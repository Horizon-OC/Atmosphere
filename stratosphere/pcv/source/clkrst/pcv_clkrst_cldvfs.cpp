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
#include "pcv_clkrst_cldvfs.hpp"
#include "pcv_clkrst_car.hpp"
#include "pcv_clkrst_cvb.hpp"
#include "pcv_clkrst_device_clock.hpp"
#include "pcv_clkrst_dvfs.hpp"
#include "pcv_clkrst_dvfs_rail.hpp"
#include "pcv_clkrst_pll.hpp"
#include "pcv_clkrst_settings.hpp"
#include "../pcv_i2c.hpp"

namespace ams::pcv::clkrst {

    namespace {

        struct ClDvfsRequest {
            u8 freq;
            u8 scale;
            u8 output;
            u8 cap;
            u64 rate;
        };

        enum ClDvfsMode : u32 {
            ClDvfsMode_Uninitialized = 0,
            ClDvfsMode_Disabled      = 1,
            ClDvfsMode_OpenLoop      = 2,
            ClDvfsMode_ClosedLoop    = 3,
        };

        enum ClDvfsCtrl : u32 {
            ClDvfsCtrl_Disable          = 0,
            ClDvfsCtrl_EnableOpenLoop   = 1,
            ClDvfsCtrl_EnableClosedLoop = 2,
        };

        enum ClDvfsTuneState : u32 {
            ClDvfsTuneState_Low         = 0,
            ClDvfsTuneState_HighPending = 1,
            ClDvfsTuneState_High        = 2,
        };

        struct ClDvfs {
            volatile uintptr_t cldvfs_base;
            volatile uintptr_t car_base;
            volatile uintptr_t apb_base;
            ClDvfsPlatformData *cldvfs_data;
            Dvfs *dvfs;
            u64 ref_rate;
            u64 i2c_rate;
            u8 freq_lut_index[DvfsTableEntryCount];
            ClDvfsVoltageRegMap *voltage_lut[MaxLutSize];
            u8 num_voltages;
            u8 safe_output;
            u8 tune_high_out_start;
            u64 tune_high_dvco_rate_min;
            u64 tune_high_out_start_rate; /* Tbreak. */
            u64 tune_high_dvco_rate_floors[10];
            u8 minimax_output;
            u8 thermal_cap_outputs[10];
            u8 thermal_floor_outputs[10];
            u8 pad_1f5[3];
            u64 dvco_rate_floors[10];
            u64 dvco_rate_min;
            s32 lut_min_millivolts;
            s32 lut_max_millivolts;
            bool limits_locked;
            u8 pad_259[3];
            u8 lut_min;
            u8 lut_max;
            u8 force_out_min;
            u32 thermal_floor_idx;
            u32 unk_264;
            ClDvfsRequest last_request;
            ClDvfsTuneState tune_state;
            ClDvfsMode mode;
            bool calibration_pending;
            u32 unk_284;
            u64 calibration_interval_ms;
            u64 last_calibration_time_ms;
            u64 calibration_rate_min;
            u64 calibration_rate_max;
        };

        ClDvfs g_cldvfs;

        /* CL-Dvfs flags */
        constexpr u32 ClDvfsFlagI2cWaitQuiet          = BIT(0);
        constexpr u32 ClDvfsFlagMonitorNewBitUnusable = BIT(2);
        constexpr u32 ClDvfsFlagUseOutputCfgRegister  = BIT(1);
        constexpr u32 ClDvfsFlagHasIdleOverride       = BIT(3);
        constexpr u32 ClDvfsFlagDeferForceCalibrate   = BIT(4);
        constexpr u32 ClDvfsFlagScaleInOpenLoop       = BIT(5);
        constexpr u32 ClDvfsFlagCalibrateForceVmin    = BIT(6);
        constexpr u32 ClDvfsFlagIgnoreRequestCap      = BIT(7);

        /* Output config values. */
        constexpr u32 ClDvfsOutputCfgSafeShift = 24;
        constexpr u32 ClDvfsOutputCfgMaxShift  = 16;
        constexpr u32 ClDvfsOutputCfgMinShift  = 8;
        constexpr u32 ClDvfsOutputCfgMaxMask   = 0x3F << ClDvfsOutputCfgMaxShift;
        constexpr u32 ClDvfsOutputCfgMinMask   = 0x3F << ClDvfsOutputCfgMinShift;
        constexpr u32 ClDvfsOutputCfgI2cEnable = BIT(30);

        /* CC4 shift. */
        constexpr u32 Cc4HvcForceValShift = 2;
        constexpr u32 Cc4HvcCtrlModeMask  = 0x3;
        constexpr u32 Cc4HvcForceEnable   = BIT(8);

        /* I2c constants. */
        constexpr u32 ClDvfsI2cStatusReqPending = BIT(0);
        constexpr u32 ClDvfsI2cLastOutputShift  = 1;
        constexpr u32 ClDvfsI2cLastOutputMask   = 0x3F;

        /* pwm constants */
        constexpr u32 PinmuxTristate            = BIT(4);

        /* freq scale constants */
        constexpr u32 FreqReqFreqMax     = 0x7F;
        constexpr u32 FreqReqFreqMask    = 0x7F;
        constexpr u32 FreqReqValid       = BIT(7);
        constexpr u32 FreqReqScaleShift  = 8;
        constexpr u32 FreqReqScaleMask   = 0xFF << FreqReqScaleShift;
        constexpr u32 FreqReqScaleMax    = 256;
        constexpr u32 FreqReqForceShift  = 16;
        constexpr u32 FreqReqForceMask   = 0xFFF << FreqReqForceShift;
        constexpr u32 FreqReqForceEnable = BIT(28);

        /* Force output values */
        constexpr u32 OutputForceValueMask = 0x3F;
        constexpr u32 OutputForceEnable    = BIT(6);

        enum ClDvfsMonitorCtrl : u32 {
            ClDvfsMonitorCtrl_Disable     = 0,
            ClDvfsMonitorCtrl_CycleInt    = 1,
            ClDvfsMonitorCtrl_ProTerm     = 2,
            ClDvfsMonitorCtrl_IntTerm     = 3,
            ClDvfsMonitorCtrl_OutputInt   = 4,
            ClDvfsMonitorCtrl_OutputValue = 5,
            ClDvfsMonitorCtrl_Freq        = 6,
        };

        ClDvfsVoltageRegMap g_cldvfs_vdd_map[256];

        bool g_cldvfs_enabled = false;

        void QueryMemoryMappings() {
            constexpr dd::PhysicalAddress CarBase    = 0x60006000;
            constexpr dd::PhysicalAddress ApbBase    = 0x70000000;
            constexpr dd::PhysicalAddress ClDvfsBase = 0x70110000;

            constexpr size_t CarSize                 = 0x1000;
            constexpr size_t ApbSize                 = 0x4000;
            constexpr size_t ClDvfsSize              = 0x400;

            uintptr_t car_address = dd::QueryIoMapping(CarBase, CarSize);
            AMS_ABORT_UNLESS(car_address != 0);

            uintptr_t apb_address = dd::QueryIoMapping(ApbBase, ApbSize);
            AMS_ABORT_UNLESS(apb_address != 0);

            uintptr_t cldvfs_address = dd::QueryIoMapping(ClDvfsBase, ClDvfsSize);
            AMS_ABORT_UNLESS(cldvfs_address != 0);

            g_cldvfs.car_base    = car_address;
            g_cldvfs.apb_base    = apb_address;
            g_cldvfs.cldvfs_base = cldvfs_address;
        }

        void SetFlags() {
            g_cldvfs.cldvfs_data->flags |= ClDvfsFlagUseOutputCfgRegister | ClDvfsFlagHasIdleOverride | ClDvfsFlagScaleInOpenLoop | ClDvfsFlagCalibrateForceVmin;
        }

        void FlushClDvfsWrites() {
            AMS_UNUSED(reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_CTRL));
            __asm__ __volatile__("dsb st" ::: "memory");
        }

        void FlushClDvfsI2cWrites() {
            AMS_UNUSED(reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_I2C_CFG));
            __asm__ __volatile__("dsb st" ::: "memory");
        }

        bool IsI2cRequestPending() {
            return (reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_I2C_STATUS) & ClDvfsI2cStatusReqPending) != 0;
        }

        bool IsI2cRequestPending(u32 status) {
            return (status & ClDvfsI2cStatusReqPending) != 0;
        }

        u32 GetI2cLastOutputValue() {
            return (reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_I2C_STATUS) >> ClDvfsI2cLastOutputShift) & ClDvfsI2cLastOutputMask;
        }

        u32 GetI2cLastOutputValue(u32 status) {
            return (status >> ClDvfsI2cLastOutputShift) & ClDvfsI2cLastOutputMask;
        }

        void SetMonitorCtrl(ClDvfsMonitorCtrl ctrl) {
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_MONITOR_CTRL, ctrl);
            FlushClDvfsWrites();
        }

        void SwitchMonitorCtrl(ClDvfsMonitorCtrl ctrl) {
            SetMonitorCtrl(ctrl);
            constexpr u32 MonitorSwitchDelayUs = 1;
            SleepUs(MonitorSwitchDelayUs);
        }

        constexpr u32 MonitorDataValueMask = 0xFFFF;
        constexpr u32 MonitorDataNew       = BIT(16);

        u32 ReadMonitorData() {
            return reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_MONITOR_DATA);
        }

        void WaitForNewMonitorData(u32 &data) {
            ReadMonitorData();

            if ((g_cldvfs.cldvfs_data->flags & ClDvfsFlagMonitorNewBitUnusable) == 0) {
                do {
                    data = ReadMonitorData();
                } while ((data & MonitorDataNew) == 0 && g_cldvfs.mode > ClDvfsMode_Disabled);
            }
        }

        bool FilterMonitorData(u32 &data) {
            constexpr s32 MaxDelta = 2;

            const u32 value = ReadMonitorData() & MonitorDataValueMask;
            data &= MonitorDataValueMask;
            if (std::abs(static_cast<s32>(data - value)) <= MaxDelta) {
                return true;
            }

            data = ReadMonitorData() & MonitorDataValueMask;
            return std::abs(static_cast<s32>(data - value)) <= MaxDelta;
        }

        u64 GetSamplePeriodUs() {
            constexpr u64 MicroSecondsPerSecond = 1'000'000;
            return util::DivideUp(MicroSecondsPerSecond, g_cldvfs.cldvfs_data->cfg_param->sample_rate);
        }

        bool IsOutputAtTarget(u8 target_output) {
            const auto &data = *g_cldvfs.cldvfs_data;

            if (data.use_i2c) {
                const u32 status = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_I2C_STATUS);
                /* we have a pending request. */
                if (IsI2cRequestPending(status)) {
                    return false;
                }

                /* The last request is our target output. */
                return GetI2cLastOutputValue(status) == target_output;
            }

            if ((data.flags & ClDvfsFlagCalibrateForceVmin) != 0) {
                return true;
            }

            /* Pwm uses monitor. */
            SwitchMonitorCtrl(ClDvfsMonitorCtrl_OutputValue);
            u32 output = ReadMonitorData();
            return FilterMonitorData(output) && output == target_output;
        }

        bool TryGetCalibrationSample(u32 &monitor_data, u8 output_min) {
            const auto &data = *g_cldvfs.cldvfs_data;

            /* We switch to monitoring frequency */
            SwitchMonitorCtrl(ClDvfsMonitorCtrl_Freq);

            if ((data.flags & ClDvfsFlagMonitorNewBitUnusable) != 0) {
                /* We can't trust the new bit */
                constexpr u32 NewDataMarginUs = 10;
                SleepUs(GetSamplePeriodUs() + NewDataMarginUs);
            }

            monitor_data = 0;
            WaitForNewMonitorData(monitor_data);
            WaitForNewMonitorData(monitor_data);

            /* Ensure monitor readings are stable */
            if (!FilterMonitorData(monitor_data)) {
                return false;
            }

            /* ensure our output meets our target */
            if (!IsOutputAtTarget(output_min)) {
                return false;
            }

            /* Readings while the last min output is also the last request force output may be slightly off */
            /* Rejecting it can slightly overestimate the min dvco rate, accepting it may underestimate it. */
            const bool defer_at_force_value = (data.flags & ClDvfsFlagDeferForceCalibrate) != 0;
            if (defer_at_force_value && output_min == g_cldvfs.last_request.output) {
                return false;
            }

            return true;
        }

        void SetMapValues(Dvfs &dvfs) {
            const u32 map_size = (dvfs.rail->max_microvolts - dvfs.rail->alignment.offset_uv) / dvfs.rail->alignment.step_uv;
            AMS_ABORT_UNLESS(map_size <= std::size(g_cldvfs_vdd_map));

            g_cldvfs.cldvfs_data->vdd_map_size = map_size;
            /* Produce the entire voltage scale from vmin to vmax. */
            for (u32 i = 0; i < map_size; ++i) {
                g_cldvfs_vdd_map[i].reg_value  = g_cldvfs.cldvfs_data->reg_value_fixed_bits | i;
                g_cldvfs_vdd_map[i].microvolts = GetVoltageFromVoltCode(i, dvfs.rail->alignment);
            }
        }

        const ClDvfsVoltageRegMap *FindVddMapEntry(s32 millivolts) {
            for (u32 i = 0; i < g_cldvfs.cldvfs_data->vdd_map_size; ++i) {
                const auto &entry = g_cldvfs.cldvfs_data->vdd_map[i];
                const s32 entry_mv = entry.microvolts / 1000;
                if (millivolts <= entry_mv) {
                    return millivolts == entry_mv ? std::addressof(entry) : nullptr;
                }
            }
            return nullptr;
        }

        ClDvfsVoltageRegMap *FindVddMapCeilEntry(s32 millivolts) {
            const auto &data = *g_cldvfs.cldvfs_data;
            for (u32 i = 0; i < data.vdd_map_size; ++i) {
                if (millivolts <= static_cast<s32>(data.vdd_map[i].microvolts / 1000)) {
                    return std::addressof(data.vdd_map[i]);
                }
            }
            return nullptr;
        }

        bool InitMaps() {
            /* Ensure we don't exceed table max. */
            if (g_cldvfs.dvfs->num_freqs > DvfsTableEntryCount) {
                return false;
            }

            const s32 *millivolts = g_cldvfs.dvfs->dfll_millivolts;

            /* ensure we're not below vmin. */
            s32 mv = g_cldvfs.dvfs->dfll_data.min_millivolts;
            if (mv > millivolts[0]) {
                return false;
            }

            const s32 max_mv = millivolts[g_cldvfs.dvfs->num_freqs - 1];
            u32 num_voltages = 0;

            const auto append = [&](ClDvfsVoltageRegMap *entry) {
                if (num_voltages == 0 || g_cldvfs.voltage_lut[num_voltages - 1] != entry) {
                    g_cldvfs.voltage_lut[num_voltages++] = entry;
                }
            };

            /* Interpolate next voltag step. */
            const auto next_step = [&]() {
                return std::max<s32>(1, (max_mv - mv) / static_cast<s32>(MaxLutSize - num_voltages));
            };

            /* Get the minimum entry. */
            auto *min_entry = FindVddMapCeilEntry(mv);
            /* If no entry was found or the lowest entry mismatches vmin, we can't continue. */
            if (min_entry == nullptr || mv != static_cast<s32>(min_entry->microvolts / 1000)) {
                g_cldvfs.voltage_lut[0] = nullptr;
                return false;
            }
            append(min_entry);

            /* Fill the table. */
            u32 i = 0;
            for (; i < g_cldvfs.dvfs->num_freqs; ++i) {
                const s32 target_mv = millivolts[i];

                /* Interpolate the map entries as much as we can. */
                for (mv += next_step(); mv < target_mv; mv += next_step()) {
                    auto *entry = FindVddMapCeilEntry(mv);
                    if (entry == nullptr) {
                        return false;
                    }
                    append(entry);
                }

                /* Cap it if needed. */
                mv = (num_voltages == MaxLutSize - 1) ? max_mv : target_mv;

                /* Append the voltage. */
                auto *entry = FindVddMapCeilEntry(mv);
                if (entry == nullptr || mv != static_cast<s32>(entry->microvolts / 1000)) {
                    return false;
                }
                append(entry);

                g_cldvfs.freq_lut_index[i] = g_cldvfs.cldvfs_data->use_i2c ? num_voltages - 1 : entry->reg_value;

                /* We exceed vmax. */
                if (mv >= max_mv) {
                    break;
                }
            }

            g_cldvfs.num_voltages = num_voltages;

            for (size_t j = i + 1; j < g_cldvfs.dvfs->num_freqs; ++j) {
                g_cldvfs.freq_lut_index[j] = g_cldvfs.freq_lut_index[i];
            }

            return true;
        }

        u8 GetOutput(u32 index) {
            return g_cldvfs.cldvfs_data->use_i2c ? index : g_cldvfs.voltage_lut[index]->reg_value;
        }

        u8 GetOutputMin() {
            u8 output = GetOutput(0);
            if (static_cast<s32>(g_cldvfs.thermal_floor_idx) < g_cldvfs.dvfs->rail->thermal_limit_count) {
                output = g_cldvfs.thermal_floor_outputs[g_cldvfs.thermal_floor_idx];
            }

            u8 tune_min;
            if (g_cldvfs.tune_state != ClDvfsTuneState_Low) {
                tune_min = g_cldvfs.tune_high_out_start;
            } else {
                tune_min = GetOutput(0);
            }

            return std::max(output, tune_min);
        }

        u8 GetOutputMax() {
            if (static_cast<s32>(g_cldvfs.thermal_floor_idx) < g_cldvfs.dvfs->rail->thermal_limit_count) {
                return g_cldvfs.thermal_cap_outputs[g_cldvfs.thermal_floor_idx];
            }

            return GetOutput(g_cldvfs.num_voltages - 1);
        }

        void EnableOutput() {
            const auto &data = *g_cldvfs.cldvfs_data;

            if (data.use_i2c) {
                reg::SetBits(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, ClDvfsOutputCfgI2cEnable);
                FlushClDvfsI2cWrites();
            } else {
                reg::ClearBits(g_cldvfs.apb_base + data.pwm.pinmux_offset, PinmuxTristate);
                AMS_UNUSED(reg::Read(g_cldvfs.apb_base + data.pwm.pinmux_offset));
            }
        }

        void SetForceOutputMin(u8 output_min, u8 bottom, u8 top) {
            const auto &data    = *g_cldvfs.cldvfs_data;

            /* Find the minimum force output voltage. */
            /* We start at the bottom. */
            u8 force_out_min = bottom;
            /* If we have a guard band configured, we need to adjust the force output further. */
            /* For us this is not the case.  */
            if (data.pmu_undershoot_gb_mv != 0) {
                /* Select the minimum entry from te voltage lut or the vdd map. */
                const auto &min_entry = data.use_i2c ? *g_cldvfs.voltage_lut[output_min] : data.vdd_map[output_min];
                /* Our target force output is the minimum + the compensation. */
                const s32 target_mv   = min_entry.microvolts / 1000 + data.pmu_undershoot_gb_mv;

                /* Find a voltage that satisfies our requirement. */
                force_out_min = top;
                for (u32 i = 0; i < g_cldvfs.num_voltages; ++i) {
                    if (g_cldvfs.voltage_lut[i]->microvolts / 1000 >= target_mv) {
                        force_out_min = GetOutput(i);
                        break;
                    }
                }

                /* We need to be above safe output. */
                if (force_out_min == g_cldvfs.safe_output) {
                    ++force_out_min;
                }
            }

            g_cldvfs.force_out_min = force_out_min;
        }

        void WriteVoltageLut() {
            constexpr u32 I2cDisableSettleUs = 2;

            const u32 output_cfg        = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG);
            /* If the flag is set and i2c is already running, we have to pause the output first. */
            const bool pause_i2c_output = (g_cldvfs.cldvfs_data->flags & ClDvfsFlagI2cWaitQuiet) == 0 && (output_cfg & ClDvfsOutputCfgI2cEnable) != 0;

            /* Disable i2c output before writing if required. */
            if (pause_i2c_output) {
                reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, output_cfg & ~ClDvfsOutputCfgI2cEnable);
                FlushClDvfsI2cWrites();
                SleepUs(I2cDisableSettleUs);
            }

            /* Write the lut table, clamping outputs to min and max.. */
            for (u32 i = 0; i < g_cldvfs.num_voltages; ++i) {
                const u32 output = std::clamp<u32>(i, g_cldvfs.lut_min, g_cldvfs.lut_max);
                reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_LUT + i * sizeof(u32), g_cldvfs.voltage_lut[output]->reg_value);
            }
            FlushClDvfsI2cWrites();

            if (pause_i2c_output) {
                /* Enable the output again. */
                reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, output_cfg);
                FlushClDvfsI2cWrites();
            }
        }

        void SetLutVoltageBounds(const ClDvfsPlatformData &data, u8 output_min, u8 output_max) {
            /* Ensure thermal limits are always set even if we don't use the output register. */
            g_cldvfs.lut_min = output_min;
            g_cldvfs.lut_max = output_max;

            /* Set min and max millivolts */
            const auto *entries_min = data.use_i2c ? g_cldvfs.voltage_lut[output_min] : std::addressof(data.vdd_map[output_min]);
            const auto *entries_max = data.use_i2c ? g_cldvfs.voltage_lut[output_max] : std::addressof(data.vdd_map[output_max]);

            g_cldvfs.lut_min_millivolts = entries_min->microvolts / 1000;
            g_cldvfs.lut_max_millivolts = entries_max->microvolts / 1000;
        }

        void SetOutputLimits(u8 out_min, u8 out_max) {
            if (g_cldvfs.limits_locked) {
                return;
            }

            if (g_cldvfs.lut_min == out_min && g_cldvfs.lut_max == out_max) {
                return;
            }

            const auto &data = *g_cldvfs.cldvfs_data;
            SetLutVoltageBounds(data, out_min, out_max);

            /* Update output register if we use it. */
            if ((data.flags & ClDvfsFlagUseOutputCfgRegister) != 0) {
                u32 output_cfg = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG);
                output_cfg &= ~(ClDvfsOutputCfgMaxMask | ClDvfsOutputCfgMinMask);
                output_cfg |= (out_max << ClDvfsOutputCfgMaxShift) | (out_min << ClDvfsOutputCfgMinShift);
                reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, output_cfg);
            } else {
                /* We update the lut instead. */
                WriteVoltageLut();
            }

            if ((data.flags & ClDvfsFlagHasIdleOverride) != 0) {
                constexpr u32 Cc4HvcForceValMask  = 0x3F << Cc4HvcForceValShift;

                const u32 cc4_hvc = reg::Read(g_cldvfs.cldvfs_base + DVFS_CC4_HVC) & ~Cc4HvcForceValMask;
                reg::Write(g_cldvfs.cldvfs_base + DVFS_CC4_HVC, cc4_hvc | (out_min << Cc4HvcForceValShift));
            }

            FlushClDvfsWrites();
        }

        void DisableIdleOverride() {
            if ((g_cldvfs.cldvfs_data->flags & ClDvfsFlagHasIdleOverride) == 0) {
                return;
            }

            reg::ClearBits(g_cldvfs.cldvfs_base + DVFS_CC4_HVC, Cc4HvcCtrlModeMask | Cc4HvcForceEnable);
        }

        void EnableIdleOverride() {
            if ((g_cldvfs.cldvfs_data->flags & ClDvfsFlagHasIdleOverride) == 0) {
                return;
            }

            constexpr u32 Cc4HvcCtrlModeOpenLoop = 1;
            const u32 cc4_hvc = reg::Read(g_cldvfs.cldvfs_base + DVFS_CC4_HVC) & ~Cc4HvcCtrlModeMask;
            reg::Write(g_cldvfs.cldvfs_base + DVFS_CC4_HVC, cc4_hvc | Cc4HvcForceEnable | Cc4HvcCtrlModeOpenLoop);
        }

        void SetIdleOverrideConfig(const ClDvfsPlatformData &data, u32 register_min) {
            if (data.flags & ClDvfsFlagHasIdleOverride) {
                reg::Write(g_cldvfs.cldvfs_base + DVFS_CC4_HVC, register_min << Cc4HvcForceValShift);
            }
        }

        void SetCldvfsInitOutputRegisters(const ClDvfsPlatformData &data, u8 register_min, u8 register_max) {
            /* Reset the output register to 0 before we write to it to ensure no previous settings are in use. */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, 0);
            FlushClDvfsI2cWrites();

            u32 cldvfs_output_register = (g_cldvfs.safe_output << ClDvfsOutputCfgSafeShift) | (register_max << ClDvfsOutputCfgMaxShift) | (register_min << ClDvfsOutputCfgMinShift);
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, cldvfs_output_register);

            /* Set min voltage during cc3. */
            SetIdleOverrideConfig(data, register_min);

            FlushClDvfsWrites();

            /* Clear any output force. */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_FORCE, 0);

            /* Disable an interrupt being raised when dfll hits the vdd max. */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_INTR_EN, 0);

            constexpr u32 IntrMinMask = BIT(0);
            constexpr u32 IntrMaxMask = BIT(1);

            /* Clear any pending interrupts. */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_INTR_STS, IntrMinMask | IntrMaxMask);
        }

        DeviceCode GetPmicDeviceCode(u16 slave_addr) {
            switch (slave_addr) {
                case 0x36: return i2c::DeviceCode_Max77621Cpu;
                case 0x62: return i2c::DeviceCode_Max77812_3;
                case 0x66: return i2c::DeviceCode_Max77812_2;
                AMS_UNREACHABLE_DEFAULT_CASE();
            }
        }

        void WritePmicVoltageRegister(u8 value) {
            const auto &data = *g_cldvfs.cldvfs_data;

            /* Open the session. */
            i2c::I2cSession session;
            R_ABORT_UNLESS(i2c::OpenSession(std::addressof(session), GetPmicDeviceCode(data.i2c_slave_addr)));
            ON_SCOPE_EXIT { i2c::CloseSession(session); };

            R_TRY_CATCH(I2cWrite(session, data.i2c_voltage_reg, value)) {
                R_CATCH(i2c::ResultNoAck)   { /* ... */ }
                R_CATCH(i2c::ResultBusBusy) { /* ... */ }
            } R_END_TRY_CATCH_WITH_ABORT_UNLESS;
        }

        bool DisableI2cOutputAndWait() {
            reg::ClearBits(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, ClDvfsOutputCfgI2cEnable);
            FlushClDvfsI2cWrites();

            constexpr s32 I2cWaitPollCount  = 500;

            for (s32 i = 0; i < I2cWaitPollCount; ++i) {
                const bool was_pending = IsI2cRequestPending();
                os::SleepThread(TimeSpan::FromMicroSeconds(2));
                if (!was_pending && !IsI2cRequestPending()) {
                    return true;
                }
            }
            return false;
        }

        bool CalculateI2cDivisor(u32 &out_divisor, u64 bus_rate, u64 prescale) {
            constexpr u64 I2cClkDivisorMax = 0xFFFF;

            const u64 divisor = util::DivideUp(g_cldvfs.i2c_rate, bus_rate * prescale);
            if (divisor == 0 || divisor > I2cClkDivisorMax) {
                return false;
            }

            out_divisor = divisor;
            return true;
        }

        void ConfigureI2cTarget(const ClDvfsPlatformData &data) {
            constexpr u32 I2cCfgSlaveAddr10Bit    = BIT(10);
            constexpr u32 I2cCfgVoltageSize       = 0x7;
            constexpr u32 I2cCfgSizeShift         = 12;
            constexpr u32 I2cCfgSizeMask          = I2cCfgVoltageSize << I2cCfgSizeShift;
            constexpr u32 I2cCfgPacketEnable      = BIT(15);
            constexpr u32 I2cCfgHsMasterCodeShift = 16;
            constexpr u32 I2cCfgArbEnable         = BIT(20);

            /* Set the slave address, the voltage size and enable arbitration  */
            u32 config = data.i2c_slave_addr | I2cCfgSizeMask | I2cCfgArbEnable;

            /* Set 10 bit addressing if configured */
            if (data.i2c_addr_10bit) {
                config |= I2cCfgSlaveAddr10Bit;
            }

            if (data.i2c.hs_rate != 0) {
                /* Enable it and set the master code. */
                config |= I2cCfgPacketEnable | (data.i2c_hs_master_code << I2cCfgHsMasterCodeShift);
            }

            /* Set i2c config. */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_I2C_CFG, config);

            /* Set the voltage register. */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_I2C_VDD_REG_ADDR, data.i2c_voltage_reg);
        }

        bool InitializeClDvfsI2cIf(const ClDvfsPlatformData &data) {
            ConfigureI2cTarget(data);

            constexpr u64 I2cFsPrescale        = 8;
            constexpr u64 I2cHsPrescale        = 12;
            constexpr u32 I2cDefaultHsDivisor  = 2;
            constexpr u32 I2cClkDivisorFsShift = 16;

            /* Calculate the fast divisor. */
            u32 fs_divisor;
            if (!CalculateI2cDivisor(fs_divisor, data.i2c.fs_rate, I2cFsPrescale)) {
                return false;
            }

            /* Calculate the high speed divisor. */
            u32 hs_divisor = I2cDefaultHsDivisor;
            if (data.i2c.hs_rate != 0 && !CalculateI2cDivisor(hs_divisor, data.i2c.hs_rate, I2cHsPrescale)) {
                return false;
            }

            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_I2C_CLK_DIVISOR, ((fs_divisor - 1) << I2cClkDivisorFsShift) | (hs_divisor - 1));

            FlushClDvfsI2cWrites();

            return true;
        }

        bool IsVlimitsDelivered() {
            if (!g_cldvfs.cldvfs_data->use_i2c) {
                return true;
            }

            const u32 last_value = GetI2cLastOutputValue();

            return last_value >= g_cldvfs.lut_min && last_value <= g_cldvfs.lut_max;
        }

        void ConfigurePwmDivider(const ClDvfsPlatformData &data) {
            constexpr u32 OutputCfgPwmDivMask = 0x3F;
            constexpr u32 OutputCfgPwmEnable  = BIT(6);

            /* Set the divider. */
            const u32 pwm_divider = util::DivideUp(g_cldvfs.ref_rate, static_cast<u64>(data.pwm.rate)) & OutputCfgPwmDivMask;

            u32 output_cfg = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG);

            /* Configure the register with the dividor and enable it. */
            output_cfg |= pwm_divider;
            output_cfg |= OutputCfgPwmEnable;

            /* Configure pinmux tristate. */
            reg::SetBits(g_cldvfs.apb_base + data.pwm.pinmux_offset, PinmuxTristate);
            AMS_UNUSED(reg::Read(g_cldvfs.apb_base + data.pwm.pinmux_offset));

            /* Write the pwm config. */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, output_cfg);

            FlushClDvfsWrites();
        }

        bool ConfigureDfllDivider(const ClDvfsPlatformData &data) {
            constexpr u64 RefCyclesPerSample = 32;
            constexpr u64 ConfigDivMax       = 0xFF;

            const u64 config_div = util::DivideUp(g_cldvfs.ref_rate, RefCyclesPerSample * data.cfg_param->sample_rate);
            if (config_div > ConfigDivMax) {
                return false;
            }
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_CONFIG, config_div);

            return true;
        }

        bool OutputDisableOpenLoopPrepare() {
            if (!g_cldvfs.cldvfs_data->use_i2c) {
                reg::SetBits(g_cldvfs.apb_base + g_cldvfs.cldvfs_data->pwm.pinmux_offset, PinmuxTristate);
                return true;
            }

            if ((g_cldvfs.cldvfs_data->flags & ClDvfsFlagI2cWaitQuiet) != 0) {
                return true;
            }

            constexpr s32 I2cWaitRetryCount = 10;

            for (s32 retry = 0; retry < I2cWaitRetryCount; ++retry) {
                if (DisableI2cOutputAndWait()) {
                    return true;
                }
                os::SleepThread(TimeSpan::FromMilliSeconds(1));
            }

            return false;
        }

        bool OutputDisablePostOpenLoop() {
            const auto &data = *g_cldvfs.cldvfs_data;

            if (!data.use_i2c || (data.flags & ClDvfsFlagI2cWaitQuiet) == 0) {
                return true;
            }

            const u32 output_cfg          = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG);
            const u32 output_cfg_disabled = output_cfg & ~ClDvfsOutputCfgI2cEnable;
            const u32 output_cfg_enabled  = output_cfg | ClDvfsOutputCfgI2cEnable;

            constexpr s32 MaxAttempts    = 500;
            constexpr u32 PollIntervalUs = 2;

            for (s32 attempt = 0; attempt < MaxAttempts; ++attempt) {
                const bool was_pending = IsI2cRequestPending();
                __asm__ __volatile__("dsb st" ::: "memory");
                SleepUs(PollIntervalUs);

                /* If there's a pending request, continue until everything is resolved. */
                if (was_pending || IsI2cRequestPending()) {
                    continue;
                }

                /* Disable control. */
                reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, output_cfg_disabled);
                const bool became_pending = IsI2cRequestPending();
                __asm__ __volatile__("dsb st" ::: "memory");

                /* If we have nothing pending, we're good to go. */
                if (!became_pending) {
                    return true;
                }

                reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, output_cfg_enabled);
            }

            __asm__ __volatile__("dsb st" ::: "memory");
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_CFG, output_cfg_disabled);
            FlushClDvfsI2cWrites();

            return false;
        }

        bool RestartVdd() {
            if (!OutputDisableOpenLoopPrepare()) {
                return false;
            }

            s32 boot_mv = g_cldvfs.dvfs->rail->override_millivolts;
            if (g_cldvfs.cldvfs_data->use_i2c && boot_mv) {
                /* Check if we have entries. */
                if (g_cldvfs.cldvfs_data->vdd_map_size == 0) {
                    return false;
                }

                /* Try to find a matching map entry. */
                const auto *boot_map_entry = FindVddMapEntry(boot_mv);
                if (boot_map_entry == nullptr) {
                    return false;
                }

                /* Finally, write the voltage */
                WritePmicVoltageRegister(boot_map_entry->reg_value);
                os::SleepThread(TimeSpan::FromMicroSeconds(g_cldvfs.cldvfs_data->voltage_settle_us));
            }

            /* Set min freq. */
            return SetDvfsFreq(g_cldvfs.dvfs->rail->type, g_cldvfs.dvfs->freqs[0]);
        }

        bool PerformClDvfsClockSetup() {
            /* Enable i2c and dvfs clocks */
            if (g_cldvfs.cldvfs_data->use_i2c && !SetDeviceClockEnabled("I2C5", true)) {
                return false;
            }

            if (!SetDeviceClockEnabled("DVFS", true)) {
                return false;
            }

            s32 i2c5_khz = GetDeviceClockFreq("I2C5");
            if (i2c5_khz == -1) {
                return false;
            }

            g_cldvfs.i2c_rate = i2c5_khz * 1000;

            /* Set dvfs rate */
            constexpr u32 DvfsRateKhz = 51000;
            if (!SetDeviceClockFreq("DVFS_SOC", DvfsRateKhz)) {
                return false;
            }

            if (!SetDeviceClockFreq("DVFS_ref", DvfsRateKhz)) {
                return false;
            }

            g_cldvfs.ref_rate = DvfsRateKhz * 1000;

            return true;
        }

        void ClearClDvfsReset() {
            SleepUs(10);
            constexpr u32 ClDvfsResetClear = BIT(27);
            reg::Write(g_cldvfs.car_base + CLK_RST_CONTROLLER_RST_DEV_W_CLR, ClDvfsResetClear);
            /* Deassert reset to dfll. */
            reg::Write(g_cldvfs.car_base + CLK_RST_CONTROLLER_DFLL_BASE, 0);
        }

        void ConfigureCalibrationTimer() {
            g_cldvfs.calibration_pending      = true;
            g_cldvfs.last_calibration_time_ms = os::ConvertToTimeSpan(os::GetSystemTick()).GetMilliSeconds();
            /* Every 10 days? whut. */
            g_cldvfs.calibration_interval_ms  = 864'000'000;

            u32 debug_mask = 0;
            if (GetNvSettingInteger(std::addressof(debug_mask), "RMOS_DEBUG_MASK")) {
                constexpr u32 RmosDebugShortCalibrationInterval = BIT(4);
                if (debug_mask & RmosDebugShortCalibrationInterval) {
                    /* Every 10 minutes */
                    g_cldvfs.calibration_interval_ms = 600'000;
                }
            }
        }

        void SetCalibrationMax() {
            constexpr u64 DfllMaxFreqMult = 127;

            const u64 dfll_step_hz = g_cldvfs.ref_rate / 2;
            const u64 dfll_max_hz  = DfllMaxFreqMult * dfll_step_hz;

            u64 &calibration_max = g_cldvfs.dvfs->dfll_data.dvco_calibration_max;
            if (calibration_max < dfll_max_hz) {
                calibration_max -= calibration_max % dfll_step_hz;
            } else {
                calibration_max = dfll_max_hz;
            }

            g_cldvfs.dvfs->dfll_data.dvco_calibration_max = calibration_max;
        }

        void InitalizeClDvfsTuningThresholds() {
            constexpr s32 DefaultTuneHighMarginMv = 20;
            constexpr u64 InvalidRate             = std::numeric_limits<u64>::max();

            const auto &dvfs      = *g_cldvfs.dvfs;
            const auto &dfll_data = dvfs.dfll_data;

            const u8 top_output = GetOutput(g_cldvfs.num_voltages - 1);

            const auto find_output = [&](s32 millivolts) -> u8 {
                for (u32 i = 0; i < g_cldvfs.num_voltages; ++i) {
                    if (static_cast<s32>(g_cldvfs.voltage_lut[i]->microvolts / 1000) >= millivolts) {
                        return GetOutput(i);
                    }
                }

                return top_output;
            };

            const auto find_rate = [&](u8 output) -> u64 {
                for (size_t i = 0; i < dvfs.num_freqs; ++i) {
                    if (g_cldvfs.freq_lut_index[i] >= output) {
                        return dvfs.freqs[i];
                    }
                }

                return dvfs.freqs[dvfs.num_freqs - 1];
            };

            g_cldvfs.minimax_output           = 0;
            g_cldvfs.tune_high_out_start      = top_output;
            g_cldvfs.tune_high_dvco_rate_min  = InvalidRate;
            g_cldvfs.tune_high_out_start_rate = InvalidRate;

            /* High vmin can't be below vmin */
            if (dfll_data.tune_high_min_millivolts < dfll_data.min_millivolts) {
                return;
            }

            const s32 margin_millivolts = dfll_data.tune_high_margin_millivolts != 0 ? dfll_data.tune_high_margin_millivolts : DefaultTuneHighMarginMv;

            /* output of high vmin. */
            const u8 out_start  = find_output(dfll_data.tune_high_min_millivolts);
            /* Output of high vmin + margin. */
            const u8 out_margin = std::max<u8>(find_output(dfll_data.tune_high_min_millivolts + margin_millivolts), out_start + 1);
            /* The maximum output that can be used by the dfll in the high voltage range with a target below it (I think lol). */
            const u8 minimax    = std::max<u8>(out_margin, out_start + 2);

            if (minimax > top_output) {
                return;
            }

            g_cldvfs.tune_high_out_start      = out_start;
            g_cldvfs.minimax_output           = minimax;
            g_cldvfs.tune_high_out_start_rate = find_rate(out_start);
            g_cldvfs.tune_high_dvco_rate_min  = find_rate(out_margin);
        }

        bool InitClDvfsThermalThresholds() {
            auto &rail         = *g_cldvfs.dvfs->rail;
            const auto &data   = *g_cldvfs.cldvfs_data;
            const bool use_i2c = data.use_i2c;

            const auto get_millivolts = [&](u8 output) -> s32 {
                const auto *entry = use_i2c ? g_cldvfs.voltage_lut[output] : std::addressof(data.vdd_map[output]);
                return entry->microvolts / 1000;
            };

            const auto slot_millivolts = [&](u32 slot) -> s32 {
                return g_cldvfs.voltage_lut[slot]->microvolts / 1000;
            };

            const u8 bottom_output = GetOutput(0);
            const u8 top_output    = GetOutput(g_cldvfs.num_voltages - 1);

            if (rail.thermal_limits == nullptr || rail.thermal_limit_count == 0) {
                g_cldvfs.safe_output = bottom_output + 1;
                if (g_cldvfs.minimax_output <= g_cldvfs.safe_output) {
                    g_cldvfs.minimax_output = bottom_output + 2;
                }
                return true;
            }

            u8 max_floor = use_i2c ? 0 : bottom_output;
            u8 min_cap   = top_output;

            for (s32 i = 0; i < rail.thermal_limit_count; ++i) {
                const auto &limit = rail.thermal_limits[i];

                /* Find the minimum and maximum voltage indexes.. */
                u32 floor_index = 0;
                while (floor_index + 1 < g_cldvfs.num_voltages && slot_millivolts(floor_index) < limit.min_millivolts) {
                    ++floor_index;
                }

                u32 cap_index = 0;
                while (cap_index < g_cldvfs.num_voltages && slot_millivolts(cap_index) <= limit.max_millivolts) {
                    ++cap_index;
                }

                const u8 floor = GetOutput(floor_index);
                const u8 cap   = GetOutput(cap_index != 0 ? cap_index - 1 : 0);

                g_cldvfs.thermal_floor_outputs[i] = floor;
                g_cldvfs.thermal_cap_outputs[i]   = cap;

                /* Highest minimum voltage under any temperature. */
                max_floor = std::max(max_floor, floor);
                /* Lowest maximum voltage under any temperature */
                min_cap   = std::min(min_cap, cap);
            }

            if (max_floor + 2 > top_output) {
                return false;
            }

            /* Safe output is the voltage that works under any temperature. */
            g_cldvfs.safe_output = data.cfg_param->force_mode ? max_floor : max_floor + 1;
            if (g_cldvfs.minimax_output <= g_cldvfs.safe_output) {
                g_cldvfs.minimax_output = g_cldvfs.safe_output + 1;
            }

            if (min_cap < g_cldvfs.minimax_output) {
                /* We have no room for regulation */
                return false;
            }

            /* write  back the limits. */
            for (s32 i = 0; i < rail.thermal_limit_count; ++i) {
                rail.thermal_limits[i].min_millivolts = get_millivolts(g_cldvfs.thermal_floor_outputs[i]);
                rail.thermal_limits[i].max_millivolts = get_millivolts(g_cldvfs.thermal_cap_outputs[i]);
            }

            return true;
        }

        u64 GetThermalFloorRate(u32 floor_index) {
            if (static_cast<s32>(g_cldvfs.thermal_floor_idx) >= g_cldvfs.dvfs->rail->thermal_limit_count) {
                return g_cldvfs.dvfs->dfll_data.fmax_at_vmin_rate;
            }

            const u8 floor_output = g_cldvfs.thermal_floor_outputs[floor_index];

            s32 freq_index = 0;
            for (size_t i = 0; i < g_cldvfs.dvfs->num_freqs && g_cldvfs.freq_lut_index[i] <= floor_output; ++i) {
                freq_index = i;
            }

            return g_cldvfs.dvfs->freqs[freq_index];
        }

        bool IsRequestRateLowTune(ClDvfsRequest &request) {
            return request.rate < g_cldvfs.tune_high_out_start_rate || (g_cldvfs.thermal_floor_idx == 0 && g_cldvfs.dvfs->dfll_data.force_low_tune);
        }

        bool NeedsRequestCalibration(ClDvfsRequest &request) {
            const bool is_request_low_tune = IsRequestRateLowTune(request);
            const u32 thermal_index        = g_cldvfs.dvfs->rail->new_thermal_index;

            /* Set tune state according to the request. */
            ClDvfsTuneState request_tune_state   = is_request_low_tune ? ClDvfsTuneState_Low : ClDvfsTuneState_High;

            const bool tune_state_changed         = request_tune_state != g_cldvfs.tune_state;
            const bool last_request_state_changed = IsRequestRateLowTune(g_cldvfs.last_request) != is_request_low_tune;
            const bool thermal_floor_updated      = g_cldvfs.thermal_floor_idx != thermal_index;

            /* if our tune state changed or our last request had a different tune state, we need to calibrate */
            /*  We also need to calibrate it our thermals have changed. */
            return tune_state_changed || last_request_state_changed || thermal_floor_updated;
        }

        bool NeedsRequestForceOutMin(u32 freq_req, u8 new_freq) {
            const bool has_valid_request = (freq_req & FreqReqValid) != 0;
            const bool is_freq_going_down = (freq_req & FreqReqFreqMask) > new_freq;

            /* If our freq is going down or the last request was invalid, apply force out min */
            return is_freq_going_down || !has_valid_request;
        }

        bool NeedsFloorCalibration() {
            return g_cldvfs.tune_state == ClDvfsTuneState_Low && g_cldvfs.dvco_rate_floors[g_cldvfs.thermal_floor_idx] == 0;
        }

        void HoldOutputAtVminForCalibration(u8 out_min) {
            constexpr u64 MicroSecondsPerSecond = 1'000'000;
            constexpr u64 SettleSampleCount     = 2;

            const uintptr_t output_force_address = g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_FORCE;
            const u32 value                      = out_min & OutputForceValueMask;

            /* write the force value  */
            reg::Write(output_force_address, (reg::Read(output_force_address) & OutputForceEnable) | value);
            FlushClDvfsWrites();

            /* Enable it */
            reg::Write(output_force_address, OutputForceEnable | value);
            FlushClDvfsWrites();

            const u64 sample_period_us = util::DivideUp(MicroSecondsPerSecond, g_cldvfs.cldvfs_data->cfg_param->sample_rate);
            os::SleepThread(TimeSpan::FromMicroSeconds(SettleSampleCount * sample_period_us));
        }

        void ReleaseOutputHold() {
            reg::ClearBits(g_cldvfs.cldvfs_base + CL_DVFS_OUTPUT_FORCE, OutputForceEnable);
            FlushClDvfsWrites();
        }

        void SetMode(ClDvfsMode mode) {
            g_cldvfs.mode = mode;
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_CTRL, mode == ClDvfsMode_ClosedLoop ? ClDvfsCtrl_EnableClosedLoop : ClDvfsCtrl_EnableOpenLoop);

            EnableIdleOverride();
            FlushClDvfsWrites();
        }

        void RestoreDvcoRateFloor(u8 output_min) {
            for (s32 i = 0; i < g_cldvfs.dvfs->rail->thermal_limit_count; ++i) {
                if (g_cldvfs.thermal_floor_outputs[i] == output_min && g_cldvfs.dvco_rate_floors[i] != 0) {
                    g_cldvfs.dvco_rate_min = g_cldvfs.dvco_rate_floors[i];
                }
            }
        }

        void StoreCalibratedRate(u64 rate_hz, u8 output_min) {
            const u32 floor_index = g_cldvfs.thermal_floor_idx;

            /* Set the minimum dvco rate. */
            g_cldvfs.dvco_rate_min = std::min(std::max(rate_hz, g_cldvfs.calibration_rate_min), g_cldvfs.calibration_rate_max);

            /* Are we at the thermal floor? */
            if (static_cast<s32>(floor_index) < g_cldvfs.dvfs->rail->thermal_limit_count && g_cldvfs.thermal_floor_outputs[floor_index] == output_min) {
                g_cldvfs.dvco_rate_floors[floor_index] = g_cldvfs.dvco_rate_min;
            }

            /* We're at high tune. */
            if (g_cldvfs.tune_high_out_start == output_min) {
                g_cldvfs.tune_high_dvco_rate_floors[floor_index] = g_cldvfs.dvco_rate_min;
            }
        }

        void Calibrate() {
            const auto &data = *g_cldvfs.cldvfs_data;
            u8 output_min = GetOutputMin();

            const bool force_vmin = (data.flags & ClDvfsFlagCalibrateForceVmin) != 0;

            if (!g_cldvfs.calibration_pending || g_cldvfs.mode != ClDvfsMode_ClosedLoop) {
                return;
            }

            if (force_vmin) {
                HoldOutputAtVminForCalibration(output_min);
            } else if (g_cldvfs.last_request.rate > g_cldvfs.dvco_rate_min) {
                return;
            }

            constexpr u32 MaxAttempts     = 32;
            constexpr u32 RequiredSamples = 10;

            u64 dvco_rate_sum = 0;
            u32 num_samples   = 0;
            bool needs_settle = true;

            /* Sample the average dvco rate */
            for (u32 attempt = 0; attempt < MaxAttempts && num_samples < RequiredSamples; ++attempt) {
                constexpr u64 RefCyclesPerMonitorSample = 4;

                u32 freq_count = 0;
                /* Sample data. */
                if (!TryGetCalibrationSample(freq_count, output_min)) {
                    os::SleepThread(TimeSpan::FromMicroSeconds(GetSamplePeriodUs()));
                    continue;
                }

                if (needs_settle) {
                    SleepUs(g_cldvfs.cldvfs_data->voltage_settle_us);
                    needs_settle = false;
                    continue;
                }

                dvco_rate_sum += (g_cldvfs.ref_rate / RefCyclesPerMonitorSample) * freq_count;
                ++num_samples;
            }

            /* Release our forced output */
            ReleaseOutputHold();

            /* Switch to open loop, then back to closed loop */
            if (force_vmin) {
                SetMode(ClDvfsMode_OpenLoop);
                SetMode(ClDvfsMode_ClosedLoop);
            }

            os::SleepThread(TimeSpan::FromMilliSeconds(1));

            if (num_samples == 0) {
                /* Nothing was sampled */
                RestoreDvcoRateFloor(output_min);
            } else {
                /* Store the sampled values */
                const u64 dfll_step     = g_cldvfs.ref_rate / 2;
                const u64 divisor       = dfll_step * num_samples;
                const u64 avg_dvco_rate = (dvco_rate_sum + divisor / 2) / divisor * dfll_step;
                StoreCalibratedRate(avg_dvco_rate, output_min);
            }

            g_cldvfs.calibration_pending = false;
        }

        u16 GetForceValue(u8 force_output) {
            constexpr s32 ForceCoefficient = 128;
            constexpr s16 ForceMin         = -2048;
            constexpr s16 ForceMax         = 2047;

            const s16 scaled_delta = static_cast<s16>((force_output - g_cldvfs.safe_output) * ForceCoefficient);
            const s16 gain         = static_cast<s8>(g_cldvfs.cldvfs_data->cfg_param->cg);

            return static_cast<u16>(std::clamp<s16>(static_cast<s16>(scaled_delta / gain), ForceMin, ForceMax));
        }

        void SetRequestOutput(ClDvfsRequest &request, u64 rate_hz) {
            const s32 freq_index = FindFreqIndex(*g_cldvfs.dvfs, rate_hz);
            request.output = g_cldvfs.freq_lut_index[freq_index];
            request.cap    = request.output;
        }

        u64 GetMinimumHighTuneRate(u64 min_rate) {
            const u32 floor_index    = g_cldvfs.thermal_floor_idx;
            u64 high_tune_floor_rate = g_cldvfs.tune_high_dvco_rate_floors[floor_index];

            /* If it's not set, use the minimum high dvco rate. */
            if (high_tune_floor_rate == 0) {
                high_tune_floor_rate = g_cldvfs.tune_high_dvco_rate_min;
            }

            return std::max(min_rate, high_tune_floor_rate);
        }

        void SetDvcoRateMin(ClDvfsRequest &request) {
            const u32 floor_index = g_cldvfs.thermal_floor_idx;

            u64 min_rate = g_cldvfs.dvco_rate_floors[floor_index];
            if (min_rate == 0) {
                min_rate = GetThermalFloorRate(floor_index);
                g_cldvfs.calibration_pending = true;
            }

            const bool is_low_range = IsRequestRateLowTune(request);
            if (is_low_range) {
                /* Check if we need to calibrate. */
                const bool is_tune_mismatched = g_cldvfs.tune_state != ClDvfsTuneState_Low;
                if (is_tune_mismatched) {
                    g_cldvfs.calibration_pending = false;
                }
            } else {
                min_rate = GetMinimumHighTuneRate(min_rate);
            }

            /* Set minimum rate. */
            const u64 dfll_step = g_cldvfs.ref_rate / 2;
            g_cldvfs.dvco_rate_min = util::DivideUp(min_rate, dfll_step) * dfll_step;

            /* Set the minimum calibration rate. */
            constexpr u32 CalibrationStepsBelow = 8;
            g_cldvfs.calibration_rate_min = std::max(g_cldvfs.dvco_rate_min - CalibrationStepsBelow * dfll_step, g_cldvfs.dvfs->freqs[0]);

            /* Set max calibration rate (although this will never run because we already set the max calibration rate). */
            constexpr u32 CalibrationStepsAbove = 32;
            g_cldvfs.calibration_rate_max = g_cldvfs.dvfs->dfll_data.dvco_calibration_max;
            if (g_cldvfs.calibration_rate_max == 0) {
                g_cldvfs.calibration_rate_max = std::min(g_cldvfs.dvco_rate_min + CalibrationStepsAbove * dfll_step, g_cldvfs.dvfs->freqs[g_cldvfs.dvfs->num_freqs - 1]);
            }
        }

        bool InitializeClDvfsOutIf() {
            g_cldvfs.tune_state = ClDvfsTuneState_Low;
            g_cldvfs.thermal_floor_idx = g_cldvfs.dvfs->rail->new_thermal_index;

            /* Ensure the dvco min rate is enough. */
            SetDvcoRateMin(g_cldvfs.last_request);

            const auto &data    = *g_cldvfs.cldvfs_data;
            /* Get the bottom and top outputs. */
            const u8 bottom     = GetOutput(0);
            const u8 top        = GetOutput(g_cldvfs.num_voltages - 1);
            /* Get the output minimum to ensure we account for thermals. */
            /* on boot this will use the worst case (<20C) */
            const u8 output_min = GetOutputMin();

            /* We'll also get the output cap, again accounting for thermals. */
            const u8 output_max = GetOutputMax();

            SetForceOutputMin(output_min, bottom, top);

            /* Determine if we need to use the output register to limit our min and max outputs (this is always the case for us..) */
            const bool use_output_register = data.flags & ClDvfsFlagUseOutputCfgRegister;
            AMS_ABORT_UNLESS(use_output_register || data.use_i2c);

            const u8 register_min = use_output_register ? output_min : bottom;
            const u8 register_max = use_output_register ? output_max : top;

            g_cldvfs.lut_min      = use_output_register ? bottom     : output_min;
            g_cldvfs.lut_max      = use_output_register ? top        : output_max;

            /* Setup the registers. */
            SetCldvfsInitOutputRegisters(data, register_min, register_max);

            /* Write to the lut. */
            if (data.use_i2c) {
                WriteVoltageLut();
            }

            /* Enforce the thermal limits. */
            SetLutVoltageBounds(data, output_min, output_max);

            /* Initialize hs and fs divisors. */
            if (data.use_i2c) {
                return InitializeClDvfsI2cIf(data);
            }

            /* Configure pwm dividers if we use pwm. */
            ConfigurePwmDivider(data);

            return true;
        }

        bool ConfigureDroopCtrl(const ClDvfsPlatformData &data) {
            constexpr u64 DroopMinFreqMax        = 0xFF;
            constexpr u32 DroopCtrlMinFreqShift  = 16;

            /* Callculate the freq and set it */
            const u64 droop_min_freq = g_cldvfs.dvfs->dfll_data.droop_rate_min / (g_cldvfs.ref_rate / 4);
            if (droop_min_freq > DroopMinFreqMax) {
                return false;
            }

            u32 droop_register = (droop_min_freq << DroopCtrlMinFreqShift) | __builtin_bswap16(data.cfg_param->droop_cut_value);

            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_DROOP_CTRL, droop_register);
            return true;
        }

        void ResetFrequencyRequest() {
            const u32 freq_req = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ);

            /* Reset last request and set the scale. */
            g_cldvfs.last_request.freq   = 0;
            g_cldvfs.last_request.scale  = (freq_req & FreqReqScaleMask) >> FreqReqScaleShift;
            g_cldvfs.last_request.output = 0;
            g_cldvfs.last_request.cap    = 0;

            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ, freq_req & FreqReqScaleMask);
        }

        void WriteFrequencyScale(const ClDvfsRequest &request) {
            u32 freq_req = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ);

            /* clear the freq scale */
            freq_req &= ~FreqReqScaleMask;

            /* Set our request */
            freq_req |= request.scale << FreqReqScaleShift;

            /* write our request */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ, freq_req);

            FlushClDvfsWrites();
        }

        void EnableForceOutputRequest(u32 freq_req_register) {
            constexpr u32 ForceEnableDelayUs = 1;
            SleepUs(ForceEnableDelayUs);

            /* Enable the forced freq output */
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ, freq_req_register | FreqReqForceEnable);
            FlushClDvfsWrites();
        }

        void WriteFrequencyRequest(const ClDvfsRequest &request, u32 freq_req_register, u16 force_value) {
            /* clear the register except force requests. */
            freq_req_register &= FreqReqForceEnable;

            /* Set the rate, scale and force value */
            freq_req_register |= request.freq;
            freq_req_register |= request.scale << FreqReqScaleShift;
            freq_req_register |= (force_value << FreqReqForceShift) & FreqReqForceMask;

            /* It is valid. */
            freq_req_register |= FreqReqValid;

            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ, freq_req_register);

            /* Read it back. */
            freq_req_register = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ);

            __asm__ __volatile__("dsb st" ::: "memory");

            /* Enable the forced output. */
            if ((freq_req_register & FreqReqForceEnable) == 0) {
                EnableForceOutputRequest(freq_req_register);
            }
        }

        void SetupScaleRamp(const ClDvfsPlatformData &data) {
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_SCALE_RAMP, data.cfg_param->scale_out_ramp);
        }

        void SetTuneLow() {
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_TUNE0, g_cldvfs.dvfs->dfll_data.tune0_low);
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_TUNE1, g_cldvfs.dvfs->dfll_data.tune1_low);
            FlushClDvfsWrites();

            if (g_cldvfs.dvfs->dfll_data.tune_trimmers) {
                g_cldvfs.dvfs->dfll_data.tune_trimmers(false);
            }
        }

        void SetTuneHigh() {
            g_cldvfs.tune_state = ClDvfsTuneState_High;
            const auto &dfll_data = g_cldvfs.dvfs->dfll_data;

            if (dfll_data.tune_trimmers) {
                dfll_data.tune_trimmers(true);
            }

            /* Use low tunings if high tunings are zero. */
            const u32 tune0 = dfll_data.tune0_high ? dfll_data.tune0_high : dfll_data.tune0_low;
            const u32 tune1 = dfll_data.tune1_high ? dfll_data.tune1_high : dfll_data.tune1_low;

            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_TUNE0, tune0);
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_TUNE1, tune1);
            FlushClDvfsWrites();
        }

        bool RequestRate(u64 rate_hz);

        void CompleteTuneHighConfig() {
            AMS_ABORT_UNLESS(g_cldvfs.lut_min < g_cldvfs.tune_high_out_start);
            const auto &data = *g_cldvfs.cldvfs_data;

            u32 initial_i2c_output = GetI2cLastOutputValue();

            os::SleepThread(TimeSpan::FromMicroSeconds(GetSamplePeriodUs() * 2));

            constexpr u32 MaxRetries   = 11;
            constexpr u32 PollMarginUs = 10;
            bool output_changed      = false;
            bool high_vmin_delivered = false;
            for (u32 i = 0; i < MaxRetries; ++i) {
                /* Read status and get the current output. */
                const u32 status = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_I2C_STATUS);
                const u32 output = GetI2cLastOutputValue(status);

                if (output != initial_i2c_output) {
                    output_changed = true;
                }

                /* if the output changes or no i2c request is pending, the request is completed */
                const bool request_done        = !IsI2cRequestPending(status)   || output_changed;
                const bool reached_high_output = !g_cldvfs.cldvfs_data->use_i2c || output >= g_cldvfs.tune_high_out_start;

                /* if the request has completed and we hit high tune millivolts, we're done. */
                if (request_done && reached_high_output) {
                    high_vmin_delivered = true;
                    break;
                }

                os::SleepThread(TimeSpan::FromMicroSeconds(GetSamplePeriodUs() + PollMarginUs));
            }

            if (!high_vmin_delivered) {
                return;
            }

            SleepUs(data.voltage_settle_us);

            SetTuneHigh();

            /* Check if we need calibration. */
            if (g_cldvfs.tune_high_dvco_rate_floors[g_cldvfs.thermal_floor_idx] == 0) {
                /* Perform calibration */
                g_cldvfs.calibration_pending = true;
                Calibrate();
                RequestRate(g_cldvfs.last_request.rate);
            }
        }

        void SetupLoopParams(const ClDvfsPlatformData &data) {
            constexpr u32 ParamsCiShift        = 8;
            constexpr u32 ParamsCfShift        = 16;
            constexpr u32 ParamsForceModeShift = 22;
            constexpr u32 ParamsCgScaleShift   = 24;

            const auto &cfg  = *data.cfg_param;
            const u32 params = (cfg.cg_scale << ParamsCgScaleShift) | (cfg.force_mode << ParamsForceModeShift) | (cfg.cf << ParamsCfShift) | (cfg.ci << ParamsCiShift) | cfg.cg;

            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_PARAMS, params);
        }

        bool InitializeClDvfsCntrlLogic() {
            const auto &data = *g_cldvfs.cldvfs_data;

            /* Ensure we can safely enable the control logic. */
            g_cldvfs.mode = ClDvfsMode_Disabled;
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_CTRL, 0);

            DisableIdleOverride();
            FlushClDvfsWrites();

            if (!ConfigureDfllDivider(data)) {
                return false;
            }

            SetupLoopParams(data);

            /* Write low tune registers. */
            SetTuneLow();

            if (!ConfigureDroopCtrl(data)) {
                return false;
            }

            ResetFrequencyRequest();
            SetupScaleRamp(data);

            /* Set the monitoring to frequency. */
            SetMonitorCtrl(ClDvfsMonitorCtrl_Freq);

            return true;
        }

        bool SetupClDvfsRail() {
            if (!EnableDvfsRail(DvfsRailType_Cpu)) {
                return false;
            }

            return SetupDvfsDfllSelection(DvfsRailType_Cpu, true);
        }

        void StartClDvfs() {
            if (!PerformClDvfsClockSetup()) {
                return;
            }

            SetCalibrationMax();
            ClearClDvfsReset();
            ConfigureCalibrationTimer();

            if (!InitMaps()) {
                return;
            }

            InitalizeClDvfsTuningThresholds();

            if (!InitClDvfsThermalThresholds()) {
                return;
            }

            if (!InitializeClDvfsOutIf()) {
                return;
            }

            if (!InitializeClDvfsCntrlLogic()) {
                return;
            }

            if (!SetupClDvfsRail()) {
                return;
            }

            /* We're ready to start accepting frequency requests, set our starting frequency to zero. */
            SetNodeFreq(ClkSourceId_DvfsClk, 0);
        }

        void SetFreqReqScale() {
            u32 freq_req = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ);

            if ((g_cldvfs.cldvfs_data->flags & ClDvfsFlagScaleInOpenLoop) == 0) {
                freq_req |= FreqReqScaleMask;
            }
            freq_req &= ~FreqReqForceEnable;
            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ, freq_req);
        }

        void InvalidateFreqRequests() {
            reg::ClearBits(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ, FreqReqValid);
            FlushClDvfsWrites();
        }

        void SetClosedLoopConfig(ClDvfsRequest &request) {
            const u8 lut_output_max = GetOutputMax();
            u8 output_cap = lut_output_max;
            if ((g_cldvfs.cldvfs_data->flags & ClDvfsFlagIgnoreRequestCap) == 0 && request.cap < lut_output_max) {
                output_cap = request.cap;
            }

            const bool is_low_tune = IsRequestRateLowTune(request);

            switch (g_cldvfs.tune_state) {
                case ClDvfsTuneState_High:
                case ClDvfsTuneState_HighPending:
                    /* We're transitioning from high to low. */
                    if (is_low_tune) {
                        g_cldvfs.tune_state = ClDvfsTuneState_Low;
                        SetTuneLow();
                        SetForceOutputMin(GetOutputMin(), GetOutput(0), GetOutput(g_cldvfs.num_voltages - 1));
                    }
                    break;
                case ClDvfsTuneState_Low:
                    /* We're transitioning from low to high. */
                    if (!is_low_tune) {
                        g_cldvfs.tune_state = ClDvfsTuneState_HighPending;
                        SetForceOutputMin(GetOutputMin(), GetOutput(0), GetOutput(g_cldvfs.num_voltages - 1));
                    }
                    break;
                default:
                    return;
            }

            const u8 output_min = GetOutputMin();

            /* Give it room to operate */
            u8 request_output = std::max<s32>(output_cap - 2, output_min + 1);
            if (request_output == g_cldvfs.safe_output) {
                /* can't be at safe output. */
                ++request_output;
            }
            request.output = request_output;

            const u8 output_max = std::max({ output_cap, static_cast<u8>(request_output + 1), g_cldvfs.minimax_output, g_cldvfs.force_out_min });

            SetOutputLimits(output_min, output_max);
        }

        void SetOpenLoopConfig() {
            if (g_cldvfs.limits_locked) {
                g_cldvfs.limits_locked = false;
                SetClosedLoopConfig(g_cldvfs.last_request);
            }

            u8 out_min = g_cldvfs.lut_min;
            if (g_cldvfs.tune_state != ClDvfsTuneState_Low) {
                g_cldvfs.tune_state = ClDvfsTuneState_Low;
                SetTuneLow();

                out_min = GetOutputMin();
            }

            SetOutputLimits(out_min, g_cldvfs.lut_max);
            SetFreqReqScale();
        }

        bool UnlockClDvfs() {
            if (g_cldvfs.mode == ClDvfsMode_OpenLoop) {
                /* We're already unlocked in open loop */
                return true;
            } if (g_cldvfs.mode != ClDvfsMode_ClosedLoop) {
                return false;
            }

            SetOpenLoopConfig();

            bool success = false;

            constexpr u32 MaxAttempts = 3;
            for (u32 i = 0; i < MaxAttempts; ++i) {
                os::SleepThread(TimeSpan::FromMilliSeconds(1));
                const bool is_prepared = OutputDisableOpenLoopPrepare();
                SetMode(ClDvfsMode_OpenLoop);

                if (!is_prepared || !OutputDisablePostOpenLoop()) {
                    break;
                }

                if (IsVlimitsDelivered()) {
                    success = true;
                    break;
                }

                /* A request outside the limits was made, we switch back to closed loop to resolve them.. */
                /* Nvidia or nintendo log random registers here lmao. */
                /* Maybe they were debugging and forgot to remove it? */

                /* We failed. */
                if (i == MaxAttempts - 1) {
                    break;
                }

                EnableOutput();
                SetMode(ClDvfsMode_ClosedLoop);
            }

            SleepUs(g_cldvfs.cldvfs_data->voltage_settle_us);

            return success;
        }

        void DisableDfllControl() {
            g_cldvfs.mode = ClDvfsMode_Disabled;

            reg::Write(g_cldvfs.cldvfs_base + CL_DVFS_CTRL, 0);
            DisableIdleOverride();

            FlushClDvfsWrites();
        }

        void DisableDfllClocks() {
            if (g_cldvfs.cldvfs_data->use_i2c) {
                if (!SetDeviceClockEnabled("I2C5", false)) {
                    return;
                }
            }

            SetDeviceClockEnabled("DVFS", false);
        }

        bool DisableClDvfsImpl() {
            switch(g_cldvfs.mode) {
                case ClDvfsMode_OpenLoop: {
                    DisableDfllControl();
                    InvalidateFreqRequests();
                    DisableDfllClocks();
                    return true;
                }
                case ClDvfsMode_ClosedLoop: {
                    /* We will disable dfll from closed mode. */
                    SetOpenLoopConfig();
                    OutputDisableOpenLoopPrepare();
                    DisableDfllControl();
                    OutputDisablePostOpenLoop();
                    InvalidateFreqRequests();
                    DisableDfllClocks();
                    return true;
                }
                default: {
                    if (g_cldvfs.mode > ClDvfsMode_ClosedLoop) {
                        return false;
                    } else {
                        return true;
                    }
                }
            }
        }

        u32 GetDfllScale(u64 rate_hz) {
            return DivRoundClosest((rate_hz / 1000) * FreqReqScaleMax, g_cldvfs.dvco_rate_min / 1000);
        }

        void SetFrequencyRequest(const ClDvfsRequest &request) {
            /* Read request register. */
            u32 freq_req = reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_FREQ_REQ);

            u8 force_output = request.output;
            if (NeedsRequestForceOutMin(freq_req, request.freq)) {
                force_output = std::max(force_output, g_cldvfs.force_out_min);
            }

            /* Get the force value used for transitioning the frequency. */
            const u16 force_value = GetForceValue(force_output);

            /* Write the frequency request */
            WriteFrequencyRequest(request, freq_req, force_value);
        }

        bool RequestRate(u64 rate_hz) {
            if (g_cldvfs.mode == ClDvfsMode_Uninitialized) {
                return false;
            }

            ClDvfsRequest request = {};
            request.rate  = rate_hz;
            request.scale = FreqReqScaleMax - 1;

            const u32 thermal_index        = g_cldvfs.dvfs->rail->new_thermal_index;
            const bool require_calibration = NeedsRequestCalibration(request);

            /* if we need calibration, update our lower bounds. */
            if (require_calibration) {
                /* Change our minimum thermals. */
                g_cldvfs.thermal_floor_idx = thermal_index;

                /* Update the dvco min rate */
                SetDvcoRateMin(request);

                /* Calibrate */
                Calibrate();
            }

            const auto fail = [&]() {
                if (require_calibration) {
                    /* Set the rate of our last request as the minimum dvco rate on failure. */
                    SetDvcoRateMin(g_cldvfs.last_request);
                }
                return false;
            };

            u64 dfll_rate = rate_hz;
            if (dfll_rate < g_cldvfs.dvco_rate_min) {
                const u64 scale = GetDfllScale(dfll_rate);

                if (scale == 0) {
                    return fail();
                }

                request.scale = scale - 1;
                dfll_rate     = g_cldvfs.dvco_rate_min;
            }

            const u64 dfll_step  = g_cldvfs.ref_rate / 2;
            const u64 freq_steps = dfll_rate / dfll_step;
            /* Ensure we don't exceed the max */
            if (freq_steps > FreqReqFreqMax) {
                return fail();
            }
            request.freq = freq_steps;

            /* Set the output of our request */
            SetRequestOutput(request, freq_steps * dfll_step);
            g_cldvfs.last_request = request;

            if (g_cldvfs.mode == ClDvfsMode_OpenLoop) {
                /* we will simply write our request in open loopf */
                if (g_cldvfs.cldvfs_data->flags & ClDvfsFlagScaleInOpenLoop) {
                    WriteFrequencyScale(request);
                }
            }  else if (g_cldvfs.mode == ClDvfsMode_ClosedLoop) {
                /* Ensure we're in closed loop */
                SetClosedLoopConfig(g_cldvfs.last_request);
                /* Set our request */
                SetFrequencyRequest(g_cldvfs.last_request);

                /* If we require calibration and floor calibration, calibrate and request the rate */
                if (require_calibration && NeedsFloorCalibration()) {
                    g_cldvfs.calibration_pending = true;
                    Calibrate();
                    /* We calibrated, we request the freq with our calibration again. */
                    RequestRate(g_cldvfs.last_request.rate);
                }

                if (g_cldvfs.tune_state == ClDvfsTuneState_HighPending) {
                    CompleteTuneHighConfig();
                }
            }

            return true;
        }

        bool LockClDvfs() {
            /* We're already looked */
            if (g_cldvfs.mode == ClDvfsMode_ClosedLoop) {
                return true;
            }

            if (g_cldvfs.mode != ClDvfsMode_OpenLoop || g_cldvfs.last_request.freq == 0) {
                return false;
            }

            /* Set closed loop config */
            SetClosedLoopConfig(g_cldvfs.last_request);

            /* Enable output. */
            EnableOutput();

            /* Set our mode. */
            SetMode(ClDvfsMode_ClosedLoop);

            /* Set a frequency request. */
            SetFrequencyRequest(g_cldvfs.last_request);

            /* Configure high tune or perform calibration */
            if (g_cldvfs.tune_state == ClDvfsTuneState_HighPending) {
                CompleteTuneHighConfig();
            } else {
                Calibrate();
            }

            return true;
        }

    }

    ClDvfsVoltageRegMap *GetCldvfsVddMap() {
        return g_cldvfs_vdd_map;
    }

    bool SetClDvfsFreq(u64 rate_hz) {
        if (!RequestRate(rate_hz)) {
            return false;
        }

        if (g_cldvfs.mode == ClDvfsMode_Uninitialized) {
            return false;
        }

        if (g_cldvfs.mode == ClDvfsMode_Disabled) {
            /* It'S disabled, time to enable it :) */
            constexpr u32 EnableSettleUs = 2;

            /* Enable the clocks. */
            if (!g_cldvfs.cldvfs_data->use_i2c || SetDeviceClockEnabled("I2C5", true)) {
                SetDeviceClockEnabled("DVFS", true);
            }

            /* Set scale */
            if ((g_cldvfs.cldvfs_data->flags & ClDvfsFlagScaleInOpenLoop) != 0) {
                WriteFrequencyScale(g_cldvfs.last_request);
            }

            /* Set our mode */
            SetMode(ClDvfsMode_OpenLoop);
            SleepUs(EnableSettleUs);
        }

        /* Enable */
        if (!g_cldvfs_enabled) {
            g_cldvfs_enabled = true;
            return true;
        }

        /* Switch to locked */
        if (!LockClDvfs()) {
            return false;
        }

        SetNodeFreq(ClkSourceId_DvfsClk, g_cldvfs.last_request.rate);

        return true;
    }

    bool DisableClDvfs() {
        if (!g_cldvfs_enabled) {
            return true;
        }

        /* Switch to open loop */
        if (!UnlockClDvfs()) {
            return false;
        }

        /* Disable cldvfs. */
        if (!DisableClDvfsImpl()) {
            return false;
        }

        g_cldvfs_enabled = false;

        SetNodeFreq(ClkSourceId_DvfsClk, 0);

        return true;
    }

    void InitializeClDvfs(Dvfs &dvfs) {
        g_cldvfs.cldvfs_data = dvfs.rail->cldvfs_data;

        QueryMemoryMappings();
        SetMapValues(dvfs);
        SetFlags();

        /* Check if cldvfs is already running. */
        /* If that's the case, we need to switch to pllx to continue. */
        if (reg::Read(g_cldvfs.cldvfs_base + CL_DVFS_CTRL) != ClDvfsCtrl_Disable) {
            if (!RestartVdd()) {
                return;
            }
        }

        StartClDvfs();
    }

}
