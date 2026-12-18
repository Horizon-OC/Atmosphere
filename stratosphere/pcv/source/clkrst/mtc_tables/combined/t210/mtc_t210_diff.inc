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

constexpr inline MtcDiffEntry T210SdevEmcDvfsTableH4gb01_204000_Diff[] = {
    { 0x04E, 0x0000000D }, { 0x068, 0x00000001 }, { 0x069, 0x80000000 }, { 0x0E6, 0x00000210 },
    { 0x133, 0x0000000D }, { 0x14D, 0x00000001 }, { 0x14E, 0x80000000 }, { 0x1CB, 0x00000200 },
    { 0x210, 0x0000000C }, { 0x2A8, 0x00000210 }, { 0x2ED, 0x00000010 }, { 0x307, 0x00000001 },
    { 0x308, 0x80000000 }, { 0x385, 0x00000210 }, { 0x48E, 0x00000005 },
};

constexpr inline MtcDiffEntry T210SdevEmcDvfsTableH4gb01_408000_Diff[] = {
    { 0x04E, 0x00000015 }, { 0x068, 0x00000001 }, { 0x069, 0x80000000 }, { 0x0E6, 0x00000210 },
    { 0x133, 0x00000015 }, { 0x14D, 0x00000001 }, { 0x14E, 0x80000000 }, { 0x1CB, 0x00000200 },
    { 0x210, 0x00000014 }, { 0x2A8, 0x00000210 }, { 0x2ED, 0x00000015 }, { 0x307, 0x00000001 },
    { 0x308, 0x80000000 }, { 0x385, 0x00000210 }, { 0x48E, 0x00000007 },
};

constexpr inline MtcDiffEntry T210SdevEmcDvfsTableH4gb01_800000_Diff[] = {
    { 0x04E, 0x00000019 }, { 0x068, 0x00000001 }, { 0x069, 0x80000000 }, { 0x0E6, 0x00000211 },
    { 0x133, 0x00000019 }, { 0x14D, 0x00000001 }, { 0x14E, 0x80000000 }, { 0x1CB, 0x00000200 },
    { 0x210, 0x00000018 }, { 0x2A8, 0x00000211 }, { 0x2ED, 0x00000019 }, { 0x307, 0x00000001 },
    { 0x308, 0x80000000 }, { 0x385, 0x00000211 }, { 0x48E, 0x00000008 }, { 0x492, 0x03040303 },
};

constexpr inline MtcDiffEntry T210SdevEmcDvfsTableH4gb01_1331200_Diff[] = {
    { 0x04E, 0x00000029 }, { 0x068, 0x00000001 }, { 0x069, 0x80000000 }, { 0x0E6, 0x00000211 },
    { 0x133, 0x00000029 }, { 0x14D, 0x00000001 }, { 0x14E, 0x80000000 }, { 0x1CB, 0x00000200 },
    { 0x210, 0x00000028 }, { 0x2A8, 0x00000211 }, { 0x2ED, 0x00000029 }, { 0x307, 0x00000001 },
    { 0x308, 0x80000000 }, { 0x385, 0x00000211 }, { 0x48E, 0x0000000C }, { 0x492, 0x04060303 },
};

constexpr inline MtcDiffEntry T210SdevEmcDvfsTableH4gb01_1600000_Diff[] = {
    { 0x04E, 0x0000002C }, { 0x068, 0x00000001 }, { 0x069, 0x80000000 }, { 0x0E6, 0x00000211 },
    { 0x133, 0x0000002C }, { 0x14D, 0x00000001 }, { 0x14E, 0x80000000 }, { 0x1CB, 0x00000200 },
    { 0x210, 0x0000002B }, { 0x2A8, 0x00000211 }, { 0x2ED, 0x0000002C }, { 0x307, 0x00000001 },
    { 0x308, 0x80000000 }, { 0x385, 0x00000211 },
};

/* These use mtc_t210.bin unmodified: T210SdevEmcDvfsTableS4gb01, T210SdevEmcDvfsTableS6gb01. */

constexpr inline MtcTableDiff T210SdevEmcDvfsTableH4gb01_Diffs[] = {
    { T210SdevEmcDvfsTableH4gb01_204000_Diff, util::size(T210SdevEmcDvfsTableH4gb01_204000_Diff) },
    { T210SdevEmcDvfsTableH4gb01_408000_Diff, util::size(T210SdevEmcDvfsTableH4gb01_408000_Diff) },
    { T210SdevEmcDvfsTableH4gb01_800000_Diff, util::size(T210SdevEmcDvfsTableH4gb01_800000_Diff) },
    { T210SdevEmcDvfsTableH4gb01_1331200_Diff, util::size(T210SdevEmcDvfsTableH4gb01_1331200_Diff) },
    { T210SdevEmcDvfsTableH4gb01_1600000_Diff, util::size(T210SdevEmcDvfsTableH4gb01_1600000_Diff) },
};
