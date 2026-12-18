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

    struct ClkDeviceClock {
        const char *name;
        u32 ref_count;
        u32 mc_client_id;
        u32 rst_set_reg;
        u32 rst_clr_reg;
        u32 clk_enb_set_reg;
        u32 clk_enb_clr_reg;
        u32 bank_bit;
        u8  touched;
        Dvfs *dvfs;
        ClkDeviceRegInfo *reg_info;
    };
    static_assert(sizeof(ClkDeviceClock) == 0x38);

    ClkDeviceClock *FindDeviceClock(const char *name);

    void SetDeviceClockSource(const ClkDeviceRegInfo &info, ClkSourceId source_id);

    void InitializeDeviceClocks();
    void MarkEnabledDeviceClocks();
    bool SetDeviceClockEnabled(const char *name, bool enable);
    bool SetDeviceReset(const char *name, bool reset);
    bool EnsureDeviceClockEnabled(const char *name);
    u32 GetDeviceClockFreq(ClkDeviceClock &clock);
    bool SetDeviceClockFreq(ClkDeviceClock &clock, u32 freq_khz);
    u32 GetDeviceClockFreq(const char *name);
    bool SetDeviceClockFreq(const char *name, u32 freq_khz);

    u32 CountDevicesUsingClockSource(ClkSourceId source_id, bool enabled_only);

}
