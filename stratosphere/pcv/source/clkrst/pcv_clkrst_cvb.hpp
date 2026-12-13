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
#include "pcv_clkrst_dvfs_rail.hpp"
#include <stratosphere.hpp>

namespace ams::pcv::clkrst {

    struct CvbCoefficient {
        s32 c0;
        s32 c1;
        s32 c2;
        s32 c3;
        s32 c4;
        s32 c5;
    };

    struct CvbEntry {
        u64 freq;
        CvbCoefficient cvb_dfll_param;
        CvbCoefficient cvb_pll_param;
    };

    struct CvbDfllData {
        u32 tune0_low;
        u32 tune0_high;
        u32 tune1_low;
        u32 tune1_high;
        bool force_low_tune;

        u64 droop_rate_min;
        u64 use_dfll_rate_min;

        u64 fmax_at_vmin_rate;
        u64 dvco_calibration_max;

        s32 tune_high_min_millivolts; /* High vmin. */
        s32 tune_high_margin_millivolts;
        s32 min_millivolts; /* vmin. */

        void (* tune_trimmers) (bool high_range);
    };

    struct CvbTable {
        u64 soc_type;
        CvbDfllData dfll_data;
        s32 pll_min_millivolts;
        s32 max_millivolts;
        s32 freqs_multiplier;
        s32 speedo_scale;
        s32 voltage_scale;
        s32 thermal_scale;
        CvbEntry entries[DvfsTableEntryCount];
    };

    inline int DivRoundClosest(int x, int divisor) {
        const int half = divisor / 2;
        return (x > 0 ? x + half : x - half) / divisor;
    }

    inline s32 GetCvbVoltage(u32 speedo, u32 speedo_scale, const CvbCoefficient &cvb) {
        s32 mv = DivRoundClosest(cvb.c2 * speedo, speedo_scale);
        mv = DivRoundClosest((mv + cvb.c1) * speedo, speedo_scale);
        return mv + cvb.c0;
    }

    inline s32 GetCvbThermalVoltage(s32 speedo, s32 temp_c, s32 speedo_scale, s32 thermal_scale, const CvbCoefficient &cvb) {
        s32 mv = DivRoundClosest(cvb.c3 * speedo, speedo_scale) + cvb.c4 + DivRoundClosest(cvb.c5 * temp_c, thermal_scale);
        return DivRoundClosest(mv * temp_c, thermal_scale);
    }

    inline s32 RoundVoltage(s32 mv, const DvfsRailAlignment &alignment, bool up) {
        const s32 offset_uv = alignment.offset_uv;
        const s32 step_uv   = alignment.step_uv;
        if (step_uv == 0) {
            return mv;
        }

        s32 uv = std::max(1000 * mv, offset_uv) - offset_uv;
        if (up) {
            uv += step_uv - 1;
        }
        return (offset_uv + uv / step_uv * step_uv) / 1000;
    }

    inline s32 RoundCvbVoltage(s32 mv, u32 voltage_scale, const DvfsRailAlignment &align) {
        const u32 step = (align.step_uv ? align.step_uv : 1000) * voltage_scale;
        const s32 offset = align.offset_uv * voltage_scale;
        const s32 uv = std::max(mv * 1000, offset) - offset;

        return (align.offset_uv + util::DivideUp(uv, step) * align.step_uv) / 1000;
    }

    ALWAYS_INLINE u32 GetVoltageFromVoltCode(u8 volt_code, const DvfsRailAlignment &alignment) {
        return alignment.offset_uv + volt_code * alignment.step_uv;
    }

    ALWAYS_INLINE bool IsVoltageAligned(u32 millivolts, const DvfsRailAlignment &alignment) {
        return (millivolts * 1000 - alignment.offset_uv) % alignment.step_uv == 0;
    }

    u32 GetMaxCvbFrequency(CvbTable &table);

}
