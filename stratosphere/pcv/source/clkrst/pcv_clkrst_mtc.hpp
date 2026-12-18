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

#pragma once
#include <stratosphere.hpp>
#include "pcv_clkrst_mtc_timing_table_mariko.hpp"
#include "pcv_clkrst_mtc_timing_table_erista.hpp"

namespace ams::pcv::clkrst {

    constexpr float GetClockPeriodNs(u32 rate_khz) {
        return static_cast<float>(1000000.0 / rate_khz);
    }

    inline u32 ReadMcRegister(dd::PhysicalAddress address) {
        constexpr dd::PhysicalAddress McBase = 0x70019000;
        u32 value = 0;
        address += McBase;
        R_ABORT_UNLESS(svc::ReadWriteRegister(std::addressof(value), address, 0, 0));
        return value;
    }

    inline void WriteMcRegister(dd::PhysicalAddress address, u32 value) {
        constexpr dd::PhysicalAddress McBase = 0x70019000;
        u32 out_value = 0;
        address += McBase;
        R_ABORT_UNLESS(svc::ReadWriteRegister(std::addressof(out_value), address, 0xFFFFFFFF, value));
    }

    enum MtcMode : u32 {
        MtcMode_Switch         = 0,
        MtcMode_Train          = 1,
        MtcMode_TrainAndSwitch = 2,
    };

    class MtcOpsBase {
        private:
        public:
            virtual void *GetTable()                                    const = 0;
            virtual u32 GetTableCount()                                 const = 0;
            virtual u32 GetRevision(u32 index)                          const = 0;
            virtual u32 GetRateKhz(u32 index)                           const = 0;
            virtual u32 GetMinMillivolts(u32 index)                     const = 0;
            virtual bool IsTrained(u32 index)                           const = 0;
            virtual bool NeedsTraining(u32 index)                       const = 0;
            virtual s32 PeriodicCompensation(u32 index)                       = 0;
            virtual bool SetClockRate(u32 next_khz, u32 prev_khz, MtcMode mode) = 0;
    };

    class SocMtcOpsBase {
        protected:
            static inline constinit uintptr_t s_emc_mapping  = 0;
            static inline constinit uintptr_t s_emc0_mapping = 0;
            static inline constinit uintptr_t s_emc1_mapping = 0;
        protected:
            static uintptr_t GetEmcRegisterAddress(dd::PhysicalAddress address) {
                const u32 offset = address & 0xFFF;
                switch (address & ~0xFFF) {
                    case EMC_BASE:  return s_emc_mapping  + offset;
                    case EMC0_BASE: return s_emc0_mapping + offset;
                    case EMC1_BASE: return s_emc1_mapping + offset;
                    AMS_UNREACHABLE_DEFAULT_CASE();
                }
            }
        public:
            static void SetEmcMappings(uintptr_t emc, uintptr_t emc0, uintptr_t emc1) {
                s_emc_mapping  = emc;
                s_emc0_mapping = emc0;
                s_emc1_mapping = emc1;
            }
    };

    class MarikoMtcOps : public SocMtcOpsBase {
        public:
            using Table = mariko::EmcDvfsTimingTable;
        private:
            static inline constinit bool s_did_first_training = false;
            static inline constinit bool s_fsp_for_next_freq  = false;
        private:
            static u32 ActualOscClocks(u32 in);
            static u32 DivideUpFloat(u32 a, u32 b);
            static u32 GetDllState(Table &timing);
            static u32 SetShadowBypass(u32 val, u32 emc_dbg);
            static void CcfifoWrite(u32 addr, u32 data, u32 wait);
            static int WaitForUpdate(u32 reg_offset, u32 mask, bool updated, u32 fbio_cfg7);
            static void TimingUpdate(u32 fbio_cfg7);
            static void ChangeDllSrc(Table &dst_timing, u32 next_clk_src);
            static void DllPrelock(Table &dst_timing, bool training_enabled, u32 next_clk_src);
            static void DllDisable(u32 fbio_cfg7);
            static void PllDisable(u32 dst_clk_src);
            static void StartPeriodicCompensation();
            static u32 UpdateClockTreeDelay(Table &src_timing, Table &dst_timing, u32 dram_dev_num, u32 mode, int type);
            static uint32_t ApplyPeriodicCompensationTrimmer(Table &timing, uint32_t trim_reg);
            static u32 PeriodicCompensationHandler(int type, u32 dram_dev_num, Table &src_timing, Table &dst_timing);
            static void DvfsPowerRampDown(Table &src_timing, Table &dst_timing, bool flip_backward, u32 vtt_vdda_channel);
            static u32 DvfsPowerRampUp(u32 dst_clock_period, bool flip_backward, Table &src_timing, Table &dst_timing, u32 training);
            static void CleanupActiveShadowCopy(Table &src_timing, Table &dst_timing);
        public:
            static s32 PeriodicCompensation(Table &table);
            static u32 SelectClockSource(const Table &src, const Table &dst, bool &next_is_pllmb);
            static void UpdateNextPll(const Table &src, const Table &dst, bool &next_is_pllmb);
            static void AfterSwitch(Table &dst, u32 table_count);
            static void ChangeFrequency(Table &src, Table &dst, u32 training, u32 clk_src);
            static void Train(Table &src, Table &dst, u32 clk_src);
    };

    class EristaMtcOps : public SocMtcOpsBase {
        public:
            using Table = erista::EmcDvfsTimingTable;
        private:
            static inline constinit bool s_did_first_training = false;
            static inline constinit bool s_fsp_for_next_freq  = false;
        private:
            static u32 ActualOscClocks(u32 in);
            static u32 GetDllState(Table &timing);
            static void SetShadowBypass(u32 val);
            static void CcfifoWrite(u32 addr, u32 data, u32 wait);
            static int WaitForUpdate(u32 reg_offset, u32 mask, bool updated, u32 fbio_cfg7);
            static void TimingUpdate(u32 fbio_cfg7);
            static void ChangeDllSrc(Table &dst_timing, u32 next_clk_src);
            static u32 DllPrelock(Table &dst_timing, bool training_enabled, u32 next_clk_src);
            static void DllDisable(u32 fbio_cfg7);
            static void DllEnableStall(u32 fbio_cfg7);
            static void StartPeriodicCompensation();
            static u32 UpdateClockTreeDelay(Table &src_timing, Table &dst_timing, u32 dram_dev_num, u32 fbio_cfg7, int type);
            static uint32_t ApplyPeriodicCompensationTrimmer(Table &dst_timing, uint32_t offset);
            static u32 PeriodicCompensationHandler(int type, u32 dram_dev_num, u32 fbio_cfg7, Table &src_timing, Table &dst_timing);
            static uint32_t DvfsPowerRampDown(bool flip_backward, Table &src_timing, Table &dst_timing, uint32_t clk);
            static uint32_t DvfsPowerRampUp(bool flip_backward, Table &src_timing, Table &dst_timing, uint32_t training, uint32_t clk);
            static void CleanupActiveShadowCopy(Table &src_timing, Table &dst_timing);
        public:
            static s32 PeriodicCompensation(Table &table);
            static u32 SelectClockSource(const Table &src, const Table &dst, bool &next_is_pllmb);
            static void UpdateNextPll(const Table &src, const Table &dst, bool &next_is_pllmb);
            static void AfterSwitch(Table &dst, u32 table_count);
            static void ChangeFrequency(Table &src, Table &dst, u32 training, u32 clk_src);
            static void Train(Table &src, Table &dst, u32 clk_src);
    };

    template<typename SocOps>
    class MtcOpsImpl final : public MtcOpsBase {
        private:
            using Table = typename SocOps::Table;

            std::span<Table> m_tables{};
            bool m_next_is_pllmb{};
        private:
            Table *FindTable(u32 rate_khz) const {
                for (Table &table : m_tables) {
                    if (table.rate_khz == rate_khz) {
                        return std::addressof(table);
                    }
                }
                return nullptr;
            }
        public:
            void *GetTable() const override                { return m_tables.data(); }
            void Initialize(std::span<Table> tables)       { m_tables = tables; }
            u32 GetTableCount() const override             { return m_tables.size(); }
            u32 GetRevision(u32 index) const override      { return m_tables[index].rev; }
            u32 GetRateKhz(u32 index) const override       { return m_tables[index].rate_khz; }
            u32 GetMinMillivolts(u32 index) const override { return m_tables[index].min_volt; }
            bool IsTrained(u32 index) const override       { return m_tables[index].trained != 0; }

            bool NeedsTraining(u32 index) const override {
                return m_tables[index].needs_training && !this->IsTrained(index);
            }

            s32 PeriodicCompensation(u32 index) override {
                Table &table = m_tables[index];
                return table.periodic_training ? SocOps::PeriodicCompensation(table) : 0;
            }

            bool SetClockRate(u32 next_khz, u32 prev_khz, MtcMode mode) override {
                Table *src = this->FindTable(prev_khz);
                Table *dst = this->FindTable(next_khz);
                if (src == nullptr || dst == nullptr) {
                    return false;
                }

                const u32 clk_src = SocOps::SelectClockSource(*src, *dst, m_next_is_pllmb);

                switch (mode) {
                    case MtcMode_Switch:
                        SocOps::ChangeFrequency(*src, *dst, 0, clk_src);
                        SocOps::AfterSwitch(*dst, m_tables.size());
                        break;
                    case MtcMode_Train:
                        SocOps::Train(*src, *dst, clk_src);
                        SocOps::UpdateNextPll(*src, *dst, m_next_is_pllmb);
                        break;
                    case MtcMode_TrainAndSwitch:
                        SocOps::Train(*src, *dst, clk_src);
                        SocOps::ChangeFrequency(*src, *dst, 0, clk_src);
                        break;
                    default:
                        return false;
                }

                return true;
            }
    };

    enum DramId : u64 {
        ICOSA_4GB_SAMSUNG_K4F6E304HB_MGCH        = 0,
        ICOSA_4GB_HYNIX_H9HCNNNBPUMLHR_NLE       = 1,
        ICOSA_4GB_MICRON_MT53B512M32D2NP_062_WTC = 2,
        ICOSA_6GB_SAMSUNG_K4FHE3D4HM_MGCH        = 4,
        ICOSA_8GB_SAMSUNG_K4FBE3D4HM_MGXX        = 7,

        HOAG_4GB_HYNIX_H9HCNNNBKMMLXR_NEE        = 3,
        AULA_4GB_HYNIX_H9HCNNNBKMMLXR_NEE        = 5,
        IOWA_4GB_HYNIX_H9HCNNNBKMMLXR_NEE        = 6,

        IOWA_4GB_SAMSUNG_K4U6E3S4AM_MGCJ         = 8,
        IOWA_8GB_SAMSUNG_K4UBE3D4AM_MGCJ         = 9,
        IOWA_4GB_HYNIX_H9HCNNNBKMMLHR_NME        = 10,
        IOWA_4GB_MICRON_MT53E512M32D2NP_046_WTE  = 11,

        HOAG_4GB_SAMSUNG_K4U6E3S4AM_MGCJ         = 12,
        HOAG_8GB_SAMSUNG_K4UBE3D4AM_MGCJ         = 13,
        HOAG_4GB_HYNIX_H9HCNNNBKMMLHR_NME        = 14,
        HOAG_4GB_MICRON_MT53E512M32D2NP_046_WTE  = 15,

        IOWA_4GB_SAMSUNG_K4U6E3S4AA_MGCL         = 17,
        IOWA_8GB_SAMSUNG_K4UBE3D4AA_MGCL         = 18,
        HOAG_4GB_SAMSUNG_K4U6E3S4AA_MGCL         = 19,

        IOWA_4GB_SAMSUNG_K4U6E3S4AB_MGCL         = 20,
        HOAG_4GB_SAMSUNG_K4U6E3S4AB_MGCL         = 21,
        AULA_4GB_SAMSUNG_K4U6E3S4AB_MGCL         = 22,

        HOAG_8GB_SAMSUNG_K4UBE3D4AA_MGCL         = 23,
        AULA_4GB_SAMSUNG_K4U6E3S4AA_MGCL         = 24,

        IOWA_4GB_MICRON_MT53E512M32D2NP_046_WTF  = 25,
        HOAG_4GB_MICRON_MT53E512M32D2NP_046_WTF  = 26,
        AULA_4GB_MICRON_MT53E512M32D2NP_046_WTF  = 27,

        AULA_8GB_SAMSUNG_K4UBE3D4AA_MGCL         = 28,

        IOWA_4GB_HYNIX_H54G46CYRBX267            = 29,
        HOAG_4GB_HYNIX_H54G46CYRBX267            = 30,
        AULA_4GB_HYNIX_H54G46CYRBX267            = 31,

        IOWA_4GB_MICRON_MT53E512M32D1NP_046_WTB  = 32,
        HOAG_4GB_MICRON_MT53E512M32D1NP_046_WTB  = 33,
        AULA_4GB_MICRON_MT53E512M32D1NP_046_WTB  = 34,
    };

}
