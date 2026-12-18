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
#include "pcv_clkrst_dvfs.hpp"
#include "../pcv_hardware_type.hpp"
#include "pcv_clkrst_cldvfs.hpp"
#include "pcv_clkrst_cvb.hpp"
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_device_info.hpp"
#include "pcv_clkrst_dvfs_rail.hpp"
#include "pcv_clkrst_pll.hpp"
#include "pcv_clkrst_pll_data.hpp"
#include "pcv_clkrst_pll_source.hpp"
#include "pcv_clkrst_pmu.hpp"
#include "pcv_clkrst_soc_dvfs.hpp"
#include "pcv_clkrst_emc_dvfs.hpp"
#include "pcv_clkrst_system_clock.hpp"

namespace ams::pcv::clkrst {

    namespace {

        constexpr u32 EristaCpuVmin     = 825;
        constexpr u32 EristaCpuVmax     = 1227;
        constexpr u32 EristaLowTempVmin = 950;

        constexpr u32 MarikoCpuVmin     = 620;
        constexpr u32 MarikoCpuVmax     = 1120;
        constexpr u32 MarikoLowTempVmin = 800;

        constexpr u32 EristaGpuVmin     = 810;
        constexpr u32 EristaGpuVmax     = 1150;

        constexpr u32 MarikoGpuVmin     = 610;
        constexpr u32 MarikoGpuVmax     = 1120;

        constinit DvfsThermalLimit g_erista_cpu_thermal_limits[] = {
            { EristaLowTempVmin, 1132,          0,     },
            { EristaLowTempVmin, EristaCpuVmax, 0,     },
            { EristaCpuVmin,     EristaCpuVmax, 15000, },
            { EristaCpuVmin,     1170,          60000, },
            { EristaCpuVmin,     1132,          80000, },
        };

        constinit DvfsThermalLimit g_mariko_cpu_thermal_limits[] = {
            { MarikoLowTempVmin, MarikoCpuVmax, 0,     },
            { MarikoLowTempVmin, MarikoCpuVmax, 0,     },
            { MarikoCpuVmin,     MarikoCpuVmax, 20000, },
            { MarikoCpuVmin,     MarikoCpuVmax, 70000, },
        };

        constinit DvfsThermalLimit g_erista_gpu_thermal_limits[] = {
            { EristaLowTempVmin, 1132, 0,      },
            { EristaGpuVmin,     1132, 15000,  },
            { EristaGpuVmin,     1132, 30000,  },
            { EristaGpuVmin,     1132, 50000,  },
            { EristaGpuVmin,     1132, 70000,  },
            /* What. */
            { EristaGpuVmin,     1132, 105000, },
        };

        constinit DvfsThermalLimit g_mariko_gpu_thermal_limits[] = {
            { MarikoLowTempVmin, MarikoGpuVmax, 0      },
            { MarikoGpuVmin,     MarikoGpuVmax, 20000, },
            { MarikoGpuVmin,     MarikoGpuVmax, 30000, },
            { MarikoGpuVmin,     MarikoGpuVmax, 50000, },
            { MarikoGpuVmin,     MarikoGpuVmax, 70000, },
            { MarikoGpuVmin,     MarikoGpuVmax, 90000, },
        };

        constinit CvbTable g_erista_cpu_cvb = {
            .soc_type = 1,
            .dfll_data = {
                .tune0_low                   = 0xFFEAD0FF,
                .tune0_high                  = 0x0,
                .tune1_low                   = 0x0,
                .tune1_high                  = 0x0,
                .droop_rate_min              = 1000000,
                .use_dfll_rate_min           = false,
                .fmax_at_vmin_rate           = 0,
                .dvco_calibration_max        = 0,
                .tune_high_min_millivolts    = 0,
                .tune_high_margin_millivolts = 0,
                .min_millivolts              = EristaCpuVmin,
                .tune_trimmers               = 0,
            },
            .pll_min_millivolts = 950,
            .max_millivolts     = EristaCpuVmax,
            .freqs_multiplier   = 1000,
            .speedo_scale       = 100,
            .voltage_scale      = 1000,
            .thermal_scale      = 0,
            .entries = {
                /*  freq     cvb_dfll_param (c0..c5)                    cvb_pll_param (c0..c5) */
                {  204000, { 721094, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                {  306000, { 754040, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                {  408000, { 786986, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                {  510000, { 819932, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                {  612000, { 852878, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                {  714000, { 885824, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                {  816000, { 918770, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                {  918000, { 951716, 0, 0, 0, 0, 0, }, {        0,       0,     0, 0, 0, 0, }, },
                { 1020000, { 984662, 0, 0, 0, 0, 0, }, { -2875621,  358099, -8585, 0, 0, 0, }, },
                { 1122000, {1017608, 0, 0, 0, 0, 0, }, {   -52225,  104159, -2816, 0, 0, 0, }, },
                { 1224000, {1050554, 0, 0, 0, 0, 0, }, {  1076868,    8356,  -727, 0, 0, 0, }, },
                { 1326000, {1083500, 0, 0, 0, 0, 0, }, {  2208191,  -84659,  1240, 0, 0, 0, }, },
                { 1428000, {1116446, 0, 0, 0, 0, 0, }, {  2519460, -105063,  1611, 0, 0, 0, }, },
                { 1581000, {1130000, 0, 0, 0, 0, 0, }, {  2889664, -122173,  1834, 0, 0, 0, }, },
                { 1683000, {1168000, 0, 0, 0, 0, 0, }, {  5100873, -279186,  4747, 0, 0, 0, }, },
                { 1785000, {1227500, 0, 0, 0, 0, 0, }, {  5100873, -279186,  4747, 0, 0, 0, }, },
            },
        };

        constinit CvbTable g_mariko_cpu_cvb = {
            .soc_type = 2,
            .dfll_data = {
                .tune0_low                   = 0xFFCF,
                .tune0_high                  = 0x0,
                .tune1_low                   = 0x12207FF,
                .tune1_high                  = 0x3FFF7FF,
                .droop_rate_min              = 1000000,
                .use_dfll_rate_min           = false,
                .fmax_at_vmin_rate           = 0,
                .dvco_calibration_max        = 3238500,
                .tune_high_min_millivolts    = 850,
                .tune_high_margin_millivolts = 38,
                .min_millivolts              = MarikoCpuVmin,
                .tune_trimmers               = 0,
            },
            .pll_min_millivolts = 800,
            .max_millivolts     = MarikoCpuVmax,
            .freqs_multiplier   = 1000,
            .speedo_scale       = 100,
            .voltage_scale      = 1000,
            .thermal_scale      = 0,
            .entries = {
                /*  freq     cvb_dfll_param (c0..c5)                        cvb_pll_param (c0..c5) */
                {  204000, {  721589, -12695, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                {  306000, {  747134, -14195, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                {  408000, {  776324, -15705, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                {  510000, {  809160, -17205, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                {  612000, {  845641, -18715, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                {  714000, {  885768, -20215, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                {  816000, {  929540, -21725, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                {  918000, {  976958, -23225, 27, 0, 0, 0, }, {             0, 0, 0, 0, 0, 0, }, },
                { 1020000, { 1028021, -24725, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1122000, { 1082730, -26235, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1224000, { 1141084, -27735, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1326000, { 1203084, -29245, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1428000, { 1268729, -30745, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1581000, { 1374032, -33005, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1683000, { 1448791, -34505, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1785000, { 1527196, -36015, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1887000, { 1609246, -37515, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
                { 1963500, { 1675751, -38635, 27, 0, 0, 0, }, { MarikoCpuVmax * 1000, 0, 0, 0, 0, 0, }, },
            },
        };

        constinit CvbTable g_erista_gpu_cvb = {
            .soc_type = 1,
            .dfll_data = {
                .tune0_low                   = 0x0,
                .tune0_high                  = 0x0,
                .tune1_low                   = 0x0,
                .tune1_high                  = 0x0,
                .droop_rate_min              = 0,
                .use_dfll_rate_min           = false,
                .fmax_at_vmin_rate           = 0,
                .dvco_calibration_max        = 0,
                .tune_high_min_millivolts    = 0,
                .tune_high_margin_millivolts = 0,
                .min_millivolts              = 0,
                .tune_trimmers               = 0,
            },
            .pll_min_millivolts = EristaGpuVmin,
            .max_millivolts     = EristaGpuVmax,
            .freqs_multiplier   = 1000,
            .speedo_scale       = 100,
            .voltage_scale      = 1000,
            .thermal_scale      = 10,
            .entries = {
                /*  freq  cvb_dfll_param (c0..c5)                     cvb_pll_param (c0..c5) */
                {  76800, { 0, 0, 0, 0, 0, 0, }, {  814294, 8144, -940, 808, -21583, 226, }, },
                { 153600, { 0, 0, 0, 0, 0, 0, }, {  856185, 8144, -940, 808, -21583, 226, }, },
                { 230400, { 0, 0, 0, 0, 0, 0, }, {  898077, 8144, -940, 808, -21583, 226, }, },
                { 307200, { 0, 0, 0, 0, 0, 0, }, {  939968, 8144, -940, 808, -21583, 226, }, },
                { 384000, { 0, 0, 0, 0, 0, 0, }, {  981860, 8144, -940, 808, -21583, 226, }, },
                { 460800, { 0, 0, 0, 0, 0, 0, }, { 1023751, 8144, -940, 808, -21583, 226, }, },
                { 537600, { 0, 0, 0, 0, 0, 0, }, { 1065642, 8144, -940, 808, -21583, 226, }, },
                { 614400, { 0, 0, 0, 0, 0, 0, }, { 1107534, 8144, -940, 808, -21583, 226, }, },
                { 691200, { 0, 0, 0, 0, 0, 0, }, { 1149425, 8144, -940, 808, -21583, 226, }, },
                { 768000, { 0, 0, 0, 0, 0, 0, }, { 1191317, 8144, -940, 808, -21583, 226, }, },
                { 844800, { 0, 0, 0, 0, 0, 0, }, { 1233208, 8144, -940, 808, -21583, 226, }, },
                { 921600, { 0, 0, 0, 0, 0, 0, }, { 1275100, 8144, -940, 808, -21583, 226, }, },
            },
        };

        constinit CvbTable g_mariko_gpu_cvb = {
            .soc_type = 2,
            .dfll_data = {
                .tune0_low                   = 0x0,
                .tune0_high                  = 0x0,
                .tune1_low                   = 0x0,
                .tune1_high                  = 0x0,
                .droop_rate_min              = 0,
                .use_dfll_rate_min           = false,
                .fmax_at_vmin_rate           = 0,
                .dvco_calibration_max        = 0,
                .tune_high_min_millivolts    = 0,
                .tune_high_margin_millivolts = 0,
                .min_millivolts              = 0,
                .tune_trimmers               = 0,
            },
            .pll_min_millivolts = MarikoGpuVmin,
            .max_millivolts     = MarikoGpuVmax,
            .freqs_multiplier   = 1000,
            .speedo_scale       = 100,
            .voltage_scale      = 1000,
            .thermal_scale      = 10,
            .entries = {
                /*  freq    cvb_dfll_param (c0..c5)                       cvb_pll_param (c0..c5) */
                {   76800, { 0, 0, 0, 0, 0, 0, }, {  610000,      0,    0,    0,      0,    0, }, },
                {  153600, { 0, 0, 0, 0, 0, 0, }, {  610000,      0,    0,    0,      0,    0, }, },
                {  230400, { 0, 0, 0, 0, 0, 0, }, {  610000,      0,    0,    0,      0,    0, }, },
                {  307200, { 0, 0, 0, 0, 0, 0, }, {  610000,      0,    0,    0,      0,    0, }, },
                {  384000, { 0, 0, 0, 0, 0, 0, }, {  610000,      0,    0,    0,      0,    0, }, },
                {  460800, { 0, 0, 0, 0, 0, 0, }, {  610000,      0,    0,    0,      0,    0, }, },
                {  537600, { 0, 0, 0, 0, 0, 0, }, {  801688, -10900, -163,  298, -10599,  162, }, },
                {  614400, { 0, 0, 0, 0, 0, 0, }, {  824214,  -5743, -452,  238,  -6325,   81, }, },
                {  691200, { 0, 0, 0, 0, 0, 0, }, {  848830,  -3903, -552,  119,  -4030,   -2, }, },
                {  768000, { 0, 0, 0, 0, 0, 0, }, {  891575,  -4409, -584,    0,  -2849,   39, }, },
                {  844800, { 0, 0, 0, 0, 0, 0, }, {  940071,  -5367, -602,  -60,    -63,  -93, }, },
                {  921600, { 0, 0, 0, 0, 0, 0, }, {  986765,  -6637, -614, -179,   1905,  -13, }, },
                {  998400, { 0, 0, 0, 0, 0, 0, }, { 1098475, -13529, -497, -179,   3626,    9, }, },
                { 1075200, { 0, 0, 0, 0, 0, 0, }, { 1163644, -12688, -648,    0,   1077,   40, }, },
                { 1152000, { 0, 0, 0, 0, 0, 0, }, { 1204812,  -9908, -830,    0,   1469,  110, }, },
                { 1228800, { 0, 0, 0, 0, 0, 0, }, { 1277303, -11675, -859,    0,   3722,  313, }, },
                { 1267200, { 0, 0, 0, 0, 0, 0, }, { 1335531, -12567, -867,    0,   3681,  559, }, },
            },
        };

        DvfsThermalLimit *g_cpu_thermal_limits = nullptr;
        DvfsThermalLimit *g_gpu_thermal_limits = nullptr;

        s32 g_cpu_thermal_limit_count = 0;

        CvbTable *g_cpu_cvb = nullptr;
        CvbTable *g_gpu_cvb = nullptr;

        uintptr_t g_fuse_mapping{};

        DvfsRail g_cpu_dvfs_rail;
        DvfsRail g_gpu_dvfs_rail;
        DvfsRail g_soc_dvfs_rail;

        s32 g_cpu_pll_millivolts[DvfsTableEntryCount];
        s32 g_cpu_dfll_millivolts[DvfsTableEntryCount];

        static_assert(std::size(g_erista_gpu_thermal_limits) == std::size(g_mariko_gpu_thermal_limits));

        constexpr size_t GpuThermalLimitCount = std::size(g_mariko_gpu_thermal_limits);
        constexpr size_t GpuThermalRangeCount = 5;
        s32 g_gpu_millivolts[GpuThermalLimitCount][DvfsTableEntryCount];

        constinit Dvfs g_cpu_dvfs = {
            .clock_name             = "CpuBus",
            .millivolts             = g_cpu_pll_millivolts,
            .dfll_millivolts        = g_cpu_dfll_millivolts,
            .rail                   = std::addressof(g_cpu_dvfs_rail),
            .cur_freq_index         = -1,
            .max_pll_freq_index     = DvfsTableEntryCount,
            .access_enabled         = true,
        };

        constinit Dvfs g_gpu_dvfs = {
            .clock_name         = "GPU",
            .deferred_rate      = 460800000,
            .millivolts         = g_gpu_millivolts[0],
            .rail               = std::addressof(g_gpu_dvfs_rail),
            .cur_freq_index     = -1,
            .max_pll_freq_index = DvfsTableEntryCount,
        };

        void SelectTables(bool is_mariko) {
            /* Select cpu and gpu cvb tables and thermal limits. */
            if (is_mariko) {
                g_cpu_thermal_limits = g_mariko_cpu_thermal_limits;
                g_gpu_thermal_limits = g_mariko_gpu_thermal_limits;

                g_cpu_thermal_limit_count = std::size(g_mariko_cpu_thermal_limits);

                g_cpu_cvb            = std::addressof(g_mariko_cpu_cvb);
                g_gpu_cvb            = std::addressof(g_mariko_gpu_cvb);
            } else {
                g_cpu_thermal_limits = g_erista_cpu_thermal_limits;
                g_gpu_thermal_limits = g_erista_gpu_thermal_limits;

                g_cpu_thermal_limit_count = std::size(g_erista_cpu_thermal_limits);

                g_cpu_cvb            = std::addressof(g_erista_cpu_cvb);
                g_gpu_cvb            = std::addressof(g_erista_gpu_cvb);
            }
        }

        void MapFuseVa() {
            constexpr dd::PhysicalAddress FuseBase = 0x7000F000;
            constexpr size_t FuseSize              = 0x1000;
            constexpr u32    FuseOffset            = 0x800;

            /* Query mappings and offset the pointer. */
            g_fuse_mapping = dd::QueryIoMapping(FuseBase, FuseSize);

            /* NOTE: Nintendo doesn't abort here and just returns, we can't properly continue without this, so aborting on failure is more sensible. */
            AMS_ABORT_UNLESS(g_fuse_mapping != 0);

            g_fuse_mapping += FuseOffset;
        }

        void SetCpuDvfsRailBootOverrideVoltage() {
            if (g_cpu_dvfs_rail.regulator_always_on) {
                u32 boot_vdd = T21xGetVoltage(g_cpu_dvfs_rail.type);

                /* Assume 1V on failure. */
                if (boot_vdd == 0) {
                    boot_vdd = 1000000;
                }

                g_cpu_dvfs_rail.override_millivolts = boot_vdd / 1000;
            }
        }

        u32 GetCpuSpeedo() {
            constexpr u32 FuseCpuSpeedoCalib = 0x114;

            return reg::Read(g_fuse_mapping + FuseCpuSpeedoCalib);
        }

        u32 GetGpuSpeedo() {
            constexpr u32 FuseGpuSpeedoCalib = 0x130;

            return reg::Read(g_fuse_mapping + FuseGpuSpeedoCalib);
        }

        u32 GetSocSpeedo() {
            constexpr u32 FuseSocSpeedoCalib = 0x134;

            return reg::Read(g_fuse_mapping + FuseSocSpeedoCalib);
        }

        void HighBinTuneAdjustment(u32 cpu_speedo) {
            if (!IsMariko()) {
                u32 tune1_low;
                if (cpu_speedo >= 2119) {
                    /* High speedo goes brr. */
                    tune1_low = 0x25501D0;
                } else {
                    tune1_low = 0x20091D9;
                }
                g_cpu_cvb->dfll_data.tune1_low = tune1_low;
            }
        }

        void SetRailLimits(DvfsRail &rail) {
            rail.min_millivolts = util::DivideUp(rail.alignment.offset_uv, 1000);
            rail.max_millivolts = rail.max_microvolts / 1000;
        }

        s32 ClipCvbMvToMin(s32 millivolt, const DvfsRail &rail) {
            /* mv can't be below rail mv. */
            /* We're rounding up. */
            return std::max(RoundVoltage(millivolt, rail.alignment, true), rail.min_millivolts);
        }

        s32 ClipCvbMvToMax(s32 millivolt, const DvfsRail &rail) {
            /* We can never be above the rail max. */
            /* Also ensure to round down here. */
            return std::min(RoundVoltage(millivolt, rail.alignment, false), rail.max_millivolts);
        }

        u32 GetMaxClock(DvfsRail &rail, CvbTable *table) {
            const u32 rail_max = rail.max_freq_khz;
            const u32 cvb_max = GetMaxCvbFrequency(*table);

            /* Rail limit of zero means there's no rail cap. */
            if (rail_max == 0) {
                return cvb_max;
            }

            return std::min(cvb_max, rail_max);
        }

        inline bool ReachedCvbTableFreqEnd(const CvbEntry &entry, u32 max_clock) {
            return entry.freq == 0 || entry.freq > max_clock;
        }

        s32 GetCpuEntryMillivolts(const CvbCoefficient &cvb, u32 cpu_speedo) {
            return RoundCvbVoltage(GetCvbVoltage(cpu_speedo, g_cpu_cvb->speedo_scale, cvb), g_cpu_cvb->voltage_scale, g_cpu_dvfs_rail.alignment);
        }

        void SetCpuDfllData(s32 min_dfll_mv, u64 dfll_fmax_at_vmin, u64 use_dfll_rate_min) {
            g_cpu_dvfs.dfll_data                       = g_cpu_cvb->dfll_data;
            g_cpu_dvfs.dfll_data.min_millivolts        = min_dfll_mv;
            g_cpu_dvfs.dfll_data.use_dfll_rate_min     = use_dfll_rate_min * g_cpu_cvb->freqs_multiplier;
            g_cpu_dvfs.dfll_data.fmax_at_vmin_rate     = dfll_fmax_at_vmin * g_cpu_cvb->freqs_multiplier;
            g_cpu_dvfs.dfll_data.dvco_calibration_max *= g_cpu_cvb->freqs_multiplier;
        }

        bool BuildCpuVoltageTable(u32 cpu_speedo, s32 min_dfll_mv, s32 min_pll_mv) {
            u32 freq_count = 0;
            u64 dfll_fmax_at_vmin  = 0;
            u64 use_dfll_rate_min  = 0;
            s32 max_pll_freq_index = -1;
            u32 max_cpu_clock      = GetMaxClock(g_cpu_dvfs_rail, g_cpu_cvb);

            for (size_t i = 0; i < DvfsTableEntryCount; ++i) {
                const auto &entry = g_cpu_cvb->entries[i];
                if (ReachedCvbTableFreqEnd(entry, max_cpu_clock)) {
                    break;
                }

                const s32 dfll_mv = GetCpuEntryMillivolts(entry.cvb_dfll_param, cpu_speedo);
                s32 pll_mv        = GetCpuEntryMillivolts(entry.cvb_pll_param, cpu_speedo);

                /* Apply the margin. */
                constexpr s32 PllMarginPercent = 125;
                pll_mv = std::max(pll_mv * PllMarginPercent / 100, min_pll_mv);

                /* Set max freq we can reach at vmin. */
                if (dfll_fmax_at_vmin == 0 && dfll_mv > min_dfll_mv) {
                    dfll_fmax_at_vmin = (i == 0) ? entry.freq : g_cpu_dvfs.freqs[i - 1];
                }

                const s32 override_mv = g_cpu_dvfs_rail.override_millivolts;
                /* We exceed our maximum voltage. */
                if (pll_mv > g_cpu_cvb->max_millivolts || (override_mv != 0 && pll_mv > override_mv)) {
                    if (i == 0) {
                        return false;
                    }

                    if (max_pll_freq_index == -1) {
                        max_pll_freq_index = i - 1;
                    }

                    g_cpu_dvfs.max_pll_freq_index = max_pll_freq_index;
                }

                /* Switch to dfll when it's more efficient.. */
                if (use_dfll_rate_min == 0 && pll_mv >= min_dfll_mv) {
                    use_dfll_rate_min = entry.freq;
                }

                g_cpu_dvfs.freqs[i]      = entry.freq;
                g_cpu_pll_millivolts[i]  = pll_mv;
                g_cpu_dfll_millivolts[i] = std::min(std::max(dfll_mv, min_dfll_mv), g_cpu_cvb->max_millivolts);
                ++freq_count;
            }

            /* Table wasn't processed properly. */
            if (freq_count == 0 || dfll_fmax_at_vmin == 0) {
                return false;
            }

            /* Check if the pll voltage is below dfll in the dfll operating range. */
            /* This should not occur.  */
            if (use_dfll_rate_min == 0 || use_dfll_rate_min > dfll_fmax_at_vmin) {
                use_dfll_rate_min = dfll_fmax_at_vmin;
            }

            const u32 last                      = freq_count - 1;
            g_cpu_dvfs.freqs_multiplier         = g_cpu_cvb->freqs_multiplier;
            /* Nominal voltage is the smallest allowex max voltage. */
            g_cpu_dvfs.rail->nominal_millivolts = std::min(g_cpu_cvb->max_millivolts, std::max(g_cpu_pll_millivolts[last], g_cpu_dfll_millivolts[last]));

            SetCpuDfllData(min_dfll_mv, dfll_fmax_at_vmin, use_dfll_rate_min);

            if (!DvfsRailInitThermalLimits(g_cpu_thermal_limits, g_cpu_thermal_limit_count, min_dfll_mv, g_cpu_dvfs.rail->nominal_millivolts, g_cpu_dvfs_rail.alignment)) {
                return false;
            }

            g_cpu_dvfs_rail.thermal_limits      = g_cpu_thermal_limits;
            g_cpu_dvfs_rail.thermal_limit_count = g_cpu_thermal_limit_count;
            g_cpu_dvfs.num_freqs                = freq_count;
            AMS_ABORT_UNLESS(g_cpu_thermal_limits->min_millivolts >= min_pll_mv);

            return true;
        }

        bool BuildGpuVoltageTable(u32 gpu_speedo) {
            const u32 max_khz = GetMaxClock(g_gpu_dvfs_rail, g_gpu_cvb);

            u32 freq_count = 0;
            for (size_t i = 0; i < DvfsTableEntryCount; ++i) {
                const auto &entry = g_gpu_cvb->entries[i];
                if (ReachedCvbTableFreqEnd(entry, max_khz)) {
                    break;
                }

                /* Raw mv without thermal adjustments. */
                const s32 raw_mv = GetCvbVoltage(gpu_speedo, g_gpu_cvb->speedo_scale, entry.cvb_pll_param);

                s32 prev_mv = 0;
                size_t range = 0;
                /* Apply thermal limits. */
                for (; range < GpuThermalLimitCount; ++range) {
                    const auto &limit = g_gpu_thermal_limits[range];
                    /* Get the mv at a specific temperature. */
                    const s32 thermal_mv = GetCvbThermalVoltage(gpu_speedo, limit.temperature_mc / 1000, g_gpu_cvb->speedo_scale, g_gpu_cvb->thermal_scale, entry.cvb_pll_param);

                    /* Round it. */
                    s32 mv = RoundCvbVoltage(raw_mv + thermal_mv, g_gpu_cvb->voltage_scale, g_gpu_dvfs_rail.alignment);
                    mv = std::max(mv, limit.min_millivolts);
                    /* We exceed the maximum voltage. */
                    if (mv > limit.max_millivolts) {
                        break;
                    }

                    /* Set the voltage for a specific thermal ranges, ensuring it raises. */
                    g_gpu_millivolts[range][i] = mv;
                    if (range > 0 && prev_mv < mv) {
                        g_gpu_millivolts[range - 1][i] = mv;
                    }
                    prev_mv = mv;
                }

                if (range != GpuThermalLimitCount) {
                    break;
                }

                g_gpu_dvfs.freqs[i] = entry.freq;
                ++freq_count;
            }

            /* Something went wrong. */
            if (freq_count == 0) {
                return false;
            }

            s32 nominal_mv = 0;
            for (size_t range = 0; range < GpuThermalRangeCount; ++range) {
                nominal_mv = std::max(nominal_mv, g_gpu_millivolts[range][freq_count - 1]);
            }

            g_gpu_dvfs_rail.thermal_limit_count = GpuThermalRangeCount;
            g_gpu_dvfs.rail->nominal_millivolts = nominal_mv;
            g_gpu_dvfs.freqs_multiplier         = g_gpu_cvb->freqs_multiplier;
            g_gpu_dvfs.num_freqs                = freq_count;

            return true;
        }

        bool SetCpuDvfsData() {
            const u32 cpu_speedo = GetCpuSpeedo();
            /* Highly binned eristas get their tune1_low adjusted. */
            HighBinTuneAdjustment(cpu_speedo);

            SetRailLimits(g_cpu_dvfs_rail);

            /* Ensure our minimimum voltage is not below the rail voltage. */
            const s32 min_dfll_mv = ClipCvbMvToMin(g_cpu_cvb->dfll_data.min_millivolts, g_cpu_dvfs_rail);
            const s32 min_pll_mv  = ClipCvbMvToMin(g_cpu_cvb->pll_min_millivolts,       g_cpu_dvfs_rail);

            /* Ensure upper bound is also set properly */
            u32 max_millivolts = ClipCvbMvToMax(g_cpu_cvb->max_millivolts, g_cpu_dvfs_rail);
            g_cpu_cvb->max_millivolts = max_millivolts;

            return BuildCpuVoltageTable(cpu_speedo, min_dfll_mv, min_pll_mv);
        }

        bool SetGpuDvfsData() {
            const u32 gpu_speedo = GetGpuSpeedo();

            SetRailLimits(g_gpu_dvfs_rail);

            const s32 min_pll_mv      = ClipCvbMvToMin(g_gpu_cvb->pll_min_millivolts, g_gpu_dvfs_rail);
            g_gpu_cvb->max_millivolts = ClipCvbMvToMax(g_gpu_cvb->max_millivolts,     g_gpu_dvfs_rail);

            /* Initialize thermal limits first, gpu voltage table will need it. */
            if (!DvfsRailInitThermalLimits(g_gpu_thermal_limits, GpuThermalLimitCount, min_pll_mv, g_gpu_cvb->max_millivolts, g_gpu_dvfs_rail.alignment)) {
                return false;
            }

            g_gpu_dvfs_rail.thermal_limits = g_gpu_thermal_limits;

            return BuildGpuVoltageTable(gpu_speedo);
        }

        void InitDvfsOne(Dvfs &dvfs) {
            DvfsRail *rail = dvfs.rail;

            /* Convert to hz and pad empty slots. */
            for (size_t i = 0; i < dvfs.num_freqs; ++i) {
                dvfs.freqs[i] *= dvfs.freqs_multiplier;
                if (dvfs.freqs[i] == 0 && i > 1) {
                    dvfs.freqs[i] = dvfs.freqs[i - 1];
                }
            }

            rail->enabled = true;
            rail->millivolts = rail->override_millivolts;

            if (rail->millivolts == 0) {
                /* No override was set, get the current voltage. */
                rail->millivolts = T21xGetVoltage(rail->type);

                if (rail->millivolts == 0) {
                    /* We failed to get the boot voltage, we disable scaling. */
                    rail->enabled = false;
                    return;
                }
                /* Convert from microvolt to millivolt . */
                rail->millivolts /= 1000;
            }

            /* Ensure our thermal voltage range is valid. */
            if (rail->thermal_limits != nullptr && rail->thermal_limit_count != 0) {
                bool valid_thermal_voltage_range = (rail->millivolts >= rail->thermal_limits[0].min_millivolts) && (rail->millivolts <= rail->thermal_limits[0].max_millivolts);
                AMS_ABORT_UNLESS(valid_thermal_voltage_range);
            }
        }

        bool SetGpuDvfsFreq(Dvfs *dvfs, u64 freq) {
            const s32 freq_index = FindFreqIndex(*dvfs, freq);

            u64 table_hz = dvfs->freqs[freq_index];

            if (!dvfs->access_enabled || dvfs->rail->suspended) {
                /* We have no access, so the freq will be set after power on. */
                dvfs->deferred_rate = table_hz;
                return true;
            }

            const s32 voltage_index  = std::max(freq_index, dvfs->min_voltage_freq_index);
            const s32 target_mv      = dvfs->millivolts[dvfs->rail->new_thermal_index * DvfsTableEntryCount + voltage_index];
            const bool raise_voltage = target_mv > dvfs->rail->millivolts;

            constexpr size_t GpuIndex = FindPllIndex("GPU");

            /* if the voltage is raised, set it first. */
            if (raise_voltage && !SetDvfsVoltage(dvfs->rail, target_mv)) {
                return false;
            }

            /* Set the freq.  */
            if (!SetPllClockSrcFreq(GpuIndex, table_hz / 1000, 0)) {
                return false;
            }

            /* Set the voltage now if we're going down. */
            if (!raise_voltage) {
                SetDvfsVoltage(dvfs->rail, target_mv);
            }

            dvfs->cur_freq_index = freq_index;

            return true;
        }

        bool SetPllCpuDvfsFreq(Dvfs *dvfs, s32 freq_index) {
            /* Rail must not be suspended. */
            AMS_ABORT_UNLESS(!dvfs->rail->suspended);

            freq_index = std::min(freq_index, dvfs->max_pll_freq_index);
            u64 table_hz = dvfs->freqs[freq_index];

            /* Park the cpu on the pllp. */
            if (!ConfigureSystemClock(ClkSystemInfoType_Cclk, ClkCclkSource_PllpOut4, 0, 0)) {
                return false;
            }

            /* Try to actually set it. */
            constexpr size_t Pllx0Index = FindPllIndex("PLLX0");
            if (!SetPllClockSrcFreq(Pllx0Index, table_hz / 1000, 0)) {
                return false;
            }

            if (dvfs->rail->regulator_always_on) {
                u32 cpu_mv = dvfs->rail->override_millivolts;
                if (cpu_mv == 0) {
                    cpu_mv = dvfs->millivolts[freq_index];
                }

                if (!SetDvfsVoltage(dvfs->rail, cpu_mv)) {
                    return false;
                }
            }

            /* Configure pllx. */
            if (!ConfigureSystemClock(ClkSystemInfoType_Cclk, ClkCclkSource_Pllx, 0, 0)) {
                return false;
            }

            /* Try to disable cldvfs */
            DisableClDvfs();

            dvfs->cur_freq_index = freq_index;
            return true;
        }

        bool EnterDfllMode(Dvfs *dvfs, u64 rate_hz) {
            /* Set dfll clock source. */
            if (!ConfigureSystemClock(ClkSystemInfoType_Cclk, ClkCclkSource_Dfll, 0, 0)) {
                return false;
            }

            if (!SetClDvfsFreq(rate_hz)) {
                return false;
            }

            dvfs->rail->dfll_mode = true;

            /* Disable pllx. */
            DisablePllX();

            return true;
        }

        bool SetDfllCpuDvfsFreq(Dvfs *dvfs, s32 freq_index) {
            u64 table_hz = dvfs->freqs[freq_index];

            if (dvfs->rail->suspended) {
                /* We can't set it currently. */
                dvfs->deferred_rate = table_hz;
                return true;
            }

            if (!SetClDvfsFreq(table_hz)) {
                return false;
            }

            if (!dvfs->rail->dfll_mode && !EnterDfllMode(dvfs, table_hz)) {
                return false;
            }

            dvfs->rail->millivolts = dvfs->dfll_millivolts[freq_index];
            dvfs->cur_freq_index   = freq_index;

            return true;
        }

        bool SetCpuDvfsFreq(Dvfs *dvfs, u64 freq) {
            /* We require access */
            AMS_ABORT_UNLESS(dvfs->access_enabled);

            const s32 freq_index = FindFreqIndex(*dvfs, freq);

            if (dvfs->use_dfll) {
                return SetDfllCpuDvfsFreq(dvfs, freq_index);
            } else {
                return SetPllCpuDvfsFreq(dvfs, freq_index);;
            }
        }

        Dvfs &GetDvfsByRailType(const DvfsRailType rail_type) {
            switch (rail_type) {
                case DvfsRailType_Cpu: return g_cpu_dvfs;
                case DvfsRailType_Gpu: return g_gpu_dvfs;
                case DvfsRailType_Soc: AMS_ABORT("TODO"); break;
                AMS_UNREACHABLE_DEFAULT_CASE();
            }
        }

    }

    s32 FindFreqIndex(const Dvfs &dvfs, u64 freq) {
        for (size_t i = 0; i < dvfs.num_freqs; ++i) {
            /* Find the requested frequency. */
            if (dvfs.freqs[i] >= freq) {
                return i;
            }
        }

        /* Freq not found, simply return the largest frequency index. */
        return dvfs.num_freqs - 1;
    }

    bool SetDvfsFreq(DvfsRailType rail_type, u64 freq) {
        Dvfs *dvfs = nullptr;
        if (rail_type == DvfsRailType_Cpu) {
            dvfs = std::addressof(g_cpu_dvfs);
        } else if (rail_type == DvfsRailType_Gpu) {
            dvfs = std::addressof(g_gpu_dvfs);
        } else {
            return false;
        }

        /* We have no freq to set. */
        if (freq == 0 || dvfs->num_freqs == 0) {
            return false;
        }

        /* Actually set the freqs. */
        if (rail_type == DvfsRailType_Gpu) {
            return SetGpuDvfsFreq(dvfs, freq);
        } else {
            return SetCpuDvfsFreq(dvfs, freq);
        }
    }

    bool SetDvfsVoltage(DvfsRail *rail, s32 millivolts) {
        s32 rail_millivolts = rail->millivolts;

        if (rail->suspended) {
            /* Suspended rail cannot be scaled up. */
            return millivolts <= rail_millivolts;
        }

        rail->new_millivolts = millivolts;

        s32 target_millivolts;
        if (rail->enabled) {
            target_millivolts = millivolts;
        } else {
            target_millivolts = rail->nominal_millivolts;
        }

        constexpr s32 MaxVoltageStepDownMv = 100;

        while (rail_millivolts != target_millivolts) {
            rail_millivolts = std::max(target_millivolts, rail_millivolts - MaxVoltageStepDownMv);

            if (R_FAILED(T21xSetVoltage(rail->type, rail_millivolts * 1000))) {
                return false;
            }

            rail->millivolts = rail_millivolts;
            os::SleepThread(TimeSpan::FromMicroSeconds(50));
        }

        return true;
    }

    DvfsRail &GetDvfsRailByType(const DvfsRailType rail_type) {
        switch (rail_type) {
            case DvfsRailType_Cpu: return g_cpu_dvfs_rail;
            case DvfsRailType_Gpu: return g_gpu_dvfs_rail;
            case DvfsRailType_Soc: return g_soc_dvfs_rail;
            AMS_UNREACHABLE_DEFAULT_CASE();
        }
    }

    bool SetupDvfsDfllSelection(const DvfsRailType rail_type, const bool use_dfll) {
        if (rail_type == DvfsRailType_Soc) {
            return false;
        }

        Dvfs &dvfs = GetDvfsByRailType(rail_type);

        dvfs.use_dfll = use_dfll;

        return true;
    }

    void InitializeDvfs() {
        bool is_mariko = IsMariko();

        /* Select cvb and thermal limit tables. */
        SelectTables(is_mariko);

        /* Map fuse memory. */
        MapFuseVa();

        /* Get the rail info. */
        DvfsGetRailsInfo(g_cpu_dvfs_rail, g_gpu_dvfs_rail, g_soc_dvfs_rail);

        /* Set verride voltage. */
        SetCpuDvfsRailBootOverrideVoltage();

        /* This is where the fun begins. */
        /* Setup dvfs data. */
        if (!SetCpuDvfsData()) {
            return;
        }

        if (!SetGpuDvfsData()) {
            return;
        }

        /* Initialize dvfs. */
        InitDvfsOne(g_cpu_dvfs);
        InitDvfsOne(g_gpu_dvfs);

        /* Initialize cl-dvfs */
        InitializeClDvfs(g_cpu_dvfs);

        /* Initialize soc dvfs */
        InitializeSocDvfs(GetSocSpeedo(), is_mariko, g_soc_dvfs_rail);

        /* Finish by initializing and training memory */
        InitializeEmcDvfs(is_mariko);
    }

}
