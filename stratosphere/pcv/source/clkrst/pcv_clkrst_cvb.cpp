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

#include "pcv_clkrst_dvfs_rail.hpp"
#include "stratosphere/clkrst/clkrst_types.hpp"
#include "pcv_clkrst_cvb.hpp"
#include <stratosphere.hpp>

namespace ams::pcv::clkrst {

    u32 GetMaxCvbFrequency(CvbTable &table) {
        /* NOTE: Nintendo assumes the last entry is always zero to know they hit the final entry. */
        /* This is dogshit design, so we won't do this. */

        u64 max_freq = 0;
        for (size_t i = 0; i < DvfsTableEntryCount; ++i) {
            /* Must be ascending */
            if (table.entries[i].freq < max_freq) {
                break;
            }

            max_freq = table.entries[i].freq;
        }

        return max_freq;
    }

}
