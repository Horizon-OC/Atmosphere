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
#include "vapours/defines.hpp"
#include <stratosphere.hpp>

namespace ams::pcv::clkrst {

    namespace mariko {

        struct EmcDvfsTimingTable;

    }

    struct ClkPllCfg {
        u32 inHz;
        u32 outHz;
        u32 n;
        u32 m;
        u32 p;
        u32 unk14;
        u32 sdm;
    };
    static_assert(sizeof(ClkPllCfg) == 0x1C);

    struct ClkPllInfo;

    struct ClkPllParam {
        u32 max_freq;
        u32 input_min_hz;
        u32 input_max_hz;
        u32 cf_min_hz;
        u32 cf_max_hz;
        u32 vco_min_hz;
        u32 vco_max_hz;
        u32 lock_delay;
        u32 fixed_rate;
        u32 unk_24;
        const ClkPllCfg *cfg;
        u32 cfg_count;
        u32 ref_div;
        u32 misc_init;
        u32 unk_3c;
        void (*setup_fn)(const ClkPllInfo &info);
    };
    static_assert(sizeof(ClkPllParam) == 0x48);

    enum ClkPllType : u32 {
        ClkPllType_Pll    = 0,
        ClkPllType_PllOut = 1,
    };

    enum PllInfoFlag : u32 {
        PllInfoFlag_PllC      = BIT(0),
        PllInfoFlag_PllC2     = BIT(1),
        PllInfoFlag_PllC3     = BIT(2),
        PllInfoFlag_PllM      = BIT(3),
        PllInfoFlag_PllP      = BIT(4),
        PllInfoFlag_PllA      = BIT(5),
        PllInfoFlag_PllD      = BIT(6),
        PllInfoFlag_PllD2     = BIT(7),
        PllInfoFlag_PllX      = BIT(8),
        PllInfoFlag_PllU      = BIT(9),
        PllInfoFlag_PllRefE   = BIT(10),
        PllInfoFlag_PllE      = BIT(11),
        PllInfoFlag_PllDP     = BIT(12),
        PllInfoFlag_PllC4     = BIT(13),
        PllInfoFlag_FixedRate = BIT(14),
        PllInfoFlag_PllA1     = BIT(15),
        PllInfoFlag_OutRatio  = BIT(17),
        PllInfoFlag_PllMB     = BIT(19),
        PllInfoFlag_Gpu       = BIT(20),
        PllInfoFlag_UtmiPll   = BIT(21),

        PllInfoFlag_PllC1     = BIT(0),
        PllInfoFlag_PllP3     = BIT(4),
        PllInfoFlag_PllP4     = BIT(5),
        PllInfoFlag_PllA0     = BIT(6),
        PllInfoFlag_PllP5     = BIT(7),
        PllInfoFlag_PllC43    = BIT(8),
        PllInfoFlag_PllU1     = BIT(9),
        PllInfoFlag_PllU2     = BIT(10),
        PllInfoFlag_PllRefE1  = BIT(11),
    };

    enum PllConfigFlag : u32 {
        PllConfigFlag_PllDDsiEnable         = BIT(2),
        PllConfigFlag_PllDDsiDisable        = BIT(3),
        PllConfigFlag_IgnoreEnabledChildren = BIT(10),
        PllConfigFlag_PllEHwControl         = BIT(30),
    };

    struct ClkPllSdm {
        u32 en_reg_idx;
        u32 en_mask;
        u32 sdm_reg_idx;
        u32 sdm_shift;
    };
    static_assert(sizeof(ClkPllSdm) == 0x10);

    struct ClkPllInfo {
        const char *name;
        ClkPllType type;
        u32 base_reg;
        u32 misc_reg;
        u32 out_reg;
        u32 unk_18;
        u32 flags;
        u32 bypass_bit;
        u32 enable_bit;
        u32 ref_dis_bit;
        u32 lock_bit;
        u8  unk_30[0x18];
        u32 override_bit;
        u32 p_div_shift;
        u32 p_div_mask;
        u32 n_div_shift;
        u32 n_div_mask;
        u32 m_div_shift;
        u32 m_div_mask;
        u32 unk_64;
        u32 unk_68;
        u32 unk_6C;
        u32 ratio_shift;
        u32 ratio_mask;
        u32 out_clken_bit;
        u32 out_rstn_bit;
        const ClkPllParam *param;
        u32 misc_regs[6];
        u32 unk_a0;
        bool setup_done;
        u8  pad_a5[3];
        const ClkPllSdm *sdm;
        u32 ref_khz;
        bool node_reloaded;
        u8  pad_b5[3];
    };
    static_assert(sizeof(ClkPllInfo) == 0xB8);

    inline bool IsValidPllType(ClkPllType type) {
        return (type == ClkPllType_Pll) || (type == ClkPllType_PllOut);
    }

    void InitializePll(bool is_mariko);

    const ClkPllInfo *GetPllInfoTable();

    u32 GetPllPDivider(size_t p);

    u32 CalcFreqFromDivider71(u32 in_khz, u32 div, bool bypass, bool enable);
    u32 CalcFreqShift(u32 in_khz, u32 shift, bool bypass, bool enable);
    u32 CommonDivMN32(u32 in_khz, u32 m, u32 n, bool bypass, bool enable);

    u32 CalcPllFreq(size_t pll_index, u32 ref_khz, u32 m, u32 n, u32 p, bool bypass, bool enable, bool shift_pdiv);
    u32 ReadPllFreq(size_t pll_index, u32 ref_khz, bool use_bypass, bool shift_pdiv);
    void ConfigurePllOut(const ClkPllInfo &info, u32 ratio);

    bool SetPllClockSrcFreq(size_t pll_index, u32 freq_khz, u32 flags);
    void DisablePllX();
    void DisableMemoryPll(size_t pll_index);
    bool IsPllmReprogramRequired(u32 next_rate_khz, u32 next_clk_src, u32 prev_rate_khz, u32 prev_clk_src);
    u32 ProgramPllm(u32 next_rate_khz, u32 next_clk_src, bool is_pllmb);
    u32 ProgramPllm(u32 next_rate_khz, u32 next_clk_src, u32 ret_clk_src, bool is_pllmb, const mariko::EmcDvfsTimingTable &timing);
    bool GetNSetPllConfigParam(const ClkPllInfo &info, u32 ref_khz, u32 target_khz, u32 flags);

}
