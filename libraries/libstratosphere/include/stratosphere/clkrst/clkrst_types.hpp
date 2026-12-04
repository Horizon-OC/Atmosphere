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
#include <vapours.hpp>

namespace ams::pcv::clkrst {

    constexpr inline size_t DvfsTableEntryCount = 32;

    constexpr inline const DeviceCode DeviceCode_Sdmmc1 = 0x40000015;
    constexpr inline const DeviceCode DeviceCode_Sdmmc2 = 0x40000016;
    constexpr inline const DeviceCode DeviceCode_Sdmmc4 = 0x40000018;

}
