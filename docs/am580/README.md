# AM580 Linux SoC documentation

Research date: 2026-11-22. Datasheet added: 2026-12-01.

**No AM580 manufacturer datasheet or technical reference manual was located.**
The datasheet PDF in this directory comes from a forum post, not from Amicro
(see [Forum datasheet](#forum-datasheet-incomplete)). This note records the search
result; it is not a substitute for a manufacturer specification.

## Forum datasheet (incomplete)

| Local document | Pages | Source |
| --- | --- | --- |
| [AM580 Laser SLAM Algorithm Module Datasheet (English)](AM580_Laser_SLAM_Algorithm_Module_Datasheet_English.pdf) | 5 | [16RD forum post](https://bbs.16rd.com/thread-654076-1-1.html) |

The datasheet PDF was retrieved from the
[16RD forum post](https://bbs.16rd.com/thread-654076-1-1.html)
"一微 AM580 40×22mm 激光SLAM算法模块 规格书 datasheet" (posted 23 July 2026) and
translated from Chinese to English. It contains only the main post. The rest of
the post is hidden from guests, so it is not included. The figures keep the
16RD watermarks. Check the file against [SHA256SUMS](SHA256SUMS).

It describes the 40 × 22 mm AM580 module: a block diagram of the robot, the
module's internal units, its 40-pin interface (LiDAR UART, SPI and reset lines
to the AM380, SDIO Wi-Fi, audio, USB, debug UART) and its electrical limits.
Treat its specification numbers as unverified. For example, it lists 128 MB of
DDR, while the boot log of the Zigma Spark-980 (hardware version?)
(`hack/uart-boot-original.txt`) shows `DRAM: 64 MiB`.

### What the pin table and block diagram tell us

Pin numbers are the module's own (1–40). Where a Linux device or GPIO is
named, it comes from this project's earlier work
([hardware-connections.md](../hardware-connections.md)), not from the datasheet.

| Module pins | Signal | What it means for this robot |
| --- | --- | --- |
| 8, 12 | `RADAR_RX`, `RADAR_PWR_EN` | The LiDAR link is **one-way**: the module only receives (`/dev/ttyS1`). Pin 12 switches the LiDAR's power (GPIO34, "Laser enable"). |
| 13–15, 18, 19 | `SPI_MOSI/MISO/CLK`, `HOSLAM_SPI_SS`, `HOSLAM_SPI_IRQ` | The SPI link to the AM380, with the AM580 as master. Matches `/dev/spidev0.1` and `/dev/spi_irq`, both held by `demo_rplidar`. |
| 17, 21 | `UART2_AM380E_TO_AM580`, `UART2_AM580_TO_AM380` (named `UART2_AM380_TO_AM380E` in the pin table; the module drawing's name is used here) | A UART between the two chips. It is `/dev/ttyS0`: the AM380 log and firmware-update port. In normal operation no process holds it open. The app server opens it only in a factory "380 upgrade test", after stopping navigation, and navigation has an AM380 log reader (`DEV_HOSLAM_380_LOG`, default `/dev/ttyS0`) that was not active when checked. |
| 22 | `AM580_RESET_AM380` | The AM580 resets the AM380. This is the line `hold380` uses (GPIO148, "Reset sequence"). |
| 16 | `AM380E_RESET_AM580` | **The AM380 can reset the AM580.** The AM580-side pin is not identified. |
| 5, 6 | `USB_DP`, `USB_DM` | A USB port. No doc covered it before. The app server has a factory test that loads the USB gadget serial driver (`g_serial`) and opens `/dev/ttyGS0`, so the port is used in device mode at least there. Whether it also offers a USB recovery boot mode (like FEL on the Allwinner V3s) is **not confirmed**. |
| 20, 23 | `AUDIO_EN`, `AUDIO_L` | Amplifier enable (GPIO147) and a single audio channel. |
| 30 | `WIFI_WAKE` | The datasheet says output; this project's diagram says input (GPIO132). **Unresolved.** |
| 10, 11 | `DEBUG_TX`, `DEBUG_RX` | The debug console, `/dev/ttyS2`. |

The block diagram puts the remote control, buttons, wall and cliff sensors,
odometer, gyroscope, ToF sensor and charging on the AM380E motion-control
board. This fits the observation that the IR remote never reaches Linux as a
device, and explains why `S51hoslam` passes gyroscope (`GYRO_*`) and ToF
(`TOF_*`) calibration to navigation: the readings arrive from the AM380 over
SPI.

## Identification

The project identifies the Linux processor as Amicro AM580, with device-tree
compatible `amicro,am580`; see the [hardware overview](../../README.md) and
[main-board photograph](../../images/zigma_logic_board_AM580_top.jpg).
It is separate from the [AM380 chassis MCU](../am380/README.md).

Amicro's [official history](https://www.amicro.com.cn/en/article/about-history)
identifies AM580 as a dedicated LiDAR-navigation chip, with successful tape-out
in its 2017–2018 period. This establishes the product identity, not its pinout,
electrical specifications or register map.

## Search results and limits

English and Chinese searches covered AM580 with Amicro, datasheet, PDF,
芯片, 数据手册 and 手册, plus GitHub-targeted searches. No matching datasheet
was found among the returned results or the locally indexed project PDFs.
The [current manufacturer catalogue](https://www.amicro.com.cn/en/products)
was accessible, but no AM580 datasheet was retrieved from it. This is a
search result, not proof that a document does not exist or is necessarily
restricted by an NDA.

Many AM580 results describe a chemical compound, an AM-580 radio, or unrelated
semiconductors containing a similar part number. Those documents must not be
used as AM580 SoC documentation. The AM380 patent in the adjacent directory is
also not an AM580 datasheet.

## Documents to request from Amicro

Use the [manufacturer contact page](https://www.amicro.com.cn/en/contact) to
request the AM580 datasheet and technical reference manual, including package
pinout, electrical limits, clock/reset/power management, boot modes, memory map,
and peripheral register descriptions. Hardware design guidelines, errata and
Linux BSP documentation would also be useful. Ask whether the documents may be
redistributed before adding any privately supplied material to this repository.

No manufacturer message was sent. No robot connection or hardware operation
was performed during this search.
