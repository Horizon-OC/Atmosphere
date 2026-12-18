/*
 * Copyright (c) Atmosphère-NX
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stratosphere.hpp>
#include "pcv_clkrst_car.hpp"
#include "pcv_clkrst_device_info.hpp"
#include "pcv_clkrst_dvfs.hpp"
#include "pcv_clkrst_mtc.hpp"
#include "pcv_clkrst_system_clock.hpp"
#include "pcv_clkrst_soc_dvfs.hpp"
#include "pcv_clkrst_mtc_mariko.hpp"
#include "pcv_clkrst_mtc_erista.hpp"
#include "../pcv_hardware_type.hpp"
#include "stratosphere/clkrst/clkrst_types.hpp"

namespace ams::pcv::clkrst {

    namespace  {

        struct EmcDvfsState {
            void *tables;
            Dvfs *dvfs;
            u32 table_count;
            u32 current_rate_hz;
            bool is_mariko;
            u32 last_rate_change_us;
            u32 suspended_rate_hz;
            os::SdkMutex mutex{};
            s32 millivolts[DvfsTableEntryCount];
        };

        EmcDvfsState g_emc_dvfs_state{};

        constinit MtcOpsImpl<EristaMtcOps> g_erista_mtc_ops;
        constinit MtcOpsImpl<MarikoMtcOps> g_mariko_mtc_ops;
        constinit MtcOpsBase *g_mtc_ops = nullptr;

        struct DvbEntry {
            s64 rate_khz;
            s32 millivolts[3];
        };

        constinit DvbEntry g_dvb_table[DvfsTableEntryCount] = {
            {  204000, { 637, 637, 637, } },
            {  408000, { 637, 637, 637, } },
            {  800000, { 637, 637, 637, } },
            { 1065600, { 637, 637, 637, } },
            { 1331200, { 650, 637, 637, } },
            { 1600000, { 675, 650, 637, } },
        };

        u32 RecordBootEmcDvfsState(bool is_mariko) {
            g_emc_dvfs_state.is_mariko = is_mariko;
            s32 boot_hz               = GetSpecialClockModuleFreq(ClkSystemInfoType_Emc) * 1000;
            AMS_ABORT_UNLESS(boot_hz != - 1);
            g_emc_dvfs_state.current_rate_hz = boot_hz;
            g_emc_dvfs_state.last_rate_change_us = os::ConvertToTimeSpan(os::GetSystemTick()).GetMicroSeconds();

            return boot_hz;
        }

        void MapEmcAddresses() {
            constexpr dd::PhysicalAddress EmcAddress  = 0x7001B000;
            constexpr dd::PhysicalAddress Emc0Address = 0x7001E000;
            constexpr dd::PhysicalAddress Emc1Address = 0x7001F000;
            constexpr size_t              EmcSize     = 0x1000;

            const uintptr_t emc_mapping  = dd::QueryIoMapping(EmcAddress,  EmcSize);
            const uintptr_t emc0_mapping = dd::QueryIoMapping(Emc0Address, EmcSize);
            const uintptr_t emc1_mapping = dd::QueryIoMapping(Emc1Address, EmcSize);

            AMS_ABORT_UNLESS(emc_mapping  != 0);
            AMS_ABORT_UNLESS(emc0_mapping != 0);
            AMS_ABORT_UNLESS(emc1_mapping != 0);

            SocMtcOpsBase::SetEmcMappings(emc_mapping, emc0_mapping, emc1_mapping);
        }

        DramId GetDramId() {
            splInitialize();

            /* Get the dram id. */
            u64 dram_id_config = 0;
            R_ABORT_UNLESS(splGetConfig(SplConfigItem_DramId, std::addressof(dram_id_config)));
            splExit();

            return static_cast<DramId>(dram_id_config);
        }

        void InitializeMtcOps(bool is_mariko) {
            DramId dram_id = GetDramId();
            /* Initialize the tabls. */
            if (is_mariko) {
                InitializeMarikoMtcTables(g_mariko_mtc_ops, dram_id);
                g_mtc_ops = std::addressof(g_mariko_mtc_ops);
            } else {
                InitializeEristaMtcTables(g_erista_mtc_ops, dram_id);
                g_mtc_ops = std::addressof(g_erista_mtc_ops);
            }
        }

        void SetEmcTableState() {
            g_emc_dvfs_state.tables      = g_mtc_ops->GetTable();
            g_emc_dvfs_state.table_count = g_mtc_ops->GetTableCount();

            AMS_ABORT_UNLESS(g_emc_dvfs_state.table_count < DvfsTableEntryCount);
        }

        u32 GetFrequencyIndex(u32 hz) {
            for (u32 i = 0; i < g_emc_dvfs_state.table_count; ++i) {
                if (g_mtc_ops->GetRateKhz(i) * 1000 >= hz) {
                    return i;
                }
            }

            return g_emc_dvfs_state.table_count;
        }

        void ExtendSwitchInterval() {
            u64 current_time_us = os::ConvertToTimeSpan(os::GetSystemTick()).GetMicroSeconds();
            u32 delta = current_time_us - g_emc_dvfs_state.last_rate_change_us;
            constexpr u64 MinSwitchDelay = 100;
            if (delta < MinSwitchDelay) {
                SleepUs(MinSwitchDelay - delta);
            }
        }

        void FialEmcFrequency(u32 table_hz) {
            u32 fialed_idx = GetFrequencyIndex(table_hz);
            u32 fialed_hz  = g_mtc_ops->GetRateKhz(fialed_idx) * 1000;
            g_emc_dvfs_state.current_rate_hz = fialed_hz;
        }

        bool IsSetEmcRateInMargin(u32 target_hz) {
            s32 new_rate = GetSpecialClockModuleFreq(ClkSystemInfoType_Emc);
            const s32 freq_margin = IsMariko() ? 1000 : 0;

            return static_cast<u32>(new_rate) == target_hz || static_cast<u32>(new_rate) <= freq_margin + target_hz;
        }

        bool SetEmcDvfsFreqImpl(u32 rate_hz, MtcMode mode) {
            u32 idx = 0;
            u32 table_hz = 0;

            u64 current_hz = g_emc_dvfs_state.current_rate_hz;

            /* Get the frequency index for the table. */
            idx = GetFrequencyIndex(rate_hz);
            table_hz = g_mtc_ops->GetRateKhz(idx) * 1000;

            AMS_ABORT_UNLESS(mode == MtcMode_Switch || g_emc_dvfs_state.dvfs == nullptr);

            /* Raise voltage first if going faster. */
            if (g_emc_dvfs_state.dvfs && rate_hz > current_hz) {
                UpdateSocDvfs(*g_emc_dvfs_state.dvfs, idx, SocDvfsMode_Update);
            }

            /* Ensure the last frequency switch was at least 100us ago. */
            ExtendSwitchInterval();

            /* Set our new clock rate. */
            if (!g_mtc_ops->SetClockRate(table_hz / 1000, current_hz / 1000, mode)) {
                return false;
            }

            /* Drop voltage when lowering clock */
            if (g_emc_dvfs_state.dvfs && table_hz < current_hz) {
                UpdateSocDvfs(*g_emc_dvfs_state.dvfs, idx, SocDvfsMode_Update);
            }

            /* Check if our frequency is within a margin. */
            if (IsSetEmcRateInMargin(table_hz)) {
                g_emc_dvfs_state.current_rate_hz = table_hz;
                return true;
            }

            /* The frequency is off, set the next closest freq */
            FialEmcFrequency(table_hz);

            return true ;
        }

        bool HasTables() {
            if (g_emc_dvfs_state.tables != nullptr) {
                return g_emc_dvfs_state.table_count != 0;
            } else {
                return false;
            }
        }

        bool SetEmcDvfsFreq(u32 rate_hz, MtcMode mode) {
            if (!HasTables()) {
                /* If we don't have tables, only succeed if we don't have to set the frequency :P */
                return g_emc_dvfs_state.current_rate_hz == rate_hz;
            }

            std::scoped_lock lk(g_emc_dvfs_state.mutex);
            return SetEmcDvfsFreqImpl(rate_hz, mode);
        }

        void DoMemoryTraining() {
            /* Train all frequencies. */
            for (u32 i = 0; i < g_emc_dvfs_state.table_count; ++i) {
                u32 train_hz = g_mtc_ops->GetRateKhz(i) * 1000;
                SetEmcDvfsFreq(train_hz, MtcMode_Train);

                if (train_hz != g_emc_dvfs_state.current_rate_hz) {
                    /* Failed to train? */
                    break;
                }
            }
        }

        NORETURN void PeriodicCompensationHandler(void *) {
            /* We can't do periodic compensation without a proper table. */
            AMS_ABORT_UNLESS(g_emc_dvfs_state.table_count != 0);

            /* As long as we have tables, continue doing periodic compensation every 100ms */
            while (g_emc_dvfs_state.table_count) {
                os::SleepThread(TimeSpan::FromMilliSeconds(100));

                std::scoped_lock lk (g_emc_dvfs_state.mutex);

                u32 current_hz = g_emc_dvfs_state.current_rate_hz;
                u32 idx = GetFrequencyIndex(current_hz);
                AMS_ABORT_UNLESS(idx < g_emc_dvfs_state.table_count);

                /* Perform periodic compensation. */
                g_mtc_ops->PeriodicCompensation(idx);
            }

            AMS_ABORT();
        }

        bool CreatePeriodicCompensationHandler() {
            static constinit os::ThreadType compensation_thread;
            /* Nintendo/Nvidia use 0x8000 here, but 0x2000 should be enough. */
            alignas(os::ThreadStackAlignment) static constinit u8 thread_stack[0x2000];

            if (R_FAILED(os::CreateThread(std::addressof(compensation_thread), PeriodicCompensationHandler, nullptr, thread_stack, sizeof(thread_stack), AMS_GET_SYSTEM_THREAD_PRIORITY(pcv, ClkrstPeriodicCompensationHandler)))) {
                return false;
            }

            return true;
        }

        s32 GetMarikoEmcMinMillivolts(u32 rate_hz) {
            u32 proces_id = GetProcessId();

            for (const auto &entry : g_dvb_table) {
                if (entry.rate_khz * 1000 >= rate_hz) {
                    /* High speedo consoles need lower voltage and vice versa */
                    return entry.millivolts[proces_id];
                }
            }

            return -1;
        }

        void SetupEmcDvfs(bool is_mariko) {
            Dvfs *emc_dvfs = GetSocDvfs("EMC");

            /* NOTE: Nintendo/nvidia do not check if this succeeds */
            AMS_ABORT_UNLESS(emc_dvfs != nullptr);

            g_emc_dvfs_state.dvfs = emc_dvfs;

            /* Initialize frequencies in the dvfs table. */
            for (u32 i = 0; i < g_emc_dvfs_state.table_count; ++i) {
                u32 rate_hz = g_mtc_ops->GetRateKhz(i) * 1000;
                g_emc_dvfs_state.dvfs->freqs[i] = rate_hz;

                /* Also set the minimum voltage. */
                s32 min_millivolt;
                if (is_mariko) {
                    min_millivolt = GetMarikoEmcMinMillivolts(rate_hz);
                } else {
                    min_millivolt = g_mtc_ops->GetMinMillivolts(i);
                }

                AMS_ABORT_UNLESS(min_millivolt != -1);

                g_emc_dvfs_state.millivolts[i] = min_millivolt;
            }

            const u32 last_index = g_emc_dvfs_state.table_count - 1;
            AMS_ABORT_UNLESS(g_emc_dvfs_state.millivolts[last_index] <= emc_dvfs->rail->nominal_millivolts);
            emc_dvfs->millivolts = g_emc_dvfs_state.millivolts;
            emc_dvfs->num_freqs = g_emc_dvfs_state.table_count;
        }

    }

    void InitializeEmcDvfs(bool is_mariko) {
        /* read the current state */
        u32 boot_hz = RecordBootEmcDvfsState(is_mariko);

        /* Map emc, emc0 and emc1 */
        MapEmcAddresses();

        /* Initialize ops */
        InitializeMtcOps(is_mariko);

        /* Fill the emc state with our tables */
        SetEmcTableState();

        u32 boot_rate_index = GetFrequencyIndex(boot_hz);
        if (g_mtc_ops->GetRateKhz(boot_rate_index) * 1000 != g_emc_dvfs_state.current_rate_hz) {
            g_emc_dvfs_state.tables = nullptr;
            return;
        }

        /* Switch to 204mhz before training. */
        SetEmcDvfsFreq(204000000, MtcMode_Switch);

        /* Train all memory frequencies. */
        DoMemoryTraining();

        /* Restore boot frequency */
        SetEmcDvfsFreq(boot_hz, MtcMode_Switch);

        /* Check if our restored frequency suddenly switched. */
        u32 current_rate_hz = GetSpecialClockModuleFreq(ClkSystemInfoType_Emc) * 1000;
        if (current_rate_hz != g_emc_dvfs_state.current_rate_hz) {
            g_emc_dvfs_state.tables = nullptr;
            return;
        }

        /* Create the periodic compensation handler to account for drift. */
        if (!CreatePeriodicCompensationHandler()) {
            g_emc_dvfs_state.tables = nullptr;
            return;
        }

        /* Setup emc dvfs. */
        SetupEmcDvfs(is_mariko);

        UpdateSocDvfs(*g_emc_dvfs_state.dvfs, boot_rate_index, SocDvfsMode_Init);
    }

}
