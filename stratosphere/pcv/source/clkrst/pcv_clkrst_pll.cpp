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
#include "pcv_clkrst_pll.hpp"
#include <stratosphere.hpp>
#include "../pcv_hardware_type.hpp"
#include "pcv_clkrst_car.hpp"
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_pll_data.hpp"
#include "pcv_clkrst_settings.hpp"
#include "pcv_clkrst_pll_source.hpp"
#include "pcv_clkrst_mtc_timing_table_mariko.hpp"

namespace ams::pcv::clkrst {

    namespace {

        constinit const ClkPllInfo *g_clk_pll_info_table = nullptr;
        constinit u32 g_usb_plls_hw_ctrl = 0;

        constinit u8 g_pll_div_table[] = { 1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 15, 16, 18, 20, 24, 30, 32, };
        static_assert(sizeof(g_pll_div_table) == 17);

        constexpr u8 PllDivTablePow2[] = { 1, 2, 4, 8, 16, 32, 64, 128, 4, };

        constexpr size_t PllPDivMax  = std::size(g_pll_div_table) - 1;
        constexpr size_t PllDPDivMax = 7;

        constexpr u32 SdmShift    = 13;
        constexpr u32 SdmRound    = 4096;
        constexpr u32 SdmDisabled = 0x10000;
        constexpr u32 SdmDinMask  = 0xFFFF;

        constexpr u32 PllCnMisc0Reset     = BIT(30);
        constexpr u32 PllCnMisc1Iddq      = BIT(27);
        constexpr u32 PllCnMiscDefaults[] = { 0x40080000, 0x08000000, 0x1F720F05, 0x000000C4 };

        constexpr u32 PllXHwCtrlCfg         = 0x548;
        constexpr u32 PllXHwCtrlCfgSwctl    = BIT(0);
        constexpr u32 PllXMisc0Default      = 0x00040000;
        constexpr u32 PllXMisc1DefaultT210  = 0x20;
        constexpr u32 PllXMisc3Iddq         = BIT(3);

        constexpr u32 PllABaseIddq            = BIT(25);
        constexpr u32 PllAMisc0DefaultT210    = 0x12000020;
        constexpr u32 PllAMisc0DefaultT210B01 = 0x10000000;
        constexpr u32 PllAMisc2Default        = 0x04000000;

        constexpr u32 PllDMisc0SdmDinMask   = 0xFFFF;
        constexpr u32 PllDMisc0EnSdm        = BIT(16);
        constexpr u32 PllDMisc0Iddq         = BIT(20);
        constexpr u32 PllDMisc0DefaultValue = BIT(18) | PllDMisc0Iddq;
        constexpr u32 PllDMisc0DsiClkEnable = BIT(21);
        constexpr u32 PllDMisc1DefaultT210  = 0x20;

        constexpr u32 PllDssBaseIddq          = BIT(18);
        constexpr u32 PllDpSsCfgSsEnable      = BIT(30);
        constexpr u32 PllDssMisc0DefaultT210  = 0x40000020;
        constexpr u32 PllDssMisc0Default      = 0x40000000;
        constexpr u32 PllD2Misc1Default       = 0x90000000;
        constexpr u32 PllDpMisc1Default       = 0x80000000;
        constexpr u32 PllDpMisc2DefaultT210   = 0xF400F0DA;
        constexpr u32 PllDpMisc2DefaultT210B01 = 0xF600F200;
        constexpr u32 PllDpMisc3DefaultT210   = 0x2004F400;
        constexpr u32 PllDpMisc3DefaultT210B01 = 0x2005F600;

        constexpr u32 PllRefEBaseClearT210B01 = BIT(22);
        constexpr u32 PllRefEMisc0Iddq        = BIT(24);
        constexpr u32 PllRefEMisc0Lock        = BIT(27);
        constexpr u32 PllRefEMisc0Default     = 0x41000000;

        constexpr u32 PllUBaseClkEnableUsb   = BIT(21);
        constexpr u32 PllUBaseClkEnableHsic  = BIT(22);
        constexpr u32 PllUBaseClkEnableIcusb = BIT(23);
        constexpr u32 PllUBaseClkEnable48M   = BIT(25);
        constexpr u32 PllUMisc0Iddq          = BIT(31);
        constexpr u32 PllUMisc0Default       = 0xA0000000;

        constexpr u32 PllUHwPwrdnCfg0ClkSwitchSwctl  = BIT(0);
        constexpr u32 PllUHwPwrdnCfg0ClkEnableSwctl  = BIT(2);
        constexpr u32 PllUHwPwrdnCfg0UseLockdet      = BIT(6);
        constexpr u32 PllUHwPwrdnCfg0UseSwitchDetect = BIT(7);
        constexpr u32 PllUHwPwrdnCfg0SeqEnable       = BIT(24);
        constexpr u32 PllUHwPwrdnCfg0IddqPdInclude   = BIT(28);

        constexpr u32 XusbPllCfg0UtmiPllLockDlyMask = 0x3FF;
        constexpr u32 XusbPllCfg0PllULockDlyMask    = 0x3FF << 14;

        constexpr u32 UtmiPllRefKhz = 38400;

        constexpr u32 UtmipPllCfg0DivMShift = 8;
        constexpr u32 UtmipPllCfg0DivNShift = 16;
        constexpr u32 UtmipPllCfg0DivMask   = 0xFF;
        constexpr u32 UtmipPllDivP          = 1;

        constexpr u32 UtmipPllCfg1XtalFreqCountMask         = 0xFFF;
        constexpr u32 UtmipPllCfg1XtalFreqCount             = 0x80;
        constexpr u32 UtmipPllCfg1ForcePllEnablePowerdown   = BIT(14);
        constexpr u32 UtmipPllCfg1ForcePllEnablePowerup     = BIT(15);
        constexpr u32 UtmipPllCfg1ForcePllUPowerdown        = BIT(16);
        constexpr u32 UtmipPllCfg1EnableDlyCountMask        = 0x1F << 27;

        constexpr u32 UtmipPllCfg2StableCountMask        = 0xFFF << 6;
        constexpr u32 UtmipPllCfg2ForcePdSampAPowerdown  = BIT(0);
        constexpr u32 UtmipPllCfg2ForcePdSampAPowerup    = BIT(1);
        constexpr u32 UtmipPllCfg2ForcePdSampBPowerdown  = BIT(2);
        constexpr u32 UtmipPllCfg2ForcePdSampBPowerup    = BIT(3);
        constexpr u32 UtmipPllCfg2ForcePdSampDPowerdown  = BIT(24);
        constexpr u32 UtmipPllCfg2ForcePdSampDPowerup    = BIT(25);

        constexpr u32 UtmiPllHwPwrdnCfg0IddqOverride   = BIT(1);
        constexpr u32 UtmiPllHwPwrdnCfg0ClkEnableSwctl = BIT(2);
        constexpr u32 UtmiPllHwPwrdnCfg0UseLockdet     = BIT(6);
        constexpr u32 UtmiPllHwPwrdnCfg0SeqEnable      = BIT(24);
        constexpr u32 UtmiPllHwPwrdnCfg0Lock           = BIT(31);

        constexpr u32 PllEAuxPllpSel      = BIT(2);
        constexpr u32 PllEAuxUseLockdet   = BIT(3);
        constexpr u32 PllEAuxEnableSwctl  = BIT(4);
        constexpr u32 PllEAuxSsSwctl      = BIT(6);
        constexpr u32 PllEAuxSeqEnable    = BIT(24);
        constexpr u32 PllEAuxPllreSel     = BIT(28);
        constexpr u32 PllEAuxSsSeqInclude = BIT(31);

        constexpr u32 PllEMiscPts         = BIT(8);
        constexpr u32 PllEMiscLockEnable  = BIT(9);
        constexpr u32 PllEMiscIddqSwValue = BIT(13);
        constexpr u32 PllEMiscIddqSwCtrl  = BIT(14);

        constexpr u32 PllESsCntlBypassSs          = BIT(10);
        constexpr u32 PllESsCntlInterpReset       = BIT(11);
        constexpr u32 PllESsCntlSscByp            = BIT(12);
        constexpr u32 PllESsCntlCoefficientsMask  = 0x3FFFC1FF;

        constexpr size_t PllCount = std::size(impl::PllInfoTableT210);

        constinit bool g_pll_setup_done[PllCount] = {};

        constexpr auto PllSourceIds = [] {
            std::array<ClkSourceId, PllCount> ids = {};
            ids.fill(ClkSourceId_Invalid);

            ids[FindPllIndex("PLLC0")]    = ClkSourceId_PllC0;
            ids[FindPllIndex("PLLC2")]    = ClkSourceId_PllC2;
            ids[FindPllIndex("PLLC3")]    = ClkSourceId_PllC3;
            ids[FindPllIndex("PLLA1")]    = ClkSourceId_PllA1;
            ids[FindPllIndex("PLLA")]     = ClkSourceId_PllA;
            ids[FindPllIndex("PLLD0")]    = ClkSourceId_PllD0;
            ids[FindPllIndex("PLLD2")]    = ClkSourceId_PllD2;
            ids[FindPllIndex("PLLDP")]    = ClkSourceId_PllDP;
            ids[FindPllIndex("PLLREFE0")] = ClkSourceId_PllREFE0;

            return ids;
        }();

        inline size_t GetPllIndex(const ClkPllInfo &info) {
            return std::addressof(info) - g_clk_pll_info_table;
        }

        inline bool IsPllSetupDone(const ClkPllInfo &info) {
            return g_pll_setup_done[GetPllIndex(info)];
        }

        inline bool IsPllEnabled(const ClkPllInfo &info, u32 base) {
            return (base & BIT(info.enable_bit)) != 0;
        }

        u32 CountPllChildren(const ClkPllInfo &info, bool enabled_only) {
            return CountDevicesUsingClockSource(PllSourceIds[GetPllIndex(info)], enabled_only);
        }

        void FlushPllReg(u32 reg) {
            AMS_UNUSED(ReadCarReg(reg));
            __asm__ __volatile__("dsb st" ::: "memory");
            SleepUs(1);
        }

        void WritePllReg(u32 reg, u32 value) {
            WriteCarReg(reg, value);
            FlushPllReg(reg);
        }

        inline u32 SetPllDivs(const ClkPllInfo &info, u32 reg, u32 divp, u32 divn, u32 divm) {
            return (reg & ~(info.m_div_mask | info.n_div_mask | info.p_div_mask)) | (divm << info.m_div_shift) | (divn << info.n_div_shift) | (divp << info.p_div_shift);
        }

        inline bool HasPllDivs(const ClkPllInfo &info, u32 reg, u32 divp, u32 divn, u32 divm) {
            return ((reg & info.m_div_mask) >> info.m_div_shift) == divm && ((reg & info.n_div_mask) >> info.n_div_shift) == divn && ((reg & info.p_div_mask) >> info.p_div_shift) == divp;
        }

        void WaitPllLock(const ClkPllInfo &info, u32 lock_reg, u32 lock_mask) {
            for (u32 retries = (info.param->lock_delay >> 1) + 1; retries > 0; --retries) {
                SleepUs(2);
                if ((ReadCarReg(lock_reg) & lock_mask) != 0) {
                    SleepUs(2);
                    return;
                }
            }
        }

        inline void WaitPllBaseLock(const ClkPllInfo &info) {
            WaitPllLock(info, info.base_reg, BIT(info.lock_bit));
        }

        u32 ReadPllSdm(const ClkPllInfo &info) {
            const ClkPllSdm &sdm = *info.sdm;
            if ((ReadCarReg(info.misc_regs[sdm.en_reg_idx]) & sdm.en_mask) == 0) {
                return SdmDisabled;
            }

            return (ReadCarReg(info.misc_regs[sdm.sdm_reg_idx]) >> sdm.sdm_shift) & SdmDinMask;
        }

        void WritePllSdm(const ClkPllInfo &info, u32 sdm_din) {
            const ClkPllSdm &sdm = *info.sdm;
            const bool enable    = sdm_din < SdmDisabled;

            if (enable) {
                const u32 sdm_reg = info.misc_regs[sdm.sdm_reg_idx];
                WriteCarReg(sdm_reg, (ReadCarReg(sdm_reg) & ~(SdmDinMask << sdm.sdm_shift)) | (sdm_din << sdm.sdm_shift));
            }

            const u32 en_reg = info.misc_regs[sdm.en_reg_idx];
            const u32 en_val = ReadCarReg(en_reg);
            if (enable != ((en_val & sdm.en_mask) != 0)) {
                WritePllReg(en_reg, en_val ^ sdm.en_mask);
            }
        }

        void SetupPllD(const ClkPllInfo &info, u32 misc1) {
            const u32 misc0 = ReadCarReg(info.misc_regs[0]) & (PllDMisc0SdmDinMask | PllDMisc0DsiClkEnable);
            WriteCarReg(info.misc_regs[0], misc0 | PllDMisc0EnSdm | PllDMisc0DefaultValue);
            WriteCarReg(info.misc_regs[1], misc1);
            FlushPllReg(info.misc_regs[1]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void SetupPllDss(const ClkPllInfo &info, u32 misc0, u32 dp_misc2, u32 dp_misc3) {
            if ((info.flags & PllInfoFlag_PllDP) != 0) {
                WriteCarReg(info.misc_regs[0], misc0);
                WriteCarReg(info.misc_regs[1], PllDpMisc1Default);
                WriteCarReg(info.misc_regs[2], dp_misc2);
                WriteCarReg(info.misc_regs[3], dp_misc3);
            } else if ((info.flags & PllInfoFlag_PllD2) != 0) {
                WriteCarReg(info.misc_regs[0], misc0);
                WriteCarReg(info.misc_regs[1], PllD2Misc1Default);
            } else {
                WriteCarReg(info.misc_regs[0], PllDssMisc0Default);
            }

            FlushPllReg(info.misc_regs[0]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void EnablePll(const ClkPllInfo &info, u32 iddq_reg, u32 iddq_mask, u32 lock_reg, u32 lock_mask) {
            if (IsPllEnabled(info, ReadCarReg(info.base_reg))) {
                return;
            }

            WritePllReg(iddq_reg, ReadCarReg(iddq_reg) & ~iddq_mask);
            SleepUs(4);
            WritePllReg(info.base_reg, ReadCarReg(info.base_reg) | BIT(info.enable_bit));

            WaitPllLock(info, lock_reg, lock_mask);
        }

        void DisablePll(const ClkPllInfo &info, u32 iddq_reg, u32 iddq_mask) {
            WritePllReg(info.base_reg, ReadCarReg(info.base_reg) & ~BIT(info.enable_bit));
            WritePllReg(iddq_reg, ReadCarReg(iddq_reg) | iddq_mask);

            if (!IsPllSetupDone(info)) {
                info.param->setup_fn(info);
            }
        }

        void RelockPll(const ClkPllInfo &info, u32 base, u32 divp, u32 divn, u32 divm, const ClkPllSdm *sdm, u32 sdm_din) {
            const u32 enable_mask = BIT(info.enable_bit);
            const u32 disabled    = base & ~enable_mask;

            WritePllReg(info.base_reg, disabled);
            if (sdm != nullptr) {
                WritePllSdm(info, sdm_din);
            }

            const u32 new_base = SetPllDivs(info, disabled, divp, divn, divm);
            WritePllReg(info.base_reg, new_base);
            WritePllReg(info.base_reg, new_base | enable_mask);
        }

        size_t RoundPToPDiv(const u8 *pdiv_table, size_t max_divp, u32 p) {
            size_t index = 0;
            while (index < max_divp && p > pdiv_table[index]) {
                ++index;
            }
            return index;
        }

        bool ConfigurePllOutRatio(const ClkPllInfo &info, u32 ref_khz, u32 target_khz) {
            if (static_cast<s32>(target_khz) <= 0) {
                return true;
            }

            if (ref_khz == 0) {
                return false;
            }

            const ClkPllParam &param = *info.param;

            /* Clamp max */
            const u32 out_khz = std::min(target_khz, param.max_freq / 1000);
            const u32 out_hz  = out_khz * 1000;

            /* If it is fixed, ensure the request does not violate it. */
            if (param.fixed_rate != 0 && out_hz != param.fixed_rate) {
                return false;
            }

            AMS_ABORT_UNLESS((info.flags & PllInfoFlag_OutRatio) != 0);

            const u32 divider = util::DivideUp(2 * ref_khz, out_khz);
            const u32 ratio   = divider >= 2 ? divider - 2 : 0;
            if (ratio > (info.ratio_mask >> info.ratio_shift)) {
                return false;
            }

            ConfigurePllOut(info, ratio);

            return true;
        }

        bool GetPllConfig(const ClkPllInfo &info, u32 ref_khz, u32 target_khz, ClkPllCfg &out_cfg, u32 &out_divp) {
            const ClkPllParam &param = *info.param;

            const bool is_plld     = (info.flags & PllInfoFlag_PllD) != 0;
            const u8 *pdiv_table   = is_plld ? PllDivTablePow2 : g_pll_div_table;
            const size_t max_divp  = is_plld ? PllDPDivMax : PllPDivMax;

            /* Ensure we're not below the minimum. */
            const u32 ref_hz = ref_khz * 1000;
            if (ref_hz < param.cf_min_hz) {
                return false;
            }

            const u32 target_hz = (target_khz << (is_plld ? 1 : 0)) * 1000;

            out_divp = 0;
            for (const ClkPllCfg &cfg : std::span(param.cfg, param.cfg_count)) {
                if (cfg.inHz != ref_hz || cfg.outHz != target_hz) {
                    continue;
                }

                if (cfg.p != 0) {
                    out_divp = RoundPToPDiv(pdiv_table, max_divp, cfg.p);
                    if (pdiv_table[out_divp] == cfg.p) {
                        if (param.fixed_rate != 0 && target_hz != param.fixed_rate) {
                            return false;
                        }

                        out_cfg = cfg;
                        return true;
                    }
                }

                break;
            }

            if (param.fixed_rate != 0) {
                AMS_ABORT_UNLESS(target_hz != param.fixed_rate);
                return false;
            }

            const u32 ref_div    = param.ref_div != 0 ? param.ref_div : ref_hz / param.cf_min_hz;
            const u32 cf_hz      = ref_hz / ref_div;
            const u32 vco_min_hz = util::DivideUp(param.vco_min_hz, cf_hz) * cf_hz;
            const u32 p_numer    = target_hz + vco_min_hz - 1;

            u32 rounded_p = std::numeric_limits<u32>::max();
            if (target_hz <= p_numer) {
                out_divp  = RoundPToPDiv(pdiv_table, max_divp, p_numer / target_hz);
                rounded_p = pdiv_table[out_divp];
            }

            const u32 vco_hz = std::min(std::max(rounded_p * target_hz, vco_min_hz), param.vco_max_hz);

            out_cfg   = {};
            out_cfg.m = ref_div;
            out_cfg.n = vco_hz / cf_hz;
            out_cfg.p = rounded_p;
            if (info.sdm != nullptr) {
                out_cfg.sdm = static_cast<u16>((static_cast<u64>(vco_hz % cf_hz) << SdmShift) / cf_hz - SdmRound);
            }

            return true;
        }

        void EnablePllCn(const ClkPllInfo &info) {
            if (IsPllEnabled(info, ReadCarReg(info.base_reg))) {
                return;
            }

            WritePllReg(info.misc_regs[1], ReadCarReg(info.misc_regs[1]) & ~PllCnMisc1Iddq);
            SleepUs(4);
            WritePllReg(info.misc_regs[0], ReadCarReg(info.misc_regs[0]) & ~PllCnMisc0Reset);
            WritePllReg(info.base_reg, ReadCarReg(info.base_reg) | BIT(info.enable_bit));

            WaitPllBaseLock(info);
            ReloadPllCnSourceClock(info);
        }

        void DisablePllCn(const ClkPllInfo &info) {
            WritePllReg(info.base_reg, ReadCarReg(info.base_reg) & ~BIT(info.enable_bit));
            WritePllReg(info.misc_regs[0], ReadCarReg(info.misc_regs[0]) | PllCnMisc0Reset);
            WritePllReg(info.misc_regs[1], ReadCarReg(info.misc_regs[1]) | PllCnMisc1Iddq);

            if (!IsPllSetupDone(info)) {
                info.param->setup_fn(info);
            }
        }

        bool ConfigurePllCn(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm, u32 flags) {
            const u32 base = ReadCarReg(info.base_reg);

            if (IsPllEnabled(info, base)) {
                if (HasPllDivs(info, base, divp, divn, divm)) {
                    return true;
                }

                if ((flags & PllConfigFlag_IgnoreEnabledChildren) == 0 && CountPllChildren(info, true) > 0) {
                    return false;
                }

                if (IsPllSetupDone(info)) {
                    RelockPll(info, base, divp, divn, divm, nullptr, 0);
                    WaitPllBaseLock(info);
                    ReloadPllCnSourceClock(info);
                    return true;
                }
            } else if (IsPllSetupDone(info)) {
                WritePllReg(info.base_reg, SetPllDivs(info, base, divp, divn, divm));
                EnablePllCn(info);
                return true;
            }

            DisablePllCn(info);
            WritePllReg(info.base_reg, SetPllDivs(info, ReadCarReg(info.base_reg), divp, divn, divm));
            EnablePllCn(info);
            return true;
        }

        void SetupPllX(const ClkPllInfo &info, u32 misc1) {
            AMS_ABORT_UNLESS((ReadCarReg(PllXHwCtrlCfg) & PllXHwCtrlCfgSwctl) != 0);

            WriteCarReg(info.misc_regs[0], PllXMisc0Default);
            WriteCarReg(info.misc_regs[1], misc1);
            WriteCarReg(info.misc_regs[2], 0);
            WriteCarReg(info.misc_regs[3], PllXMisc3Iddq);
            WriteCarReg(info.misc_regs[4], 0);
            WriteCarReg(info.misc_regs[5], 0);
            FlushPllReg(info.misc_regs[5]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void EnablePllX(const ClkPllInfo &info) {
            EnablePll(info, info.misc_regs[3], PllXMisc3Iddq, info.base_reg, BIT(info.lock_bit));
            ReloadPllxSourceClock();
        }

        bool ConfigurePllX(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm) {
            const u32 base = ReadCarReg(info.base_reg);

            if (IsPllSetupDone(info)) {
                if (IsPllEnabled(info, base)) {
                    RelockPll(info, base, divp, divn, divm, nullptr, 0);
                    WaitPllBaseLock(info);
                    ReloadPllxSourceClock();
                    return true;
                }

                WritePllReg(info.base_reg, SetPllDivs(info, base, divp, divn, divm));
            } else {
                DisablePll(info, info.misc_regs[3], PllXMisc3Iddq);
                WritePllReg(info.base_reg, SetPllDivs(info, ReadCarReg(info.base_reg), divp, divn, divm));
            }

            EnablePllX(info);
            return true;
        }

        void EnablePllA(const ClkPllInfo &info) {
            EnablePll(info, info.base_reg, PllABaseIddq, info.base_reg, BIT(info.lock_bit));
        }

        bool ConfigurePllA(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm, u32 sdm_din) {
            const u32 base    = ReadCarReg(info.base_reg);
            const u32 cur_sdm = ReadPllSdm(info);

            if (IsPllEnabled(info, base)) {
                if (HasPllDivs(info, base, divp, divn, divm) && cur_sdm == sdm_din) {
                    return true;
                }

                if (static_cast<s32>(GetNodeFreq(ClkSourceId_PllA0)) >= 1) {
                    return false;
                }

                if (CountPllChildren(info, true) > 0) {
                    return false;
                }

                if (IsPllSetupDone(info)) {
                    RelockPll(info, base, divp, divn, divm, info.sdm, sdm_din);
                    WaitPllBaseLock(info);
                    return true;
                }
            } else if (IsPllSetupDone(info)) {
                WritePllSdm(info, sdm_din);
                WritePllReg(info.base_reg, SetPllDivs(info, base, divp, divn, divm));
                EnablePllA(info);
                return true;
            }

            DisablePll(info, info.base_reg, PllABaseIddq);
            const u32 reloaded = ReadCarReg(info.base_reg);
            WritePllSdm(info, sdm_din);
            WritePllReg(info.base_reg, SetPllDivs(info, reloaded, divp, divn, divm));
            EnablePllA(info);
            return true;
        }

        bool ConfigurePllD(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm, u32 sdm_din, u32 flags) {
            AMS_ABORT_UNLESS((flags & (PllConfigFlag_PllDDsiEnable | PllConfigFlag_PllDDsiDisable)) != (PllConfigFlag_PllDDsiEnable | PllConfigFlag_PllDDsiDisable));

            const u32 misc0_reg    = info.misc_regs[0];
            const u32 base         = ReadCarReg(info.base_reg);
            const u32 misc0        = ReadCarReg(misc0_reg);
            const u32 cur_sdm      = ReadPllSdm(info);
            const bool enabled     = IsPllEnabled(info, base);
            const bool dsi_on      = (misc0 & PllDMisc0DsiClkEnable) != 0;
            const bool dsi_enable  = (flags & PllConfigFlag_PllDDsiEnable) != 0;
            const bool dsi_disable = (flags & PllConfigFlag_PllDDsiDisable) != 0;

            if (enabled) {
                if (HasPllDivs(info, base, divp, divn, divm) && cur_sdm == sdm_din) {
                    if (dsi_on ? dsi_disable : dsi_enable) {
                        WritePllReg(misc0_reg, misc0 ^ PllDMisc0DsiClkEnable);
                    }
                    return true;
                }

                if (CountPllChildren(info, false) > 0) {
                    return false;
                }
            }

            if (dsi_on) {
                WritePllReg(misc0_reg, misc0 & ~PllDMisc0DsiClkEnable);
            }

            if (!IsPllSetupDone(info)) {
                DisablePll(info, misc0_reg, PllDMisc0Iddq);
                const u32 reloaded = ReadCarReg(info.base_reg);
                WritePllSdm(info, sdm_din);
                WritePllReg(info.base_reg, SetPllDivs(info, reloaded, divp, divn, divm));
                EnablePll(info, misc0_reg, PllDMisc0Iddq, info.base_reg, BIT(info.lock_bit));
            } else if (enabled) {
                RelockPll(info, base, divp, divn, divm, info.sdm, sdm_din);
                WaitPllBaseLock(info);
            } else {
                WritePllSdm(info, sdm_din);
                WritePllReg(info.base_reg, SetPllDivs(info, base, divp, divn, divm));
                EnablePll(info, misc0_reg, PllDMisc0Iddq, info.base_reg, BIT(info.lock_bit));
            }

            if (dsi_enable || (!dsi_disable && dsi_on)) {
                WritePllReg(misc0_reg, ReadCarReg(misc0_reg) | PllDMisc0DsiClkEnable);
            }

            return true;
        }

        void EnablePllDss(const ClkPllInfo &info) {
            if (IsPllEnabled(info, ReadCarReg(info.base_reg))) {
                return;
            }

            EnablePll(info, info.base_reg, PllDssBaseIddq, info.base_reg, BIT(info.lock_bit));

            if ((info.flags & PllInfoFlag_PllDP) != 0) {
                WritePllReg(info.misc_regs[1], ReadCarReg(info.misc_regs[1]) | PllDpSsCfgSsEnable);
            }
        }

        void DisablePllDss(const ClkPllInfo &info) {
            if ((info.flags & PllInfoFlag_PllDP) != 0) {
                WritePllReg(info.misc_regs[1], ReadCarReg(info.misc_regs[1]) & ~PllDpSsCfgSsEnable);
            }

            DisablePll(info, info.base_reg, PllDssBaseIddq);
        }

        bool ConfigurePllDss(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm, u32 sdm_din) {
            const bool has_sdm = info.sdm != nullptr;
            const u32 base     = ReadCarReg(info.base_reg);
            const u32 cur_sdm  = has_sdm ? ReadPllSdm(info) : 0;
            const bool enabled = IsPllEnabled(info, base);

            if (enabled) {
                if (HasPllDivs(info, base, divp, divn, divm) && cur_sdm == sdm_din) {
                    return true;
                }

                if (has_sdm) {
                    if (CountPllChildren(info, false) > 0) {
                        return false;
                    }
                } else {
                    if (CountDevicesUsingClockSource(ClkSourceId_PllC40, true) > 0 || CountDevicesUsingClockSource(ClkSourceId_PllC41, true) > 0 || CountDevicesUsingClockSource(ClkSourceId_PllC42, true) > 0 || static_cast<s32>(GetNodeFreq(ClkSourceId_PllC43)) >= 1) {
                        return false;
                    }
                }
            }

            u32 reg     = base;
            bool relock = false;
            if (!IsPllSetupDone(info) || (info.flags & PllInfoFlag_PllDP) != 0) {
                DisablePllDss(info);
                reg = ReadCarReg(info.base_reg);
            } else if (enabled) {
                relock = true;
                reg    = base & ~BIT(info.enable_bit);
                WritePllReg(info.base_reg, reg);
            }

            if (has_sdm) {
                WritePllSdm(info, sdm_din);
            }

            const u32 new_base = SetPllDivs(info, reg, divp, divn, divm);
            WritePllReg(info.base_reg, new_base);

            if (relock) {
                WritePllReg(info.base_reg, new_base | BIT(info.enable_bit));
                WaitPllBaseLock(info);
            } else {
                EnablePllDss(info);
            }

            return true;
        }

        void EnablePllRefE(const ClkPllInfo &info) {
            EnablePll(info, info.misc_regs[0], PllRefEMisc0Iddq, info.misc_regs[0], PllRefEMisc0Lock);
        }

        bool ConfigurePllRefE(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm) {
            const u32 base = ReadCarReg(info.base_reg);

            if (IsPllEnabled(info, base)) {
                if (HasPllDivs(info, base, divp, divn, divm)) {
                    return true;
                }

                if (CountPllChildren(info, true) > 0) {
                    return false;
                }

                if (IsPllSetupDone(info)) {
                    RelockPll(info, base, divp, divn, divm, nullptr, 0);
                    WaitPllLock(info, info.misc_regs[0], PllRefEMisc0Lock);
                    return true;
                }
            } else if (IsPllSetupDone(info)) {
                WritePllReg(info.base_reg, SetPllDivs(info, base, divp, divn, divm));
                EnablePllRefE(info);
                return true;
            }

            DisablePll(info, info.misc_regs[0], PllRefEMisc0Iddq);
            WritePllReg(info.base_reg, SetPllDivs(info, ReadCarReg(info.base_reg), divp, divn, divm));
            EnablePllRefE(info);
            return true;
        }

        void SetPllUHwControl(const ClkPllInfo &info) {
            constexpr u32 ClkEnables = PllUBaseClkEnableHsic | PllUBaseClkEnableIcusb | PllUBaseClkEnable48M;

            const u32 base = (ReadCarReg(info.base_reg) & ~(PllUBaseClkEnableUsb | ClkEnables)) | ClkEnables;
            WritePllReg(info.base_reg, base);

            const u32 override_mask = BIT(info.override_bit);
            if ((base & override_mask) == 0) {
                return;
            }

            if (g_usb_plls_hw_ctrl == 0) {
                return;
            }

            WritePllReg(info.base_reg, base & ~override_mask);

            constexpr u32 HwPwrdnClearMask = PllUHwPwrdnCfg0ClkSwitchSwctl | PllUHwPwrdnCfg0ClkEnableSwctl | PllUHwPwrdnCfg0UseLockdet | PllUHwPwrdnCfg0UseSwitchDetect | PllUHwPwrdnCfg0IddqPdInclude;
            const u32 hw_pwrdn_set = PllUHwPwrdnCfg0UseLockdet | PllUHwPwrdnCfg0UseSwitchDetect | (IsMariko() ? 0 : PllUHwPwrdnCfg0IddqPdInclude);
            WriteCarReg(CLK_RST_CONTROLLER_PLLU_HW_PWRDN_CFG0, (ReadCarReg(CLK_RST_CONTROLLER_PLLU_HW_PWRDN_CFG0) & ~HwPwrdnClearMask) | hw_pwrdn_set);

            WritePllReg(CLK_RST_CONTROLLER_XUSB_PLL_CFG0, ReadCarReg(CLK_RST_CONTROLLER_XUSB_PLL_CFG0) & ~XusbPllCfg0PllULockDlyMask);
            WritePllReg(CLK_RST_CONTROLLER_PLLU_HW_PWRDN_CFG0, ReadCarReg(CLK_RST_CONTROLLER_PLLU_HW_PWRDN_CFG0) | PllUHwPwrdnCfg0SeqEnable);
        }

        bool ConfigurePllU(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm) {
            const u32 base = ReadCarReg(info.base_reg);

            if (IsPllEnabled(info, base)) {
                if (!HasPllDivs(info, base, divp, divn, divm)) {
                    return false;
                }
            } else {
                AMS_ABORT_UNLESS((base & BIT(info.override_bit)) != 0);

                if (!IsPllSetupDone(info)) {
                    info.param->setup_fn(info);
                }

                WritePllReg(info.base_reg, SetPllDivs(info, base, divp, divn, divm));
                EnablePll(info, info.misc_regs[0], PllUMisc0Iddq, info.base_reg, BIT(info.lock_bit));
            }

            SetPllUHwControl(info);
            return true;
        }

        bool ConfigureUtmiPll(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm) {
            const u32 cfg0     = ReadCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG0);
            const u32 cur_divm = (cfg0 >> UtmipPllCfg0DivMShift) & UtmipPllCfg0DivMask;
            const u32 cur_divn = (cfg0 >> UtmipPllCfg0DivNShift) & UtmipPllCfg0DivMask;
            if (divp != UtmipPllDivP || cur_divm != divm || cur_divn != divn) {
                return false;
            }

            AMS_ABORT_UNLESS(GetNodeFreq(ClkSourceId_PllRef) == UtmiPllRefKhz);

            const u32 hw_pwrdn = ReadCarReg(CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0);
            if ((hw_pwrdn & UtmiPllHwPwrdnCfg0IddqOverride) != 0) {
                WriteCarReg(CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0, hw_pwrdn & ~UtmiPllHwPwrdnCfg0IddqOverride);
                SleepUs(10);
            }

            if ((ReadCarReg(CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0) & UtmiPllHwPwrdnCfg0SeqEnable) != 0) {
                return true;
            }

            WriteCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG2, ReadCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG2) & ~UtmipPllCfg2StableCountMask);

            constexpr u32 Cfg1ClearMask = UtmipPllCfg1XtalFreqCountMask | UtmipPllCfg1ForcePllUPowerdown | UtmipPllCfg1EnableDlyCountMask;
            WriteCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG1, (ReadCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG1) & ~Cfg1ClearMask) | UtmipPllCfg1ForcePllUPowerdown | UtmipPllCfg1XtalFreqCount);

            constexpr u32 Cfg1PowerMask = UtmipPllCfg1ForcePllEnablePowerdown | UtmipPllCfg1ForcePllEnablePowerup;
            const u32 cfg1 = ReadCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG1);
            if ((cfg1 & Cfg1PowerMask) != UtmipPllCfg1ForcePllEnablePowerup) {
                WritePllReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG1, (cfg1 & ~Cfg1PowerMask) | UtmipPllCfg1ForcePllEnablePowerup);
                WaitPllLock(info, CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0, UtmiPllHwPwrdnCfg0Lock);

                constexpr u32 SampPowerups   = UtmipPllCfg2ForcePdSampAPowerup | UtmipPllCfg2ForcePdSampBPowerup | UtmipPllCfg2ForcePdSampDPowerup;
                constexpr u32 SampPowerdowns = UtmipPllCfg2ForcePdSampAPowerdown | UtmipPllCfg2ForcePdSampBPowerdown | UtmipPllCfg2ForcePdSampDPowerdown;
                WriteCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG2, (ReadCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG2) & ~(SampPowerups | SampPowerdowns)) | SampPowerups);
            }

            if (g_usb_plls_hw_ctrl == 0) {
                return true;
            }

            WriteCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG1, ReadCarReg(CLK_RST_CONTROLLER_UTMIP_PLL_CFG1) & ~Cfg1PowerMask);

            const u32 hw_lockdet = ReadCarReg(CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0) & ~(UtmiPllHwPwrdnCfg0ClkEnableSwctl | UtmiPllHwPwrdnCfg0UseLockdet);
            WriteCarReg(CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0, hw_lockdet | UtmiPllHwPwrdnCfg0UseLockdet);

            WritePllReg(CLK_RST_CONTROLLER_XUSB_PLL_CFG0, ReadCarReg(CLK_RST_CONTROLLER_XUSB_PLL_CFG0) & ~XusbPllCfg0UtmiPllLockDlyMask);
            WritePllReg(CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0, ReadCarReg(CLK_RST_CONTROLLER_UTMIPLL_HW_PWRDN_CFG0) | UtmiPllHwPwrdnCfg0SeqEnable);

            return true;
        }

        bool ConfigurePllE(const ClkPllInfo &info, u32 divp, u32 divn, u32 divm, u32 flags) {
            const u32 misc_reg = info.misc_regs[0];

            if ((flags & PllConfigFlag_PllEHwControl) != 0) {
                if (!IsPllEnabled(info, ReadCarReg(info.base_reg))) {
                    return false;
                }

                if ((ReadCarReg(CLK_RST_CONTROLLER_PLLE_AUX) & PllEAuxSeqEnable) == 0) {
                    WriteCarReg(misc_reg, ReadCarReg(misc_reg) & ~PllEMiscIddqSwCtrl);

                    constexpr u32 AuxClearMask = PllEAuxUseLockdet | PllEAuxEnableSwctl | PllEAuxSsSwctl | PllEAuxSsSeqInclude;
                    const u32 aux = (ReadCarReg(CLK_RST_CONTROLLER_PLLE_AUX) & ~AuxClearMask) | PllEAuxUseLockdet | PllEAuxSsSeqInclude;
                    WritePllReg(CLK_RST_CONTROLLER_PLLE_AUX, aux);
                    WritePllReg(CLK_RST_CONTROLLER_PLLE_AUX, aux | PllEAuxSeqEnable);
                }

                return true;
            }

            const u32 base = ReadCarReg(info.base_reg);
            if (IsPllEnabled(info, base)) {
                return HasPllDivs(info, base, divp, divn, divm);
            }

            const u32 aux = ReadCarReg(CLK_RST_CONTROLLER_PLLE_AUX);
            AMS_ABORT_UNLESS((aux & PllEAuxSeqEnable) == 0);
            WritePllReg(CLK_RST_CONTROLLER_PLLE_AUX, aux & ~(PllEAuxPllpSel | PllEAuxSeqEnable | PllEAuxPllreSel));

            constexpr u32 MiscClearMask = PllEMiscPts | PllEMiscLockEnable | PllEMiscIddqSwValue | PllEMiscIddqSwCtrl;
            WritePllReg(misc_reg, (ReadCarReg(misc_reg) & ~MiscClearMask) | PllEMiscPts | PllEMiscLockEnable | PllEMiscIddqSwCtrl);
            SleepUs(4);

            constexpr u32 SsBypassMask = PllESsCntlBypassSs | PllESsCntlInterpReset | PllESsCntlSscByp;
            WriteCarReg(CLK_RST_CONTROLLER_PLLE_SS_CNTL, ReadCarReg(CLK_RST_CONTROLLER_PLLE_SS_CNTL) | SsBypassMask);

            const u32 new_base = SetPllDivs(info, base, divp, divn, divm);
            WritePllReg(info.base_reg, new_base);
            WritePllReg(info.base_reg, new_base | BIT(info.enable_bit));
            WaitPllLock(info, misc_reg, BIT(info.lock_bit));

            const u32 ss_cntl = (ReadCarReg(CLK_RST_CONTROLLER_PLLE_SS_CNTL) & ~PllESsCntlCoefficientsMask) | info.param->misc_init;
            WritePllReg(CLK_RST_CONTROLLER_PLLE_SS_CNTL, ss_cntl);
            WritePllReg(CLK_RST_CONTROLLER_PLLE_SS_CNTL, ss_cntl & ~PllESsCntlBypassSs);
            WritePllReg(CLK_RST_CONTROLLER_PLLE_SS_CNTL, ss_cntl & ~(PllESsCntlBypassSs | PllESsCntlSscByp));
            WritePllReg(CLK_RST_CONTROLLER_PLLE_SS_CNTL, ss_cntl & ~SsBypassMask);

            return true;
        }

    }

    void DisablePllX() {
        constexpr size_t Pllx0Index = FindPllIndex("PLLX0");
        const ClkPllInfo &info = GetPllInfoTable()[Pllx0Index];

        DisablePll(info, info.misc_regs[3], PllXMisc3Iddq);
        ReloadPllxSourceClock();
    }

    namespace impl {

        void SetupPllCnT210(const ClkPllInfo &info) {
            for (size_t i = 0; i < std::size(PllCnMiscDefaults); ++i) {
                WriteCarReg(info.misc_regs[i], PllCnMiscDefaults[i]);
            }
            FlushPllReg(info.misc_regs[3]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void SetupPllXT210(const ClkPllInfo &info) {
            SetupPllX(info, PllXMisc1DefaultT210);
        }

        void SetupPllXT210B01(const ClkPllInfo &info) {
            SetupPllX(info, 0);
        }

        void SetupPllCnT210B01(const ClkPllInfo &info) {
            SetupPllCnT210(info);
        }

        void SetupPllAT210(const ClkPllInfo &info) {
            WriteCarReg(info.misc_regs[0], PllAMisc0DefaultT210);
            WriteCarReg(info.misc_regs[2], PllAMisc2Default);
            FlushPllReg(info.misc_regs[2]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void SetupPllAT210B01(const ClkPllInfo &info) {
            WriteCarReg(info.misc_regs[0], PllAMisc0DefaultT210B01);
            WriteCarReg(info.misc_regs[2], PllAMisc2Default);
            FlushPllReg(info.misc_regs[2]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void SetupPllDT210(const ClkPllInfo &info) {
            SetupPllD(info, PllDMisc1DefaultT210);
        }

        void SetupPllDT210B01(const ClkPllInfo &info) {
            SetupPllD(info, 0);
        }

        void SetupPllDssT210(const ClkPllInfo &info) {
            SetupPllDss(info, PllDssMisc0DefaultT210, PllDpMisc2DefaultT210, PllDpMisc3DefaultT210);
        }

        void SetupPllDssT210B01(const ClkPllInfo &info) {
            SetupPllDss(info, PllDssMisc0Default, PllDpMisc2DefaultT210B01, PllDpMisc3DefaultT210B01);
        }

        void SetupPllRefET210(const ClkPllInfo &info) {
            WriteCarReg(info.misc_regs[0], PllRefEMisc0Default);
            FlushPllReg(info.misc_regs[0]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void SetupPllRefET210B01(const ClkPllInfo &info) {
            WriteCarReg(info.base_reg, ReadCarReg(info.base_reg) & ~PllRefEBaseClearT210B01);
            SetupPllRefET210(info);
        }

        void SetupPllUT210(const ClkPllInfo &info) {
            WriteCarReg(info.misc_regs[0], PllUMisc0Default);
            WriteCarReg(info.misc_regs[1], 0);
            FlushPllReg(info.misc_regs[1]);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void SetupPllUT210B01(const ClkPllInfo &info) {
            SetupPllUT210(info);
        }

        void SetupPllM(const ClkPllInfo &info, u32 pllmb_misc) {
            constexpr u32 PllmMiscDefault = 0x10;

            const bool is_pllm = (info.flags & PllInfoFlag_PllM) != 0;

            WriteCarReg(info.misc_regs[0], is_pllm ? PllmMiscDefault : pllmb_misc);
            AMS_UNUSED(ReadCarReg(info.misc_regs[0]));
            SleepUs(5);

            g_pll_setup_done[GetPllIndex(info)] = true;
        }

        void SetupPllMT210(const ClkPllInfo &info) {
            SetupPllM(info, 0x10000);
        }

        void SetupPllMT210B01(const ClkPllInfo &info) {
            SetupPllM(info, 0x10000000);
        }

    }

    void InitializePll(bool is_mariko) {
        if (!GetNvSettingInteger(std::addressof(g_usb_plls_hw_ctrl), "NV_USB_PLLS_HW_CTRL")) {
            g_usb_plls_hw_ctrl = 1;
        }

        g_clk_pll_info_table = is_mariko ? impl::PllInfoTableT210B01 : impl::PllInfoTableT210;

        g_pll_div_table[std::size(g_pll_div_table) - 1] = is_mariko ? 31 : 32;
    }

    const ClkPllInfo *GetPllInfoTable() {
        return g_clk_pll_info_table;
    }

    u32 GetPllPDivider(size_t p) {
        AMS_ABORT_UNLESS(p < std::size(g_pll_div_table));
        return g_pll_div_table[p];
    }

    u32 CalcFreqFromDivider71(u32 in_khz, u32 div, bool bypass, bool enable) {
        if (bypass) {
            return in_khz;
        }

        if (!enable) {
            return 0;
        }

        return static_cast<u32>((2 * static_cast<u64>(in_khz)) / (div + 2));
    }

    u32 CalcFreqShift(u32 in_khz, u32 shift, bool bypass, bool enable) {
        if (bypass) {
            return in_khz;
        }

        if (!enable) {
            return 0;
        }

        return in_khz >> shift;
    }

    u32 CommonDivMN32(u32 in_khz, u32 m, u32 n, bool bypass, bool enable) {
        if (bypass) {
            return in_khz;
        }

        if (!enable || m == 0 || n == 0) {
            return 0;
        }

        if (m > n) {
            return in_khz;
        }

        return m * in_khz / n;
    }

    u32 CalcPllFreq(size_t pll_index, u32 ref_khz, u32 m, u32 n, u32 p, bool bypass, bool enable, bool shift_pdiv) {
        AMS_ABORT_UNLESS(pll_index < std::size(impl::PllInfoTableT210));

        if (bypass) {
            return ref_khz;
        }

        if (!enable || m == 0 || n == 0) {
            return 0;
        }

        const ClkPllInfo &info = g_clk_pll_info_table[pll_index];

        if (const ClkPllSdm *sdm = info.sdm; sdm != nullptr && (sdm->en_mask & ~ReadCarReg(info.misc_regs[sdm->en_reg_idx])) == 0) {
            AMS_ABORT_UNLESS(p < (shift_pdiv ? std::size(PllDivTablePow2) : std::size(g_pll_div_table)));

            const u32 m_pdiv   = (m * (shift_pdiv ? PllDivTablePow2[p] : g_pll_div_table[p])) << SdmShift;
            const s32 sdm_frac = static_cast<s16>(ReadCarReg(info.misc_regs[sdm->sdm_reg_idx]) >> sdm->sdm_shift);
            const u32 numer    = static_cast<u32>(sdm_frac) + (n << SdmShift) + SdmRound;

            return static_cast<u32>((m_pdiv + static_cast<u64>(numer) * ref_khz - 1) / m_pdiv);
        }

        const u32 pre_div = ref_khz / m * n;

        if (shift_pdiv) {
            return pre_div >> p;
        }

        return pre_div / GetPllPDivider(p);
    }

    u32 ReadPllFreq(size_t pll_index, u32 ref_khz, bool use_bypass, bool shift_pdiv) {
        const ClkPllInfo &info = g_clk_pll_info_table[pll_index];
        const u32 reg = ReadCarReg(info.base_reg);

        const u32 m = (reg & info.m_div_mask) >> info.m_div_shift;
        const u32 n = (reg & info.n_div_mask) >> info.n_div_shift;
        const u32 p = (reg & info.p_div_mask) >> info.p_div_shift;

        const bool bypass = use_bypass && ((reg & (1u << info.bypass_bit)) != 0);
        const bool enable = (reg & (1u << info.enable_bit)) != 0;

        return CalcPllFreq(pll_index, ref_khz, m, n, p, bypass, enable, shift_pdiv);
    }

    void ConfigurePllOut(const ClkPllInfo &info, u32 ratio) {
        const u32 enable_bits = (1u << info.out_clken_bit) | (1u << info.out_rstn_bit);

        u32 reg = ReadCarReg(info.out_reg);
        u32 new_reg = (reg & ~info.ratio_mask) | ((ratio << info.ratio_shift) & info.ratio_mask);
        if (new_reg != reg) {
            WriteClkReg(info.out_reg, new_reg);
        }

        reg = ReadCarReg(info.out_reg);
        new_reg = reg | enable_bits;
        if (new_reg != reg) {
            WriteClkReg(info.out_reg, new_reg);
        }
    }

    namespace {

        constexpr u32 PllmMisc2LckdetEnable  = BIT(4);
        constexpr u32 PllmbMisc1LckdetEnable = BIT(28);

        bool IsSameEmcPll(u32 next_2x, u32 prev_2x) {
            if (next_2x == prev_2x) {
                return true;
            } else if ((next_2x == PLLM_OUT0 || next_2x == PLLM_UD) && (prev_2x == PLLM_OUT0 || prev_2x == PLLM_UD)) {
                return true;
            } else {
                return false;
            }
        }

        u32 AdjustEmcClockSourcePll(u32 clk_src, bool is_pllmb) {
            if (is_pllmb) {
                switch (reg::GetField(clk_src, CLK_RST_REG_BITS_MASK(CLK_SOURCE_EMC_EMC_2X_CLK_SRC))) {
                    case PLLM_OUT0:
                        reg::SetField(clk_src, CLK_RST_REG_BITS_VALUE(CLK_SOURCE_EMC_EMC_2X_CLK_SRC, PLLMB_OUT0));
                        break;
                    case PLLM_UD:
                        reg::SetField(clk_src, CLK_RST_REG_BITS_VALUE(CLK_SOURCE_EMC_EMC_2X_CLK_SRC, PLLMB_UD));
                        break;
                }
            }

            return clk_src;
        }

        void CalculatePllmDividers(u32 rate_khz, u32 emc_divisor, u32 &out_divm, u32 &out_divn, u32 &out_divp) {
            constexpr u32 OscKhz        = 38400;
            constexpr u32 MaxDivM       = 0xFF;
            constexpr u32 MaxDivN       = 0xFF;
            constexpr u32 MaxDivP       = 5;
            constexpr int VcoMinMhz     = 802;
            constexpr float VcoFloorMhz = 500.0f;

            const auto SelectCompareMhz = [](u32 khz) -> float {
                const u32 half_rem    = khz % (OscKhz / 2);
                const u32 quarter_rem = khz % (OscKhz / 4);
                const u32 third_rem   = khz % (OscKhz / 3);

                if (half_rem <= third_rem) {
                    return static_cast<float>(OscKhz * (half_rem <= quarter_rem ? 0.5 : 0.25) / 1000.0);
                } else if (quarter_rem <= third_rem) {
                    return static_cast<float>(OscKhz * 0.25 / 1000.0);
                } else {
                    return static_cast<float>(OscKhz / 3.0 / 1000.0);
                }
            };

            const float osc_mhz  = static_cast<float>(OscKhz / 1000.0);
            const float rate_mhz = static_cast<float>(rate_khz / 1000.0);
            const double ratio   = ((emc_divisor >> 1) + 1) + (emc_divisor & 1) * 0.5;

            const auto CalculateDivN = [&](u32 divm, u32 divp) -> u32 {
                return static_cast<u32>(std::rint(ratio * (rate_mhz * static_cast<float>(divm) * static_cast<float>(divp + 1)) / osc_mhz));
            };

            u32 divm = std::min(static_cast<u32>(osc_mhz / SelectCompareMhz(rate_khz)), MaxDivM);
            u32 divp = 0;
            u32 divn = CalculateDivN(divm, divp);

            float vco_numerator = osc_mhz * static_cast<float>(divn);
            while (static_cast<int>(static_cast<double>(vco_numerator) / divm) < VcoMinMhz) {
                ++divp;
                divm = static_cast<u32>(osc_mhz / SelectCompareMhz((divp + 1) * rate_khz));
                divn = CalculateDivN(divm, divp);
                AMS_ABORT_UNLESS(divp <= MaxDivP);

                vco_numerator = osc_mhz * static_cast<float>(divn);
            }

            if (divn > MaxDivN && divm > 1) {
                divm = 1;
            }

            if (vco_numerator / static_cast<float>(divm) < VcoFloorMhz) {
                divn = CalculateDivN(divm, divp);
            }

            out_divm = divm & 0xFF;
            out_divn = divn & 0xFF;
            out_divp = divp & 0x1F;
        }

        void SetPllEnableBit(const ClkPllInfo &info) {
            WriteCarReg(info.base_reg, ReadCarReg(info.base_reg) | BIT(info.enable_bit));
        }

        void WaitForPllLock(const ClkPllInfo &info) {
            while ((ReadCarReg(info.base_reg) & BIT(info.lock_bit)) == 0) { /* ... */ }
        }

    }

    bool IsPllmReprogramRequired(u32 next_rate_khz, u32 next_clk_src, u32 prev_rate_khz, u32 prev_clk_src) {
        constexpr size_t PllmIndex  = FindPllIndex("PLLM");
        constexpr size_t PllmbIndex = FindPllIndex("PLLMB");

        /* Get the current divp value. */
        u32 pll_p = 0;
        switch (reg::GetField(ReadCarReg(CLK_RST_CONTROLLER_CLK_SOURCE_EMC), CLK_RST_REG_BITS_MASK(CLK_SOURCE_EMC_EMC_2X_CLK_SRC))) {
            case PLLM_UD:
            case PLLM_OUT0: {
                const ClkPllInfo &info = GetPllInfoTable()[PllmIndex];
                pll_p = (ReadCarReg(info.base_reg) & info.p_div_mask) >> info.p_div_shift;
                break;
            }
            case PLLMB_UD:
            case PLLMB_OUT0: {
                const ClkPllInfo &info = GetPllInfoTable()[PllmbIndex];
                pll_p = (ReadCarReg(info.base_reg) & info.p_div_mask) >> info.p_div_shift;
                break;
            }
            default:
                break;
        }

        /* Check pll divp. */
        AMS_ABORT_UNLESS(pll_p <= 5);

        /* Get clk src/divisor. */
        const u32 next_2x  = reg::GetField(next_clk_src, CLK_RST_REG_BITS_MASK(CLK_SOURCE_EMC_EMC_2X_CLK_SRC));
        const u32 prev_2x  = reg::GetField(prev_clk_src, CLK_RST_REG_BITS_MASK(CLK_SOURCE_EMC_EMC_2X_CLK_SRC));
        u32 next_div = reg::GetField(next_clk_src, CLK_RST_REG_BITS_MASK(CLK_SOURCE_EMC_EMC_2X_CLK_DIVISOR));
        u32 prev_div = reg::GetField(prev_clk_src, CLK_RST_REG_BITS_MASK(CLK_SOURCE_EMC_EMC_2X_CLK_DIVISOR));

        /* Update divisor, if necessary. */
        if (next_2x == PLLM_UD || next_2x == PLLMB_UD) {
            next_div = 0;
        }
        if (prev_2x == PLLM_UD || prev_2x == PLLMB_UD) {
            prev_div = 0;
        }

        /* If the pll is different, reprogramming is necessary. */
        if (!IsSameEmcPll(next_2x, prev_2x)) {
            return true;
        }

        /* Return whether the ratios are different. */
        const float next_freq = next_rate_khz * (1 + (next_div >> 1) + (0.5 * (next_div & 1))) * (pll_p + 1);
        const float prev_freq = prev_rate_khz * (1 + (prev_div >> 1) + (0.5 * (prev_div & 1))) * (pll_p + 1);

        const float ratio = prev_freq / next_freq;

        return ratio > 1.01 || ratio < 0.99;
    }

    u32 ProgramPllm(u32 next_rate_khz, u32 next_clk_src, bool is_pllmb) {
        constexpr size_t PllmIndex  = FindPllIndex("PLLM");
        constexpr size_t PllmbIndex = FindPllIndex("PLLMB");

        u32 divm, divn, divp;
        CalculatePllmDividers(next_rate_khz, reg::GetField(next_clk_src, CLK_RST_REG_BITS_MASK(CLK_SOURCE_EMC_EMC_2X_CLK_DIVISOR)), divm, divn, divp);

        const ClkPllInfo &info = GetPllInfoTable()[is_pllmb ? PllmbIndex : PllmIndex];

        /* Set divisors. */
        WriteCarReg(info.base_reg, SetPllDivs(info, 0, divp, divn, divm));
        AMS_UNUSED(ReadCarReg(info.base_reg));

        /* Set LKCDET. */
        if (!is_pllmb) {
            WriteCarReg(info.misc_regs[0], ReadCarReg(info.misc_regs[0]) | PllmMisc2LckdetEnable);
        }

        /* Set enable. */
        SetPllEnableBit(info);

        /* Adjust next clock source. */
        next_clk_src = AdjustEmcClockSourcePll(next_clk_src, is_pllmb);

        /* Wait for pll to lock. */
        WaitForPllLock(info);

        return next_clk_src;
    }

    u32 ProgramPllm(u32 next_rate_khz, u32 next_clk_src, u32 ret_clk_src, bool is_pllmb, const mariko::EmcDvfsTimingTable &timing) {
        constexpr size_t PllmIndex  = FindPllIndex("PLLM");
        constexpr size_t PllmbIndex = FindPllIndex("PLLMB");

        AMS_UNUSED(next_rate_khz, next_clk_src);

        const ClkPllInfo &info = GetPllInfoTable()[is_pllmb ? PllmbIndex : PllmIndex];

        /* Set divisors. */
        WriteCarReg(info.base_reg, SetPllDivs(info, 0, timing.pllmb_divp & 1, timing.pllmb_divn & 0xFF, timing.pllmb_divm & 0xFF));
        AMS_UNUSED(ReadCarReg(info.base_reg));

        /* Set LKCDET. */
        WriteCarReg(info.misc_regs[0], ReadCarReg(info.misc_regs[0]) | (is_pllmb ? PllmbMisc1LckdetEnable : PllmMisc2LckdetEnable));

        /* Set spread spectrum. */
        const u32 ss_cfg   = is_pllmb ? timing.pllmb_ss_cfg   : timing.pllm_ss_cfg;
        const u32 ss_ctrl1 = is_pllmb ? timing.pllmb_ss_ctrl1 : timing.pllm_ss_ctrl1;
        const u32 ss_ctrl2 = is_pllmb ? timing.pllmb_ss_ctrl2 : timing.pllm_ss_ctrl2;
        if ((timing.pll_en_ssc & 1) != 0) {
            WriteCarReg(info.misc_regs[1], ss_cfg);
            WriteCarReg(info.misc_regs[2], ss_ctrl1);
            WriteCarReg(info.misc_regs[3], ss_ctrl2);
        } else {
            WriteCarReg(info.misc_regs[1], ss_cfg   & 0xBFFFFFFF);
            WriteCarReg(info.misc_regs[3], ss_ctrl2 & 0x0000FFFF);
        }

        /* Set enable. */
        SetPllEnableBit(info);

        /* Adjust the returned clock source. */
        const u32 clk_src = AdjustEmcClockSourcePll(ret_clk_src, is_pllmb);

        /* Wait for pll to lock. */
        WaitForPllLock(info);

        return clk_src;
    }

    void DisableMemoryPll(size_t pll_index) {
        const ClkPllInfo &info = GetPllInfoTable()[pll_index];

        if (!IsMariko()) {
            WritePllReg(info.base_reg, ReadCarReg(info.base_reg) & ~BIT(info.enable_bit));
        }

        if (!IsPllSetupDone(info)) {
            info.param->setup_fn(info);
        }
    }

    bool GetNSetPllConfigParam(const ClkPllInfo &info, u32 ref_khz, u32 target_khz, u32 flags) {
        if (!IsValidPllType(info.type)) {
            return false;
        }

        if (info.type == ClkPllType_PllOut) {
            return ConfigurePllOutRatio(info, ref_khz, target_khz);
        }

        AMS_ABORT_UNLESS((info.flags & (PllInfoFlag_PllM | PllInfoFlag_PllMB)) == 0);

        ClkPllCfg cfg;
        u32 divp;
        if (!GetPllConfig(info, ref_khz, target_khz, cfg, divp)) {
            return false;
        }

        if ((info.flags & PllInfoFlag_PllX) != 0) {
            return ConfigurePllX(info, divp, cfg.n, cfg.m);
        }

        if ((info.flags & (PllInfoFlag_PllC | PllInfoFlag_PllC2 | PllInfoFlag_PllC3 | PllInfoFlag_PllA1)) != 0) {
            return ConfigurePllCn(info, divp, cfg.n, cfg.m, flags);
        }

        if ((info.flags & PllInfoFlag_PllA) != 0) {
            return ConfigurePllA(info, divp, cfg.n, cfg.m, cfg.sdm);
        }

        if ((info.flags & PllInfoFlag_PllD) != 0) {
            return ConfigurePllD(info, divp, cfg.n, cfg.m, cfg.sdm, flags);
        }

        if ((info.flags & (PllInfoFlag_PllD2 | PllInfoFlag_PllDP)) != 0) {
            return ConfigurePllDss(info, divp, cfg.n, cfg.m, cfg.sdm);
        }

        if ((info.flags & PllInfoFlag_PllC4) != 0) {
            return ConfigurePllDss(info, divp, cfg.n, cfg.m, 0);
        }

        if ((info.flags & PllInfoFlag_PllP) != 0) {
            return true;
        }

        if ((info.flags & PllInfoFlag_PllRefE) != 0) {
            return ConfigurePllRefE(info, divp, cfg.n, cfg.m);
        }

        if ((info.flags & PllInfoFlag_PllU) != 0) {
            return ConfigurePllU(info, divp, cfg.n, cfg.m);
        }

        if ((info.flags & PllInfoFlag_UtmiPll) != 0) {
            return ConfigureUtmiPll(info, divp, cfg.n, cfg.m);
        }

        if ((info.flags & PllInfoFlag_PllE) != 0) {
            return ConfigurePllE(info, divp, cfg.n, cfg.m, flags);
        }

        return false;
    }

}
