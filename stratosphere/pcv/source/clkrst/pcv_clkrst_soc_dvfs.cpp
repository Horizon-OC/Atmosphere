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

#include "pcv_clkrst_soc_dvfs.hpp"
#include "pcv_clkrst_cvb.hpp"
#include "pcv_clkrst_dvfs.hpp"
#include "pcv_clkrst_dvfs_rail.hpp"
#include "pcv_clkrst_dvfs_thermal.hpp"
#include "pcv_clkrst_pmu.hpp"
#include "../pcv_hardware_type.hpp"
#include "vapours/assert.hpp"
#include <stratosphere.hpp>

namespace ams::pcv::clkrst {

    namespace {

        DvfsThermalLimit g_erista_soc_thermal_limits[] = {
            { 950, 1132,     0, },
            { 850, 1132, 15000, },
        };

        DvfsThermalLimit g_mariko_soc_thermal_limits[] = {
            { 800, 1120,     0, },
            { 637, 1120, 20000, },
        };
        static_assert(std::size(g_erista_soc_thermal_limits) == std::size(g_mariko_soc_thermal_limits), "Soc dvfs thermal limit size definition");
        constexpr s32 SocThermalLimitCount = std::size(g_mariko_soc_thermal_limits);

        constinit s32 g_erista_soc_millivolts[DvfsTableEntryCount] = {
            800,  825,  850,  875,  900,  925,  950, 975, 1000, 1025, 1050, 1062, 1075, 1100, 1125,
        };

        constinit s32 g_mariko_soc_millivolts[DvfsTableEntryCount] = {
            637,  650,  675,  700,  725,  750,  775,  800,  825,  850,  875,  900,  925,  950,  975, 1000, 1025, 1050,
        };

        s32 g_soc_millivolts[DvfsTableEntryCount];

        #include "pcv_clkrst_soc_dvfs_table_data.inc"

        s32 g_soc_vmax = 0;

        u32 g_soc_process_id;
        size_t g_soc_dvfs_size = 0;

        Dvfs *g_soc_dvfs                       = nullptr;
        DvfsThermalLimit *g_soc_thermal_limits = nullptr;

        u32 GetSocBinningData(u32 soc_speedo, bool is_mariko) {
            u32 nominal_mv = 0;
            if (is_mariko) {
                if (soc_speedo >= 1709) {
                    /* we're cooking. */
                    nominal_mv       = 1000;
                    g_soc_process_id = 2;
                } else if (soc_speedo >= 1598) {
                    nominal_mv       = 1025;
                    g_soc_process_id = 1;
                } else {
                    /* slowos */
                    nominal_mv       = 1050;
                    g_soc_process_id = 0;
                }
            } else {
                /* erista */
                if (soc_speedo >= 2073) {
                    /* I've never seen an erista with an soc speedo this high^^, crazy */
                    nominal_mv       = 1000;
                    g_soc_process_id = 2;
                } else if (soc_speedo >= 1950) {
                    nominal_mv       = 1075;
                    g_soc_process_id = 1;
                } else {
                    nominal_mv       = 1125;
                    g_soc_process_id = 0;
                }
            }

            return nominal_mv;
        }

        void SetDvfsData(bool is_mariko, DvfsRail &soc_rail) {
            if (is_mariko) {
                g_soc_dvfs           = g_mariko_soc_dvfs_table;
                g_soc_thermal_limits = g_mariko_soc_thermal_limits;
                g_soc_dvfs_size      = std::size(g_mariko_soc_dvfs_table);
            } else {
                g_soc_dvfs           = g_erista_soc_dvfs_table;
                g_soc_thermal_limits = g_erista_soc_thermal_limits;
                g_soc_dvfs_size      = std::size(g_erista_soc_dvfs_table);
            }

            /* Copy the voltage tables and set vmax. */
            const s32 *millivolts = is_mariko ? g_mariko_soc_millivolts : g_erista_soc_millivolts;
            for (size_t i = 0; i < DvfsTableEntryCount; ++i) {
                g_soc_millivolts[i] = millivolts[i];
                g_soc_vmax          = std::max(g_soc_vmax, millivolts[i]);
            }

            /* Set min and max millivolts */
            soc_rail.min_millivolts = util::DivideUp(soc_rail.alignment.offset_uv, 1000);
            soc_rail.max_millivolts = soc_rail.max_microvolts / 1000;
        }

        void AssertLimits(u32 nominal_mv, DvfsRail &soc_rail) {
            /* Ensure the voltage is exact and in our boundaries. */
            const s32 nominal_uv = nominal_mv * 1000;
            AMS_ABORT_UNLESS(nominal_uv >= soc_rail.alignment.offset_uv);
            AMS_ABORT_UNLESS(nominal_uv <= soc_rail.max_microvolts);
            AMS_ABORT_UNLESS(IsVoltageAligned(nominal_mv, soc_rail.alignment));
        }

        s32 FindNominalIndex(s32 nominal_mv) {
            s32 nominal_index = -1;
            for (size_t i = 0; i < DvfsTableEntryCount; ++i) {
                if (g_soc_millivolts[i] == nominal_mv) {
                    nominal_index = i;
                    break;
                }
            }

            return nominal_index;
        }

        bool IsCorrectBoard(bool is_dp, bool is_hdmi, FormFactor form_factor) {
            if (is_dp) {
                /* standard uses display port. */
                return form_factor == FormFactor_Standard;
            }

            if (is_hdmi) {
                /* Copper and calcio use hdmi. */
                return form_factor == FormFactor_Console;
            }

            return true;
        }

        void FillFrequencyTable(Dvfs &dvfs, DvfsRail &rail, s32 nominal_index) {
            dvfs.freqs[0] *= dvfs.freqs_multiplier;
            for (s32 i = 1; i <= nominal_index; ++i) {
                dvfs.freqs[i] *= dvfs.freqs_multiplier;

                /* Fill empty tables  */
                if (dvfs.freqs[i] == 0 && i >= 2) {
                    dvfs.freqs[i] = dvfs.freqs[i - 1];
                } else {
                    /* Ensure frequencies always ascend */
                    AMS_ABORT_UNLESS(dvfs.freqs[i] >= dvfs.freqs[i - 1]);
                }
            }

            dvfs.num_freqs = nominal_index + 1;
            dvfs.rail      = std::addressof(rail);
        }

        void SetupSocDvfsTable(s32 nominal_index, DvfsRail &rail) {
            const auto form_factor = GetBoardInfo().form_factor;

            for (size_t i = 0; i < g_soc_dvfs_size; ++i) {
                Dvfs &dvfs = g_soc_dvfs[i];

                const bool is_dp   = strcasecmp(dvfs.clock_name, "SOR1_DP") == 0;
                const bool is_hdmi = strcasecmp(dvfs.clock_name, "SOR1_HDMI") == 0;

                /* Ensure the id matches. */
                const bool correct_bin   = dvfs.process_id == -1 || dvfs.process_id == static_cast<s32>(g_soc_process_id);
                const bool correct_board = IsCorrectBoard(is_dp, is_hdmi, form_factor);

                /* If anything is incorrect, disable it. */
                if (!correct_board || !correct_bin) {
                    dvfs.is_unused = true;
                    continue;
                }

                /* Set the name that we use. */
                if (is_dp || is_hdmi) {
                    dvfs.clock_name = "SOR1";
                }

                FillFrequencyTable(dvfs, rail, nominal_index);
            }
        }

        bool ValidateBootVoltage(DvfsRail &rail) {
            u32 boot_uv = T21xGetVoltage(rail.type);
            if (boot_uv) {
                 rail.millivolts = boot_uv / 1000;

                 if (rail.millivolts < rail.nominal_millivolts) {
                     /* The voltage is too low, try to correct it. */
                     SetDvfsVoltage(std::addressof(rail), rail.nominal_millivolts);
                }
            } else {
                return false;
            }

            return true;
        }

        void InitializeSocThermalLimits(DvfsRail &rail) {
            if (!DvfsRailInitThermalLimits(g_soc_thermal_limits, SocThermalLimitCount, g_soc_millivolts[0], g_soc_vmax, rail.alignment)) {
                return;
            }

            /* Validate the thermal limits. */
            for (s32 i = 0; i < SocThermalLimitCount; ++i) {
                if (g_soc_thermal_limits[i].max_millivolts < rail.nominal_millivolts) {
                    return;
                }
            }

            /* Attach the thermal limits */
            rail.thermal_limits      = g_soc_thermal_limits;
            rail.thermal_limit_count = SocThermalLimitCount;
        }

        s32 GetMaxSocMillivolts() {
            s32 mv = g_soc_millivolts[0];

            for (size_t i = 0; i < g_soc_dvfs_size; ++i) {
                const auto &entry = g_soc_dvfs[i];
                if (entry.is_unused || entry.cur_freq_index < 0) {
                    continue;
                }

                s32 idx = std::max(entry.cur_freq_index, entry.min_voltage_freq_index);
                mv      = std::max(mv, entry.millivolts[idx]);
            }

            return mv;
        }

        bool UpdateSocVoltage(DvfsRail *rail, s32 target_mv) {
            if (rail->thermal_limits != nullptr && rail->new_thermal_index < rail->thermal_limit_count) {
                target_mv = std::max(target_mv, rail->thermal_limits[rail->new_thermal_index].min_millivolts);
            }

            return SetDvfsVoltage(rail, target_mv);
        }

    }

    u32 GetProcessId() {
        return g_soc_process_id;
    }

    Dvfs *GetSocDvfs(const char *clock_name) {
        AMS_ABORT_UNLESS(clock_name != nullptr);

        if (g_soc_dvfs_size == 1) {
            return nullptr;
        }

        for (size_t i = 0; i < g_soc_dvfs_size; ++i) {
            if (strcasecmp(g_soc_dvfs[i].clock_name, clock_name) == 0) {
                return std::addressof(g_soc_dvfs[i]);
            }
        }

        return nullptr;
    }

    bool UpdateSocDvfs(Dvfs &dvfs, s32 freq_index, SocDvfsMode mode) {
        AMS_ABORT_UNLESS(static_cast<size_t>(freq_index) < dvfs.num_freqs);

        switch (mode) {
            case SocDvfsMode_Init: {
                dvfs.cur_freq_index = freq_index;
                return true;
            }
            case SocDvfsMode_Update: {
                if (dvfs.cur_freq_index < 0) {
                    return false;
                }

                const auto *millivolts = dvfs.millivolts;
                s32 current_freq_index = dvfs.cur_freq_index;
                if (current_freq_index == freq_index) {
                    return true;
                }

                dvfs.prev_freq_index = current_freq_index;
                dvfs.cur_freq_index  = freq_index;

                if (millivolts[freq_index] == millivolts[current_freq_index]) {
                    return true;
                }

                auto *rail                    = dvfs.rail;
                const bool rail_in_transition = (rail->millivolts != rail->new_millivolts);
                s32 target_mv                 = millivolts[std::max(current_freq_index, dvfs.min_voltage_freq_index)];

                if (rail_in_transition || target_mv < rail->millivolts) {
                    target_mv = GetMaxSocMillivolts();
                }

                return UpdateSocVoltage(rail, target_mv);
            }
            case SocDvfsMode_Recompute: {
                auto *rail = dvfs.rail;

                s32 target_mv = GetMaxSocMillivolts();

                return UpdateSocVoltage(rail, target_mv);
            }
            AMS_UNREACHABLE_DEFAULT_CASE();
        }
    }

    void InitializeSocDvfs(u32 soc_speedo, bool is_mariko, DvfsRail &soc_rail) {
        u32 nominal_mv = GetSocBinningData(soc_speedo, is_mariko);

        SetDvfsData(is_mariko, soc_rail);
        AssertLimits(nominal_mv, soc_rail);
        soc_rail.nominal_millivolts = nominal_mv;

        s32 nominal_index = FindNominalIndex(nominal_mv);
        AMS_ABORT_UNLESS(nominal_index != -1);

        SetupSocDvfsTable(nominal_index, soc_rail);
        if (!ValidateBootVoltage(soc_rail)) {
            return;
        }

        InitializeSocThermalLimits(soc_rail);
    }

}
