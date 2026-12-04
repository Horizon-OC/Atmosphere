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

    u32 T21xGetVoltage(DvfsRailType rail);
    Result T21xSetVoltage(DvfsRailType rail, u32 voltage_uv);

    void InitializePmu();

}
