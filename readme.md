# RoboEyes ESP-IDF Pure

Animated robotic eyes for SSD1306 OLED displays using pure ESP-IDF.

## Features

- Pure ESP-IDF
- No Arduino dependency
- No LVGL dependency
- SSD1306 framebuffer rendering
- Emotional expressions
- Individual eye control
- Curiosity mode
- Cyclops mode
- Idle movement engine
- Automatic blinking
- Flicker effects
- Smooth animations
- Lightweight rendering

---

## Hardware

Tested with:

- Seeed Studio XIAO ESP32S3
- SSD1306 128x64 OLED I2C

## Pictures

![Demo 1](demo_files/demo1.jpeg)

![Demo 2](demo_files/demo2.jpeg)


---

## Pinout

| OLED | ESP32S3 |
|---|---|
| SDA | GPIO5 |
| SCL | GPIO6 |
| VCC | 3.3V |
| GND | GND |

---

## Build

```bash
idf.py build
idf.py flash monitor

Project Structure
Plain text
main/
 ├── main.c
 └── CMakeLists.txt
Features Implemented
Rounded robotic eyes
Independent eye sizing
Independent eye positioning
Eye spacing control
Blink animations
Happy expression
Angry expression
Tired expression
Idle random movement
Curiosity mode
Horizontal flicker
Vertical flicker
Laugh animation
Confused animation
Cyclops mode
Inspired By
FluxGarage RoboEyes:
https://github.com/FluxGarage/RoboEyes⁠
This project is a native ESP-IDF reimplementation.
License
MIT License