# TU Delft CTF 2026 Hardware Firmware Starter

This repository contains all you need to get started making your own firmware for the TU Delft CTF 2026 hardware badge. You can write firmware for the ESP32 or gateware for the FPGA (or both!).

## Development
The easiest way to get started developing is to use the provided devcontainer. You can use the [VSCode extension](https://marketplace.visualstudio.com/items?itemName=ms-vscode-remote.remote-containers) and select `Dev Containers: Reopen in Container` from the command palette. 
### Directory structure
```text
TUDCTF-2026-firmware/
├── ESP/
│   ├── main/               Source code for the microcontroller firmware
│   ├── CMakeLists.txt      CMake configuration
│   └── sdkconfig.defaults  Default configuration for Espressif's IoT Development Framework
├── RTL/                    Source files for the FPGA gateware
├── FPGA/                   FPGA configuration files
├── scripts/                Scripts for common development operations
├── bitstreams/             Generated bitstreams for the FPGA
└── tooling/                (See next paragraph)
```
### If you want to modify the FPGA
If you want to modify the FPGA gateware, you will need some additional tooling to create the bitstream. You need to put three files in the `tooling` directory in the repository root, and the devcontainer will set things up automatically.
```text
tooling/
├── QuartusLiteSetup-25.1std.0.1129-linux.run
├── cyclone-25.1std.0.1129.qdz
└── Supra-2026.03.b0-a052d0a8-all.tar.gz
```
You can get Quartus and Cyclone from [Altera](https://www.altera.com/downloads/fpga-development-tools/quartus-prime-lite-edition-design-software-version-25-1-linux) (switch to the `Individual Files` tab).
For Supra, the [official](https://www.agm-micro.com/products.aspx?id=77&lang=en&p=2075) downloads are hosted on Baidu, which is hard to access without a Chinese phone number (and difficult to navigate if you do not speak Chinese). Luckily, some people have archived the software over on the [internet archive](https://archive.org/download/agm-micro/FPGA).
### Available scripts
We have a few scripts to make development easier:

```bash
./scripts/build.sh # Builds the ESP firmware (does not regenerate bitstreams)
./scripts/flash.sh -p /dev/ttyACM0 # Builds and flashes the firmware to the provided board
./scripts/reconfigure.sh # Reconfigures the development environment (use this if you add e.g. dependencies to the project)
./scripts/generate_bitstream.sh # Synthesizes the RTL
```

## ESP32
The board has an ESP32 (`ESP32-S3-WROOM-1` to be specific), which is a dual-core microcontroller that has on-board wifi and bluetooth capabilities. It has 8MB of flash storage and 512KB of RAM. The ESP32 is the chip connected to the USB port, so this is what you'll connect to. We recommend architectures where the user interacts with the ESP32, and the ESP communicates with the FPGA and sends the result back to the user.

## FPGA
The board has a `AG10KL144H`, which is an FPGA (Field-Programmable Gate Array), which is effectively reprogrammable hardware. You describe your hardware in a Hardware Description Language (usually `VHDL`, `Verilog` or `SystemVerilog`), which then gets converted to a bitstream that can be programmed into the FPGA chip. From then, it starts behaving like the hardware that you described. In this repository, we have set up an extremely basic 16-bit processor in SystemVerilog. It communicates with the ESP over `SPI` (Serial Peripheral Interface),
### Interacting with the FPGA
The board has a ton of GPIO pins you can use to communicate with your hardware design, but the easiest way is to talk to the ESP32. The pins of the ESP's fast SPI controller are connected to the FPGA, which means you can use the built-in SPI implementation of the ESP to talk to the FPGA. The FPGA does not have an SPI controller by default, so you will need to implement this yourself. Also note that SPI only describes how to get bits to and from components (the ESP and FPGA in this case), not what they do with that information. As such, designing a protocol for your FPGA hardware is entirely up to you as well!
### Programming the FPGA
The FPGA is wiped when power is removed, so the firmware needs to program the FPGA on every boot. We recommend embedding the bitstream directly in the firmware (the repository is set up to do this), as it is a relatively small file. You can also opt to stream the bitstream over USB if you would like, but keep in mind this comes with extra setup as you need to do this on every boot. The sequence needed to program the bitstream is as follows:
- Power the FPGA by setting `GPIO16` high.
- Pulse `GPIO6` low for a brief moment.
- Wait for `nSTATUS` on `GPIO7` to be high.
- Send gateware (the bitstream) over `DATA0` (on `GPIO5`) and `DCLK` (on `GPIO4`).
- Wait for `CONF_DONE` (on `GPIO8`) to be high.
- Send eight startup pulses on `DCLK`, then wait briefly for initialization.
- Enable the FPGA's clock by setting `GPIO18` high.

## Accelerometer
the board has a `QMA6100P` accelerometer connected to the ESP32 over I2C. `SDA` is connected on `GPIO35` and `SCL` is connected on `GPIO36` 

## Touch sensor
The board has a capacitive touch sensor (the flame between the USB port and ESP32), which you can use on `GPIO2`.

## LEDs
The board has a couple of LEDs. Some are connected to the ESP and some are connected to the FPGA. LED1 is on the very bottom of the board, and LEDs 6-15 are placed in a row. The LEDs connected to the FPGA are all green.
| LED           | Connected Component | Pin #    |
| ------------- | ------------------- | -------- |
| White         | ESP32               | `GPIO1`  |
| Green         | ESP32               | `GPIO21` |
| Yellow        | ESP32               | `GPIO47` |
| Red           | ESP32               | `GPIO48` |
| LED1 (status) | FPGA                | 119      |
| LED6          | FPGA                | 111      |
| LED7          | FPGA                | 115      |
| LED8          | FPGA                | 121      |
| LED9          | FPGA                | 125      |
| LED10         | FPGA                | 127      |
| LED11         | FPGA                | 129      |
| LED12         | FPGA                | 133      |
| LED13         | FPGA                | 136      |
| LED14         | FPGA                | 138      |
| LED15         | FPGA                | 143      |

## Shift register 
The board has a `74HC164` connected to the ESP, which is a serial-in parallel-out shift register. You can clock in data through `GPIO39` (the clock is on `GPIO37`), and read it back through `Qc` on `GPIO38`. The reset pin is connected to `GPIO40`. Note that the other outputs are not connected.

## Additional pin info

| ESP32 GPIO | ESP pin | Signal | FPGA pin |
| ---------- | ------- | ------ | -------- |
| GPIO4 | 4 | DCLK | 12 |
| GPIO5 | 5 | DATA0 | 13 |
| GPIO6 | 6 | nCONFIG | 14 |
| GPIO7 | 7 | nSTATUS | 9 |
| GPIO8 | 12 | CONF_DONE | 92 |
| GPIO10 | 18 | SPI_CS | 64 |
| GPIO11 | 19 | SPI_MOSI | 66 |
| GPIO12 | 20 | SPI_SCK | 67 |
| GPIO13 | 21 | SPI_MISO | 65 |
| GPIO14 | 22 | IRQ | 73 |
| GPIO15 | 8 | FAULT | 75 |
| GPIO17 | 10 | READY | 74 |

| ESP32 GPIO | ESP pin | Signal |
| ---------- | ------- | ------ |
| GPIO0 | 27 | BOOT button |
| EN | 3 | RESET button |
| GPIO1 | 39 | White LED |
| GPIO2 | 38 | Breakout / touch |
| GPIO3 | 15 | Breakout |
| GPIO9 | 17 | Breakout |
| GPIO16 | 9 | FPGA core power enable |
| GPIO18 | 11 | FPGA oscillator enable |
| GPIO19 | 13 | USB D- |
| GPIO20 | 14 | USB D+ |
| GPIO21 | 23 | Breakout / green LED |
| GPIO35 | 28 | QMA6100P I2C SDA |
| GPIO36 | 29 | QMA6100P I2C SCL |
| GPIO37 | 30 | 74HC164 CLK (pin 8) |
| GPIO38 | 31 | 74HC164 Qc (pin 5) |
| GPIO39 | 32 | 74HC164 A (pin 1) |
| GPIO40 | 33 | 74HC164 CLR (pin 9) |
| GPIO41 | 34 | Breakout |
| GPIO42 | 35 | Breakout |
| GPIO43 | 37 | UART TX |
| GPIO44 | 36 | UART RX |
| GPIO45 | 26 | Breakout / strapping |
| GPIO46 | 16 | Breakout / strapping |
| GPIO47 | 24 | Breakout / yellow LED |
| GPIO48 | 25 | Breakout / red LED |

| FPGA pin | Signal |
| -------- | ------ |
| 15 | JTAG TDI |
| 16 | JTAG TCK |
| 18 | JTAG TMS |
| 20 | JTAG TDO |
| 21 | nCE (GND) |
| 76 | TEST |
| 94 | MSEL0 (GND) |
| 96 | MSEL1 (GND) |
| 97 | MSEL2 (GND) |
| 119 | STATUS / LED1 |
| 111 | LED6 |
| 115 | LED7 |
| 121 | LED8 |
| 125 | LED9 |
| 127 | LED10 |
| 129 | LED11 |
| 133 | LED12 |
| 136 | LED13 |
| 138 | LED14 |
| 143 | LED15 |

| JTAG header pin | Signal |
| --------------- | ------ |
| 1 | TDI |
| 2 | TDO |
| 3 | TCK |
| 4 | TMS |
| 5 | GND |
| 6 | 3.3V |

| Header pin | J1 | J2 | J3 | J4 |
| ---------- | -- | -- | -- | -- |
| 1 | F_1 | F_38 | F_106 | F_144 |
| 2 | F_2 | F_39 | F_105 | F_142 |
| 3 | F_3 | F_42 | F_104 | F_141 |
| 4 | F_ASDO | F_43 | F_103 | F_137 |
| 5 | F_7 | F_44 | F_101 | F_135 |
| 6 | F_nCSO | F_46 | F_99 | F_132 |
| 7 | F_10 | F_49 | F_98 | F_128 |
| 8 | F_11 | F_50 | F_CLK4 | F_126 |
| 9 | F_CLK1 | F_51 | F_CLK5 | F_124 |
| 10 | F_CLK2 | F_52 | F_CLK6 | F_120 |
| 11 | F_28 | F_53 | F_CLK7 | F_114 |
| 12 | F_30 | F_54 | F_86 | F_113 |
| 13 | F_31 | F_55 | F_85 | F_112 |
| 14 | F_32 | F_58 | F_84 | F_110 |
| 15 | F_33 | F_59 | F_80 | GND |
| 16 | F_34 | F_60 | F_77 | 3.3V |
| 17 | — | F_68 | — | — |
| 18 | — | F_69 | — | — |
| 19 | — | F_70 | — | — |
