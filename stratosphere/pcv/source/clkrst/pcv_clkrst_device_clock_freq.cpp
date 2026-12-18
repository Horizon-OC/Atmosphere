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

#include <stratosphere.hpp>
#include "pcv_clkrst_dvfs.hpp"
#include "pcv_clkrst_pll_source.hpp"
#include "pcv_clkrst_device_info.hpp"
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_device_clock_reg.hpp"
#include "pcv_clkrst_pll.hpp"
#include "pcv_clkrst_soc_dvfs.hpp"
#include "vapours/assert.hpp"

namespace ams::pcv::clkrst {

    namespace {

        u32 CalcDeviceClockDivider(const ClkDeviceRegInfo &info, u32 src_khz, u32 target_khz, u32 &out_div) {
            constexpr u32 InvalidFreq            = 0xFFFFFFFF;
            constexpr u32 RestrictedSrcKhz       = 408000;
            constexpr u32 RestrictedMinTargetKhz = 51001;
            constexpr u32 FractionalDivMask      = 0xFF;
            constexpr u32 UartDivMask            = 0xFFFF;

            if (src_khz == InvalidFreq) {
                return InvalidFreq;
            }

            if ((info.flags & ClkDeviceFlag_RestrictLowFreq) != 0 && src_khz != RestrictedSrcKhz && static_cast<s32>(target_khz) < static_cast<s32>(RestrictedMinTargetKhz)) {
                return InvalidFreq;
            }

            const bool is_div71     = info.div_type == ClkDivType_Fractional || info.div_type == ClkDivType_Uart || info.div_type == ClkDivType_Unk5;
            const bool is_i2c_fast  = strstr(info.name, "I2C") != nullptr && strcasecmp(info.name, "I2C_SLOW") != 0;
            const u32 div71_mask    = info.div_type == ClkDivType_Uart ? UartDivMask : FractionalDivMask;
            const u32 round_up_step = info.div_type == ClkDivType_Unk5 ? 2 : 1;

            const u32 quotient = static_cast<u32>(static_cast<s32>(src_khz) / static_cast<s32>(target_khz));
            const bool inexact = quotient != 0 && src_khz / quotient > target_khz;

            out_div = quotient;
            if (is_div71) {
                out_div = quotient != 0 ? 2 * quotient - 2 : 0;
            } else if (info.div_type == ClkDivType_Integer16 && is_i2c_fast) {
                out_div = quotient != 0 ? quotient - 1 : 0;
            }

            if (inexact && static_cast<s32>(src_khz) > static_cast<s32>(target_khz)) {
                out_div += round_up_step;
            }

            u32 freq_khz;
            switch (info.div_type) {
                case ClkDivType_Fractional:
                case ClkDivType_Uart:
                case ClkDivType_Unk5:
                    if (out_div == 1) {
                        out_div = 2;
                    }
                    freq_khz = CalcFreqFromDivider71(src_khz, out_div & div71_mask, false, true);
                    break;
                case ClkDivType_Integer16: {
                    const u32 divisor = is_i2c_fast ? out_div + 1 : out_div;
                    freq_khz = divisor != 0 ? static_cast<u32>(static_cast<float>(src_khz / divisor)) : 0;
                    break;
                }
                default:
                    freq_khz = src_khz;
                    out_div  = 1;
                    break;
            }

            if (static_cast<s32>(freq_khz) > static_cast<s32>(target_khz) && is_div71) {
                out_div += round_up_step;
                freq_khz = CalcFreqFromDivider71(src_khz, out_div & div71_mask, false, true);
            }

            const u32 max_div = info.div_mask >> info.div_shift;
            if (out_div > max_div) {
                out_div = max_div - (info.div_type == ClkDivType_Unk5 ? 1 : 0);
            }

            return freq_khz;
        }

        void GetDeviceClockStatusSet1stEnable(ClkDeviceClock &clock) {
            if (IsDeviceClockEnabled(clock.clk_enb_set_reg, clock.bank_bit)) {
                clock.touched = true;
                return;
            } else {
                SetDeviceClockEnabled(clock.name, true);
            }
        }

        bool GetBestClockSourceNDivider(const ClkDeviceRegInfo &info, u32 target_khz, u32 &mux, u32 &div) {
            constexpr u32 ParentCount = std::size(info.parent_ids);
            constexpr u32 InvalidFreq = 0xFFFFFFFF;

            const u32 initial_mux = mux;
            s32 best_diff         = std::numeric_limits<s32>::max();
            bool found            = false;

            /* Try to find the best parent. */
            const auto consider_parent = [&](u32 index) {
                const u32 src_khz = GetNodeFreq(static_cast<ClkSourceId>(info.parent_ids[index]));

                if (src_khz == 0) {
                    return;
                }

                u32 cand_div = 0;
                u32 freq_khz = src_khz;
                if (info.parent_fixed_div[index] == 0) {
                    freq_khz = CalcDeviceClockDivider(info, src_khz, target_khz, cand_div);
                }

                if (freq_khz == InvalidFreq) {
                    return;
                }

                const s32 diff = std::abs(static_cast<s32>(freq_khz) - static_cast<s32>(target_khz));
                if (diff < best_diff) {
                    best_diff = diff;
                    found     = true;
                    /* Assign the new best divider. */
                    mux       = index;
                    div       = cand_div;
                }
            };

            consider_parent(initial_mux);
            for (u32 i = 0; i < ParentCount && best_diff != 0; ++i) {
                if (i != initial_mux) {
                    consider_parent(i);
                }
            }

            return found;

        }

        bool SetDeviceClockSourceAndDivider(ClkDeviceRegInfo &info, u32 mux, u32 div) {
            constexpr u32 InvalidDivider         = 0xFFFFFFFF;

            if (div == InvalidDivider) {
                return ChangeDeviceClockSource(info, mux);
            }

            u32 cur_div;
            AMS_ABORT_UNLESS(GetDeviceClockDivider(info, cur_div));

            if (div > cur_div) {
                ChangeDeviceClockDivider(info, div);
            }

            bool result = ChangeDeviceClockSource(info, mux);

            if (div < cur_div) {
                ChangeDeviceClockDivider(info, div);
            }

            return result;
        }

    }

    u32 GetDeviceClockFreq(ClkDeviceClock &clock) {
        constexpr u32 InvalidFreq = 0xFFFFFFFF;

        if (!IsDeviceClockEnabled(clock.clk_enb_set_reg, clock.bank_bit)) {
            return InvalidFreq;
        }

        return ReadDeviceClockSource(*clock.reg_info).freq_khz;
    }

    u32 GetDeviceClockFreq(const char *name) {
        ClkDeviceClock *clock = FindDeviceClock(name);
        AMS_ABORT_UNLESS(clock != nullptr);

        return GetDeviceClockFreq(*clock);
    }

    bool SetDeviceClockFreq(ClkDeviceClock &clock, u32 freq_khz) {
        if (freq_khz == 0) {
            return false;
        }

        ClkDeviceRegInfo *info = clock.reg_info;
        if (info == nullptr) {
            return false;
        }

        /* Clamp */
        freq_khz = std::min(freq_khz, info->max_freq_khz);

        /* Handle sor clock. */
        {
            int res = SetSorClockSelect(*info, freq_khz);
            if (res == 1) {
                return true;
            } else if (res == -1) {
                return false;
            }
        }

        GetDeviceClockStatusSet1stEnable(clock);

        /* Get mux */
        u32 cur_mux;
        AMS_ABORT_UNLESS(GetDeviceClockMux(*info, cur_mux));

        /* Get the current divider */
        u32 cur_div;
        AMS_ABORT_UNLESS(GetDeviceClockDivider(*info, cur_div));

        /* Get the new, best divider */
        u32 new_mux = cur_mux;
        u32 new_div = cur_div;
        if (!GetBestClockSourceNDivider(*info, freq_khz, new_mux, new_div)) {
            return false;
        }

        /* Check if we need to apply the new divisor */
        if (cur_div == new_div && cur_mux == new_mux) {
            return true;
        }

        s32 cur_index = 0;
        s32 target_index = 0;
        /* Apply voltage when going faster. */
        if (info->dvfs != nullptr) {
            cur_index    = info->dvfs->cur_freq_index;
            target_index = FindFreqIndex(*info->dvfs, static_cast<u64>(freq_khz) * 1000);

            if (cur_index < target_index && !UpdateSocDvfs(*info->dvfs, target_index, SocDvfsMode_Update)) {
                return false;
            }
        }

        /* Actually apply the frequency */
        SetDeviceClockSourceAndDivider(*info, new_mux, new_div);

        /* Lower voltage when going to a slower clock */
        if (cur_index > target_index) {
            UpdateSocDvfs(*info->dvfs, target_index, SocDvfsMode_Update);
        }

        return true;
    }

    bool SetDeviceClockFreq(const char *name, u32 freq_khz) {
        ClkDeviceClock *clock = FindDeviceClock(name);
        AMS_ABORT_UNLESS(clock != nullptr);

        return SetDeviceClockFreq(*clock, freq_khz);
    }

}
