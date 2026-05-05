# BLE Jamming Project

Final project for MicroControllers, characterizing how Bluetooth Low Energy's
Adaptive Frequency Hopping (AFH) responds to controlled interference.

## Overview

This project uses two nRF24L01+ radio modules driven by an ESP32 to generate
constant-carrier interference across the 2.4 GHz band. Two jamming approaches
were implemented and compared: a broadband approach that covers the entire band,
and a BLE-targeted approach that focuses only on the channels BLE uses. Three
buttons let you switch between modes during testing.


## Hardware

- ESP32 development board
- 2x nRF24L01+ radio modules
- 2x 10 µF decoupling capacitors (soldered to each module's VCC/GND)
- 3x momentary push buttons
- Breadboard and jumper wires

## Code

The `code/` folder contains three Arduino sketches:

- `jamV2.ino` — broadband mode only, the original prototype
- `jamV3.ino` — BLE-targeted mode only
- `jamV4.ino` — both modes plus an off mode, switchable with buttons

Pin assignments and full setup details are in the report.

## Authors
Aiden McHugh

- [Your Name]
- [Partner's Name]
