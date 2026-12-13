# Smart Screen Distance Monitoring and Warning System

An embedded systems mini project (ICT 3143 – Embedded Systems Lab, MIT Manipal) built using the **LPC1768 ARM Cortex-M3** microcontroller and an **HC-SR04** ultrasonic sensor to monitor viewing distance from a computer screen and alert the user when they sit closer than **25 cm**.

## Features
- Real-time distance measurement using HC-SR04 echo pulse timing.
- Live distance and status readout on a 16x2 alphanumeric LCD (4-bit mode).
- Progressive 8-LED proximity bar indicator (lights up more LEDs as distance decreases).
- Audible wailing buzzer alert and `"TOO CLOSE!"` LCD warning below 25 cm.

## Hardware & Pin Mapping
| Component | LPC1768 Pins |
| :--- | :--- |
| HC-SR04 TRIG / ECHO | `P0.15` (out) / `P0.16` (in) |
| 16x2 LCD (D4–D7, RS, EN) | `P0.23–P0.26`, `P0.27`, `P0.28` |
| 8 On-board LEDs | `P1.23–P1.26` and `P2.10–P2.13` |
| Buzzer (Active High) | `P0.11` |

## Repository Contents
- [`src/main.c`](./src/main.c) — Complete Embedded C firmware for LPC1768.
- [`docs/report.pdf`](./docs/report.pdf) — Full lab report including block diagram, methodology, test results, and hardware setup photos.
