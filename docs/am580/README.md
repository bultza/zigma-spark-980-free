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
