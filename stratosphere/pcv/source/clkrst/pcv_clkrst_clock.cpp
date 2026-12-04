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
#include "../pcv_hardware_type.hpp"
#include "pcv_clkrst_device_clock_reg.hpp"
#include "pcv_clkrst_settings.hpp"
#include "pcv_clkrst_car.hpp"
#include "pcv_clkrst_pll.hpp"
#include "pcv_clkrst_pll_source.hpp"
#include "pcv_clkrst_device_info.hpp"
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_clock.hpp"
#include "pcv_clkrst_gpu.hpp"
#include "pcv_clkrst_system_clock.hpp"
#include "pcv_clkrst_table_util.hpp"
#include "pcv_clkrst_dvfs.hpp"
#include "pcv_clkrst_pmu.hpp"

namespace ams::pcv::clkrst {

    namespace {

        uintptr_t g_gpu_mapping{};
        uintptr_t g_fuse_mapping{};

        void InitGpuClockMappings() {
            /* Query gpu mapping. */
            constexpr dd::PhysicalAddress GpuBase = 0x57000000;
            constexpr size_t              GpuSize = 0x1000000;

            g_gpu_mapping = dd::QueryIoMapping(GpuBase, GpuSize);

            AMS_ABORT_UNLESS(g_gpu_mapping != 0);

            /* Query fuse mapping. */
            constexpr dd::PhysicalAddress FuseBase = 0x7000F000;
            constexpr size_t              FuseSize = 0x1000;

            g_fuse_mapping = dd::QueryIoMapping(FuseBase, FuseSize);

            AMS_ABORT_UNLESS(g_fuse_mapping != 0);
            constexpr u32 FuseOffset = 0x800;

            g_fuse_mapping += FuseOffset;
        }

        void SetupUsb2ClkSource() {
            constexpr u32 Usb2Divisor = 6;
            WriteClkReg(CLK_RST_CONTROLLER_CLK_SOURCE_USB2_HSIC_TRK, Usb2Divisor);
        }

        void SetupSataUsbClkSource() {
            constexpr u32 DivisorMask  = 0xFF;
            constexpr u32 RefclkDivBy4 = 6;
            constexpr u32 RefClkEnable = BIT(8);

            u32 reg = ReadCarReg(CLK_RST_CONTROLLER_CLK_SOURCE_PEX_SATA_USB_RX_BYP);

            /* Set the divisor */
            reg &= ~DivisorMask;
            reg |= RefclkDivBy4;

            WriteClkReg(CLK_RST_CONTROLLER_CLK_SOURCE_PEX_SATA_USB_RX_BYP, reg);

            /* Enable the clock */
            WriteClkReg(CLK_RST_CONTROLLER_CLK_SOURCE_PEX_SATA_USB_RX_BYP, reg | RefClkEnable);
        }

        void SetupUartFstMipiCalClkSource() {
            /* Check if it's already running */
            constexpr u32 ClkEnabled = BIT(17);
            if (ReadCarReg(CLK_RST_CONTROLLER_CLK_SOURCE_UART_FST_MIPI_CAL) & ClkEnabled) {
                return;
            }

            constexpr u32 ClkSrcPllpOut0 = BIT(29);
            constexpr u32 DivBy6         = 10;

            /* Enable it */
            WriteClkReg(CLK_RST_CONTROLLER_CLK_SOURCE_UART_FST_MIPI_CAL, ClkSrcPllpOut0 | DivBy6);
        }

        void SetupSpdifInClkSource() {
            /* Once again check if it's enabled */
            constexpr u32 ClkEnabled  = BIT(10);
            constexpr u32 ClkSrcShift = 29;
            constexpr u32 ClkSrcClkM  = 5 << ClkSrcShift;
            constexpr u32 DivBy1      = 0;

            if (ReadCarReg(CLK_RST_CONTROLLER_CLK_SOURCE_SPDIF_IN) & ClkEnabled) {
                return;
            }

            WriteClkReg(CLK_RST_CONTROLLER_CLK_SOURCE_SPDIF_IN, ClkSrcClkM | DivBy1);
        }

        inline void EnableThermalControls() {
            constexpr u32 SuperCclkgDividerUseThermControls = BIT(30);
            WriteCarReg(CLK_RST_CONTROLLER_SUPER_CCLKG_DIVIDER, SuperCclkgDividerUseThermControls);
        }

        void EnableMemorySelect() {
            SetDeviceClockEnabled("MSELECT", true);
            SetDeviceClockFreq("MSELECT", 204000);
        }

        void EnableKFuse() {
            SetDeviceClockEnabled("KFUSE", true);
            SetDeviceReset("KFUSE", false);
        }

        void EnableLegacySddm() {
            SetDeviceClockEnabled("SDMMC_LEGACY_TM", true);
            SetDeviceClockFreq("SDMMC_LEGACY_TM", 12000);
        }

        void ConfigureDsi() {
            SetDeviceClockEnabled("DSIA_LP", true);
            SetDeviceClockFreq("DSIA_LP", 68000);

            auto *dsia_lp_clock = FindDeviceClock("DSIA_LP");
            auto *dsi_clock     = FindDeviceClock("DSI");

            /* If dsi is disabled, also disable DSIA_LP. */
            if (!IsDeviceClockEnabled(dsi_clock->clk_enb_set_reg, dsi_clock->bank_bit)) {
                SetDeviceClockEnabled("DSIA_LP", false);
            }

            dsia_lp_clock->touched = false;
        }

        void EnableXusb() {
            SetDeviceClockEnabled("XUSB", true);
        }

        void EnableAudioSyncClk() {
            constexpr u32 EnableClock = BIT(4);

            WriteCarReg(CLK_RST_CONTROLLER_AUDIO_SYNC_CLK_I2S1, EnableClock);
            WriteCarReg(CLK_RST_CONTROLLER_AUDIO_SYNC_CLK_I2S2, EnableClock);
            WriteCarReg(CLK_RST_CONTROLLER_AUDIO_SYNC_CLK_I2S3, EnableClock);
            WriteCarReg(CLK_RST_CONTROLLER_AUDIO_SYNC_CLK_I2S4, EnableClock);
            WriteCarReg(CLK_RST_CONTROLLER_AUDIO_SYNC_CLK_I2S5, EnableClock);
            SleepUs(2);
        }

        void DisablePcieClockIfPllEOff() {
            if (static_cast<s32>(GetNodeFreq(ClkSourceId_PllE0)) <= 0) {
                SetDeviceClockEnabled("PCIE", false);
            }
        }

        void EnsureDsibDisabled() {
            auto *dsib_clock = FindDeviceClock("DSIB");

            if (IsDeviceClockEnabled(dsib_clock->clk_enb_set_reg, dsib_clock->bank_bit)) {
                SetDeviceClockEnabled("DSIB", false);
            }
        }

        void ConfigureTscMultiplier() {
            u32 tsc_multiplier;
            R_DISCARD(svc::ReadWriteRegister(std::addressof(tsc_multiplier), APBDEV_PMC_TSC_MULT, 0, 0));
            constexpr u32 MulMask = 0xFFFF;

            /* Multiplier value is oscil freq * 16 / 32.768khz. */
            /* This simplifies to freq / 2048. */
            const u32 clk_m_freq = GetNodeFreq(ClkSourceId_ClkM);

            AMS_ABORT_UNLESS(clk_m_freq != static_cast<u32>(-1));

            u32 mult_val = clk_m_freq / 2048;
            mult_val     = (tsc_multiplier & ~MulMask) | (mult_val & MulMask);

            R_DISCARD(svc::ReadWriteRegister(std::addressof(mult_val), APBDEV_PMC_TSC_MULT, mult_val, ~0));
            R_DISCARD(svc::ReadWriteRegister(std::addressof(tsc_multiplier), APBDEV_PMC_TSC_MULT, 0, 0));
        }

        u32 GetPowerGoodWrField(s32 timer_config) {
            constexpr s32 OscTickHz          = 32768 / 4;
            constexpr s32 OscPrepwrBaseUnits = 250000;
            constexpr s32 PrepWrUsMax        = 0x79B5;

            if (timer_config > PrepWrUsMax) {
                return 0xFF;
            } else {
                /* Smallest value such that N * 122.07us + 30.51us >= us */
                return (timer_config * OscTickHz + 1000000 - OscPrepwrBaseUnits) / 1000000;
            }
        }

        /* Convert ns to cycles, round up. */
        ALWAYS_INLINE u32 GetCycleCeil(double tck, u32 ns) {
            return static_cast<u32>(std::ceil(static_cast<double>(ns) / tck));
        }

        u32 GetPowerGoodUs(s32 power_good_us) {
            constexpr s32 PowerGoodMaxUs = 7811;
            constexpr u32 OscRate        = 32768;
            /* 30.5176 us */
            constexpr double Tck         = 1'000'000.0 / OscRate;

            if (power_good_us > PowerGoodMaxUs) {
                return 0xFF;
            }

            const u32 cycles = GetCycleCeil(Tck, power_good_us);
            return static_cast<u8>(cycles - 1);
        }

        void ConfigureWakeupResetLength() {
            BoardInfo &info = GetBoardInfo();

            if (info.pwr_good_override_enable) {
                u32 reg;
                R_DISCARD(svc::ReadWriteRegister(std::addressof(reg), APBDEV_PMC_PWRGOOD_TIMER, 0, 0));
                constexpr s32 NotSpecified = -1;

                constexpr u32 PwrGoodPrepwrShift = 16;
                constexpr u32 PwrGoodPrepwrMask  = 0xFF << PwrGoodPrepwrShift;

                constexpr u32 PwrGoodPostwrShift = 8;
                constexpr u32 PwrGoodPostwrMask  = 0xFF << PwrGoodPostwrShift;

                constexpr u32 PwrGoodMask        = 0xFF;

                /* Configure all timers. */
                if (info.osc_prepwr_us != NotSpecified) {
                    reg = (reg & ~PwrGoodPrepwrMask) | (GetPowerGoodWrField(info.osc_prepwr_us) << PwrGoodPrepwrShift);
                }

                if (info.osc_postpwr_us != NotSpecified) {
                    reg = (reg & ~PwrGoodPostwrMask) | (GetPowerGoodWrField(info.osc_postpwr_us) << PwrGoodPostwrShift);
                }

                if (info.pwrgood_us != NotSpecified) {
                    reg = (reg & ~PwrGoodMask) | GetPowerGoodUs(info.pwrgood_us);
                }

                R_DISCARD(svc::ReadWriteRegister(std::addressof(reg), APBDEV_PMC_PWRGOOD_TIMER, reg, ~0));
            }
        }

        void ConfigureWakeDelay() {
            const auto &info = GetBoardInfo();

            if (!info.pwr_good_override_enable) {
                return;
            }

            u32 reg;
            R_DISCARD(svc::ReadWriteRegister(std::addressof(reg), APBDEV_PMC_WAKE_DELAY, 0, 0));
            constexpr s32 NotSpecified = -1;

            constexpr u32 WakeDelayMask = 0xFFFF;

            if (info.wake_delay_us != NotSpecified) {
                /* silly code duplication because lazy. */
                constexpr u32 OscRate        = 32768;
                /* 30.5176 us */
                constexpr double Tck         = 1'000'000.0 / OscRate;

                const u32 cycles = GetCycleCeil(Tck, info.wake_delay_us);

                reg = (reg & ~WakeDelayMask) | static_cast<u16>(cycles);
            }

            reg = std::max<u32>(reg, 1);

            R_DISCARD(svc::ReadWriteRegister(std::addressof(reg), APBDEV_PMC_WAKE_DELAY, reg, ~0));
        }

        void ConfigurePmcSleepTiming() {
            ConfigureTscMultiplier();
            ConfigureWakeupResetLength();
            ConfigureWakeDelay();
            SleepUs(62);
        }

        void InitClockSocInfo() {
            /* Setup mappings */
            InitializeCar();

            InitGpuClockMappings();

            SetupUsb2ClkSource();

            bool is_mariko = IsMariko();

            /* Configure tables and adjust max freq. */
            InitializePll(is_mariko);
            InitializeDeviceInfo(is_mariko);

            if (is_mariko) {
                /* Setup clock sources. */
                SetupSataUsbClkSource();
                SetupUartFstMipiCalClkSource();
                SetupSpdifInClkSource();
            }

            /* Reload them. */
            ReloadSourceClocks();

            /* Reload pll. */
            ReloadPllxSourceClock();

            /* Set gpu node frequency: Note this will just set 0khz. */
            SetNodeFreq(ClkSourceId_Gpu, GetGpcPllFreqKhz());

            /* Link the device clocks to their sources. */
            InitializeDeviceClocks();

            /* Enable thermal controls. */
            EnableThermalControls();

            /* Set system bus clock to 102Mhz */
            SetSpecialClockModuleFreq(ClkSystemInfoType_Sclk, 102000);

            /* Mark all enabled devices. */
            MarkEnabledDeviceClocks();

            /* Configure clocks */
            EnableMemorySelect();
            EnableKFuse();
            EnableLegacySddm();
            ConfigureDsi();
            EnableXusb();
            EnableAudioSyncClk();
            DisablePcieClockIfPllEOff();
            EnsureDsibDisabled();

            /* Configure sleep timing. */
            ConfigurePmcSleepTiming();
        }

    }

    void InitializeClock() {
        /* NOTE: Nintendo reads various rmos settings here but none of these actually apply to retail. */
        /* In fact all of them are unused except rmos_debug_flag, which isn't even used here and actually just re-read later */
        /* So we will skip this for now. */
        InitClockSocInfo();
        InitializePmu();
        InitializeDvfs();
    }

}
