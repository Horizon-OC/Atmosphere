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
#include "pcv_clkrst_cldvfs.hpp"
#include "pcv_clkrst_dvfs_thermal.hpp"

namespace ams::pcv::clkrst {

    enum DvfsRailType : u32 {
        DvfsRailType_Soc = 0,
        DvfsRailType_Cpu = 1,
        DvfsRailType_Gpu = 2,
    };

    struct DvfsRailAlignment {
        s32 offset_uv;
        s32 step_uv;
    };

    struct DvfsRail {
        const char *name;
        DvfsRailType type;
        s32 min_millivolts;
        s32 max_millivolts;
        s32 nominal_millivolts;
        s32 override_millivolts;
        s32 unk_1C;
        u64 max_freq_khz;
        DvfsThermalLimit *thermal_limits;
        s32 thermal_limit_count;
        s32 new_thermal_index;
        s32 thermal_index;
        s32 millivolts;
        s32 new_millivolts;
        bool suspended;
        bool enabled;
        bool dfll_mode;
        bool regulator_always_on;
        DvfsRailAlignment alignment;
        s32 max_microvolts;
        s32 unk_54;
        ClDvfsPlatformData *cldvfs_data;
        os::SdkMutex mutex;
    };

    void DvfsGetRailsInfo(DvfsRail &cpu_rail, DvfsRail &gpu_rail, DvfsRail &soc_rail);
    bool EnableDvfsRail(const DvfsRailType rail_type);
    bool DvfsRailInitThermalLimits(DvfsThermalLimit *limits, s32 count, s32 min_mv, s32 max_mv, const DvfsRailAlignment &alignment);

}
