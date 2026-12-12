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

#include <memory>
#include <stratosphere.hpp>
#include "pcv_clkrst_dvfs_rail.hpp"
#include "pcv_clkrst_cldvfs.hpp"
#include "pcv_clkrst_cvb.hpp"
#include "../pcv_hardware_type.hpp"
#include "pcv_clkrst_dvfs.hpp"
#include "pcv_clkrst_dvfs_thermal.hpp"
#include "pcv_clkrst_pmu.hpp"
#include "stratosphere/regulator/regulator_types.hpp"

namespace ams::pcv::clkrst {

    namespace {

        ClDvfsCfgParam g_cldvfs_cfg_param = {
            .cf = 5,
            .cg = 2,
            .droop_cut_value = 15,
        };

        ClDvfsPlatformData g_cldvfs_data_default = {
            .pwm               = { .rate = 12750000, .pinmux_offset = 0x3184, },
            .vdd_map           = GetCldvfsVddMap(),
            .voltage_settle_us = 100,
            .cfg_param         = std::addressof(g_cldvfs_cfg_param),
        };

        ClDvfsPlatformData g_cldvfs_data_max77621 = {
            .use_i2c              = true,
            .i2c                  = { .fs_rate = 400000, },
            .i2c_voltage_reg      = 0x01,
            .i2c_slave_addr       = 0x36,
            .vdd_map              = GetCldvfsVddMap(),
            .voltage_settle_us    = 100,
            .reg_value_fixed_bits = Max77621DvcDvsEnableBit,
            .cfg_param            = std::addressof(g_cldvfs_cfg_param),
        };

        ClDvfsPlatformData g_cldvfs_data_max77812B = {
            .flags             = 0x80,
            .use_i2c           = true,
            .i2c               = { .fs_rate = 400000, },
            .i2c_voltage_reg   = 0x26,
            .i2c_slave_addr    = 0x66,
            .vdd_map           = GetCldvfsVddMap(),
            .voltage_settle_us = 120,
            .cfg_param         = std::addressof(g_cldvfs_cfg_param),
        };

        ClDvfsPlatformData g_cldvfs_data_max77812A = {
            .flags             = 0x80,
            .use_i2c           = true,
            .i2c               = { .fs_rate = 400000, },
            .i2c_voltage_reg   = 0x26,
            .i2c_slave_addr    = 0x62,
            .vdd_map           = GetCldvfsVddMap(),
            .voltage_settle_us = 120,
            .cfg_param         = std::addressof(g_cldvfs_cfg_param),
        };

        DvfsRail g_cpu_rail_info_default = {
            .name                = "vdd_cpu",
            .type                = DvfsRailType_Cpu,
            .override_millivolts = 1000,
            .alignment           = { 708000, 19200, },
            .max_microvolts      = 1322400,
            .cldvfs_data         = std::addressof(g_cldvfs_data_default),
        };

        DvfsRail g_gpu_rail_info_default = {
            .name           = "vdd_gpu",
            .type           = DvfsRailType_Gpu,
            .alignment      = { 710000, 10000, },
            .max_microvolts = 1320000,
        };

        DvfsRail g_cpu_rail_info_max77621 = {
            .name                = "vdd_cpu",
            .type                = DvfsRailType_Cpu,
            .regulator_always_on = true,
            .alignment           = { 606250, 6250, },
            .max_microvolts      = 1400000,
            .cldvfs_data         = std::addressof(g_cldvfs_data_max77621),
        };

        DvfsRail g_gpu_rail_info_max77621 = {
            .name                = "vdd_gpu",
            .type                = DvfsRailType_Gpu,
            .regulator_always_on = true,
            .alignment           = { 606250, 6250, },
            .max_microvolts      = 1400000,
        };

        DvfsRail g_cpu_rail_info_max77812 = {
            .name                = "vdd_cpu",
            .type                = DvfsRailType_Cpu,
            .max_freq_khz        = 1785000,
            .regulator_always_on = true,
            .alignment           = { 250000, 5000, },
            .max_microvolts      = 1525000,
        };

        DvfsRail g_gpu_rail_info_max77812 = {
            .name                = "vdd_gpu",
            .type                = DvfsRailType_Gpu,
            .regulator_always_on = true,
            .alignment           = { 250000, 5000 },
            .max_microvolts      = 1525000,
        };

        DvfsRail g_soc_rail_info = {
            .name           = "vdd_soc",
            .type           = DvfsRailType_Soc,
            .alignment      = { 600000, 12500 },
            .max_microvolts = 1400000,
        };

        bool TripsDescending(s32 idx, DvfsThermalLimit *limit) {
            return idx > 0 && limit[idx - 1].temperature_mc > limit[idx].temperature_mc;
        }

    }

    bool DvfsRailInitThermalLimits(DvfsThermalLimit *limits, s32 count, s32 min_mv, s32 max_mv, const DvfsRailAlignment &alignment) {
        AMS_ABORT_UNLESS(count <= 10);

        for (s32 i = 0; i < count; ++i) {
            if (TripsDescending(i, limits)) {
                return false;
            }

            const s32 clipped_min_mv = std::max(RoundVoltage(limits[i].min_millivolts, alignment, true),  min_mv);
            const s32 clipped_max_mv = std::min(RoundVoltage(limits[i].max_millivolts, alignment, false), max_mv);

            if (clipped_min_mv > clipped_max_mv) {
                return false;
            }

            limits[i].min_millivolts = clipped_min_mv;
            limits[i].max_millivolts = clipped_max_mv;
        }

        return true;
    }

    void DvfsGetRailsInfo(DvfsRail &cpu_rail, DvfsRail &gpu_rail, DvfsRail &soc_rail) {
        const auto &info = GetBoardInfo();

        switch (info.regulator_variant) {
            case rgltr::RegulatorVariant_Erista_Max77621: {
                g_cldvfs_cfg_param.sample_rate = 12500;

                cpu_rail = g_cpu_rail_info_max77621;
                gpu_rail = g_gpu_rail_info_max77621;
                break;
            }
            case rgltr::RegulatorVariant_Mariko_Max77812_A:
            case rgltr::RegulatorVariant_Mariko_Max77812_B: {
                g_cldvfs_cfg_param.sample_rate        = 12500;
                g_cpu_rail_info_max77812.cldvfs_data  = info.regulator_variant == rgltr::RegulatorVariant_Mariko_Max77812_B ? std::addressof(g_cldvfs_data_max77812B) :std::addressof(g_cldvfs_data_max77812A);
                /* Beefy 3+1 config uses 1228mhz max gpu. */
                /* 2+1+1 config only gets 921 because Nintendo are cowards. */
                /* RIP switch pro. */
                g_gpu_rail_info_max77812.max_freq_khz = info.regulator_variant == rgltr::RegulatorVariant_Mariko_Max77812_B ? 921600 : 1228800;

                cpu_rail = g_cpu_rail_info_max77812;
                gpu_rail = g_gpu_rail_info_max77812;
                break;
            }
            default: {
                g_cldvfs_cfg_param.sample_rate = 25000;
                cpu_rail = g_cpu_rail_info_default;
                gpu_rail = g_gpu_rail_info_default;
                break;
            }
        }

        soc_rail = g_soc_rail_info;
    }

    bool EnableDvfsRail(const DvfsRailType rail_type) {
        DvfsRail &rail = GetDvfsRailByType(rail_type);

        if (rail.millivolts == 0) {
            return false;
        }

        if (rail_type != DvfsRailType_Soc) {
            rail.enabled = true;
            return true;
        }

        AMS_ABORT("TODO return VerifySocDvfsBindings");
    }

}
