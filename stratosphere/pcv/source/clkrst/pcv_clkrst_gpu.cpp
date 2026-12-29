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
#include "pcv_clkrst_cvb.hpp"
#include "pcv_clkrst_dvfs.hpp"
#include "pcv_clkrst_dvfs_rail.hpp"
#include "pcv_clkrst_pll.hpp"
#include "pcv_clkrst_pll_source.hpp"
#include "../pcv_hardware_type.hpp"

namespace ams::pcv::clkrst {

    namespace {

        uintptr_t g_fuse_mapping{};

        struct Gm20bPllParams {
            u32 min_freq;
            u32 max_freq;
            u32 min_vco;
            u32 max_vco;
            u32 min_u;
            u32 max_u;
            u32 min_m;
            u32 max_m;
            u32 min_n;
            u32 max_n;
            u32 min_pl;
            u32 max_pl;
            s32 dfs_coeff_slope;
            s32 dfs_coeff_offset;
            s32 uvdet_slope;
            s32 uvdet_offset;
            u32 vco_ctrl;
            u32 lock_timeout_us;
            u32 na_lock_delay_us;
            u32 iddq_exit_delay_us;
            u32 dfs_ctrl;
        };

        constinit Gm20bPllParams g_pll_params = {
            .max_freq           = 2600000,
            .min_vco            = 1300000,
            .max_vco            = 2600000, /* ~1305 max gpu. */
            .min_u              = 19200,
            .max_u              = 38400,
            .min_m              = 1,
            .max_m              = 255,
            .min_n              = 8,
            .max_n              = 255,
            .min_pl             = 1,
            .max_pl             = 31,
            .lock_timeout_us    = 500,
            .na_lock_delay_us   = 40,
            .iddq_exit_delay_us = 5,
        };

        struct NaDvfs {
            u32 n_int;
            u32 sdm_din;
            s32 dfs_coeff;
            s32 dfs_det_max;
            s32 dfs_ext_cal;
            s32 uvdet_cal;
            s32 millivolts;
        };

        struct Gm20bPll {
            u32 ref_khz;
            u32 m;
            u32 n;
            u32 pl;
            u32 out_khz;
            bool programmed;
            s32 na_mode;
            NaDvfs dvfs;
        };

        struct Gmb20bClk {
            uintptr_t regs;
            Gm20bPll pll;
            Gm20bPll last_pll;
        };

        constinit Gmb20bClk g_gpu_clk = {};

        bool g_gpu_clock_enabled  = false;
        bool g_gpcpll_initialized = false;

        s32 g_boot_microvolts;
        u64 g_gpcpll_safe_max_khz;

        constexpr u32 PllCfgEnable   = BIT(0);
        constexpr u32 PllCfgIddq     = BIT(1);
        constexpr u32 PllCfgSyncMode = BIT(2);

        constexpr u32 CoeffMDivMask   = 0xFF;
        constexpr u32 CoeffNDivShift  = 8;
        constexpr u32 CoeffNDivMask   = 0xFF;
        constexpr u32 CoeffPlDivShift = 16;
        constexpr u32 CoeffPlDivMask  = 0x3F;

        constexpr u32 Cfg2SdmDinMask = 0xFF;

        constexpr u32 Dvfs0DfsCoeffMask   = 0x7F;
        constexpr u32 Dvfs1EnableDfsCalib = BIT(30);
        constexpr u32 Dvfs2DfsExtStrobe   = BIT(16);
        constexpr u32 DfsDetRange         = 6;

        constexpr u32 NdivSlowdownUsingPll      = BIT(22);
        constexpr u32 NdivSlowdownEnableDynRamp = BIT(31);

        constexpr u32 SelVcoGpcPllOut = BIT(0);

        constexpr u32 Gpc2ClkOutVcoDivShift = 8;
        constexpr u32 Gpc2ClkOutVcoDivMask  = 0x3F << Gpc2ClkOutVcoDivShift;

        constexpr u32 ClkSlowdownIdleFactorMask = 0x3F << 16;

        void DisableClockSlowdown() {
            reg::ClearBits(g_gpu_clk.regs + GPU_THERM_CLK_SLOWDOWN, ClkSlowdownIdleFactorMask);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_THERM_CLK_SLOWDOWN));
        }

        constexpr u32 ClockCounterReferenceCycles = 800;

        void ConfigureClockCounter() {
            constexpr u32 ClockCounterAssertReset = BIT(24);
            constexpr u32 ClockCounterEnable      = BIT(20);
            constexpr u32 ClockCounterWriteEn     = BIT(16);

            /* Assert reset. */
            reg::Write(g_gpu_clk.regs + GPU_TRIM_GPC_CLK_CNTR_NCGPCCLK_CFG, ClockCounterAssertReset);

            constexpr u32 ClockCounterCfg = ClockCounterEnable | ClockCounterWriteEn | ClockCounterReferenceCycles;
            reg::Write(g_gpu_clk.regs + GPU_TRIM_GPC_CLK_CNTR_NCGPCCLK_CFG, ClockCounterCfg);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_GPC_CLK_CNTR_NCGPCCLK_CFG));
        }

        void SetFuseCoefCalibs() {
            /* Set the coefficients */
            constexpr u32 FuseReservedCalib0  = 0x304;
            constexpr u32 FuseCalibFusedShift = 30;
            constexpr u32 UvdetSlope1Shift    = 24;
            constexpr u32 UvdetSlope1Mask     = 0x3F;
            constexpr u32 UvdetSlope0Shift    = 14;
            constexpr u32 UvdetSlope0Mask     = 0x3FF;
            constexpr u32 UvdetOffset1Shift   = 4;
            constexpr u32 UvdetOffset1Mask    = 0x3FF;
            constexpr u32 UvdetOffset0Mask    = 0xF;

            u32 fuse_calib = reg::Read(g_fuse_mapping + FuseReservedCalib0);

            bool is_fused = (fuse_calib >> FuseCalibFusedShift) != 0;
            if (is_fused) {
                g_pll_params.uvdet_slope  = ((fuse_calib >> UvdetSlope1Shift) & UvdetSlope1Mask) * 1000 + ((fuse_calib >> UvdetSlope0Shift) & UvdetSlope0Mask);
                g_pll_params.uvdet_offset = ((fuse_calib >> UvdetOffset1Shift) & UvdetOffset1Mask) * 1000 + (fuse_calib & UvdetOffset0Mask) * 100;
            }
        }

        void ConfigurePllParams() {
            if (IsMariko()) {
                g_pll_params.dfs_ctrl         =  3072;
                g_pll_params.vco_ctrl         =  0xF;
                g_pll_params.min_freq         =  76800;
                g_pll_params.dfs_coeff_slope  = -172550;
                g_pll_params.dfs_coeff_offset =  195374;
                g_boot_microvolts             =  800000;
            } else {
                g_pll_params.vco_ctrl         =  0x38;
                g_pll_params.min_freq         =  128000;
                g_pll_params.dfs_coeff_slope  = -165230;
                g_pll_params.dfs_coeff_offset =  214007;
                g_boot_microvolts             =  1000000;
            }

            g_gpu_clk.pll.ref_khz = GetNodeFreq(ClkSourceId_PllRef);

            /* We will be <=90% fmax at vmin. */
            g_gpcpll_safe_max_khz = 2 * (90 * (GetDvfsFmaxAtVmin(DvfsRailType_Gpu) / 1000) / 100);

            /* Set pl value */
            {
                u32 pl = 0;
                if (g_gpcpll_safe_max_khz != 0) {
                    pl = util::DivideUp(g_pll_params.min_vco, g_gpcpll_safe_max_khz);
                }
                pl = std::max(pl, 4u);

                g_gpu_clk.pll.pl = pl;
            }

            g_gpu_clk.pll.m           = 1;
            g_gpu_clk.pll.n           = util::DivideUp(g_pll_params.min_vco, g_gpu_clk.pll.ref_khz);
            g_gpu_clk.pll.out_khz = g_gpu_clk.pll.n * g_gpu_clk.pll.ref_khz / g_gpu_clk.pll.pl;

            SetFuseCoefCalibs();

            AMS_ABORT_UNLESS(g_gpu_clk.pll.ref_khz == g_pll_params.max_u);
            g_pll_params.min_u    = g_gpu_clk.pll.ref_khz;
            g_gpu_clk.pll.na_mode = 1;
            g_gpcpll_initialized  = true;
        }

        void ConfigureLdiv() {
            constexpr u32 Gpc2ClkOutBypDivMask = 0x3F << 0;
            constexpr u32 Gpc2ClkOutSdiv14     = BIT(31);

            /* Set div4 mode, bypass and both dvco ratios to 1:1 */
            u32 gpc2clk_out = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT);
            gpc2clk_out &= ~(Gpc2ClkOutBypDivMask | Gpc2ClkOutVcoDivMask);
            gpc2clk_out |= Gpc2ClkOutSdiv14;
            reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT, gpc2clk_out);
        }

        void ClearBypassControl() {
            /* Ensure no dvco bypass is set. */
            constexpr u32 BypassCtrlDvco = BIT(0);

            u32 bypass_ctrl = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_BYPASS_CTRL);

            bypass_ctrl &= ~BypassCtrlDvco;
            reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_BYPASS_CTRL, bypass_ctrl);
        }

        void ConfigureRamSvop() {
            u32 ram_svop  = reg::Read(g_gpu_clk.regs + GPU_FUSE_CTRL_OPT_RAM_SVOP_PDP);
            bool fuse_missing = (ram_svop & 3) == 0;

            /* If it isn't fused, write 0x2 and enable ram override. */
            /* Nvidia why is this 0x2? ¯\_(ツ)_/¯ */
            if (fuse_missing) {
                reg::SetBits(g_gpu_clk.regs + GPU_FUSE_CTRL_OPT_RAM_SVOP_PDP,          0x2);
                reg::SetBits(g_gpu_clk.regs + GPU_FUSE_CTRL_OPT_RAM_SVOP_PDP_OVERRIDE, 0x1);
            }
        }

        void DisableIdleSlowDown() {
            /* Zero out the factor. */
            reg::ClearBits(g_gpu_clk.regs + GPU_THERM_CLK_SLOWDOWN, ClkSlowdownIdleFactorMask);

            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_THERM_CLK_SLOWDOWN));
        }

        void EnableNaDvfs() {
            constexpr u32 EnableNaDvfs = BIT(29);
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_DVFS1, EnableNaDvfs);
        }

        void SetVcoCtrl() {
            constexpr u32 VcoCtrlMask = 0x1ff;

            const u32 vco_ctrl = g_pll_params.vco_ctrl & VcoCtrlMask;

            if (vco_ctrl) {
                reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG3, vco_ctrl, VcoCtrlMask);
            }
        }

        void SetNaModeDvfsCtrl() {
            constexpr u32 DfsCtrlShift = 16;
            constexpr u32 DfsCtrlMask  = 0xfff << DfsCtrlShift;

            if (g_pll_params.dfs_ctrl) {
                reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_DVFS1, g_pll_params.dfs_ctrl << DfsCtrlShift, DfsCtrlMask);
            }
        }

        void WriteCalibrationParams(bool calibrated) {
            if (calibrated) {
                reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_DVFS1, Dvfs1EnableDfsCalib);
            }
        }

        void ExitIddqMode() {
            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, PllCfgIddq);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG));

            SleepUs(g_pll_params.iddq_exit_delay_us);
        }

        void SetNdivSlideSteps(u32 ref_khz) {
            constexpr u32 StepAShift = 24;
            constexpr u32 StepAMask  = 0xFF << StepAShift;
            constexpr u32 StepBShift = 16;
            constexpr u32 StepBMask  = 0xFF << StepBShift;

            u32 step_a;
            u32 step_b;

            switch (ref_khz) {
                case 12000:
                case 12800:
                case 13000: {
                    step_a = 0x2B;
                    step_b = 0x0B;
                    break;
                }
                case 19200: {
                    step_a = 0x12;
                    step_b = 0x08;
                    break;
                }
                case 38400: {
                    step_a = 0x04;
                    step_b = 0x05;
                    break;
                }
                AMS_UNREACHABLE_DEFAULT_CASE();
            }

            reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG2, step_a << StepAShift, StepAMask);
            reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG3, step_b << StepBShift, StepBMask);
        }

        void EnableInternalCalibration() {
             reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_DVFS1, Dvfs1EnableDfsCalib);
        }

        void EnablePllForInternalCalibration() {
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, PllCfgEnable);
        }

        void DisablePllForInternalCalibration() {
            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, PllCfgEnable);

            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG));
        }

        ALWAYS_INLINE s32 WaitCalibrationDone() {
            s32 delay = g_pll_params.iddq_exit_delay_us;
            do {
                u32 reg = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_DVFS1);
                constexpr u32 CalibrationDoneShift = 31;
                constexpr u32 CalibrationDoneMask  = 0x1;

                bool calibration_done = (reg >> CalibrationDoneShift) & CalibrationDoneMask;
                if (calibration_done) {
                    break;
                }

                SleepUs(1);
                --delay;
            } while (delay > 0);

            return delay;
        }

        u32 GetCalibrationResults() {
            u32 cfg3 = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG3);

            constexpr u32 DfsTestoutShift = 24;
            constexpr u32 DfsTestoutMask  = 0x7F;

            return (cfg3 >> DfsTestoutShift) & DfsTestoutMask;
        }

        Result EnbalePllDvfs() {
            /* We start noise aware dvfs, if we enbale it is the question. */
            EnableNaDvfs();

            /* configure vco control */
            SetVcoCtrl();

            /* set na mode dvfs control */
            SetNaModeDvfsCtrl();

            bool calibrated = g_pll_params.uvdet_slope && g_pll_params.uvdet_offset;

            /* If we have any calibration data, use them. */
            WriteCalibrationParams(calibrated);

            /* exit iddq mode */
            ExitIddqMode();

            /* Set slide steps, note that we always use 38.4khz. */
            SetNdivSlideSteps(g_gpu_clk.pll.ref_khz);

            /* If we have calibration, there's nothing left to do. */
            R_SUCCEED_IF(calibrated);

            /* We don't have any calibration fused, so start internal calibration */
            EnableInternalCalibration();

            /* Mariko needs pll to be enabled to read calibration results. */
            bool is_mariko = IsMariko();
            if (is_mariko) {
                EnablePllForInternalCalibration();
            }

            /* Wait until calibration is done. */
            u32 calibration_delay = WaitCalibrationDone();

            /* Read the calibration results. */
            u32 calibration_results = GetCalibrationResults();

            /* Disable the pll on mariko because we're done for calibration */
            if (is_mariko) {
                DisablePllForInternalCalibration();
            }

            /* Check if calibration timed out. */
            R_UNLESS(calibration_delay > 0, ResultFailed());

            /* Set the calibration results */
            constexpr u32 AdcSlopeUv  = 10000;
            g_pll_params.uvdet_offset = g_boot_microvolts - calibration_results * AdcSlopeUv;
            g_pll_params.uvdet_slope  = AdcSlopeUv;

            /* We finished enbaling our existence. */
            R_SUCCEED();
        }

        Result GpuClockPowerOn() {
            g_gpu_clock_enabled = true;

            ConfigureLdiv();

            ClearBypassControl();

            ConfigureRamSvop();

            DisableIdleSlowDown();

            /* Enable noise aware mode */
            if (g_gpu_clk.pll.na_mode == 1) {
                R_TRY(EnbalePllDvfs());
            }

            R_SUCCEED();
        }

        void ExtractCoeff(Gm20bPll &pll) {
            const u32 coeff = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_COEFF);

            pll.m  = coeff & CoeffMDivMask;
            pll.n  = (coeff >> CoeffNDivShift) & CoeffNDivMask;
            pll.pl = (coeff >> CoeffPlDivShift) & CoeffPlDivMask;
        }

        bool IsClkSlideAllowed(const bool allow_slide) {
            return (reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG) & PllCfgEnable) && allow_slide;
        }

        void ConfigureNdivSlowdown() {
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_NDIV_SLOWDOWN, NdivSlowdownUsingPll);
        }

        void UpdateNdivForRamp(Gm20bPll &pll) {
            if (pll.na_mode == 1) {
                /* update sdm. */
                constexpr u32 SdmShift = 8;

                const u32 new_sdm = (pll.dvfs.sdm_din & Cfg2SdmDinMask) << SdmShift;

                reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG2, new_sdm, Cfg2SdmDinMask << SdmShift);

                SleepUs(1);

                /* Update ndiv. */
                const u32 new_ndiv = (pll.dvfs.n_int & CoeffNDivMask) << CoeffNDivShift;
                reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_COEFF, new_ndiv, CoeffNDivMask << CoeffNDivShift);
            } else {
                SleepUs(1);
                const u32 new_n = (pll.n & CoeffNDivMask) << CoeffNDivShift;
                reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_COEFF, new_n, CoeffNDivMask << CoeffNDivShift);
            }
        }

        s32 UpdateDynamicRamp(s32 ramp_timeout) {
            /* Enable the dynamic ramp */
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_NDIV_SLOWDOWN));
            SleepUs(1);
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_NDIV_SLOWDOWN, NdivSlowdownEnableDynRamp);

            do {
                SleepUs(1);
                --ramp_timeout;

                constexpr u32 DynRampSyncedShift = 24;

                const u32 sync_done = reg::Read(g_gpu_clk.regs + GPU_TRIM_GPC_BCAST_GPC_PLL_NDIV_SLOWDOWN_DEBUG);

                /* Check if synchronization is done. */
                if ((sync_done >> DynRampSyncedShift) & 1) {
                    break;
                }
            } while (ramp_timeout > 0);

            return ramp_timeout;
        }

        void CompleteSdmUpdate(u32 sdm_din) {
            sdm_din &= Cfg2SdmDinMask;

            reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG2, sdm_din, Cfg2SdmDinMask);
        }

        void ExitSlowdownMode() {
            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_NDIV_SLOWDOWN, NdivSlowdownUsingPll | NdivSlowdownEnableDynRamp);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_NDIV_SLOWDOWN));
        }

        Result SlideGpcPll(Gm20bPll &pll) {
            const u32 old_coeff = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_COEFF);
            const u32 old_ndiv  = (old_coeff >> CoeffNDivShift) & CoeffNDivMask;

            /* if ndiv is unchanged, do nothing. */
            if (pll.na_mode == 1) {
                const u32 cfg2        = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG2);
                const u32 sdm_old     = cfg2 & Cfg2SdmDinMask;

                R_SUCCEED_IF((pll.dvfs.n_int == old_ndiv) && (pll.dvfs.sdm_din == sdm_old));
            } else {
                R_SUCCEED_IF(pll.n == old_ndiv);

                SetNdivSlideSteps(pll.ref_khz / pll.m);
            }

            /* Configure the slowdown for ndiv. */
            ConfigureNdivSlowdown();

            /* Update ndiv */
            UpdateNdivForRamp(pll);

            /* Update dynamic ramp */
            s32 delay_time = UpdateDynamicRamp(static_cast<s32>(g_pll_params.lock_timeout_us));

            /* Complete sdm in dvfs mode. */
            if (pll.na_mode == 1 && delay_time > 0) {
                CompleteSdmUpdate(pll.dvfs.sdm_din);
            }

            /* Exit slowdown mode */
            ExitSlowdownMode();

            R_SUCCEED_IF(delay_time > 0);

            R_THROW(ResultFailed());
        }

        void ConfigureDvfsNdiv(NaDvfs &dvfs, u32 n) {
            constexpr u32 SdmDinRange = 12;
            constexpr s32 NdivOne     = 1 << DfsDetRange;
            constexpr u32 SdmDinShift = SdmDinRange + 1 - DfsDetRange;
            constexpr s32 SdmDinHalf  = 1 << SdmDinRange;

            const s32 det_code  = DivRoundClosest(dvfs.millivolts * 1000 - g_pll_params.uvdet_offset, g_pll_params.uvdet_slope);
            const s32 det_delta = std::min(det_code - dvfs.dfs_ext_cal, dvfs.dfs_det_max);

            const s32 scaled_ndiv = static_cast<s32>(n) * NdivOne - det_delta * dvfs.dfs_coeff;
            AMS_ABORT_UNLESS(0 <= scaled_ndiv && scaled_ndiv <= static_cast<s32>(g_pll_params.max_n) * NdivOne);

            const s32 fraction = scaled_ndiv % NdivOne;
            const s32 sdm_din  = (fraction << SdmDinShift) - SdmDinHalf;

            dvfs.n_int   = scaled_ndiv / NdivOne;
            dvfs.sdm_din = (sdm_din >> BITSIZEOF(u8)) & 0xFF;
        }

        void SetVcoOutputDivider2() {
            constexpr u32 VcoDivBy2 = 2 << Gpc2ClkOutVcoDivShift;

            const u32 gpc2clk_out = (reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT) & ~Gpc2ClkOutVcoDivMask) | VcoDivBy2;

            reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT, gpc2clk_out);
            reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT, gpc2clk_out);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT));

            SleepUs(2);
        }

        void RestoreVcoOutputDivider() {
            const u32 clk_out = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT);
            if ((clk_out & Gpc2ClkOutVcoDivMask) != 0) {
                SleepUs(2);
                reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT, clk_out & ~Gpc2ClkOutVcoDivMask);
                reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT, clk_out & ~Gpc2ClkOutVcoDivMask);
                AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC2CLK_OUT));
            }
        }

        u32 GetInterimPlDiv(u32 old_pl, u32 new_pl) {
            if (IsMariko() || (old_pl & new_pl)) {
                return 0;
            }

            return std::min(old_pl | util::LeastSignificantOneBit(new_pl), new_pl | util::LeastSignificantOneBit(old_pl));
        }

        void SetPlDiv(u32 pl) {
            const u32 coeff = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_COEFF);
            if (((coeff >> CoeffPlDivShift) & CoeffPlDivMask) != pl) {
                reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_COEFF, (coeff & ~(CoeffPlDivMask << CoeffPlDivShift)) | (pl << CoeffPlDivShift));
            }
        }

        void SetInterimPlDiv(u32 old_pl, u32 new_pl) {
            const u32 interim_pl = GetInterimPlDiv(old_pl, new_pl);
            if (interim_pl != 0) {
                SetPlDiv(interim_pl);
            }
        }

        void EnableGpcPllBypass() {
            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_SYS_SEL_VCO, SelVcoGpcPllOut);
        }

        void DisableGpcPllBypass() {
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_SEL_VCO, SelVcoGpcPllOut);
        }

        void DisableGpcPllUnderBypass() {
            /* Disable sync mode. */
            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, PllCfgSyncMode);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG));

            /* Disable the pll. */
            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, PllCfgEnable);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG));
        }

        void EnableSyncMode() {
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, PllCfgSyncMode);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG));
        }

        void SetDfsCoeff(u32 dfs_coeff) {
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_GPC_BCST_GPC_PLL_DVFS2, Dvfs2DfsExtStrobe);

            reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PL_DVFS0, dfs_coeff & Dvfs0DfsCoeffMask, Dvfs0DfsCoeffMask);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_GPC_BCST_GPC_PLL_DVFS2));
            SleepUs(1);

            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_GPC_BCST_GPC_PLL_DVFS2, Dvfs2DfsExtStrobe);
        }

        void SetDfsExtCal(u32 dfs_ext_cal) {
            constexpr u32 DfsExtCalMask = 0x7F;
            reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_GPC_BCST_GPC_PLL_DVFS2, dfs_ext_cal & DfsExtCalMask, DfsExtCalMask);

            const u32 dvfs1 = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_DVFS1);
            SleepUs(1);

            constexpr u32 DfsTestoutDet = BIT(16);
            constexpr u32 DfsExtCalEn   = BIT(25);
            if ((dvfs1 & DfsExtCalEn) == 0) {
                reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_DVFS1, dvfs1 | DfsExtCalEn | DfsTestoutDet);
            }
        }

        void SetupDvfsDetection(Gm20bPll &pll) {
            /* Toggle ext strobe. */
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_GPC_BCST_GPC_PLL_DVFS2, Dvfs2DfsExtStrobe);

            /* Setup dfs values. */
            const u32 dfs_coeff = pll.dvfs.dfs_coeff & Dvfs0DfsCoeffMask;

            constexpr u32 DfsDetShift  = 8;
            constexpr u32 DfsDetMask   = 0x7F;
            const u32 dfs_det_max      = (pll.dvfs.dfs_det_max & DfsDetMask) << DfsDetShift;

            const u32 reg         = dfs_det_max | dfs_coeff;
            constexpr u32 RegMask = (DfsDetMask << DfsDetShift) | Dvfs0DfsCoeffMask;

            reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PL_DVFS0, reg, RegMask);
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_GPC_BCST_GPC_PLL_DVFS2));
            SleepUs(1);

            /* Clear ext strobe. */
            reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_GPC_BCST_GPC_PLL_DVFS2, Dvfs2DfsExtStrobe);

            /* Set calibration values. */
            SetDfsExtCal(pll.dvfs.dfs_ext_cal);
        }

        void WriteCoefficients(u32 m, u32 n, u32 pl) {
            const u32 coeff = (m & CoeffMDivMask) | ((n & CoeffNDivMask) << CoeffNDivShift) | ((pl & CoeffPlDivMask) << CoeffPlDivShift);

            reg::Write(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_COEFF, coeff);
        }
        void UpdateSdmDin(Gm20bPll &pll) {
            const u32 sdm_din = pll.dvfs.sdm_din & Cfg2SdmDinMask;
            reg::ReadWrite(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG2, sdm_din, Cfg2SdmDinMask);
        }

        void UpdateCoefficients(Gm20bPll &pll) {
            if (pll.na_mode == 1) {
                /* Set dvfs detection. */
                SetupDvfsDetection(pll);

                /* Update sdm. */
                UpdateSdmDin(pll);

                WriteCoefficients(pll.m, pll.dvfs.n_int, pll.pl);
            } else {
                WriteCoefficients(pll.m, pll.n, pll.pl);
            }
        }

        void EnableGpcPllUnderBypass() {
            reg::SetBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, PllCfgEnable);
        }

        bool WaitGpcPllLock(Gm20bPll &pll) {
            constexpr u32 EnbLckdet = BIT(4);
            constexpr u32 PllLock   = BIT(17);

            /* In noise aware mode we just wait, we can't use the lock */
            if (pll.na_mode == 1) {
                AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG));
                SleepUs(g_pll_params.na_lock_delay_us);
                return true;
            }

            /* We can use the lock. */
            if (reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG) & EnbLckdet) {
                reg::ClearBits(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG, EnbLckdet);
                AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG));
            }

            /* Wait until we hopefully lock. */
            s32 timeout = g_pll_params.lock_timeout_us + 1;
            do {
                SleepUs(1);
                if (reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG) & PllLock) {
                    /* We locked. */
                    return true;
                }
            } while (--timeout > 0);

            return false;
        }

        void ClkChangeGpcPllUnderBypass(Gm20bPll &pll) {
            /* Save throttle and disable it. */
            const u32 throttle = reg::Read(g_gpu_clk.regs + GPU_THERM_USE);
            reg::Write(g_gpu_clk.regs + GPU_THERM_USE, 0);

            EnableGpcPllBypass();

            u32 cfg = reg::Read(g_gpu_clk.regs + GPU_TRIM_SYS_GPC_PLL_CFG);
            SleepUs(1);
            bool is_iddq_cfg = cfg & PllCfgIddq;
            if (is_iddq_cfg) {
                ExitIddqMode();
            } else {
                DisableGpcPllUnderBypass();
            }

            /* Change coefficients */
            UpdateCoefficients(pll);

            /* Enable pll again. */
            EnableGpcPllUnderBypass();

            if (!WaitGpcPllLock(pll)) {
                reg::Write(g_gpu_clk.regs + GPU_THERM_USE, throttle);
                /* We failed to lock ourselves */
                AMS_ABORT();
            }

            /* Enable sync mode again. */
            EnableSyncMode();

            /* Disable the gpc bypass */
            DisableGpcPllBypass();

            /* Restore throttle settings. */
            AMS_UNUSED(reg::Read(g_gpu_clk.regs + GPU_THERM_USE));
            reg::Write(g_gpu_clk.regs + GPU_THERM_USE, throttle);
        }

        Result ProgramGplPllFreq(Gm20bPll &new_pll, const u32 allow_slide) {
            Gm20bPll gpll;

            /* Extract the current coeffs. */
            ExtractCoeff(gpll);

            gpll.ref_khz = new_pll.ref_khz;
            gpll.dvfs    = new_pll.dvfs;
            gpll.na_mode = new_pll.na_mode;

            /* Check if we can slide */
            const bool can_slide = IsClkSlideAllowed(allow_slide) && new_pll.programmed;

            /* perform ndiv slide if m and pl are identical */
            if (can_slide && (new_pll.m == gpll.m) && (new_pll.pl == gpll.pl)) {
                R_RETURN(SlideGpcPll(new_pll));
            }

            /* slide to minimum ndiv if we can. */
            if (can_slide) {
                gpll.n = util::DivideUp(gpll.m * g_pll_params.min_vco, gpll.ref_khz);

                if (gpll.na_mode == 1) {
                    ConfigureDvfsNdiv(gpll.dvfs, gpll.n);
                }

                R_TRY(SlideGpcPll(gpll));
            }

            if (new_pll.pl < 2 || gpll.pl < 2) {
                SetVcoOutputDivider2();
            }

            const bool pldiv_only = can_slide && (new_pll.m == gpll.m);

            /* With only pldiv, insert the interim pldiv state, no need to do bypass. */
            if (pldiv_only) {
                SetInterimPlDiv(gpll.pl, new_pll.pl);
            } else {
                /* build new pldiv and lock under bypass. */
                gpll = new_pll;

                if (allow_slide) {
                    gpll.n = util::DivideUp(new_pll.m * g_pll_params.min_vco, new_pll.ref_khz);

                    if (gpll.na_mode == 1) {
                        ConfigureDvfsNdiv(gpll.dvfs, gpll.n);
                    }
                }

                /* Change the clock under bypass. */
                ClkChangeGpcPllUnderBypass(gpll);
            }

            /* Set pl value. */
            SetPlDiv(new_pll.pl);

            /* restore the vco divider settings. */
            RestoreVcoOutputDivider();

            /* slide the gpc. */
            R_RETURN(SlideGpcPll(new_pll));
        }

        void CalculateDvfsDetectionParams(Gm20bPll &pll, s32 millivolts) {
            u32 coeff = DivRoundClosest(millivolts * g_pll_params.dfs_coeff_slope, 1000) + g_pll_params.dfs_coeff_offset;
            coeff     = DivRoundClosest(coeff, 1000);
            coeff     = std::min(coeff, Dvfs0DfsCoeffMask);

            pll.dvfs.dfs_coeff   = coeff;
            pll.dvfs.dfs_ext_cal = DivRoundClosest(millivolts * 1000 - g_pll_params.uvdet_offset, g_pll_params.uvdet_slope);

            AMS_ABORT_UNLESS(std::abs(pll.dvfs.dfs_ext_cal) < static_cast<s32>(BIT(DfsDetRange)));

            pll.dvfs.uvdet_cal   = g_pll_params.uvdet_offset + pll.dvfs.dfs_ext_cal * g_pll_params.uvdet_slope;
            pll.dvfs.dfs_det_max = 0;
        }

        void CalculateDvfsVoltageParams(Gm20bPll &pll) {
            /* Get the required voltage. */
            R_ABORT_UNLESS(GetDvfsVoltageAtFreq(DvfsRailType_Gpu, 1000 * (pll.out_khz / 2), false, std::addressof(pll.dvfs.millivolts)));

            /* Recalculate detection params. */
            CalculateDvfsDetectionParams(pll, pll.dvfs.millivolts);

            /* Adjust ndiv. */
            ConfigureDvfsNdiv(pll.dvfs, pll.n);
        }

        void CalculateDvfsSafePllParams(Gm20bPll &gpll) {
            if (gpll.out_khz > g_gpcpll_safe_max_khz) {
                /* Lower it by a safety margin if needed. */
                constexpr u32 DvfsSafeMargin = 10;
                gpll.out_khz = gpll.out_khz * (100 - DvfsSafeMargin) / 100;
            }

            const u32 n_min  = util::DivideUp(gpll.m * g_pll_params.min_vco, gpll.ref_khz);
            u32 n_safe       = gpll.m * gpll.out_khz / gpll.ref_khz;

            if (n_safe < n_min) {
                gpll.pl = util::DivideUp(n_min * gpll.ref_khz, gpll.m * gpll.out_khz);
                n_safe  = n_min;
            }

            gpll.n = n_safe;

            ConfigureDvfsNdiv(gpll.dvfs, gpll.n);
        }

        Result ProgramSafeDvfsPll(const Gm20bPll &old_pll, const Gm20bPll &new_pll) {
            Gm20bPll safe_pll;
            if (old_pll.dvfs.millivolts < new_pll.dvfs.millivolts) {
                safe_pll                 = old_pll;
                safe_pll.dvfs.millivolts = new_pll.dvfs.millivolts;
            } else {
                safe_pll      = new_pll;
                safe_pll.dvfs = old_pll.dvfs;
            }

            /* Calculate new params based off safe pll. */
            CalculateDvfsSafePllParams(safe_pll);

            /* Program pll according to safe pll. */
            R_RETURN(ProgramGplPllFreq(safe_pll, true));
        }

        Result ProgramNaGpcPllFreq(Gm20bPll &new_gpll, const u32 allow_slide) {
            Gm20bPll &gpll_old = g_gpu_clk.last_pll;

            /* With noise aware mode, we only have m = 1 */
            AMS_ABORT_UNLESS(new_gpll.m == 1);

            /* Recalculate voltage based paramaters */
            CalculateDvfsVoltageParams(new_gpll);

            if (!allow_slide || !new_gpll.programmed || (gpll_old.dvfs.millivolts == new_gpll.dvfs.millivolts)) {
                /* if the pll dvfs will be configured under bypass or the voltage requirement is identical, we can simply reprogram the pll since dvfs detection values are unchanged. */
                R_RETURN(ProgramGplPllFreq(new_gpll, allow_slide));
            }

            /* We now neex to switch to a safe frequency, to avoid potentially pushing the gpu above what it can stably run at the current voltage. */
            /* If the frequency rises, we obviously need to use the previous, slower frequency. */
            /* On frequency drops, we can simply use the new target rate */
            /* On frequency increase, the voltage is already set. */
            /* On decrease, it will be set afterwards.  */
            /* We keep the old detection settings for this intermediate safe frequency. */
            if (gpll_old.out_khz > g_gpcpll_safe_max_khz) {
                R_TRY(ProgramSafeDvfsPll(gpll_old, new_gpll));
            }

            /* Switch detection. */
            SetDfsCoeff(0);
            SetDfsExtCal(new_gpll.dvfs.dfs_ext_cal);
            SetDfsCoeff(new_gpll.dvfs.dfs_coeff);

            /* Change to the final frequency. */
            R_RETURN(ProgramGplPllFreq(new_gpll, true));
        }

        Result GpcPllSetFreq() {
            /* Try to set the frequency. */
            if (g_gpu_clk.pll.na_mode == 1) {
                if (R_FAILED(ProgramNaGpcPllFreq(g_gpu_clk.pll, true))) {
                    R_TRY(ProgramNaGpcPllFreq(g_gpu_clk.pll, false));
                }
            } else {
                if (R_FAILED(ProgramGplPllFreq(g_gpu_clk.pll, true))) {
                    R_TRY(ProgramGplPllFreq(g_gpu_clk.pll, false));
                }
            }

            /* We succeeded. */
            g_gpu_clk.pll.programmed = true;
            g_gpu_clk.last_pll = g_gpu_clk.pll;

            R_SUCCEED();
        }

    }

    u32 GetGpcPllFreqKhz() {
        if (!g_gpu_clk.pll.programmed) {
            return 0;
        } else {
            return g_gpu_clk.pll.out_khz / 2;
        }
    }

    Result GetGpcClockCounterRate(u32 *out_rate_khz) {
        R_UNLESS(g_gpu_clock_enabled, ResultFailed());

        /* Disable slowdown slowdown so we can measure properly */
        const u32 clk_slowdown_save = reg::Read(g_gpu_clk.regs + GPU_THERM_CLK_SLOWDOWN);
        DisableClockSlowdown();

        ConfigureClockCounter();
        SleepUs(200);

        /* Read the counter twice. */
        const u32 first_count  = reg::Read(g_gpu_clk.regs + GPU_TRIM_GPC_CLK_CNTR_NCGPCCLK_CNT);
        SleepUs(100);
        const u32 second_count = reg::Read(g_gpu_clk.regs + GPU_TRIM_GPC_CLK_CNTR_NCGPCCLK_CNT);

        constexpr u32 ClkCounterMask = 0xFFFFF;

        *out_rate_khz = ((second_count & ClkCounterMask) * g_gpu_clk.pll.ref_khz) / ClockCounterReferenceCycles;

        /* Restore clock slowdown. */
        reg::Write(g_gpu_clk.regs + GPU_THERM_CLK_SLOWDOWN, clk_slowdown_save);

        R_UNLESS(first_count == second_count, ResultFailed());

        R_SUCCEED();
    }

    void InitGpuClockMappings() {
        /* Query gpu mapping. */
        constexpr dd::PhysicalAddress GpuBase = 0x57000000;
        constexpr size_t              GpuSize = 0x1000000;

        g_gpu_clk.regs = dd::QueryIoMapping(GpuBase, GpuSize);

        AMS_ABORT_UNLESS(g_gpu_clk.regs != 0);

        /* Query fuse mapping. */
        constexpr dd::PhysicalAddress FuseBase = 0x7000F000;
        constexpr size_t              FuseSize = 0x1000;

        g_fuse_mapping = dd::QueryIoMapping(FuseBase, FuseSize);

        AMS_ABORT_UNLESS(g_fuse_mapping != 0);
        constexpr u32 FuseOffset = 0x800;

        g_fuse_mapping += FuseOffset;
    }

    Result SetGpuClockEnabled() {
        /* Configure pll params if we haven't initialized the gpc pll yet. */
        if (!g_gpcpll_initialized) {
            ConfigurePllParams();
        }

        /* If the clock isn't enabled, power it on. */
        if (!g_gpu_clock_enabled) {
            R_TRY(GpuClockPowerOn());
        }

        /* We need to set the starting freq if it wasn't already done. */
        if (!g_gpu_clk.pll.programmed) {
            /* The clock must now be enabled. */
            R_UNLESS(g_gpu_clock_enabled, ResultFailed());

            /* Set start freq. */
            R_TRY(GpcPllSetFreq());
        }

        /* Finally set the node freq. */
        SetNodeFreq(ClkSourceId_Gpu, GetGpcPllFreqKhz());

        R_SUCCEED();
    }

}
