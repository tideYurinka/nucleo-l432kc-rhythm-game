# 4K Musical Game

> ⚠️ **Course Project** — This is a microelectronics course assignment, built for learning purposes only. Not intended for production use.

A **4-key rhythm game** on the STM32L432KCU6 (Nucleo-L432KC) — hit falling notes to the beat with capacitive touch keys, real-time OLED display, and DAC-driven audio feedback.

## Hardware

| Component | Detail |
|-----------|--------|
| MCU | STM32L432KCU6 (Nucleo-L432KC) |
| Display | 0.96" OLED (I2C) |
| Input | 4× capacitive touch keys + 1× mechanical key|
| Audio | DAC + DMA + LM386 + Speaker |

## Features

- Menu system (START / SETTING)
- Adjustable speed, difficulty, BPM, note count
- Multi-note support
- 50fps game loop with real-time scoring
- Audio feedback (click, clear, fail sounds)


## Disclaimer

This project was built as a **university course assignment**. Code quality, hardware reliability, and gameplay polish are not production-grade — expect rough edges, hacks, and shortcuts that made sense under a deadline. Use at your own learning pleasure.
