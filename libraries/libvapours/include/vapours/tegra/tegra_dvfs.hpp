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

#define CL_DVFS_CTRL             (0x000)
#define CL_DVFS_CONFIG           (0x004)
#define CL_DVFS_PARAMS           (0x008)
#define CL_DVFS_TUNE0            (0x00C)
#define CL_DVFS_TUNE1            (0x010)
#define CL_DVFS_FREQ_REQ         (0x014)
#define CL_DVFS_SCALE_RAMP       (0x018)
#define CL_DVFS_DROOP_CTRL       (0x01C)
#define CL_DVFS_I2C_CLK_DIVISOR  (0x16C)
#define CL_DVFS_OUTPUT_CFG       (0x020)
#define CL_DVFS_OUTPUT_FORCE     (0x024)
#define CL_DVFS_MONITOR_CTRL     (0x028)
#define CL_DVFS_MONITOR_DATA     (0x02C)
#define CL_DVFS_I2C_CFG          (0x040)
#define CL_DVFS_I2C_VDD_REG_ADDR (0x044)
#define CL_DVFS_I2C_STATUS       (0x048)
#define CL_DVFS_INTR_STS         (0x05C)
#define CL_DVFS_INTR_EN          (0x060)
#define    DVFS_CC4_HVC          (0x074)
#define CL_DVFS_OUTPUT_LUT       (0x200)
