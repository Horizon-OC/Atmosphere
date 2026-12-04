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
        u8 unk_12;
        u8 unk_13[5];
    };

    struct ClDvfsPlatformData {
        u32 flags;
        u8 pmu_if;
        u32 i2c_fs_rate;
        u32 unk_0C[3];
        u8 unk_18;
        u8 i2c_voltage_reg;
        u16 i2c_slave_addr;
        u32 unk_1C;
        ClDvfsVoltageRegMap *vdd_map;
        int vdd_map_size;
        int unk_2C;
        u32 unk_30;
        u32 unk_34;
        ClDvfsCfgParam *cfg_param;
    };

    ClDvfsVoltageRegMap *GetCldvfsVddMap();

}
