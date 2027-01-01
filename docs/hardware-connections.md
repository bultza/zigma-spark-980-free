# Hardware connections

GPIO: orange · UART: blue · SPI: purple. The reset line from the AM380 (grey) comes from the [AM580 module pin table](am580/README.md#forum-datasheet-incomplete); its AM580-side pin is not identified.

The picture in the main README, [hardware-connections.svg](hardware-connections.svg), is rendered from [hardware-connections.dot](hardware-connections.dot) with `dot -Tsvg hardware-connections.dot -o hardware-connections.svg`. Keep it and the diagram below in sync.

```mermaid
flowchart LR
    LIDAR["LiDAR"]
    CPU["AM580<br/>Linux processor"]
    MCU["AM380<br/>Microcontroller"]
    NOR["NOR Flash<br/>32 MiB"]
    DEBUG["Debug console"]
    WIFI["Wi-Fi"]
    AUDIO["Audio output stage"]
    SPEAKER["Speaker"]
    BUTTONS["Buttons"]
    LEDS["LEDs"]
    MOTORS["Motors"]
    FANS["Fans"]
    SENSORS["Sensors"]

    LIDAR -->|"UART1 · /dev/ttyS1<br/>LiDAR data (receive only)"| CPU
    LIDAR <-.-|"GPIO34 · Laser enable"| CPU
    NOR <-->|"SPI0 · CS0<br/>spi0.0 · MTD"| CPU
    DEBUG <-->|"UART2 · /dev/ttyS2"| CPU

    CPU <-->|"SPI0 · CS1<br/>/dev/spidev0.1"| MCU
    CPU <-->|"UART0 · /dev/ttyS0<br/>Logs / firmware update"| MCU
    CPU -.->|"GPIO35 · Startup pulse<br/>Exact role unconfirmed"| MCU
    CPU -.->|"GPIO148 · Reset sequence"| MCU
    CPU -.->|"GPIO165 · Bootloader control<br/>Exact pin role unconfirmed"| MCU
    MCU -.->|"Reset of AM580 · module pin 16<br/>AM580-side pin unconfirmed"| CPU

    CPU <-->|"SDIO · Data"| WIFI
    CPU -.->|"GPIO146 · Power enable"| WIFI
    CPU <-.-|"GPIO132 · Wake-up input"| WIFI

    CPU -->|"Audio signal"| AUDIO
    CPU -.->|"GPIO147 · Audio enable"| AUDIO
    AUDIO --> SPEAKER

    MCU --- BUTTONS
    MCU --> LEDS
    MCU --> MOTORS
    MCU --> FANS
    MCU --- SENSORS

    linkStyle 0,3,5 stroke:#2563eb,stroke-width:3px,color:#2563eb
    linkStyle 2,4 stroke:#9333ea,stroke-width:3px,color:#9333ea
    linkStyle 1,6,7,8,11,12,14 stroke:#ea580c,stroke-width:3px,color:#ea580c

    style CPU fill:#dbeafe,stroke:#2563eb,stroke-width:3px
    style MCU fill:#dcfce7,stroke:#16a34a,stroke-width:3px
    style LIDAR fill:#ffedd5,stroke:#ea580c,stroke-width:2px
    style NOR fill:#f3e8ff,stroke:#9333ea,stroke-width:2px
```
