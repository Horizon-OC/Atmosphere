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

constinit Dvfs g_mariko_soc_dvfs_table[] = {
    {
        .clock_name = "EMC", .speedo_id = 0, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 0, 0, 0, 0, 0, 0, 1600000, 1600000, 1600000, 1600000, 1600000, 1600000, 1600000, 1600000, 1600000, 1600000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C2BUS", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 307200, 364800, 441600, 499200, 518400, 537600, 556800, 576000, 576000, 595200, 614400, 614400, 633600, 633600, 652800, 652800, 652800, 652800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C3BUS", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 364800, 403200, 499200, 576000, 595200, 672000, 710400, 748800, 787200, 825600, 844800, 864000, 883200, 902400, 921600, 940800, 960000, 979200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "ACLK", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 576000, 691200, 729600, 768000, 844800, 921600, 998400, 1036800, 1113600, 1152000, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "APE", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 422400, 480000, 499200, 595200, 633600, 652800, 691200, 729600, 768000, 806400, 844800, 883200, 940800, 979200, 998400, 998400, 998400, 998400 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SCLK", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 102000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HOST1X", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 102000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "TSEC", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 307200, 364800, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "MSELECT", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 102000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP1", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 300000, 350000, 450000, 500000, 525000, 550000, 600000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP2", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 300000, 350000, 450000, 500000, 525000, 550000, 600000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SE", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 307200, 364800, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR1_HDMI", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 297000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR1_DP", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 270000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HDA", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HDA2CODEC_2X", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 48000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "MAUD", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000, 102000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C2BUS", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 422400, 441600, 499200, 518400, 537600, 556800, 576000, 576000, 595200, 614400, 633600, 633600, 652800, 652800, 652800, 652800, 652800, 652800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C3BUS", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 460800, 499200, 556800, 633600, 652800, 710400, 748800, 787200, 825600, 844800, 883200, 902400, 921600, 940800, 960000, 979200, 979200, 979200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "ACLK", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 691200, 768000, 806400, 883200, 921600, 960000, 1075200, 1113600, 1152000, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "APE", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 441600, 499200, 537600, 633600, 672000, 691200, 729600, 787200, 806400, 844800, 883200, 921600, 979200, 998400, 998400, 998400, 998400, 998400 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SCLK", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HOST1X", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "MSELECT", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP1", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 400000, 500000, 535000, 600000, 635000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP2", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 400000, 500000, 535000, 600000, 635000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR1_HDMI", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 297000, 297000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR1_DP", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 270000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C2BUS", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 499200, 499200, 537600, 556800, 576000, 595200, 614400, 614400, 633600, 652800, 652800, 652800, 652800, 652800, 652800, 652800, 652800, 652800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C3BUS", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 556800, 595200, 652800, 691200, 748800, 787200, 825600, 844800, 864000, 883200, 921600, 940800, 940800, 960000, 979200, 979200, 979200, 979200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "ACLK", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 768000, 844800, 921600, 960000, 998400, 1075200, 1113600, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400, 1190400 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "APE", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 576000, 595200, 652800, 710400, 729600, 806400, 844800, 883200, 921600, 960000, 998400, 998400, 998400, 998400, 998400, 998400, 998400, 998400 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SCLK", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HOST1X", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "MSELECT", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 204000, 204000, 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP1", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 450000, 500000, 550000, 600000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP2", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 450000, 500000, 550000, 600000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000, 665000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR1_HDMI", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 297000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
};

constinit Dvfs g_erista_soc_dvfs_table[] = {
    {
        .clock_name = "EMC", .speedo_id = 0, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 0, 0, 0, 0, 0, 0, 1200000, 1200000, 1200000, 1200000, 1200000, 1200000, 1200000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C2BUS", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 140800, 140800, 268800, 332800, 371200, 409600, 435200, 473600, 499200, 537600, 563200, 563200, 588800, 601600, 627200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SE", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 140800, 140800, 268800, 332800, 371200, 409600, 435200, 473600, 499200, 537600, 563200, 563200, 588800, 601600, 627200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C3BUS", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 192000, 192000, 345600, 396800, 435200, 473600, 512000, 563200, 601600, 627200, 652800, 652800, 678400, 691200, 716800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "ACLK", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 153600, 153600, 332800, 371200, 422400, 486400, 563200, 614400, 691200, 742400, 780800, 780800, 819200, 844800, 844800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "APE", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 140800, 140800, 230400, 268800, 307200, 345600, 384000, 448000, 486400, 499200, 499200, 499200, 499200, 499200, 499200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SCLK", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 115200, 115200, 179200, 217600, 243200, 268800, 294400, 320000, 345600, 358400, 371200, 371200, 384000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HOST1X", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 81600, 81600, 140800, 153600, 166400, 192000, 230400, 281600, 320000, 345600, 371200, 371200, 384000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "TSEC", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 217600, 217600, 384000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "MSELECT", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP1", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 153600, 153600, 332800, 371200, 409600, 422400, 460800, 499200, 537600, 576000, 601600, 601600, 640000, 665600, 665600 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP2", .speedo_id = 0, .process_id = 0, .freqs_multiplier = 1000,
        .freqs = { 153600, 153600, 332800, 371200, 409600, 422400, 460800, 499200, 537600, 576000, 601600, 601600, 640000, 665600, 665600 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C2BUS", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 192000, 192000, 307200, 345600, 409600, 486400, 524800, 550400, 576000, 588800, 614400, 614400, 627200, 627200, 627200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SE", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 192000, 192000, 307200, 345600, 409600, 486400, 524800, 550400, 576000, 588800, 614400, 614400, 627200, 627200, 627200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C3BUS", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 268800, 268800, 384000, 448000, 486400, 550400, 576000, 614400, 652800, 678400, 691200, 691200, 716800, 716800, 716800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "ACLK", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 230400, 230400, 422400, 460800, 524800, 601600, 652800, 704000, 755200, 819200, 844800, 844800, 844800, 844800, 844800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "APE", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 179200, 179200, 307200, 345600, 371200, 409600, 422400, 460800, 499200, 499200, 499200, 499200, 499200, 499200, 499200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SCLK", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 140800, 140800, 230400, 256000, 281600, 307200, 332800, 358400, 371200, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HOST1X", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 81600, 81600, 153600, 179200, 192000, 217600, 345600, 358400, 384000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "TSEC", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 268800, 268800, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "MSELECT", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP1", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 243200, 243200, 422400, 460800, 499200, 524800, 563200, 576000, 601600, 640000, 665600, 665600, 665600, 665600, 665600 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP2", .speedo_id = 0, .process_id = 1, .freqs_multiplier = 1000,
        .freqs = { 243200, 243200, 422400, 460800, 499200, 524800, 563200, 576000, 601600, 640000, 665600, 665600, 665600, 665600, 665600 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C2BUS", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 230400, 230400, 371200, 448000, 499200, 563200, 627200, 627200, 627200, 627200, 627200, 627200, 627200, 627200, 627200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SE", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 230400, 230400, 371200, 448000, 499200, 563200, 627200, 627200, 627200, 627200, 627200, 627200, 627200, 627200, 627200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "C3BUS", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 307200, 307200, 486400, 563200, 614400, 640000, 652800, 678400, 716800, 716800, 716800, 716800, 716800, 716800, 716800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "ACLK", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 281600, 281600, 499200, 576000, 652800, 691200, 755200, 793600, 844800, 844800, 844800, 844800, 844800, 844800, 844800 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "APE", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 230400, 230400, 358400, 396800, 422400, 486400, 499200, 499200, 499200, 499200, 499200, 499200, 499200, 499200, 499200 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SCLK", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 204800, 204800, 307200, 332800, 371200, 384000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "HOST1X", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 128000, 128000, 217600, 345600, 384000, 384000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "TSEC", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 345600, 345600, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "MSELECT", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 204000, 204000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000, 408000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP1", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 345600, 345600, 486400, 524800, 563200, 576000, 627200, 640000, 665600, 665600, 665600, 665600, 665600, 665600, 665600 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DISP2", .speedo_id = 0, .process_id = 2, .freqs_multiplier = 1000,
        .freqs = { 345600, 345600, 486400, 524800, 563200, 576000, 627200, 640000, 665600, 665600, 665600, 665600, 665600, 665600, 665600 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DSI", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 500000, 500000, 500000, 500000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "DSIB", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 500000, 500000, 500000, 500000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000, 750000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR0", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 162000, 162000, 270000, 270000, 270000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR1_HDMI", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 148500, 148500, 297000, 297000, 297000, 297000, 297000, 594000, 594000, 594000, 594000, 594000, 594000, 594000, 594000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SOR1_DP", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 162000, 162000, 270000, 270000, 270000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000, 540000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "AHUB", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 49152, 49152, 98304, 98304, 98304, 98304, 98304, 98304, 98304, 98304, 98304, 98304, 98304, 98304, 98304 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SPDIF", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 24576, 24576, 24576, 24576, 24576, 24576, 24728, 24728, 24728, 24728, 24728, 24728, 24728, 24728, 24728 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SDMMC1", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 136000, 136000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SDMMC3", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 136000, 136000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SDMMC2", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 102000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SDMMC4", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 102000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000, 204000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "XUSB_HOST", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "XUSB_DEV", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000, 112000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "XUSB_SS", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 120000, 120000, 120000, 120000, 120000, 120000, 120000, 120000, 120000, 120000, 120000, 120000, 120000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "PCIE", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 0, 0, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000, 100000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SPI1", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 12000, 35000, 50000, 50000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SPI2", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 12000, 35000, 50000, 50000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SPI3", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 12000, 35000, 50000, 50000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "SPI4", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 12000, 35000, 50000, 50000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000, 65000 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
    {
        .clock_name = "QSPI", .speedo_id = -1, .process_id = -1, .freqs_multiplier = 1000,
        .freqs = { 81600, 81600, 116600, 116600, 116600, 116600, 116600, 116600, 116600, 116600, 116600, 116600, 116600, 116600, 116600 },
        .millivolts = g_soc_millivolts, .cur_freq_index = -1, .prev_freq_index = -1, .max_pll_freq_index = DvfsTableEntryCount, .access_enabled = true,
    },
};
