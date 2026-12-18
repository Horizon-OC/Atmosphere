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

constexpr ClkPllCfg Pllx0CfgT210[] = {
    { 19200000, 1000000000, 52, 1, 1, 0, 0 },
    {                                      },
};

constexpr ClkPllCfg Pllc0CfgT210[] = {
    { 38400000, 510000000, 79, 3, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllc2CfgT210[] = {
    { 38400000, 510000000, 79, 3, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllc3CfgT210[] = {
    { 38400000, 510000000, 79, 3, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Plla1CfgT210[] = {
    { 38400000, 510000000, 79, 3, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg PllaCfgT210[] = {
    { 38400000, 282240000, 44, 3, 2, 0, 62259 },
    { 38400000, 368640000, 57, 3, 2, 0, 819 },
    {                                         },
};

constexpr ClkPllCfg Plld0CfgT210[] = {
    { 38400000, 594000000, 30, 1, 2, 0, 3584 },
    {                                        },
};

constexpr ClkPllCfg Plld2CfgT210[] = {
    { 38400000, 594000000, 30, 1, 2, 0, 3584 },
    {                                        },
};

constexpr ClkPllCfg PlldpCfgT210[] = {
    { 38400000, 270000000, 28, 1, 4, 0, 62464 },
    {                                         },
};

constexpr ClkPllCfg Pllc40CfgT210[] = {
    { 38400000, 998400000, 104, 4, 1, 0, 0 },
    {                                      },
};

constexpr ClkPllCfg PllmCfgT210[] = {
    { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
};

constexpr ClkPllCfg PllmbCfgT210[] = {
    { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
};

constexpr ClkPllCfg Pllp0CfgT210[] = {
    { 38400000, 408000000, 85, 8, 1, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllrefe0CfgT210[] = {
    { 38400000, 624000000, 65, 4, 1, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllu0CfgT210[] = {
    { 38400000, 240000000, 25, 2, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Plle0CfgT210[] = {
    { 38400000, 100000000, 125, 2, 24, 0, 0 },
    {                                       },
};

constexpr ClkPllCfg UtmipllCfgT210[] = {
    { 38400000, 480000000, 25, 1, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllSdm PllaSdm  = { 0x2, 0x4000000,  0x1, 0x0 };
constexpr ClkPllSdm Plld0Sdm = { 0x0, 0x10000,    0x0, 0x0 };
constexpr ClkPllSdm Plld2Sdm = { 0x1, 0x80000000, 0x3, 0x0 };
constexpr ClkPllSdm PlldpSdm = { 0x1, 0x80000000, 0x3, 0x0 };

constexpr ClkPllParam Pllx0Param    = { 2700000000, 12000000, 800000000,  12000000, 38400000, 1350000000, 2700000000, 300, 0,         0x0, Pllx0CfgT210,    2, 0x0, 0x0,        0x0, SetupPllXT210 };
constexpr ClkPllParam Pllc0Param    = { 1130000000, 12000000, 700000000,  12000000, 50000000, 600000000,  1200000000, 300, 0,         0x0, Pllc0CfgT210,    2, 0x0, 0x0,        0x0, SetupPllCnT210 };
constexpr ClkPllParam Pllc2Param    = { 1130000000, 12000000, 700000000,  12000000, 50000000, 600000000,  1200000000, 300, 0,         0x0, Pllc2CfgT210,    2, 0x0, 0x0,        0x0, SetupPllCnT210 };
constexpr ClkPllParam Pllc3Param    = { 1130000000, 12000000, 700000000,  12000000, 50000000, 600000000,  1200000000, 300, 0,         0x0, Pllc3CfgT210,    2, 0x0, 0x0,        0x0, SetupPllCnT210 };
constexpr ClkPllParam Plla1Param    = { 1130000000, 12000000, 700000000,  12000000, 50000000, 600000000,  1200000000, 300, 0,         0x0, Plla1CfgT210,    2, 0x0, 0x0,        0x0, SetupPllCnT210 };
constexpr ClkPllParam PllaParam     = { 1000000000, 12000000, 800000000,  12000000, 19200000, 500000000,  1000000000, 300, 0,         0x0, PllaCfgT210,     3, 0x2, 0x0,        0x0, SetupPllAT210 };
constexpr ClkPllParam Plld0Param    = { 1500000000, 12000000, 800000000,  12000000, 38400000, 750000000,  1500000000, 300, 0,         0x0, Plld0CfgT210,    2, 0x1, 0x0,        0x0, SetupPllDT210 };
constexpr ClkPllParam Plld2Param    = { 1130000000, 12000000, 800000000,  12000000, 38400000, 750000000,  1500000000, 300, 0,         0x0, Plld2CfgT210,    2, 0x1, 0x0,        0x0, SetupPllDssT210 };
constexpr ClkPllParam PlldpParam    = { 1130000000, 12000000, 800000000,  12000000, 38400000, 750000000,  1500000000, 300, 270000000, 0x0, PlldpCfgT210,    2, 0x1, 0x0,        0x0, SetupPllDssT210 };
constexpr ClkPllParam Pllc40Param   = { 1080000000, 9600000,  800000000,  9600000,  19200000, 500000000,  1080000000, 300, 998400000, 0x0, Pllc40CfgT210,   2, 0x0, 0x0,        0x0, SetupPllDssT210 };
constexpr ClkPllParam PllmParam     = { 1866000000, 9600000,  500000000,  9600000,  19200000, 800000000,  1866000000, 300, 0,         0x0, PllmCfgT210,     1, 0x0, 0x0,        0x0, SetupPllMT210 };
constexpr ClkPllParam PllmbParam    = { 1866000000, 9600000,  500000000,  9600000,  19200000, 800000000,  1866000000, 300, 0,         0x0, PllmbCfgT210,    1, 0x0, 0x0,        0x0, SetupPllMT210 };
constexpr ClkPllParam Pllp0Param    = { 700000000,  9600000,  800000000,  9600000,  19200000, 350000000,  700000000,  300, 408000000, 0x0, Pllp0CfgT210,    2, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllrefe0Param = { 700000000,  9600000,  800000000,  9600000,  19200000, 350000000,  700000000,  300, 624000000, 0x0, Pllrefe0CfgT210, 2, 0x0, 0x0,        0x0, SetupPllRefET210 };
constexpr ClkPllParam Pllu0Param    = { 700000000,  9600000,  800000000,  9600000,  19200000, 350000000,  700000000,  300, 240000000, 0x0, Pllu0CfgT210,    2, 0x0, 0x0,        0x0, SetupPllUT210 };
constexpr ClkPllParam Plle0Param    = { 100000000,  12000000, 800000000,  12000000, 38400000, 1600000000, 2500000000, 300, 100000000, 0x0, Plle0CfgT210,    2, 0x0, 0x23010021, 0x0, nullptr };
constexpr ClkPllParam UtmipllParam  = { 500000000,  12000000, 1000000000, 12000000, 38400000, 500000000,  1000000000, 300, 480000000, 0x0, UtmipllCfgT210,  2, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam PllGpuParam   = { 921600000,  0,        0,          0,        0,        0,          0,          0,   0,         0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllc1Param    = { 1130000000, 0,        0,          0,        0,        0,          0,          0,   0,         0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllc43Param   = { 1080000000, 0,        0,          0,        0,        0,          0,          0,   0,         0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllp3Param    = { 700000000,  0,        0,          0,        0,        0,          0,          0,   102000000, 0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllp4Param    = { 700000000,  0,        0,          0,        0,        0,          0,          0,   102000000, 0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllp5Param    = { 700000000,  0,        0,          0,        0,        0,          0,          0,   204000000, 0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Plla0Param    = { 1000000000, 0,        0,          0,        0,        0,          0,          0,   0,         0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllrefe1Param = { 700000000,  0,        0,          0,        0,        0,          0,          0,   0,         0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllu1Param    = { 700000000,  0,        0,          0,        0,        0,          0,          0,   48000000,  0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllu2Param    = { 700000000,  0,        0,          0,        0,        0,          0,          0,   60000000,  0x0, nullptr,         0, 0x0, 0x0,        0x0, nullptr };

constexpr ClkPllInfo PllInfoTableT210[] = {
    { "PLLX0",    ClkPllType_Pll,    224,  228,  0,    0, PllInfoFlag_PllX,                            31, 30, 29, 27, {}, 0,  20, 0x1F00000,  8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllx0Param),    {  228, 1296, 1300, 1304, 1520, 1524, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLC0",    ClkPllType_Pll,    128,  136,  0,    0, PllInfoFlag_PllC,                            31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc0Param),    {  136,  140, 1488, 1492,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLC2",    ClkPllType_Pll,    1256, 1260, 0,    0, PllInfoFlag_PllC2,                           31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc2Param),    { 1260, 1264, 1268, 1272,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLC3",    ClkPllType_Pll,    1276, 1280, 0,    0, PllInfoFlag_PllC3,                           31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc3Param),    { 1280, 1284, 1288, 1292,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLA1",    ClkPllType_Pll,    1700, 1704, 0,    0, PllInfoFlag_PllA1,                           31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Plla1Param),    { 1704, 1708, 1712, 1716,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLA",     ClkPllType_Pll,    176,  188,  0,    0, PllInfoFlag_PllA,                            31, 30, 29, 27, {}, 0,  20, 0x1F00000,  8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllaParam),     {  188,  184, 1496,    0,    0,    0, }, 0, false, {}, std::addressof(PllaSdm),   0, false, {}, },
    { "PLLD0",    ClkPllType_Pll,    208,  220,  0,    0, PllInfoFlag_PllD,                            31, 30, 29, 27, {}, 0,  20, 0x700000,   11, 0x7F800, 0, 0xFF, 0, 21, 0, 0,  0x0,        0,  0,  std::addressof(Plld0Param),    {  220,  216,    0,    0,    0,    0, }, 0, false, {}, std::addressof(Plld0Sdm),  0, false, {}, },
    { "PLLD2",    ClkPllType_Pll,    1208, 1212, 0,    0, PllInfoFlag_PllD2,                           31, 30, 29, 27, {}, 0,  19, 0xF80000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Plld2Param),    { 1212, 1392, 1396, 1400,    0,    0, }, 0, false, {}, std::addressof(Plld2Sdm),  0, false, {}, },
    { "PLLDP",    ClkPllType_Pll,    1424, 1428, 0,    0, PllInfoFlag_PllDP,                           31, 30, 29, 27, {}, 0,  19, 0xF80000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PlldpParam),    { 1428, 1432, 1436, 1440,    0,    0, }, 0, false, {}, std::addressof(PlldpSdm),  0, false, {}, },
    { "PLLC40",   ClkPllType_Pll,    1444, 1448, 0,    0, PllInfoFlag_PllC4,                           31, 30, 29, 27, {}, 0,  19, 0xF80000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc40Param),   { 1448,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLM",     ClkPllType_Pll,    144,  156,  0,    0, PllInfoFlag_PllM,                            31, 30, 29, 27, {}, 0,  20, 0x1F00000,  8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllmParam),     {  156,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLMB",    ClkPllType_Pll,    1512, 1516, 0,    0, PllInfoFlag_PllMB,                           0,  30, 0,  27, {}, 0,  20, 0x1F00000,  8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllmbParam),    { 1516,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLP0",    ClkPllType_Pll,    160,  172,  0,    0, PllInfoFlag_PllP,                            31, 30, 29, 27, {}, 28, 20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllp0Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLREFE0", ClkPllType_Pll,    1220, 1224, 0,    0, PllInfoFlag_PllRefE,                         31, 30, 29, 27, {}, 0,  16, 0x1F0000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllrefe0Param), { 1224,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLU0",    ClkPllType_Pll,    192,  204,  0,    0, PllInfoFlag_PllU,                            31, 30, 29, 27, {}, 24, 16, 0x1F0000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllu0Param),    {  204,  200,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLE0",    ClkPllType_Pll,    232,  236,  0,    0, PllInfoFlag_PllE,                            0,  31, 0,  11, {}, 0,  24, 0x1F000000, 8,  0xFF00,  0, 0xFF, 0, 0,  9, 0,  0x0,        0,  0,  std::addressof(Plle0Param),    {  236,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "UTMIPLL",  ClkPllType_Pll,    0,    0,    0,    0, PllInfoFlag_UtmiPll,                         0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 0,  0x0,        0,  0,  std::addressof(UtmipllParam),  {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "GPU",      ClkPllType_Pll,    0,    0,    0,    0, PllInfoFlag_Gpu,                             0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllGpuParam),   {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLC1",    ClkPllType_PllOut, 0,    0,    132,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllC1,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllc1Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLC43",   ClkPllType_PllOut, 0,    0,    1508, 0, PllInfoFlag_OutRatio | PllInfoFlag_PllC43,   0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllc43Param),   {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLP3",    ClkPllType_PllOut, 0,    0,    168,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllP3,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllp3Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLP4",    ClkPllType_PllOut, 0,    0,    168,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllP4,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 24, 0xFF000000, 17, 16, std::addressof(Pllp4Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLP5",    ClkPllType_PllOut, 0,    0,    1660, 0, PllInfoFlag_OutRatio | PllInfoFlag_PllP5,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 24, 0xFF000000, 17, 16, std::addressof(Pllp5Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLA0",    ClkPllType_PllOut, 0,    0,    180,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllA0,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Plla0Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLREFE1", ClkPllType_PllOut, 0,    0,    1228, 0, PllInfoFlag_OutRatio | PllInfoFlag_PllRefE1, 0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllrefe1Param), {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLU1",    ClkPllType_PllOut, 0,    0,    196,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllU1,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllu1Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
    { "PLLU2",    ClkPllType_PllOut, 0,    0,    196,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllU2,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 24, 0xFF000000, 17, 16, std::addressof(Pllu2Param),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                   0, false, {}, },
};

constexpr ClkPllCfg Pllx0CfgT210B01[] = {
    { 38400000, 1000000000, 104, 2, 2, 0, 0 },
    {                                       },
};

constexpr ClkPllCfg Pllc0CfgT210B01[] = {
    { 38400000, 510000000, 53, 2, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllc2CfgT210B01[] = {
    { 38400000, 510000000, 53, 2, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllc3CfgT210B01[] = {
    { 38400000, 510000000, 53, 2, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Plla1CfgT210B01[] = {
    { 38400000, 510000000, 53, 2, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg PllaCfgT210B01[] = {
    { 38400000, 282240000, 29, 2, 2, 0, 64716 },
    { 38400000, 368640000, 38, 2, 2, 0, 64716 },
    {                                         },
};

constexpr ClkPllCfg Plld0CfgT210B01[] = {
    { 38400000, 594000000, 30, 1, 2, 0, 3584 },
    {                                        },
};

constexpr ClkPllCfg Plld2CfgT210B01[] = {
    { 38400000, 594000000, 30, 1, 2, 0, 3584 },
    {                                        },
};

constexpr ClkPllCfg PlldpCfgT210B01[] = {
    { 38400000, 270000000, 42, 1, 6, 0, 62976 },
    {                                         },
};

constexpr ClkPllCfg Pllc40CfgT210B01[] = {
    { 38400000, 998400000, 52, 2, 1, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg PllmCfgT210B01[] = {
    { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
};

constexpr ClkPllCfg PllmbCfgT210B01[] = {
    { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
};

constexpr ClkPllCfg Pllp0CfgT210B01[] = {
    { 38400000, 408000000, 85, 8, 1, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllrefe0CfgT210B01[] = {
    { 38400000, 624000000, 65, 4, 1, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Pllu0CfgT210B01[] = {
    { 38400000, 240000000, 25, 2, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllCfg Plle0CfgT210B01[] = {
    { 38400000, 100000000, 125, 2, 24, 0, 0 },
    {                                       },
};

constexpr ClkPllCfg UtmipllCfgT210B01[] = {
    { 38400000, 480000000, 25, 1, 2, 0, 0 },
    {                                     },
};

constexpr ClkPllSdm PllaSdmT210B01  = { 0x2, 0x4000000,  0x1, 0x0 };
constexpr ClkPllSdm Plld0SdmT210B01 = { 0x0, 0x10000,    0x0, 0x0 };
constexpr ClkPllSdm Plld2SdmT210B01 = { 0x1, 0x80000000, 0x3, 0x0 };
constexpr ClkPllSdm PlldpSdmT210B01 = { 0x1, 0x80000000, 0x3, 0x0 };
constexpr ClkPllSdm PllmSdmT210B01  = { 0x1, 0x80000000, 0x3, 0x0 };
constexpr ClkPllSdm PllmbSdmT210B01 = { 0x1, 0x80000000, 0x3, 0x0 };

constexpr ClkPllParam Pllx0ParamT210B01    = { 3000000000, 13500000, 800000000, 13500000, 38400000, 1300000000, 3000000000, 300, 0,         0x0, Pllx0CfgT210B01,    2, 0x2, 0x0,        0x0, SetupPllXT210B01 };
constexpr ClkPllParam Pllc0ParamT210B01    = { 1200000000, 19200000, 700000000, 19200000, 38400000, 600000000,  1200000000, 300, 0,         0x0, Pllc0CfgT210B01,    2, 0x2, 0x0,        0x0, SetupPllCnT210B01 };
constexpr ClkPllParam Pllc2ParamT210B01    = { 1200000000, 19200000, 700000000, 19200000, 38400000, 600000000,  1200000000, 300, 0,         0x0, Pllc2CfgT210B01,    2, 0x2, 0x0,        0x0, SetupPllCnT210B01 };
constexpr ClkPllParam Pllc3ParamT210B01    = { 1200000000, 19200000, 700000000, 19200000, 38400000, 600000000,  1200000000, 300, 0,         0x0, Pllc3CfgT210B01,    2, 0x2, 0x0,        0x0, SetupPllCnT210B01 };
constexpr ClkPllParam Plla1ParamT210B01    = { 1200000000, 19200000, 700000000, 19200000, 38400000, 600000000,  1200000000, 300, 0,         0x0, Plla1CfgT210B01,    2, 0x2, 0x0,        0x0, SetupPllCnT210B01 };
constexpr ClkPllParam PllaParamT210B01     = { 1000000000, 12000000, 800000000, 12000000, 38400000, 500000000,  1000000000, 300, 0,         0x0, PllaCfgT210B01,     3, 0x2, 0x0,        0x0, SetupPllAT210B01 };
constexpr ClkPllParam Plld0ParamT210B01    = { 1620000000, 13500000, 800000000, 13500000, 38400000, 800000000,  1620000000, 300, 0,         0x0, Plld0CfgT210B01,    2, 0x1, 0x0,        0x0, SetupPllDT210B01 };
constexpr ClkPllParam Plld2ParamT210B01    = { 1500000000, 13500000, 800000000, 13500000, 38400000, 780000000,  1620000000, 300, 0,         0x0, Plld2CfgT210B01,    2, 0x1, 0x0,        0x0, SetupPllDssT210B01 };
constexpr ClkPllParam PlldpParamT210B01    = { 1500000000, 13500000, 800000000, 13500000, 38400000, 780000000,  1620000000, 300, 270000000, 0x0, PlldpCfgT210B01,    2, 0x0, 0x0,        0x0, SetupPllDssT210B01 };
constexpr ClkPllParam Pllc40ParamT210B01   = { 1000000000, 12000000, 800000000, 12000000, 38400000, 500000000,  1000000000, 300, 998400000, 0x0, Pllc40CfgT210B01,   2, 0x0, 0x0,        0x0, SetupPllDssT210B01 };
constexpr ClkPllParam PllmParamT210B01     = { 2133000000, 19200000, 800000000, 19200000, 38400000, 1050000000, 2133000000, 300, 0,         0x0, PllmCfgT210B01,     1, 0x0, 0x0,        0x0, SetupPllMT210B01 };
constexpr ClkPllParam PllmbParamT210B01    = { 2133000000, 19200000, 800000000, 19200000, 38400000, 1050000000, 2133000000, 300, 0,         0x0, PllmbCfgT210B01,    1, 0x0, 0x0,        0x0, SetupPllMT210B01 };
constexpr ClkPllParam Pllp0ParamT210B01    = { 700000000,  9600000,  800000000, 9600000,  19200000, 350000000,  700000000,  300, 408000000, 0x0, Pllp0CfgT210B01,    2, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllrefe0ParamT210B01 = { 700000000,  9600000,  800000000, 9600000,  19200000, 350000000,  700000000,  300, 624000000, 0x0, Pllrefe0CfgT210B01, 2, 0x0, 0x0,        0x0, SetupPllRefET210B01 };
constexpr ClkPllParam Pllu0ParamT210B01    = { 700000000,  9600000,  800000000, 9600000,  19200000, 350000000,  700000000,  300, 240000000, 0x0, Pllu0CfgT210B01,    2, 0x0, 0x0,        0x0, SetupPllUT210B01 };
constexpr ClkPllParam Plle0ParamT210B01    = { 100000000,  19200000, 800000000, 19200000, 38400000, 1250000000, 2500000000, 300, 100000000, 0x0, Plle0CfgT210B01,    2, 0x0, 0x20010025, 0x0, nullptr };
constexpr ClkPllParam UtmipllParamT210B01  = { 500000000,  12000000, 800000000, 12000000, 38400000, 500000000,  1000000000, 300, 480000000, 0x0, UtmipllCfgT210B01,  2, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam PllGpuParamT210B01   = { 1300000000, 0,        0,         0,        0,        0,          0,          0,   0,         0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllc1ParamT210B01    = { 1500000000, 0,        0,         0,        0,        0,          0,          0,   0,         0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllc43ParamT210B01   = { 1000000000, 0,        0,         0,        0,        0,          0,          0,   0,         0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllp3ParamT210B01    = { 700000000,  0,        0,         0,        0,        0,          0,          0,   102000000, 0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllp4ParamT210B01    = { 700000000,  0,        0,         0,        0,        0,          0,          0,   102000000, 0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllp5ParamT210B01    = { 700000000,  0,        0,         0,        0,        0,          0,          0,   204000000, 0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Plla0ParamT210B01    = { 1000000000, 0,        0,         0,        0,        0,          0,          0,   0,         0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllrefe1ParamT210B01 = { 700000000,  0,        0,         0,        0,        0,          0,          0,   0,         0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllu1ParamT210B01    = { 700000000,  0,        0,         0,        0,        0,          0,          0,   48000000,  0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };
constexpr ClkPllParam Pllu2ParamT210B01    = { 700000000,  0,        0,         0,        0,        0,          0,          0,   60000000,  0x0, nullptr,            0, 0x0, 0x0,        0x0, nullptr };

constexpr ClkPllInfo PllInfoTableT210B01[] = {
    { "PLLX0",    ClkPllType_Pll,    224,  228,  0,    0, PllInfoFlag_PllX,                            31, 30, 29, 27, {}, 0,  20, 0x1F00000,  8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllx0ParamT210B01),    {  228, 1296, 1300, 1304, 1520, 1524, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLC0",    ClkPllType_Pll,    128,  136,  0,    0, PllInfoFlag_PllC,                            31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc0ParamT210B01),    {  136,  140, 1488, 1492,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLC2",    ClkPllType_Pll,    1256, 1260, 0,    0, PllInfoFlag_PllC2,                           31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc2ParamT210B01),    { 1260, 1264, 1268, 1272,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLC3",    ClkPllType_Pll,    1276, 1280, 0,    0, PllInfoFlag_PllC3,                           31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc3ParamT210B01),    { 1280, 1284, 1288, 1292,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLA1",    ClkPllType_Pll,    1700, 1704, 0,    0, PllInfoFlag_PllA1,                           31, 30, 29, 26, {}, 0,  20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Plla1ParamT210B01),    { 1704, 1708, 1712, 1716,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLA",     ClkPllType_Pll,    176,  188,  0,    0, PllInfoFlag_PllA,                            31, 30, 29, 27, {}, 0,  20, 0x1F00000,  8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllaParamT210B01),     {  188,  184, 1496,    0,    0,    0, }, 0, false, {}, std::addressof(PllaSdmT210B01),   0, false, {}, },
    { "PLLD0",    ClkPllType_Pll,    208,  220,  0,    0, PllInfoFlag_PllD,                            31, 30, 29, 27, {}, 0,  20, 0x700000,   11, 0x7F800, 0, 0xFF, 0, 21, 0, 0,  0x0,        0,  0,  std::addressof(Plld0ParamT210B01),    {  220,  216,    0,    0,    0,    0, }, 0, false, {}, std::addressof(Plld0SdmT210B01),  0, false, {}, },
    { "PLLD2",    ClkPllType_Pll,    1208, 1212, 0,    0, PllInfoFlag_PllD2,                           31, 30, 29, 27, {}, 0,  19, 0xF80000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Plld2ParamT210B01),    { 1212, 1392, 1396, 1400,    0,    0, }, 0, false, {}, std::addressof(Plld2SdmT210B01),  0, false, {}, },
    { "PLLDP",    ClkPllType_Pll,    1424, 1428, 0,    0, PllInfoFlag_PllDP,                           31, 30, 29, 27, {}, 0,  19, 0xF80000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PlldpParamT210B01),    { 1428, 1432, 1436, 1440,    0,    0, }, 0, false, {}, std::addressof(PlldpSdmT210B01),  0, false, {}, },
    { "PLLC40",   ClkPllType_Pll,    1444, 1448, 0,    0, PllInfoFlag_PllC4,                           31, 30, 29, 27, {}, 0,  19, 0xF80000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllc40ParamT210B01),   { 1448,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLM",     ClkPllType_Pll,    144,  156,  0,    0, PllInfoFlag_PllM,                            31, 30, 29, 27, {}, 0,  20, 0x100000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllmParamT210B01),     {  156, 1908, 1912, 1916,    0,    0, }, 0, false, {}, std::addressof(PllmSdmT210B01),   0, false, {}, },
    { "PLLMB",    ClkPllType_Pll,    1512, 1516, 0,    0, PllInfoFlag_PllMB,                           0,  30, 0,  27, {}, 0,  20, 0x100000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllmbParamT210B01),    { 1516, 1920, 1924, 1928,    0,    0, }, 0, false, {}, std::addressof(PllmbSdmT210B01),  0, false, {}, },
    { "PLLP0",    ClkPllType_Pll,    160,  172,  0,    0, PllInfoFlag_PllP,                            31, 30, 29, 27, {}, 28, 20, 0x1F00000,  10, 0x3FC00, 0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllp0ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLREFE0", ClkPllType_Pll,    1220, 1224, 0,    0, PllInfoFlag_PllRefE,                         31, 30, 29, 27, {}, 0,  16, 0x1F0000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllrefe0ParamT210B01), { 1224,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLU0",    ClkPllType_Pll,    192,  204,  0,    0, PllInfoFlag_PllU,                            31, 30, 29, 27, {}, 24, 16, 0x1F0000,   8,  0xFF00,  0, 0xFF, 0, 0,  0, 0,  0x0,        0,  0,  std::addressof(Pllu0ParamT210B01),    {  204,  200,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLE0",    ClkPllType_Pll,    232,  236,  0,    0, PllInfoFlag_PllE,                            0,  31, 0,  11, {}, 0,  24, 0x1F000000, 8,  0xFF00,  0, 0xFF, 0, 0,  9, 0,  0x0,        0,  0,  std::addressof(Plle0ParamT210B01),    {  236,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "UTMIPLL",  ClkPllType_Pll,    0,    0,    0,    0, PllInfoFlag_UtmiPll,                         0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 0,  0x0,        0,  0,  std::addressof(UtmipllParamT210B01),  {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "GPU",      ClkPllType_Pll,    0,    0,    0,    0, PllInfoFlag_Gpu,                             0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 0,  0x0,        0,  0,  std::addressof(PllGpuParamT210B01),   {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLC1",    ClkPllType_PllOut, 0,    0,    132,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllC1,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllc1ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLC43",   ClkPllType_PllOut, 0,    0,    1508, 0, PllInfoFlag_OutRatio | PllInfoFlag_PllC43,   0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllc43ParamT210B01),   {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLP3",    ClkPllType_PllOut, 0,    0,    168,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllP3,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllp3ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLP4",    ClkPllType_PllOut, 0,    0,    168,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllP4,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 24, 0xFF000000, 17, 16, std::addressof(Pllp4ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLP5",    ClkPllType_PllOut, 0,    0,    1660, 0, PllInfoFlag_OutRatio | PllInfoFlag_PllP5,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 24, 0xFF000000, 17, 16, std::addressof(Pllp5ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLA0",    ClkPllType_PllOut, 0,    0,    180,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllA0,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Plla0ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLREFE1", ClkPllType_PllOut, 0,    0,    1228, 0, PllInfoFlag_OutRatio | PllInfoFlag_PllRefE1, 0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllrefe1ParamT210B01), {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLU1",    ClkPllType_PllOut, 0,    0,    196,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllU1,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 8,  0xFF00,     1,  0,  std::addressof(Pllu1ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
    { "PLLU2",    ClkPllType_PllOut, 0,    0,    196,  0, PllInfoFlag_OutRatio | PllInfoFlag_PllU2,    0,  0,  0,  0,  {}, 0,  0,  0x0,        0,  0x0,     0, 0x0,  0, 0,  0, 24, 0xFF000000, 17, 16, std::addressof(Pllu2ParamT210B01),    {    0,    0,    0,    0,    0,    0, }, 0, false, {}, nullptr,                          0, false, {}, },
};
