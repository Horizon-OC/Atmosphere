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
#include "../pcv_hardware_type.hpp"
#include "../pcv_device_registry.hpp"
#include "pcv_clkrst_device.hpp"
#include "pcv_clkrst_clock.hpp"

namespace ams::pcv::clkrst {

    namespace {

        constinit ClkrstDevice g_device_table[] = {
            { ModuleId_CpuBus,            Module_Cpu             },
            { ModuleId_Gpu,               Module_Gpu             },
            { ModuleId_I2s1,              Module_I2s1            },
            { ModuleId_I2s2,              Module_I2s2            },
            { ModuleId_I2s3,              Module_I2s3            },
            { ModuleId_Pwm,               Module_Pwm             },
            { ModuleId_I2c1_Alias,        Module_I2c1            },
            { ModuleId_I2c2_Alias,        Module_I2c2            },
            { ModuleId_I2c3_Alias,        Module_I2c3            },
            { ModuleId_I2c4_Alias,        Module_I2c4            },
            { ModuleId_I2c5_Alias,        Module_I2c5            },
            { ModuleId_I2c6_Alias,        Module_I2c6            },
            { ModuleId_Spi1_Alias,        Module_Spi1            },
            { ModuleId_Spi2_Alias,        Module_Spi2            },
            { ModuleId_Spi3_Alias,        Module_Spi3            },
            { ModuleId_Spi4_Alias,        Module_Spi4            },
            { ModuleId_Disp1,             Module_Disp1           },
            { ModuleId_Disp2,             Module_Disp2           },
            { ModuleId_Isp,               Module_Isp             },
            { ModuleId_Vi,                Module_Vi              },
            { ModuleId_Sdmmc1,            Module_Sdmmc1          },
            { ModuleId_Sdmmc2,            Module_Sdmmc2          },
            { ModuleId_Sdmmc3,            Module_Sdmmc3          },
            { ModuleId_Sdmmc4,            Module_Sdmmc4          },
            { ModuleId_Owr,               Module_Owr             },
            { ModuleId_Csite,             Module_Csite           },
            { ModuleId_Tsec,              Module_Tsec            },
            { ModuleId_Mselect,           Module_Mselect         },
            { ModuleId_Hda2codec_2x,      Module_Hda2codec2x     },
            { ModuleId_Actmon,            Module_Actmon          },
            { ModuleId_I2c_Slow,          Module_I2cSlow         },
            { ModuleId_Sor1,              Module_Sor1            },
            { ModuleId_Sata,              Module_Sata            },
            { ModuleId_Hda,               Module_Hda             },
            { ModuleId_Xusb_Core_Host,    Module_XusbCoreHostSrc },
            { ModuleId_Xusb_Falcon,       Module_XusbFalconSrc   },
            { ModuleId_Xusb_Fs,           Module_XusbFsSrc       },
            { ModuleId_Xusb_Core_Dev,     Module_XusbCoreDevSrc  },
            { ModuleId_Xusb_Ss_Hostdev,   Module_XusbSsSrc       },
            { ModuleId_UartA_Alias,       Module_UartA           },
            { ModuleId_UartB_Alias,       Module_UartB           },
            { ModuleId_UartC_Alias,       Module_UartC           },
            { ModuleId_UartD_Alias,       Module_UartD           },
            { ModuleId_Host1x,            Module_Host1x          },
            { ModuleId_Entropy,           Module_Entropy         },
            { ModuleId_Soc_Therm,         Module_SocTherm        },
            { ModuleId_Vic,               Module_Vic             },
            { ModuleId_Nvenc,             Module_Nvenc           },
            { ModuleId_Nvjpg,             Module_Nvjpg           },
            { ModuleId_Nvdec,             Module_Nvdec           },
            { ModuleId_Qspi,              Module_Qspi            },
            { ModuleId_Vi_I2c,            Module_ViI2c           },
            { ModuleId_Tsecb,             Module_Tsecb           },
            { ModuleId_Ape,               Module_Ape             },
            { ModuleId_Aclk,              Module_AudioDsp        },
            { ModuleId_Uartape,           Module_AudioUart       },
            { ModuleId_Emc,               Module_Emc             },
            { ModuleId_Plle0_0,           Module_Plle            },
            { ModuleId_Plle0_1,           Module_PlleHwSeq       },
            { ModuleId_Dsi,               Module_Dsi             },
            { ModuleId_Maud,              Module_Maud            },
            { ModuleId_Dpaux1,            Module_Dpaux1          },
            { ModuleId_Mipi_Cal,          Module_MipiCal         },
            { ModuleId_Uart_Fst_Mipi_Cal, Module_UartFstMipiCal  },
            { ModuleId_Osc,               Module_Osc             },
            { ModuleId_Sclk,              Module_SysBus          },
            { ModuleId_Sor_Safe,          Module_SorSafe         },
            { ModuleId_Xusb_Ss,           Module_XusbSs          },
            { ModuleId_Xusb_Host,         Module_XusbHost        },
            { ModuleId_Xusb_Dev,          Module_XusbDevice      },
            { ModuleId_Extperiph1,        Module_Extperiph1      },
            { ModuleId_Ahub,              Module_Ahub            },
            { ModuleId_Hda2hdmicodec,     Module_Hda2hdmicodec   },
            { ModuleId_Pllp5,             Module_Gpuaux          },
            { ModuleId_Usbd,              Module_UsbD            },
            { ModuleId_Usb2,              Module_Usb2            },
            { ModuleId_Pcie,              Module_Pcie            },
            { ModuleId_Afi,               Module_Afi             },
            { ModuleId_Pciexclk,          Module_PciExClk        },
            { ModuleId_Pex_Usb_Uphy,      Module_PExUsbPhy       },
            { ModuleId_Xusb_Padctl,       Module_XUsbPadCtl      },
            { ModuleId_Apbdma,            Module_Apbdma          },
            { ModuleId_Usb2_Trk,          Module_Usb2TrkClk      },
            { ModuleId_Plle0_2,           Module_XUsbIoPll       },
            { ModuleId_Plle0_3,           Module_XUsbIoPllHwSeq  },
            { ModuleId_Cec,               Module_Cec             },
            { ModuleId_Extperiph2,        Module_Extperiph2      },
            { ModuleId_Max,               Module_Count           },
        };

        constexpr size_t ClkrstDeviceCount = std::size(g_device_table);

        constinit ClkrstDeviceAlias g_device_alias_table[] = {
            { ModuleId_I2c1_Alias,  ModuleId_I2c1   },
            { ModuleId_I2c2_Alias,  ModuleId_I2c2   },
            { ModuleId_I2c3_Alias,  ModuleId_I2c3   },
            { ModuleId_I2c4_Alias,  ModuleId_I2c4   },
            { ModuleId_I2c5_Alias,  ModuleId_I2c5   },
            { ModuleId_I2c6_Alias,  ModuleId_I2c6   },
            { ModuleId_Spi1_Alias,  ModuleId_Spi1   },
            { ModuleId_Spi2_Alias,  ModuleId_Spi2   },
            { ModuleId_Spi3_Alias,  ModuleId_Spi3   },
            { ModuleId_Spi4_Alias,  ModuleId_Spi4   },
            { ModuleId_UartA_Alias, ModuleId_UartA  },
            { ModuleId_UartB_Alias, ModuleID_UartA2 },
            { ModuleId_UartC_Alias, ModuleId_UartC2 },
            { ModuleId_UartD_Alias, ModuleId_UartD2 },
            { ModuleId_UartB_Alias, ModuleId_UartB  },
            { ModuleId_UartC_Alias, ModuleId_UartC  },
            { ModuleId_UartD_Alias, ModuleId_UartD  },
        };

        constexpr size_t ClkrstDeviceAliasCount = std::size(g_device_alias_table);

        constinit DeviceRegistry<ClkrstDevice, ClkrstDeviceCount + ClkrstDeviceAliasCount> g_device_registry;

        bool NeedsRegistering(ClkrstDevice &device, bool is_mariko) {
            switch (device.module_id) {
                case ModuleId_Extperiph2: return is_mariko;
                case ModuleId_Owr:        return false; /* NOTE: Nvidia registers this with vcc_debug_ip enabled. */
                default:                  return true;
            }
        }

        inline void RegisterAlias(ClkrstDevice &device) {
            for (const auto &alias : g_device_alias_table) {
                if (alias.module_id == device.module_id) {
                    g_device_registry.Register(DeviceCode(alias.alias_id), std::addressof(device));
                }
            }
        }

        void RegisterModules(bool is_mariko) {
            for (auto &device : g_device_table) {
                /* Register all devices that need to be registered. */
                if (!NeedsRegistering(device, is_mariko)) {
                    continue;
                }

                /* Register the device. */
                g_device_registry.Register(DeviceCode(device.module_id), std::addressof(device));

                /* If it has an alias, register it as well. */
                RegisterAlias(device);
            }
        }
    }

    void Initialize() {
        RegisterModules(IsMariko());

        /* Entering hell. */
        InitializeClock();
    }

}
