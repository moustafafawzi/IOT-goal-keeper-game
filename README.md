# IoT Goalkeeper Game on STM32F091RC

This project is an embedded goalkeeper game developed for the **STM32F091RC / Nucleo-F091RC** board. The game is displayed on an **SSD1306 OLED screen** and uses push buttons to control a goalkeeper. When the goalkeeper saves the ball, the score is published over **MQTT** using an **ESP32-C3 WiFi module**.

## Table of Contents

- [Description](#description)
- [Features](#features)
- [Hardware Used](#hardware-used)
- [Software Used](#software-used)
- [Project Structure](#project-structure)
- [Controls](#controls)
- [MQTT](#mqtt)
- [How to Open and Flash the Project](#how-to-open-and-flash-the-project)
- [Important Note About Credentials](#important-note-about-credentials)
- [Author](#author)

## Description

The game simulates a simple football goalkeeper game on an OLED display. A ball moves from the right side of the screen toward the goalkeeper. The player controls the goalkeeper using two push buttons and tries to stop the ball.

Each successful save increases the score counter. The updated score is then published via MQTT, allowing it to be monitored externally using an MQTT client, dashboard, or IoT platform.

## Features

- Football goalkeeper game on a 128x64 OLED display.
- Goalkeeper movement using push buttons.
- Ball movement with horizontal and vertical speed.
- Collision detection between the ball and the goalkeeper.
- Score tracking based on the number of saves.
- Score publishing via MQTT in JSON format.
- Pause and resume functionality using the user button.
- Communication with the ESP32-C3 module using AT commands.
- Debug output via USART2, for example to PuTTY.
- Circular buffer implementation for reliable serial data reception.

## Hardware Used

- STM32F091RC / Nucleo-F091RC
- ESP32-C3 WiFi module
- SSD1306 OLED display using I2C
- Push buttons for game control
- Optional serial monitor, such as PuTTY, for debug output

## Software Used

- Keil µVision
- C with register-level STM32 programming
- MQTT broker
- Serial terminal, such as PuTTY

## Project Structure

```text
voetbal game/
├── main.c              # Main entry point of the program
├── game.c / game.h     # Game logic, goalkeeper, ball, score and drawing functions
├── buttons.c / .h      # Push button input handling
├── leds.c / .h         # LED control
├── oled.c / .h         # OLED/SSD1306 display control
├── i2c1.c / .h         # I2C communication
├── spi1.c / .h         # SPI communication
├── usart1.c / .h       # Communication with the ESP32-C3 module
├── usart2.c / .h       # Debug output to a serial monitor
├── esp32c3.c / .h      # ESP32-C3 AT commands, WiFi and MQTT handling
├── circularBuffer.c/.h # Circular buffer for serial data
├── watchdog.c / .h     # Watchdog functionality
├── wifi.h              # WiFi and MQTT settings
└── tutorial.uvprojx    # Keil µVision project file
```

## Controls

| Button | Function |
|---|---|
| SW1 | Move the goalkeeper up |
| SW2 | Move the goalkeeper down |
| User Button | Pause or resume the game |

## MQTT

When the player saves the ball, the score is published as a JSON payload:

```json
{"saves": 1}
```

The MQTT topic is configured in `wifi.h`:

```c
#define MQTT_PUB_TOPIC ".../voetbal/score"
```

The MQTT connection is established during startup after the ESP32-C3 has been checked and reset using AT commands.

## How to Open and Flash the Project

1. Clone or download this repository.
2. Open the project file `tutorial.uvprojx` in **Keil µVision**.
3. Check the WiFi and MQTT settings in `wifi.h`.
4. Build the project.
5. Flash the program to the STM32F091RC / Nucleo-F091RC board.
6. Optionally open PuTTY or another serial monitor to view debug messages via USART2.
7. Restart the board.

During startup, the program performs the following steps:

1. Initializes the clock, buttons, LEDs, USART, I2C and OLED display.
2. Checks the ESP32-C3 module using the `AT` command.
3. Resets the ESP32-C3 and waits for the `ready` response.
4. Connects to WiFi.
5. Connects to the MQTT broker.
6. Publishes the initial score.
7. Starts the game loop.

## Important Note About Credentials

Do **not** publish personal data such as WiFi passwords, MQTT usernames or MQTT passwords on GitHub.

A better approach is to use an example file, for example:

```c
// wifi.example.h
#define WIFI_SSID           "your_wifi_name"
#define WIFI_PWD            "your_wifi_password"
#define MQTT_PUB_TOPIC      "your/topic"
#define MQTT_BROKER_ADDRESS "broker_address"
#define MQTT_PORT           1883
#define MQTT_USER           "your_username"
#define MQTT_PWD            "your_password"
#define MQTT_CLIENT_ID      "STM32_client"
```

You can then add the real `wifi.h` file to `.gitignore`, so it will not be uploaded to GitHub.

Example `.gitignore`:

```gitignore
# Keil build output
Objects/
Listings/
*.uvguix.*
*.build_log.htm
*.map
*.o
*.d
*.axf
*.htm
*.lnp
*.dep

# Personal settings
wifi.h
```

## Author

Created by **Mustafa Fawzi** as an embedded IoT project using the STM32F091RC.
