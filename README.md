# MSP430FR6989 Bare-Metal Cooperative Real-Time Scheduler & Parking Radar

> **Zero-DriverLib, register-level embedded C firmware** for the **TI MSP-EXP430FR6989 LaunchPad**: deterministic cooperative task scheduler (`200 ms` minor cycle, `10 s` major cycle), per-task **WCET (Worst-Case Execution Time) profiling**, ultrasonic distance measurement (`HC-SR04`), dual-axis ADC joystick (`HW-504`), segmented `LCD_C` driver (`FH-1138P`), internal temperature sensing via TLV calibration, **115200-baud UART CSV telemetry**, and a **host PC GCC simulation harness**.

---

## 1. System Architecture & Real-Time Visuals

| Deterministic 6-Task Scheduler Gantt (`200 ms` Minor Cycle) | Hardware Wiring & Pinout Diagram |
| :---: | :---: |
| ![Scheduler Gantt](assets/scheduler_gantt_FR6989.png) | ![Wiring Diagram](assets/schema_conexiuni_FR6989.png) |

---

## 2. Bare-Metal Firmware Architecture (`src/`)

Written directly against the MSP430FR6989 Family User's Guide registers (zero HAL / zero TI DriverLib):

* **Clock Tree (`main.c`):** `MCLK = 8 MHz`, `SMCLK = 4 MHz`, `ACLK = 32.768 kHz` (`XT1`), `PM5CTL0 &= ~LOCKLPM5`.
* **Timers (`timer.c`):** `TA0` hardware tick interrupt (`ACLK/8`, `CCR0 = 819` → `200 ms` minor cycle) + free-running `TA1` microsecond profiler (`SMCLK/4 = 1 MHz`, `1 tick = 1 µs`) for live WCET instrumentation.
* **Ultrasonic Driver (`hcsr04.c`):** Non-blocking timeout capture on `P2.6` (TRIG) / `P2.7` (ECHO via `5 V → 3.3 V` divider) with 5-sample median filtering.
* **ADC12_B (`adc.c` & `joystick.c`):** Multi-channel reads for `HW-504` (`P8.4/A7`, `P8.5/A6`) + internal temperature sensor (`A30`, `Vref = 2.5 V`) calibrated directly from factory TLV registers (`0x1A22`/`0x1A24`).
* **Segmented Display (`lcd.c`):** Direct `LCD_C` register driver for onboard `FH-1138P` (distance, threshold, temperature views + 6-bar proximity graph + alarm/TX indicators).
* **Telemetry (`uart.c`):** Backchannel `eUSCI_A1` (`P3.4/P3.5`) @ `115200 8N1` streaming live CSV rows (`TICK,DIST_CM,PRAG_CM,TEMP_X10,...,L1..W6,OVR_TOT`) and round-robin WCET diagnostics.

---

## 3. Cooperative Task Schedule (`TASK_COUNT = 6`)

| Index | Task | Period | Offset | State Machine Behavior |
| :---: | :--- | :---: | :---: | :--- |
| `0` | `task1_sensor` | `400 ms` (`2` ticks) | `0` | Non-blocking HC-SR04 capture → 5-sample median filter → internal temperature ADC read |
| `1` | `task2_input` | `200 ms` (`1` tick) | `0` | Samples joystick (`VRx/VRy/SW`) + onboard `S1`/`S2`, adjusts alarm threshold (`10–150 cm`) & LCD screen |
| `2` | `task3_process` | `200 ms` (`1` tick) | `200 ms` | 4-sample moving average temperature, proximity threshold comparator, red/green LED + bargraph state |
| `3` | `task4_lcd` | `200 ms` (`1` tick) | `200 ms` | Updates `FH-1138P` alphanumeric segments (`DIST` / `PRAG` / `TEMP`) & 6-segment bargraph |
| `4` | `task5_report` | `2.0 s` (`10` ticks) | `2.0 s` | Streams structured CSV telemetry frame over `115200` baud UART |
| `5` | `task6_diag` | `5.0 s` (`25` ticks) | `5.0 s` | Prints per-task `runs`, `lastExecUs`, `wcetUs`, CPU cycles, and overrun counters |

---

## 4. Host PC Unit/Simulation Harness (No Hardware Needed to Test Logic)

The scheduler, state machines, joystick logic, and LCD formatter compile cleanly with standard `gcc` on Windows/Linux using mocked peripheral registers in [`pc_test/`](pc_test/):

```bash
gcc -std=c11 -Wall -Wextra -DPC_SIM_HOST -I pc_test -I src \
    -o pc_test/harness pc_test/harness.c pc_test/adc_mock.c \
    src/scheduler.c src/task.c src/gpio.c src/joystick.c src/lcd.c
./pc_test/harness
```

To deploy to hardware: create a TI Code Composer Studio project targeting **MSP430FR6989**, import `src/*.c` and `src/*.h` (exclude `pc_test/`), build, flash, and open the `MSP Application UART1` serial port at `115200 8N1`.

---

*Engineered by **David Pocol** — Bare-Metal Embedded & Hardware Systems Engineer.*
