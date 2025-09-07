# ESP32 T-Display Spaceship Game

A classic spaceship shooting game ported from Arduino to ESP-IDF for the ESP32 T-Display board.

## Hardware Requirements

- ESP32 T-Display board (LilyGo TTGO T-Display)
- ST7789 1.14" TFT display (135x240 pixels)
- Two buttons for game control

## Features

- Classic space shooter gameplay
- Multiple levels with increasing difficulty
- Score tracking
- Collision detection
- Bitmap graphics rendering
- Button input handling

## Pin Configuration

The game uses the following pins on the ESP32 T-Display:

- **SPI Display:**
  - MOSI: GPIO 19
  - CLK: GPIO 18
  - CS: GPIO 5
  - DC: GPIO 16
  - RST: GPIO 23
  - Backlight: GPIO 4

- **Buttons:**
  - Button 1 (Right): GPIO 35
  - Button 2 (Left): GPIO 0

## Building and Flashing

### Prerequisites

1. Install ESP-IDF v4.4 or later
2. Set up ESP-IDF environment variables

### Build Instructions

1. Clone or download this project
2. Navigate to the project directory
3. Build the project:
   ```bash
   idf.py build
   ```
4. Flash to your ESP32 T-Display:
   ```bash
   idf.py -p /dev/ttyUSB0 flash monitor
   ```
   (Replace `/dev/ttyUSB0` with your actual serial port)

### Configuration

You can configure the project using:
```bash
idf.py menuconfig
```

## Game Controls

- **Button 1 (GPIO 35):** Move ship right / Start game
- **Button 2 (GPIO 0):** Move ship left / Start game

## Game Mechanics

- **Objective:** Destroy all aliens while avoiding their attacks
- **Scoring:** Points awarded for each alien destroyed
- **Levels:** Game becomes progressively faster and more challenging
- **Lives:** Game ends when aliens reach the bottom or collide with your ship

## Project Structure

```
├── CMakeLists.txt          # Root CMake configuration
├── main/
│   ├── CMakeLists.txt      # Main component CMake configuration
│   ├── main.c              # Main game logic and ESP-IDF integration
│   ├── st7789_driver.h     # ST7789 display driver header
│   └── st7789_driver.c     # ST7789 display driver implementation
└── README.md               # This file
```

## Technical Details

### Display Driver
- Custom ST7789 driver implementation
- SPI communication at 26 MHz
- 16-bit color mode (RGB565)
- Hardware-accelerated rectangle filling

### Game Engine
- FreeRTOS task-based architecture
- Interrupt-driven button handling
- Timer-based game loop (100 FPS)
- Efficient bitmap rendering

### Memory Management
- Static allocation for game objects
- Optimized display buffer management
- Minimal heap usage

## Troubleshooting

### Display Issues
- Ensure correct pin connections
- Check SPI configuration
- Verify display initialization sequence

### Button Issues
- Check GPIO pull-up configuration
- Verify interrupt handling
- Test button debouncing

### Performance Issues
- Monitor FreeRTOS task stack usage
- Check SPI transfer efficiency
- Optimize display update frequency

## License

This project is open source. Feel free to modify and distribute.

## Contributing

Contributions are welcome! Please feel free to submit issues and pull requests.

## Acknowledgments

- Original Arduino implementation by the ESP32 community
- ST7789 driver based on Espressif's display panel component
- ESP-IDF framework by Espressif Systems