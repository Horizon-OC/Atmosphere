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
#include "pcv_clkrst_pmu.hpp"
#include "../pcv_device_handle.hpp"
#include "../pcv_hardware_type.hpp"
#include "../rgltr/pcv_rgltr_device_handle.hpp"
#include "../rgltr/pcv_rgltr_control.hpp"
#include "pcv_clkrst_dvfs_rail.hpp"
#include "vapours/results/results_common.hpp"

namespace ams::pcv::clkrst {

    namespace {

        DeviceHandle g_vdd_cpu_handle;
        DeviceHandle g_vdd_gpu_handle;
        DeviceHandle g_vdd_soc_handle;

    }

    u32 T21xGetVoltage(DvfsRailType rail) {
        u32 voltage_uv = 0;
        switch (rail) {
            case DvfsRailType_Cpu: R_DISCARD(rgltr::GetVoltageImpl(g_vdd_cpu_handle.device_index, voltage_uv)); break;
            case DvfsRailType_Gpu: R_DISCARD(rgltr::GetVoltageImpl(g_vdd_gpu_handle.device_index, voltage_uv)); break;
            case DvfsRailType_Soc: R_DISCARD(rgltr::GetVoltageImpl(g_vdd_soc_handle.device_index, voltage_uv)); break;
        }

        return voltage_uv;
    }

    Result T21xSetVoltage(DvfsRailType rail, u32 voltage_uv) {
        switch (rail) {
            case DvfsRailType_Cpu: R_RETURN(rgltr::SetVoltageImpl(g_vdd_cpu_handle.device_index, voltage_uv));
            case DvfsRailType_Gpu: R_RETURN(rgltr::SetVoltageImpl(g_vdd_gpu_handle.device_index, voltage_uv));
            case DvfsRailType_Soc: R_RETURN(rgltr::SetVoltageImpl(g_vdd_soc_handle.device_index, voltage_uv));
        }

        R_SUCCEED();
    }

    /* TODO: Other pmu functions. */

    void InitializePmu() {
        const auto &info = GetBoardInfo();
        /* initialize all vdd handles. */
        switch (info.regulator_variant) {
            case rgltr::RegulatorVariant_Erista_Max77621: {
                rgltr::InitializeHandleByName(std::addressof(g_vdd_cpu_handle), "max77621_cpu");
                rgltr::InitializeHandleByName(std::addressof(g_vdd_gpu_handle), "max77621_gpu");
                break;
            }
            case rgltr::RegulatorVariant_Mariko_Max77812_A:
            case rgltr::RegulatorVariant_Mariko_Max77812_B: {
                rgltr::InitializeHandleByName(std::addressof(g_vdd_cpu_handle), "max77812_cpu");
                rgltr::InitializeHandleByName(std::addressof(g_vdd_gpu_handle), "max77812_gpu");
                break;
            }
            /* NOTE: Nintendo initializes a pwm0 register for the gpu handle on the default case. */
            /* This regulator seemingly doesn't exist, what is it? */
        }

        rgltr::InitializeHandleByName(std::addressof(g_vdd_soc_handle), "max77620_sd0");
    }

}
