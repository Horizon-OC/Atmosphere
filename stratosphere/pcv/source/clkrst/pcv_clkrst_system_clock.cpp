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
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_system_clock.hpp"
#include "pcv_clkrst_device_info.hpp"
#include "pcv_clkrst_pll_data.hpp"
#include "pcv_clkrst_pll_source.hpp"
#include "pcv_clkrst_table_util.hpp"
#include "pcv_clkrst_table_util.hpp"
#include "pcv_clkrst_pll.hpp"
#include "../pcv_hardware_type.hpp"

namespace ams::pcv::clkrst {

    namespace {

        void ConfigureBurstPolicy(u32 policy_register, u32 src, u32 source_mask) {
            constexpr u32 SourceIdleShift  = 0;
            constexpr u32 SourceRunShift   = 4;
            constexpr u32 SourceIrqShift   = 8;
            constexpr u32 SourceFiqShift   = 12;
            constexpr u32 SysStateShift    = 28;
            constexpr u32 SysStateRun      = 2;

            src &= source_mask;

            /* Configure the policy */
            const u32 policy = (SysStateRun << SysStateShift) | (src << SourceFiqShift) | (src << SourceIrqShift) | (src << SourceRunShift) | (src << SourceIdleShift);
            WriteCarReg(policy_register, policy);
        }

        void ConfigureDivider(u32 reg, u32 dividend, u32 divisor) {
            constexpr u32 DividendShift = 8;
            constexpr u32 FieldMask     = 0xFF;
            constexpr u32 EnableDivisor = BIT(31);

            const u32 value = EnableDivisor | ((dividend & FieldMask) << DividendShift) | (divisor & FieldMask);

            /* NOTE: Nintendo does not perform databarrier synchronization here. */
            WriteCarReg(reg, value);
        }

        void ConfigureSuperDivider(u32 reg, u32 extra_bits, u32 dividend, u32 divisor) {
            constexpr u32 EnableDivisor = BIT(31);
            constexpr u32 DividendShift = 8;
            constexpr u32 FieldMask     = 0xFF;

            WriteCarReg(reg, EnableDivisor | extra_bits | ((dividend & FieldMask) << DividendShift) | (divisor & FieldMask));
        }

        inline void EnsurePllpEnabled(u32 source) {
            constexpr u32 SourcePllpOut0 = 4;
            constexpr u32 SourcePllpOut4 = 5;

            if (source == SourcePllpOut0 || source == SourcePllpOut4) {
                constexpr u32 EnablePllp = BIT(31);
                WriteClkReg(CLK_RST_CONTROLLER_CLK_ENB_Y_SET, EnablePllp);
            }
        }

        inline void ConfigureHclk(u32 divisor) {
            constexpr u32 RateShift = 4;
            constexpr u32 RateMask  = 0x3;

            u32 reg = ReadCarReg(CLK_RST_CONTROLLER_CLK_SYSTEM_RATE);
            reg &= ~(RateMask << RateShift);
            reg |= (divisor & RateMask) << RateShift;
            WriteCarReg(CLK_RST_CONTROLLER_CLK_SYSTEM_RATE, reg);
        }

        inline void ConfigurePclk(u32 divisor) {
            constexpr u32 RateShift = 0;
            constexpr u32 RateMask  = 0x3;

            u32 reg = ReadCarReg(CLK_RST_CONTROLLER_CLK_SYSTEM_RATE);
            reg &= ~(RateMask << RateShift);
            reg |= (divisor & RateMask) << RateShift;
            WriteCarReg(CLK_RST_CONTROLLER_CLK_SYSTEM_RATE, reg);
        }

        inline bool UseSclkPllSource(u32 freq_khz) {
            return freq_khz <= 204000 || freq_khz == 408000;
        }

        ClkSclkSource SelectSclkSource(u32 freq_khz) {
            constexpr u32 PllpMaxFreqKhz  = 204000;
            constexpr u32 PllpFullFreqKhz = 408000;

            if (freq_khz <= PllpMaxFreqKhz || freq_khz == PllpFullFreqKhz) {
                return ClkSclkSource_Pllp;
            }

            return ClkSclkSource_PllC4Out;
        }

        u32 PrepareSclkRoot(const ClkPllInfo &pll, ClkSclkSource source) {
            constexpr u32 PllpRootKhz = 816000;

            if (source == ClkSclkSource_Pllp) {
                return PllpRootKhz;
            }

            const u32 pllc4_khz = GetNodeFreq(ClkSourceId_PllC40);
            AMS_ABORT_UNLESS(pllc4_khz != 0);

            ConfigurePllOut(pll, 0);
            SetNodeFreq(ClkSourceId_PllC43, pllc4_khz);

            return pllc4_khz * 2;
        }

        u32 CalcSclkDivisor(u32 root_khz, u32 freq_khz) {
            constexpr u32 MaxDivisor  = 0xFF;
            constexpr u32 DivisorBias = 2;

            const u32 ratio = (root_khz + freq_khz - 1) / freq_khz;
            const u32 field = (ratio >= DivisorBias) ? (ratio - DivisorBias) : 0;

            return std::min(field, MaxDivisor);
        }

        u32 CalcSclkFreq(u32 root_khz, u32 divisor) {
            constexpr u32 DivisorBias = 2;

            return (root_khz + divisor + DivisorBias - 1) / (divisor + DivisorBias);
        }

        void UpdateSocDvfs(void *dvfs, u32 freq_khz) {
            AMS_UNUSED(dvfs);
            AMS_UNUSED(freq_khz);
            AMS_ABORT("TODO");
        }

        void DisablePllOut(const ClkPllInfo &pll) {
            const u32 reg     = ReadCarReg(pll.out_reg);
            const u32 cleared = reg & ~((1u << pll.out_rstn_bit) | (1u << pll.out_clken_bit));

            if (cleared != reg) {
                WriteClkReg(pll.out_reg, cleared);
            }
        }

        inline bool SetPllA1Freq(u32 freq_khz) {
            return SetPllClockSrcFreq(FindPllIndex("PLLA1"), freq_khz, PllConfigFlag_IgnoreEnabledChildren);
        }

        bool SetSclkFreq(ClkSystemInfo &info, u32 freq_khz) {
            constexpr u32 PclkDivisor = 1;
            constexpr u32 HclkDivisor = 0;
            static constinit bool bus_clocks_configured = false;

            /* Get pll info */
            const ClkPllInfo &pll = GetPllInfoTable()[FindPllIndex("PLLC43")];

            if (!bus_clocks_configured) {
                /* Configure the peripheral and high speed bus */
                ConfigureSystemClock(ClkSystemInfoType_Pclk, 0, 0, PclkDivisor);
                ConfigureSystemClock(ClkSystemInfoType_Hclk, 0, 0, HclkDivisor);
                bus_clocks_configured = true;
            }

            const u32 old_khz = info.source->freq_khz;

            /* Nothing left to configure. */
            if (old_khz == freq_khz && info.dvfs != nullptr) {
                return true;
            }

            /* Get clock source */
            const ClkSclkSource source = SelectSclkSource(freq_khz);
            const u32 root_khz         = PrepareSclkRoot(pll, source);

            /* Get new and old divisors. */
            const u32 divisor     = CalcSclkDivisor(root_khz, freq_khz);
            const u32 sclk_khz    = CalcSclkFreq(root_khz, divisor);
            const u32 old_divisor = ReadCarReg(CLK_RST_CONTROLLER_CLK_SOURCE_SYS);

            if (info.dvfs != nullptr && old_khz < sclk_khz) {
                UpdateSocDvfs(info.dvfs, sclk_khz);
            }

            if (old_divisor < divisor) {
                WriteClkReg(CLK_RST_CONTROLLER_CLK_SOURCE_SYS, divisor);
            }

            /* Configure system clock with new values. */
            ConfigureSystemClock(info.type, source, 0, 0);

            if (old_divisor > divisor) {
                WriteClkReg(CLK_RST_CONTROLLER_CLK_SOURCE_SYS, divisor);
            }

            if (info.dvfs != nullptr && old_khz > sclk_khz) {
                UpdateSocDvfs(info.dvfs, sclk_khz);
            }

            /* Disable pllp */
            if (source == ClkSclkSource_Pllp) {
                DisablePllOut(pll);
                SetNodeFreq(ClkSourceId_PllC43, 0);
            }

            /* Update node freqs */
            SetNodeFreq(ClkSourceId_SystemBus, sclk_khz);
            SetNodeFreq(ClkSourceId_Ahb, sclk_khz);
            SetNodeFreq(ClkSourceId_Apb, sclk_khz >> 1);

            return true;
        }

        bool SetAclkFreq(ClkSystemInfo &info, u32 freq_khz) {
            constexpr u32 SourcePllpOut0   = 2;
            constexpr u32 SourcePllA1OutLj = 8;
            constexpr u32 PllpDivisor      = 3;

            const ClkSourceId aclk_node = static_cast<ClkSourceId>(info.source_id);

            /* Ensure these are enabled. */
            AMS_ABORT_UNLESS(EnsureDeviceClockEnabled("ADSP"));
            AMS_ABORT_UNLESS(EnsureDeviceClockEnabled("ADSPNEON"));

            const u32 old_khz = info.source->freq_khz;

            /* Nothing left to configure. */
            if (old_khz == freq_khz && info.dvfs != nullptr) {
                return true;
            }

            if (info.dvfs != nullptr && old_khz < freq_khz) {
                UpdateSocDvfs(info.dvfs, freq_khz);
            }

            ConfigureSystemClock(info.type, SourcePllpOut0, 0, 0);

            if (!SetPllA1Freq(freq_khz)) {
                SetNodeFreq(aclk_node, GetNodeFreq(ClkSourceId_PllP0) / PllpDivisor);
                return false;
            }

            ConfigureSystemClock(info.type, SourcePllA1OutLj, 0, 0);

            if (info.dvfs != nullptr && old_khz > freq_khz) {
                UpdateSocDvfs(info.dvfs, freq_khz);
            }

            SetNodeFreq(aclk_node, GetNodeFreq(ClkSourceId_PllA1));

            return true;
        }

        u32 ReloadEmcFreq(const ClkSystemInfo &info) {
            constexpr u32 SourceShift   = 29;
            constexpr u32 DivisorMask   = 0xFF;
            constexpr u32 DivisorBias   = 2;
            constexpr u32 SourcePllmUd  = 4;
            constexpr u32 SourcePllmbUd = 5;
            constexpr u32 SourcePllmb   = 6;
            constexpr u32 SourcePllpUd  = 7;
            constexpr u32 SourcePllm    = 0;

            constexpr ClkSourceId ParentIds[] = {
                ClkSourceId_PllM,  ClkSourceId_PllC0,  ClkSourceId_PllP0,  ClkSourceId_ClkM,
                ClkSourceId_PllM,  ClkSourceId_PllMB,  ClkSourceId_PllMB,  ClkSourceId_PllP0,
            };

            /* Read the register */
            const u32 reg    = ReadCarReg(CLK_RST_CONTROLLER_CLK_SOURCE_EMC);
            const u32 source = reg >> SourceShift;

            if (!IsMariko()) {
                if (source != SourcePllm && source != SourcePllmUd) {
                    DisableMemoryPll(FindPllIndex("PLLM"));
                }
                if (source != SourcePllmbUd && source != SourcePllmb) {
                    DisableMemoryPll(FindPllIndex("PLLMB"));
                }
            }

            /* Reload clock sources */
            ReloadSourceClocks();

            u32 freq_khz = GetNodeFreq(ParentIds[source]);
            if (source != SourcePllmUd && source != SourcePllmbUd && source != SourcePllpUd) {
                freq_khz = (freq_khz * 2) / ((reg & DivisorMask) + DivisorBias);
            }

            /* Set the node freq. */
            SetNodeFreq(static_cast<ClkSourceId>(info.source_id), freq_khz);

            /* return the ram frequency. */
            return freq_khz;
        }

    }

    bool ConfigureSystemClock(ClkSystemInfoType type, u32 source, u32 dividend, u32 divisor) {
        switch (type) {
            /* Configure system bus clock. */
            case ClkSystemInfoType_Sclk: {
                constexpr u32 SourceMask = 0x7;
                ConfigureBurstPolicy(CLK_RST_CONTROLLER_SCLK_BURST_POLICY, source, SourceMask);
                ConfigureDivider(CLK_RST_CONTROLLER_SUPER_SCLK_DIVIDER, dividend, divisor);
                break;
            }
            /* Configure cpu cluster clock */
            case ClkSystemInfoType_Cclk: {
                constexpr u32 SourceMask = 0xF;
                EnsurePllpEnabled(source);
                ConfigureBurstPolicy(CLK_RST_CONTROLLER_CCLKG_BURST_POLICY, source, SourceMask);

                constexpr u32 SuperCclkgDividerUseThermControls = BIT(30);
                if ((ReadCarReg(CLK_RST_CONTROLLER_SUPER_CCLKG_DIVIDER) & SuperCclkgDividerUseThermControls) == 0) {
                    ConfigureDivider(CLK_RST_CONTROLLER_SUPER_CCLKG_DIVIDER, dividend, divisor);
                }
                break;
            }
            /* Configure high-speed bus clock */
            case ClkSystemInfoType_Hclk: {
                ConfigureHclk(divisor);
                break;
            }
            /* Configure peripheral bus clock */
            case ClkSystemInfoType_Pclk: {
                ConfigurePclk(divisor);
                break;
            }
            /* Configure audio dsp clock */
            case ClkSystemInfoType_Aclk: {
                constexpr u32 SourcePllpOut0      = 2;
                constexpr u32 SourceClkM          = 6;
                constexpr u32 SourcePllA1OutLj    = 8;
                constexpr u32 ClkEnbPllpAdsp      = BIT(27);
                constexpr u32 AclkClkDivisor      = 4;
                constexpr u32 AclkClkDivisorShift = 16;

                if (source != SourcePllpOut0 && source != SourceClkM && source != SourcePllA1OutLj) {
                    return false;
                }

                /* Configure the super divider */
                ConfigureSuperDivider(CLK_RST_CONTROLLER_SUPER_ACLK_DIVIDER, AclkClkDivisor << AclkClkDivisorShift, dividend, divisor);

                /* Ensure it's enabled.*/
                if (source == SourcePllpOut0) {
                    WriteClkReg(CLK_RST_CONTROLLER_CLK_ENB_X_SET, ClkEnbPllpAdsp);
                }

                constexpr u32 SourceMask = 0xF;
                ConfigureBurstPolicy(CLK_RST_CONTROLLER_ACLK_BURST_POLICY, source, SourceMask);
                break;
            }
            case ClkSystemInfoType_Emc:
            default: {
                break;
            }
        }

        AMS_UNUSED(ReadCarReg(CLK_RST_CONTROLLER_CLK_SYSTEM_RATE));
        SleepUs(2);

        return true;
    }

    bool SetSpecialClockModuleFreq(const ClkSystemInfoType type, u32 freq_khz) {
        /* Get system info */
        ClkSystemInfo &info = GetClkSystemInfoTable()[type];

        /* Return on invalid freqs. */
        if (freq_khz <= 0) {
            return false;
        }

        /* Ensure we're not outside the operating range */
        freq_khz = std::min(info.max_freq_khz, freq_khz);

        switch (info.type) {
            case ClkSystemInfoType_Sclk: {
                return SetSclkFreq(info, freq_khz);
            }
            case ClkSystemInfoType_Aclk:
                return SetAclkFreq(info, freq_khz);
            default:
                break;
        }

        return false;
    }

    s32 GetSpecialClockModuleFreq(const ClkSystemInfoType type) {
        /* Get system info */
        ClkSystemInfo &info = GetClkSystemInfoTable()[type];

        switch (type) {
            case ClkSystemInfoType_Sclk:
            case ClkSystemInfoType_Aclk: {
                return info.source->freq_khz;
            }
            case ClkSystemInfoType_Emc: {
                return ReloadEmcFreq(info);
            }
            default: {
                /* Not implemented by neither us nor nintendo/nvidia. */
                return -1;
            }
        }
    }

}
