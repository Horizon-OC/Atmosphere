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
#include "pcv_clkrst_pll_source.hpp"
#include "pcv_clkrst_device_info.hpp"
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_device_clock_reg.hpp"
#include "pcv_clkrst_soc_dvfs.hpp"
#include "pcv_clkrst_table_util.hpp"
#include "pcv_clkrst_pll.hpp"
#include "vapours/assert.hpp"

namespace ams::pcv::clkrst {

    namespace {

        #include "pcv_clkrst_device_clock_table.inc"

        constexpr size_t DeviceClockCount = std::size(g_device_clock_table);
        static_assert(DeviceClockCount == 138);

        constinit ClkSourceId g_device_clock_source[ClkDeviceRegInfoCount] = {};

        /* TODO: Move this to compile time. */
        size_t FindDeviceClockIndex(const char *name) {
            for (size_t i = 0; i < DeviceClockCount; ++i) {
                if (strcasecmp(name, g_device_clock_table[i].name) == 0) {
                    return i;
                }
            }

            return DeviceClockCount;
        }

        void DecrementReferenceCount(u32 &ref_count) {
            if (ref_count > 0) {
                --ref_count;
            } else {
                ref_count = 0;
            }
        }

        inline bool IsSharedClockRegister(ClkDeviceClock &clock) {
            return clock.clk_enb_set_reg == clock.clk_enb_clr_reg;
        }

        inline bool HasRegisterUnset(u32 reg) {
            return reg == ClkRegNone;
        }

        void DisableClock(ClkDeviceClock &clock) {
            /* Nothing to do. */
            if (HasRegisterUnset(clock.clk_enb_clr_reg)) {
                return;
            }

            u32 enb_clr_reg = ReadCarReg(clock.clk_enb_clr_reg);

            u32 en_mask = 1 << clock.bank_bit;
            if ((enb_clr_reg & en_mask) == 0) {
                 /* Already disabled. */
                 return;
            }

            if (IsSharedClockRegister(clock)) {
                WriteClkReg(clock.clk_enb_clr_reg, enb_clr_reg & ~en_mask);
            } else {
                WriteClkReg(clock.clk_enb_clr_reg, en_mask);
            }

            /* Disable clock source. */
            if (clock.reg_info != nullptr) {
                SetDeviceClockSource(*clock.reg_info, ClkSourceId_Invalid);
            }
        }

        void EnableClock(ClkDeviceClock &clock) {
            /* Nothing to do. */
            if (HasRegisterUnset(clock.clk_enb_set_reg)) {
                return;
            }

            u32 clk_enb_value = ReadCarReg(clock.clk_enb_set_reg);

            u32 en_mask = 1 << clock.bank_bit;
            if ((clk_enb_value & en_mask) != 0) {
                /* Already enabled. */
                return;
            }

            if (IsSharedClockRegister(clock)) {
                WriteClkReg(clock.clk_enb_set_reg, clk_enb_value | en_mask);
            } else {
                WriteClkReg(clock.clk_enb_set_reg, en_mask);
            }

            /* Set clock source. */
            if (clock.reg_info != nullptr) {
                const auto source = ReadDeviceClockSource(*clock.reg_info);
                SetDeviceClockSource(*clock.reg_info, source.source_id);
            }
        }

        /* Move this into a separate file?*/
        bool DeviceSocDvfsControl(ClkDeviceClock &clock, bool enable) {
            if (clock.dvfs == nullptr) {
                return true;
            }

            Dvfs &dvfs = *static_cast<Dvfs *>(clock.dvfs);

            s32 freq_index = 0;
            if (enable) {
                const auto source = ReadDeviceClockSource(*clock.reg_info);
                if (static_cast<s32>(source.freq_khz) <= 0) {
                    return false;
                }

                freq_index = FindFreqIndex(dvfs, static_cast<u64>(source.freq_khz) * 1000);
            }

            return UpdateSocDvfs(dvfs, freq_index, SocDvfsMode_Update);
        }

        bool SetResetModule(u32 mc_client_id, u32 rst_set_reg, u32 bank_bit) {
            if (rst_set_reg == ClkRegNone) {
                return false;
            }

            constexpr u32 InvalidMcId = 0xFFFF;
            if (mc_client_id != InvalidMcId) {
                /* NOTE: Nintendo does not check if this succeeds. */
                EnterMcClientHotReset(mc_client_id);
            }

            WriteClkReg(rst_set_reg, 1 << bank_bit);

            return true;
        }

        bool ClearResetModule(u32 mc_client_id, u32 rst_clr_reg, u32 bank_bit) {
            if (rst_clr_reg == ClkRegNone) {
                return false;
            }

            WriteClkReg(rst_clr_reg, 1 << bank_bit);

            constexpr u32 InvalidMcId = 0xFFFF;
            if (mc_client_id != InvalidMcId) {
                /* NOTE: Nintendo does not check if this succeeds. */
                ExitMcClientHotReset(mc_client_id);
            }

            return true;
        }

    }

    ClkDeviceClock *FindDeviceClock(const char *name) {
        const size_t clock_index = FindDeviceClockIndex(name);
        if (clock_index == DeviceClockCount) {
            return nullptr;
        }

        return std::addressof(g_device_clock_table[clock_index]);
    }

    void SetDeviceClockSource(const ClkDeviceRegInfo &info, ClkSourceId source_id) {
        g_device_clock_source[std::addressof(info) - GetClkDeviceRegInfoTable()] = source_id;
    }

    bool SetDeviceClockEnabled(const char *name, bool enable) {
        const size_t clock_index = FindDeviceClockIndex(name);
        AMS_ABORT_UNLESS(clock_index < DeviceClockCount);

        auto &clock = g_device_clock_table[clock_index];

        if (!enable) {
            clock.touched = true;
            DecrementReferenceCount(clock.ref_count);

            if (clock.ref_count == 0) {
                /* We need to disable the clock. */
                DisableClock(clock);
                DeviceSocDvfsControl(clock, enable);
            }

            return true;
        } else {
            const bool was_touched = clock.touched;
            /* Increment reference count */
            if (clock.ref_count == 0 || was_touched) {
                ++clock.ref_count;
            }

            /* Check if we need to enable the clock */
            if (clock.ref_count != 1) {
                return true;
            }

            if (DeviceSocDvfsControl(clock, enable)) {
                EnableClock(clock);
                return true;
            }

            /* Rollback on failure */
            if (!was_touched) {
                clock.touched = false;
                return false;
            }

            DecrementReferenceCount(clock.ref_count);
            return false;
        }
    }

    bool SetDeviceReset(const char *name, bool reset) {
        auto *device_clk = FindDeviceClock(name);
        AMS_ABORT_UNLESS(device_clk != nullptr);

        if (reset) {
            if (device_clk->rst_set_reg == ClkRegNone) {
                /* Nothing to reset. */
                return false;
            }

            return SetResetModule(device_clk->mc_client_id, device_clk->rst_set_reg, device_clk->bank_bit);
        } else {
            return ClearResetModule(device_clk->mc_client_id, device_clk->rst_clr_reg, device_clk->bank_bit);
        }
    }

    bool EnsureDeviceClockEnabled(const char *name) {
        const size_t clock_index = FindDeviceClockIndex(name);
        AMS_ABORT_UNLESS(clock_index < DeviceClockCount);

        auto &clock = g_device_clock_table[clock_index];
        if (IsDeviceClockEnabled(clock.clk_enb_set_reg, clock.bank_bit)) {
            clock.touched = true;
            return true;
        }

        return SetDeviceClockEnabled(name, true);
    }

    void InitializeDeviceClocks() {
        ClkDeviceRegInfo *table = GetClkDeviceRegInfoTable();

        for (size_t i = 0; i < ClkDeviceRegInfoCount; ++i) {
            ClkDeviceRegInfo &info = table[i];

            const size_t clock_index = FindDeviceClockIndex(info.name);
            AMS_ABORT_UNLESS(clock_index < DeviceClockCount);
            g_device_clock_table[clock_index].reg_info = std::addressof(info);
            const auto &device_clock = g_device_clock_table[clock_index];

            if (IsDeviceClockEnabled(device_clock.clk_enb_set_reg, device_clock.bank_bit)) {
                g_device_clock_source[i] = ReadDeviceClockSource(info).source_id;
            }

            if (info.gate_clock_name != nullptr) {
                const size_t gate_index = FindDeviceClockIndex(info.gate_clock_name);
                AMS_ABORT_UNLESS(gate_index < DeviceClockCount);
                g_device_clock_table[gate_index].reg_info = std::addressof(info);
            }
        }
    }

    void MarkEnabledDeviceClocks() {
        for (size_t i = 0; i < DeviceClockCount; ++i) {
            ClkDeviceClock &clock = g_device_clock_table[i];

            if (IsDeviceClockEnabled(clock.clk_enb_set_reg, clock.bank_bit)) {
                clock.ref_count = 1;
            }
        }
    }

    u32 CountDevicesUsingClockSource(ClkSourceId source_id, bool enabled_only) {
        const ClkDeviceRegInfo *table = GetClkDeviceRegInfoTable();

        u32 count = 0;
        for (size_t i = 0; i < ClkDeviceRegInfoCount; ++i) {
            if (g_device_clock_source[i] != source_id) {
                continue;
            }

            const ClkDeviceRegInfo &info = table[i];
            if (enabled_only && !HasRegisterUnset(info.rst_set_reg) && ((ReadCarReg(info.rst_set_reg) >> info.bank_bit) & 1) != 0) {
                continue;
            }

            ++count;
        }

        return count;
    }

}
