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

namespace ams::pcv::clkrst {

    struct ClDvfsVoltageRegMap {
        u32 reg_value;
        s32 microvolts;
    };

    struct ClDvfsCfgParam {
        u64 sample_rate;
        u32 force_mode;
        u8 cf;
        u8 ci;
        u8 cg;
        u8 cg_scale;
        u16 droop_cut_value;
        u8 scale_out_ramp;
        u8 unk_13[5];
    };

    struct ClDvfsPlatformData {
        u32 flags;
        u8 use_i2c;
        union {
            struct {
                u64 fs_rate;
                u64 hs_rate;
            } i2c;
            struct {
                u32 rate;
                u32 unk_0C;
                u32 unk_10;
                u32 pinmux_offset;
            } pwm;
        };
        u8 i2c_hs_master_code;
        u8 i2c_voltage_reg;
        u16 i2c_slave_addr;
        u32 i2c_addr_10bit;
        ClDvfsVoltageRegMap *vdd_map;
        u32 vdd_map_size;
        s32 pmu_undershoot_gb_mv;
        u32 voltage_settle_us;
        u32 reg_value_fixed_bits;
        ClDvfsCfgParam *cfg_param;
    };

    ClDvfsVoltageRegMap *GetCldvfsVddMap();

    struct Dvfs;

    bool SetClDvfsFreq(u64 rate_hz);
    void InitializeClDvfs(Dvfs &dvfs);
    bool DisableClDvfs();

}
