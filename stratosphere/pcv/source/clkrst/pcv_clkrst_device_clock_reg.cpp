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

#include <memory>
#include <stratosphere.hpp>
#include "pcv_clkrst_car.hpp"
#include "pcv_clkrst_pll_source.hpp"
#include "pcv_clkrst_device_info.hpp"
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_device_clock_reg.hpp"
#include "pcv_clkrst_pll.hpp"
#include "vapours/assert.hpp"
#include "vapours/reg.hpp"
#include "vapours/svc/svc_definitions.hpp"

namespace ams::pcv::clkrst {

    namespace {

        constexpr u32 SorClkSel0        = BIT(14);
        constexpr u32 SorClkSel1        = BIT(15);
        constexpr u32 SorSafeClkMask    = SorClkSel0 | SorClkSel1;
        constinit u32 g_sor_dp_link_khz = 540000;

        constexpr u32 ClkSourceDivSelectBit = BIT(24);

        DeviceClockSource ReadSorClockSource(u32 clk_source_reg) {
            const u32 sor_reg = ReadCarReg(clk_source_reg);

            /* Check if it's using the safe clock */
            if ((sor_reg & SorSafeClkMask) == 0) {
                return { ClkSourceId_PllPaux, 0.0f, GetNodeFreq(ClkSourceId_PllPaux) };
            }

            /* Check if it uses brick output */
            if ((sor_reg & SorClkSel0) != 0) {
                g_sor_dp_link_khz = 540000;

                const double dp_khz = GetNodeFreq(ClkSourceId_PllDP);
                return { ClkSourceId_PllDP, static_cast<float>(dp_khz / g_sor_dp_link_khz), g_sor_dp_link_khz };
            }

            return { ClkSourceId_Invalid, 0.0f, 0 };
        }

        inline u32 ReadMux(const ClkDeviceRegInfo &info, u32 clk_source_value) {
            return (clk_source_value & info.mux_mask) >> info.mux_shift;
        }

        inline u32 ReadDivider(const ClkDeviceRegInfo &info, u32 clk_source_value) {
            if ((info.flags & ClkDeviceFlag_Uart) != 0 && (clk_source_value & ClkSourceDivSelectBit) == 0) {
                return 0;
            }

            if (info.div_shift == ClkRegNone || info.div_mask == ClkRegNone) {
                return 1;
            }

            return (clk_source_value & info.div_mask) >> info.div_shift;
        }

        void ReadDeviceClockSourceAndDivider(const ClkDeviceRegInfo &info, DeviceClockSource &source, u32 &div) {
            u32 mux = 0;
            div     = 0;

            if (info.clk_source_reg != ClkRegNone) {
                const u32 reg = ReadCarReg(info.clk_source_reg);

                mux = ReadMux(info, reg);
                div = ReadDivider(info, reg);
            }

            source.source_id = static_cast<ClkSourceId>(info.parent_ids[mux]);
            source.divider   = 0.0f;
            source.freq_khz  = GetNodeFreq(source.source_id);
        }

        void ApplyDeviceClockDivider(const ClkDeviceRegInfo &info, u32 div, DeviceClockSource &source) {
            constexpr u32 FractionalDivMask = 0xFF;
            constexpr u32 UartDivMask       = 0xFFFF;

            switch (info.div_type) {
                case ClkDivType_Fractional:
                case ClkDivType_Unk5:
                case ClkDivType_Uart: {
                    const u32 value = div & (info.div_type == ClkDivType_Uart ? UartDivMask : FractionalDivMask);
                    source.divider = static_cast<float>(value + 2) * 0.5f;
                    source.freq_khz = CalcFreqFromDivider71(source.freq_khz, value, false, true);
                    break;
                }
                case ClkDivType_Integer16: {
                    ++div;
                    source.divider  = static_cast<float>(div);
                    source.freq_khz = CommonDivMN32(source.freq_khz, 1, div, false, true);
                    break;
                }
                default:
                    break;
            }
        }

    }

    bool IsDeviceClockEnabled(u32 en_reg, u32 bank_bit) {
        if (en_reg == ClkRegNone) {
            return true;
        }

        return ((ReadCarReg(en_reg) >> bank_bit) & 1) != 0;
    }

    bool GetDeviceClockMux(const ClkDeviceRegInfo &info, u32 &out_mux) {
        if (!IsDeviceClockEnabled(info.clk_enb_set_reg, info.bank_bit)) {
            return false;
        }

        if (info.clk_source_reg == ClkRegNone) {
            out_mux = 0;
            return true;
        }

        out_mux = ReadMux(info, ReadCarReg(info.clk_source_reg));
        return true;
    }

    bool GetDeviceClockDivider(const ClkDeviceRegInfo &info, u32 &out_div) {
        if (!IsDeviceClockEnabled(info.clk_enb_set_reg, info.bank_bit)) {
            return false;
        }

        if (info.clk_source_reg == ClkRegNone) {
            out_div = 0;
            return true;
        }

        out_div = ReadDivider(info, ReadCarReg(info.clk_source_reg));
        return true;
    }

    bool ChangeDeviceClockSource(const ClkDeviceRegInfo &info, u32 mux) {
        constexpr u32 ParentCount = 8;

        if (!IsDeviceClockEnabled(info.clk_enb_set_reg, info.bank_bit)) {
            return false;
        }

        if (info.clk_source_reg == ClkRegNone) {
            return mux == 0;
        }

        const u32 reg     = ReadCarReg(info.clk_source_reg);
        const u32 cur_mux = ReadMux(info, reg);
        AMS_ABORT_UNLESS(cur_mux < ParentCount && mux < ParentCount);

        if (cur_mux == mux) {
            return true;
        }

        const bool is_sor_source = info.flags == 0x10 && ReadSorClockSource(info.clk_source_reg).source_id != ClkSourceId_Invalid;
        if (!is_sor_source) {
            SetDeviceClockSource(info, static_cast<ClkSourceId>(info.parent_ids[mux]));
        }

        WriteClkReg(info.clk_source_reg, (reg & ~info.mux_mask) | ((mux << info.mux_shift) & info.mux_mask));
        return true;
    }

    bool ChangeDeviceClockDivider(const ClkDeviceRegInfo &info, u32 div) {
        if (!IsDeviceClockEnabled(info.clk_enb_set_reg, info.bank_bit)) {
            return false;
        }

        if (info.clk_source_reg == ClkRegNone) {
            return div == 0;
        }

        if (info.div_mask == ClkRegNone && info.div_shift == ClkRegNone) {
            return true;
        }

        u32 reg = ReadCarReg(info.clk_source_reg);

        if ((info.flags & ClkDeviceFlag_Uart) != 0) {
            if (div == 1) {
                return false;
            }

            if (div != 0) {
                reg |= ClkSourceDivSelectBit;
            } else {
                reg &= ~ClkSourceDivSelectBit;
            }
        }

        AMS_ABORT_UNLESS(div <= (info.div_mask >> info.div_shift));

        WriteClkReg(info.clk_source_reg, (reg & ~info.div_mask) | ((div << info.div_shift) & info.div_mask));
        return true;
    }

    DeviceClockSource ReadDeviceClockSource(const ClkDeviceRegInfo &info) {
        /* TODO: Figure out what these flags are, 0x10 is only set on sor1 and 0x20 is never set. */
        if (info.flags == 0x10 || info.flags == 0x20) {
            const DeviceClockSource sor_source = ReadSorClockSource(info.clk_source_reg);
            if (sor_source.source_id != ClkSourceId_Invalid) {
                return sor_source;
            }
        }

        DeviceClockSource source;
        u32 div;
        ReadDeviceClockSourceAndDivider(info, source, div);
        if (static_cast<s32>(source.freq_khz) == -1) {
            return source;
        }

        ApplyDeviceClockDivider(info, div, source);

        return source;
    }

    int SetSorClockSelect(ClkDeviceRegInfo &info, u32 freq_khz) {
        if (info.flags != 0x10 && info.flags != 0x20) {
            return 0;
        }

        if (IsDeviceClockEnabled(info.clk_enb_set_reg, info.bank_bit)) {
            return -1;
        }

        u32 reg = ReadCarReg(info.clk_source_reg);
        reg &= ~SorSafeClkMask;

        int ret_value;
        /* TODO figure out what these return values are. */
        if (freq_khz == 24000) {
            ret_value = 1;
        } else if (freq_khz >= 1000) {
            reg      |= SorClkSel1;
            ret_value = 0;
        } else {
            reg              |= SorClkSel0;
            g_sor_dp_link_khz = freq_khz;
            ret_value         = 1;
        }

        WriteClkReg(info.clk_source_reg, reg);

        return ret_value;
    }

    bool EnterMcClientHotReset(u32 mc_client_id) {
        constexpr u32 ClientsPerRegister = 32;
        constexpr u32 PollIterations     = 100000;
        constexpr u32 PollIntervalUs     = 10;
        constexpr u32 StableStatusReads  = 6;
        constexpr u32 SettleUs           = 2;

        const bool use_upper_register = mc_client_id >= ClientsPerRegister;
        const u32 ctrl_reg            = use_upper_register ? MC_CLIENT_HOTRESET_CTRL_1   : MC_CLIENT_HOTRESET_CTRL;
        const u32 status_reg          = use_upper_register ? MC_CLIENT_HOTRESET_STATUS_1 : MC_CLIENT_HOTRESET_STATUS;
        const u32 client_bit          = 1u << (mc_client_id % ClientsPerRegister);

        /* Write to the control register. */
        u32 ctrl;
        R_DISCARD(svc::ReadWriteRegister(std::addressof(ctrl), ctrl_reg, 0, 0));
        if ((ctrl & client_bit) != 0) {
            return true;
        }

        /* Set the client value. */
        ctrl |= client_bit;

        R_DISCARD(svc::ReadWriteRegister(std::addressof(ctrl), ctrl_reg, ctrl, ~0));
        R_DISCARD(svc::ReadWriteRegister(std::addressof(ctrl), ctrl_reg, ctrl, 0));

        /* Ensure it is stable. */
        for (u32 i = 0; i < PollIterations; ++i) {
            SleepUs(PollIntervalUs);

            u32 status;
            R_DISCARD(svc::ReadWriteRegister(std::addressof(status), status_reg, 0, 0));
            bool stable      = (status & client_bit) != 0;
            for (u32 read = 1; stable && read < StableStatusReads; ++read) {
                u32 stable_val;
                R_DISCARD(svc::ReadWriteRegister(std::addressof(stable_val), status_reg, 0, 0));

                stable = stable_val == status;
            }

            if (stable) {
                SleepUs(SettleUs);
                return true;
            }
        }

        return false;
    }

    void ExitMcClientHotReset(u32 mc_client_id) {
        constexpr u32 ClientsPerRegister = 32;
        const bool use_upper_register = mc_client_id >= ClientsPerRegister;
        const u32 ctrl_reg            = use_upper_register ? MC_CLIENT_HOTRESET_CTRL_1   : MC_CLIENT_HOTRESET_CTRL;

        u32 reg;
        R_DISCARD(svc::ReadWriteRegister(std::addressof(reg), ctrl_reg, 0, 0));
        reg &= ~(1 << mc_client_id);
        R_DISCARD(svc::ReadWriteRegister(std::addressof(reg), ctrl_reg, reg, ~0));
        R_DISCARD(svc::ReadWriteRegister(std::addressof(reg), ctrl_reg, 0, 0));
    }

}
