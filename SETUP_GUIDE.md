# ESP32 Crack Detection Robot - Setup Guide

## Hardware Requirements

### Components
- ESP32 development board
- HC-SR04 Ultrasonic Sensor
- 2x L298N Motor Drivers (for 4 motors)
- 4x DC Motors with wheels
- Power supply (battery pack recommended)
- Jumper wires

### Pin Connections

#### Ultrasonic Sensor (HC-SR04)
```
VCC  -> 5V or 3.3V
TRIG -> GPIO 5
ECHO -> GPIO 4
GND  -> GND
```

#### Motor 1 - L298N #1 Driver (Front Left Motor)
```
IN1 -> GPIO 26
IN2 -> GPIO 27
ENA -> GPIO 14 (PWM)
OUT1, OUT2 -> Motor 1 terminals
```

#### Motor 2 - L298N #1 Driver (Front Right Motor)
```
IN3 -> GPIO 33
IN4 -> GPIO 32
ENB -> GPIO 12 (PWM)
OUT3, OUT4 -> Motor 2 terminals
```

#### Motor 3 - L298N #2 Driver (Back Left Motor)
```
IN1 -> GPIO 19
IN2 -> GPIO 18
ENA -> GPIO 16 (PWM)
OUT1, OUT2 -> Motor 3 terminals
```

#### Motor 4 - L298N #2 Driver (Back Right Motor)
```
IN3 -> GPIO 17
IN4 -> GPIO 25
ENB -> GPIO 13 (PWM)
OUT3, OUT4 -> Motor 4 terminals
```

#### L298N Power Connections
```
+12V  -> Battery positive (+)
GND   -> Battery negative (-) AND ESP32 GND (common ground!)
+5V   -> Can power ESP32 via VIN (optional)
```

## Software Setup

### 1. Install Arduino IDE
Download and install from: https://www.arduino.cc/en/software

### 2. Add ESP32 Board Support
1. Open Arduino IDE
2. Go to File → Preferences
3. Add this URL to "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to Tools → Board → Boards Manager
5. Search for "ESP32" and install "ESP32 by Espressif Systems"

### 3. Install Required Libraries
In Arduino IDE, go to Sketch → Include Library → Manage Libraries and install:
- **WebSockets** by Markus Sattler (Search: WebSockets)
- WiFi library is built-in with ESP32

### 4. Configure and Upload
1. Open `esp32_crack_detection_robot.ino`
2. Optionally customize the WiFi hotspot name and password (lines 27-28):
   ```cpp
   const char* AP_SSID = "PiggieRobot";      // Hotspot name
   const char* AP_PASSWORD = "12345678";     // Password (min 8 chars)
   ```
3. Select your board: Tools → Board → ESP32 Arduino → ESP32 Dev Module
4. Select correct COM port
5. Click Upload

## Using the Web Interface

1. After upload, open Serial Monitor (115200 baud)
2. The ESP32 will start its own WiFi hotspot
3. On your phone/computer, WiFi settings, connect to **"PiggieRobot"** (password: 12345678)
4. Open browser and go to: **`http://192.168.4.1`**
5. The web interface will show live crack detection and motor controls

## Web Interface Features

### Motor Controls
- **D-pad buttons**: Move forward/backward/turn (hold to move)
- **Q/E buttons**: Spin left/right in place
- **Strafe buttons**: Move sideways (if mecanum wheels)
- **STOP button**: Emergency stop
- **Individual motor controls**: Control each motor separately
- **Speed slider**: Adjust motor speed (50-255)

### Crack Detection
- Live status display (Clear/Crack Detected/Bump Detected)
- Real-time baseline and deviation values
- Detection counter
- Live log of all detections

### Keyboard Shortcuts
- `W` / `↑` : Forward
- `S` / `↓` : Backward
- `A` / `←` : Turn Left
- `D` / `→` : Turn Right
- `Q` : Spin Left
- `E` : Spin Right
- `Space` : Stop

## Troubleshooting

### Motors not spinning
- Check GND connections between ESP32 and L298N (must share common ground!)
- Verify 12V power supply is connected to L298N
- Check all pin connections match the code

### Can't connect to ESP32 hotspot
- Make sure ESP32 is powered on (check Serial Monitor)
- WiFi name is "PiggieRobot" (or whatever you set)
- Password is "12345678" (or what you configured)
- Wait ~10 seconds after power-up for hotspot to start
- Try restarting ESP32 if connection fails

### Serial Monitor shows garbage
- Set baud rate to 115200
- Check "Both NL & CR" is selected

### Sensor readings are erratic
- Ensure HC-SR04 has stable power
- Keep sensor at least 5cm from surface
- Check for obstacles in sensor path

## Customization

### Adjust Crack Sensitivity
Edit these values in the code (lines 46-47):
```cpp
#define CRACK_THRESHOLD_LOW    -5.0   // cm (lower = more sensitive)
#define CRACK_THRESHOLD_HIGH   5.0    // cm (lower = more sensitive)
```

### Change Motor Pins
Update the pin definitions at the top of the file (lines 30-49).

### Adjust Calibration Time
Change line 317:
```cpp
while (millis() - start < 2000) {  // 2000ms = 2 seconds
```
