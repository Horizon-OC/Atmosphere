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

namespace ams::pcv::clkrst {

    namespace {

        struct GpcPllState {
            u32  ref_khz;
            u32  m;
            u32  n;
            u32  pl;
            u32  vco_out_khz;
            bool programmed;
        };
        constinit GpcPllState g_gpcpll_state = {};

    }

    u32 GetGpcPllFreqKhz() {
        if (!g_gpcpll_state.programmed) {
            return 0;
        } else {
            return g_gpcpll_state.vco_out_khz;
        }
    }

}
