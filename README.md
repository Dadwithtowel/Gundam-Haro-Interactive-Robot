# Gundam Haro – Interactive ESP32 Robot

A 3D-printed interactive Haro inspired by the Gundam universe.

This project brings Haro to life using an ESP32 microcontroller, two micro servos for animated ears, LED eyes, and an INMP441 microphone for sound detection.

Haro features a startup animation, randomized idle movements, sound reactive animations, and several personality routines.

[![Download Firmware](https://img.shields.io/badge/Download-Haro_Firmware-brightgreen?style=for-the-badge&logo=arduino)](https://github.com/Dadwithtowel/Gundam-Haro-Interactive-Robot/releases/latest)

[![3D Printing Files](https://img.shields.io/badge/Download-3D_Printing_Files-blue?style=for-the-badge)](https://www.thingiverse.com/thing:7418849)

## Project Resources

- [3D Printing Files – Thingiverse](https://www.thingiverse.com/thing:7418849)
- [Latest Firmware Release](https://github.com/Dadwithtowel/Gundam-Haro-Interactive-Robot/releases/latest)
- Full Step-by-Step Instructables Guide – Coming Soon
- Full YouTube Build Video – Coming Soon


## Features

- ESP32 powered animation control
- Two MG90S servos for independent ear movement
- INMP441 microphone for sound detection
- Two LED eyes with adjustable brightness
- Randomized idle animations
- Multiple ear movement routines
- Interchangeable arms and legs using twist lock connections
- Compact internal electronics

## Hardware

- ESP32-WROOM-32 development board
- 2 × MG90S micro servos
- 1 × INMP441 I2S microphone
- 2 × warm white LEDs
- External 5V servo power supply
- 1000µF capacitor for servo power stabilization
- 3D printed Haro body and components

## ESP32 Pinout

| Component | ESP32 GPIO |
|---|---|
| Left ear servo | GPIO 25 |
| Right ear servo | GPIO 26 |
| LED Eye 1 | GPIO 16 |
| LED Eye 2 | GPIO 17 |
| Optional WS2812B | GPIO 23 |
| INMP441 BCLK | GPIO 33 |
| INMP441 LRCLK | GPIO 27 |
| INMP441 DOUT | GPIO 32 |

**Power Note:** The servos use an external 5V supply with a common ground shared with the ESP32. The INMP441 operates at 3.3V.

## 3D Printing and Assembly

The Haro body is 3D printed, with removable arms and legs, articulated ears, and internal mounting locations for the electronics.

3D files: https://www.thingiverse.com/thing:7418849

Original Haro model: https://www.thingiverse.com/thing:6335808

Full step-by-step assembly guide: [Instructables link will be added still]

## Software Requirements

- Arduino IDE
- ESP32 board support by Espressif Systems
- ESP32Servo library

### Installing the Required Libraries

1. Open Arduino IDE.
2. Open Boards Manager.
3. Search for "esp32" and install the package by Espressif Systems.
4. Open Library Manager.
5. Search for "ESP32Servo" and install the library.
6. Select ESP32 Dev Module as your board if using a generic ESP32-WROOM-32 development board.

The I2S microphone driver (driver/i2s.h) is included with
the ESP32 board package and does not require a separate
library installation.


## Firmware Download and Installation

1. Download the repository using the green **Code** button and select **Download ZIP**.
2. Extract the ZIP file.
3. Open the `Gundam_HARO` folder.
4. Open `Gundam_HARO.ino` using the Arduino IDE.
5. Install the ESP32 board support and required libraries.
6. Select your ESP32 development board and the appropriate COM port.
7. Upload the sketch to your ESP32.

[Download the Haro Firmware](Gundam_HARO/Gundam_HARO.ino)

[Download Arduino IDE](https://www.arduino.cc/en/software)

The firmware controls Haro's startup sequence, ear movements, LED eyes, sound detection, and randomized personality animations.

## Credits

Created by **dadwithtowel**.

PCB development supported by PCBWay.

Inspired by Haro from the Gundam franchise. Gundam and Haro are the intellectual property of their respective owners.

## Licensing

The original firmware provided in this repository is released
under the MIT License.

The 3D models are distributed separately through Thingiverse
and remain subject to their respective Creative Commons
licensing terms.

- [Modified Haro 3D Models](https://www.thingiverse.com/thing:7418849)
- [Original Haro 3D Model](https://www.thingiverse.com/thing:6335808)

This is an unofficial, fan-made Gundam project and is not
affiliated with or endorsed by the Gundam franchise owners.

