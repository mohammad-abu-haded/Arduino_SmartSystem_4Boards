# Arduino Smart System - 4 Boards

This folder contains an Arduino-based smart system project with 4 boards and a Proteus simulation file.

## Files

- `Mega_Master_OLED_Node.ino`
  - Main MEGA board sketch
  - Uses OLED display and communicates with the other boards
- `Uno_Sensor_Node_DHT11_Ultrasonic.ino`
  - Sensor node for temperature/humidity (DHT11) and ultrasonic distance
- `Uno_Actuator_Node_PIR_Motor.ino`
  - Actuator node with PIR motion sensor, LED, speaker, and DC motor control
- `Uno_Keypad_LCD_Control.ino`
  - User interface node with keypad input and LCD display
- `Proteus_SmartSystem_HW1.pdsprj`
  - Proteus project file for circuit simulation

## Usage

1. Open the `.ino` sketch files in the Arduino IDE.
2. Upload each sketch to the corresponding Arduino board.
3. Open the Proteus project file to simulate the full system.

## Notes

- Filenames are renamed for clarity and best practice.
- Keep the folder structure intact to match the project organization.
