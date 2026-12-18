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
#include "pcv_clkrst_cvb.hpp"
#include "pcv_clkrst_dvfs_rail.hpp"

namespace ams::pcv::clkrst {

    struct Dvfs {
        const char *clock_name;
        s32 speedo_id;
        s32 process_id;
        s32 freqs_multiplier;
        u64 freqs[DvfsTableEntryCount];
        u64 deferred_rate;
        s32 *millivolts;
        s32 *dfll_millivolts;
        DvfsRail *rail;
        s32 cur_freq_index;
        s32 prev_freq_index;
        s32 min_voltage_freq_index;
        s32 max_pll_freq_index;
        bool access_enabled;
        s32 access_count;
        bool use_dfll;
        bool is_unused;
        size_t num_freqs;
        CvbDfllData dfll_data;
    };

    DvfsRail &GetDvfsRailByType(const DvfsRailType rail_type);
    s32 FindFreqIndex(const Dvfs &dvfs, u64 freq);
    bool SetDvfsFreq(DvfsRailType rail_type, u64 freq);
    bool SetDvfsVoltage(DvfsRail *rail, s32 millivolts);
    bool SetupDvfsDfllSelection(const DvfsRailType rail_type, const bool use_dfll);
    void InitializeDvfs();

}
