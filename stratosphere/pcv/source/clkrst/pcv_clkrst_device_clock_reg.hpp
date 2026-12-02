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
#include "pcv_clkrst_device_info.hpp"

namespace ams::pcv::clkrst {

    constexpr u32 ClkRegNone = 0x1000;

    struct DeviceClockSource {
        ClkSourceId source_id;
        float       divider;
        u32         freq_khz;
    };

    bool IsDeviceClockEnabled(u32 en_reg, u32 bank_bit);

    bool GetDeviceClockMux(const ClkDeviceRegInfo &info, u32 &out_mux);
    bool GetDeviceClockDivider(const ClkDeviceRegInfo &info, u32 &out_div);
    bool ChangeDeviceClockSource(const ClkDeviceRegInfo &info, u32 mux);
    bool ChangeDeviceClockDivider(const ClkDeviceRegInfo &info, u32 div);

    DeviceClockSource ReadDeviceClockSource(const ClkDeviceRegInfo &info);

    int SetSorClockSelect(ClkDeviceRegInfo &info, u32 freq_khz);
    bool EnterMcClientHotReset(u32 mc_client_id);
    void ExitMcClientHotReset(u32 mc_client_id);

}
