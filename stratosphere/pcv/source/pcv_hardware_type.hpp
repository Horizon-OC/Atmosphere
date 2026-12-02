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

namespace ams::pcv {

    spl::HardwareType GetHardwareType();
    bool IsMariko();

    namespace clkrst {

        enum FormFactor : u32 {
            FormFactor_Console  = 1,
            FormFactor_Standard = 4,
            FormFactor_Handheld = 7,
        };

        struct BoardInfo {
            const char *code_name;
            FormFactor form_factor;
            rgltr::RegulatorVariant regulator_variant;
            bool pwr_good_override_enable;
            s32 osc_prepwr_us;
            s32 osc_postpwr_us;
            s32 pwrgood_us;
            s32 wake_delay_us;
        };

        BoardInfo &GetBoardInfo();

    }

}
