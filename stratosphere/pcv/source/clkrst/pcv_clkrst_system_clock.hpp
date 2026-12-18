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

#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_device_info.hpp"
#include <stratosphere.hpp>

namespace ams::pcv::clkrst {

    s32 GetSpecialClockModuleFreq(const ClkSystemInfoType type);
    bool SetSpecialClockModuleFreq(const ClkSystemInfoType type, u32 freq_khz);
    bool ConfigureSystemClock(ClkSystemInfoType type, u32 source, u32 dividend, u32 divisor);

}
