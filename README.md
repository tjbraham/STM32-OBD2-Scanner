# Bare-Metal STM32 OBD-II Automotive Diagnostic Scanner

A bare-metal automotive diagnostic scanner written in C for the **STM32F103 (ARM Cortex-M3)** without HAL or RTOS abstractions. Every peripheral driver—clock tree, CAN 2.0A, I2C, UART, GPIO, and SysTick—is configured directly at the CMSIS register level to query live vehicle telemetry and manage Diagnostic Trouble Codes (DTCs) over a standard 500 kbps OBD-II CAN bus.

## Key Features

* **Zero-HAL Bare-Metal Architecture:** Manual 72 MHz PLL clock configuration (36 MHz APB1 for CAN/USART2/I2C1) and custom register-level peripheral drivers in C.
* **500 kbps CAN 2.0A Driver:** Configured with an 83.3% sample point (18 Tq), 3-mailbox TX arbitration, hardware 32-bit identifier mask filtering (`0x7E8`–`0x7EF`), RX FIFO draining, and automatic bus-off recovery (`ABOM`).
* **SAE J1979 OBD-II Protocol Layer:**
  * **Mode 01 (Live Data):** Engine RPM, Vehicle Speed (MPH), and Coolant Temperature (°F) using fixed-point integer math (no software floating-point overhead).
  * **Mode 03 (Read DTCs):** Decodes stored powertrain, chassis, body, and network fault codes.
  * **Mode 04 (Clear DTCs):** Confirmation-gated over Bluetooth or 3s button hold to prevent accidental fault erasure.
* **Dual Interface:** Real-time I2C OLED display with debounced push-button cycling (`PB12`) paired with a 9600-baud bidirectional Bluetooth SPP serial console.
* **Compile-Time Loopback Harness:** Single-macro switch (`BENCH_LOOPBACK_TEST`) toggles between internal hardware CAN loopback with mock ECU responses and live vehicle operation.

## Hardware Architecture

| Subsystem | STM32 Peripheral | Pins | Notes |
| :--- | :--- | :--- | :--- |
| **CAN Bus** | `CAN1` (500 kbps) | `PA11` (RX), `PA12` (TX) | Wired to 3.3V CAN transceiver (`CANH` → OBD Pin 6, `CANL` → Pin 14, `GND` → Pin 5) |
| **Bluetooth Console** | `USART2` (9600 8N1) | `PA2` (TX), `PA3` (RX) | Crossed over (`TX ↔ RX`) to Bluetooth SPP module |
| **Display** | `I2C1` | `PB6` (SCL), `PB7` (SDA) | 128×64 monochrome OLED status display |
| **Mode Input** | `GPIOB` | `PB12` | Software-debounced momentary push button |

> **Power Note:** Powered via 5V USB (or regulated 5V supply). OBD-II Pin 16 (+12V battery) is left disconnected and insulated.

## Operating Modes & Bluetooth Commands

Press the hardware button on `PB12` or send commands over the paired Bluetooth serial port (**9600 baud, 8N1**):

* **`n`** — Cycle through modes (`Engine RPM` → `Vehicle Speed` → `Coolant Temp` → `Read DTCs` → `Clear DTCs`)
* **`r`** — Re-trigger a Mode 03 DTC scan (when in `Read DTCs` mode)
* **`c`** — Confirm and transmit a Mode 04 DTC erase request (when in `Clear DTCs` mode)

## Bench Testing vs. Live Vehicle Mode

Switch between desk loopback verification and a live vehicle bus using the master macro in `Inc/can.h`:

```c
#define BENCH_LOOPBACK_TEST 1  // 1 = Hardware CAN loopback + mock ECU frames
                               // 0 = Live 500 kbps vehicle CAN bus
```

* **`1` (Bench Mode):** Enables `CAN_BTR_LBKM`, opens Filter Bank 0 to all IDs, and injects simulated `0x7E8` ECU frames (climbing RPM, 55 MPH, 194 °F, `P0171` / `P0300`) through the real bxCAN hardware.
* **`0` (Vehicle Mode):** Disables loopback and locks Filter Bank 0 to standard 11-bit ECU response frames (`0x7E8`–`0x7EF`).

## Build & Debug

Built with **CMake**, **ARM GCC** (`arm-none-eabi-gcc`), and **VS Code** using the STM32CubeIDE extension and an **ST-Link V2** over SWD:

1. Clone the repository and open the workspace in VS Code with the STM32Cube bundles (`gnu-tools-for-stm32`, `programmer`, `stlink-gdbserver`) installed.
2. Set `BENCH_LOOPBACK_TEST` in `Inc/can.h` for bench (`1`) or vehicle (`0`) operation.
3. Build, flash, and launch a live GDB debug session via **F5** (`STM32Cube: Launch ST-Link GDB Server`).
