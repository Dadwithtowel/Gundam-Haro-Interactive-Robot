# Gundam-Haro-Interactive-Robot
DIY interactive Gundam Haro robot powered by an ESP32 featuring servo controlled ears, sound reactive animations, LED eyes, and interchangeable 3D printed limbs.

# Gundam Haro – Interactive ESP32 Robot

A 3D-printed interactive Haro inspired by the Gundam universe!

This project brings Haro to life using an ESP32 microcontroller, two micro servos for animated ears, LED eyes, and an INMP441 microphone for sound detection.

Haro features a startup animation, randomized idle movements, sound-reactive animations, and several personality routines.

## Features

- ESP32-powered animation control
- Two MG90S servos for independent ear movement
- INMP441 microphone for sound detection
- Two LED eyes with adjustable brightness
- Randomized idle animations
- Multiple ear movement routines
- Interchangeable arms and legs using twist-lock connections
- Compact internal electronics

## Hardware

- ESP32-WROOM-32 development board
- 2 × MG90S micro servos
- 1 × INMP441 I2S microphone
- 2 × warm white LEDs
- External 5V servo power supply
- 1000µF capacitor for servo power stabilization
- 3D-printed Haro body and components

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

Full step-by-step assembly guide: [Add Instructables link]

## Firmware

The ESP32 firmware controls the ear servos, LED eyes, microphone input, startup sequence, and idle animations.

Upload the Arduino sketch using the Arduino IDE with the required ESP32 board support and libraries.

## Credits

Created by **dadwithtowel**.

PCB development supported by PCBWay.

Inspired by Haro from the Gundam franchise. Gundam and Haro are the intellectual property of their respective owners.

This is an unofficial fan-made project.
