# ESP32 Crack Detection Robot - Complete Wiring Guide

## Components Needed

| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32 Development Board | 1 | Any ESP32 variant |
| L298N Motor Driver | 1 | Controls up to 2 channels (4 motors with parallel wiring) |
| DC Motors with Wheels | 4 | Standard geared motors |
| HC-SR04 Ultrasonic Sensor | 1 | For crack detection |
| Battery Pack | 1 | 7.4V-12V recommended (2S or 3S LiPo) |
| Jumper Wires | Multiple | Male-Male and Male-Female |

---

## Pin Connections Summary

### 1. ESP32 to Ultrasonic Sensor (HC-SR04)

```
HC-SR04 Pin    →    ESP32 Pin
─────────────────────────────
VCC           →    5V (or 3.3V)
TRIG          →    GPIO 5
ECHO          →    GPIO 4
GND           →    GND
```

### 2. ESP32 to L298N Motor Driver

```
L298N Pin      →    ESP32 Pin    Description
────────────────────────────────────────────────
IN1           →    GPIO 26       Left Channel Direction A
IN2           →    GPIO 27       Left Channel Direction B
ENA           →    GPIO 14       Left Channel PWM (Speed)
IN3           →    GPIO 33       Right Channel Direction A
IN4           →    GPIO 32       Right Channel Direction B
ENB           →    GPIO 12       Right Channel PWM (Speed)
```

### 3. Motors to L298N Driver

**Important:** With one L298N, motors share channels. Connect motors in parallel:

```
Motor Position         →    L298N Output
──────────────────────────────────────
Front Left (FL)       →    OUT1 and OUT2
Back Left (BL)        →    OUT1 and OUT2 (parallel with FL)
Front Right (FR)      →    OUT3 and OUT4
Back Right (BR)       →    OUT3 and OUT4 (parallel with FR)
```

**Result:**
- Left side motors (FL + BL) move together
- Right side motors (FR + BR) move together
- This is perfect for differential drive (tank-style steering)

### 4. Power Connections (CRITICAL!)

```
L298N Pin      →    Connection
─────────────────────────────
+12V          →    Battery Positive (+)
GND           →    Battery Negative (-)
GND           →    ESP32 GND (Must share ground!)
+5V           →    ESP32 VIN (optional, powers ESP32 from battery)
```

---

## Complete Wiring Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                            ESP32                                │
│                                                                 │
│  GPIO 5  ──────────────► HC-SR04 TRIG                          │
│  GPIO 4  ──────────────► HC-SR04 ECHO                          │
│  GPIO 26 ──────────────► L298N IN1                             │
│  GPIO 27 ──────────────► L298N IN2                             │
│  GPIO 14 ──────────────► L298N ENA                             │
│  GPIO 33 ──────────────► L298N IN3                             │
│  GPIO 32 ──────────────► L298N IN4                             │
│  GPIO 12 ──────────────► L298N ENB                             │
│  VIN     ◄────────────── L298N +5V (optional)                  │
│  GND     ──────────────► L298N GND + HC-SR04 GND               │
│  5V      ──────────────► HC-SR04 VCC                           │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                          L298N DRIVER                           │
│                                                                 │
│  IN1  IN2  IN3  IN4  ENA  ENB  +12V  GND  +5V                  │
│   │    │    │    │    │    │    │     │     │                  │
│   │    │    │    │    │    │    │     │     └─────┬────────────┤
│   │    │    │    │    │    │    │     │           │            │
│   │    │    │    │    │    │    │     └───────────┤            │
│   │    │    │    │    │    │    │                 │            │
│   │    │    │    │    │    │    └─────────────────┤──── ESP32 GND
│   │    │    │    │    │    │                      │
│   │    │    │    │    └────┴─────── ESP32 PWM Speed Control
│   │    │    │    │
│   │    │    └────┴───────► OUT3/OUT4 → FR + BR Motors
│   │    │
│   ▼    ▼
│  OUT1 OUT2 ────────────► FL + BL Motors
│                                                                 │
│  +12V ◄──────────────── Battery Positive (+)                  │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                      HC-SR04 SENSOR                             │
│                                                                 │
│  VCC  TRIG  ECHO  GND                                           │
│   │    │     │    │                                            │
│   │    │     │    └──────────────────► ESP32 GND               │
│   │    │     │                                                 │
│   │    │     └──────────────────────► ESP32 GPIO 4             │
│   │    │                                                       │
│   │    └───────────────────────────► ESP32 GPIO 5             │
│   │                                                             │
│   └────────────────────────────────► ESP32 5V                  │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                       BATTERY PACK                              │
│                      (7.4V - 12V)                              │
│                                                                 │
│   Positive (+) ───────────────► L298N +12V                     │
│   Negative (-) ───────────────► L298N GND                      │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

---

## Complete Pin Reference Table

| ESP32 Pin | Component | Component Pin | Function |
|-----------|-----------|---------------|----------|
| GPIO 5 | HC-SR04 | TRIG | Ultrasonic trigger |
| GPIO 4 | HC-SR04 | ECHO | Ultrasonic echo |
| GPIO 26 | L298N | IN1 | Left motor direction |
| GPIO 27 | L298N | IN2 | Left motor direction |
| GPIO 14 | L298N | ENA | Left motor PWM |
| GPIO 33 | L298N | IN3 | Right motor direction |
| GPIO 32 | L298N | IN4 | Right motor direction |
| GPIO 12 | L298N | ENB | Right motor PWM |
| VIN | L298N | +5V | ESP32 power (optional) |
| 5V | HC-SR04 | VCC | Sensor power |
| GND | L298N + HC-SR04 | GND | Common ground |

---

## Motor Wiring Details

### Motor Assignment (Differential Drive)

| Motor | Position | L298N Output | Notes |
|-------|----------|--------------|-------|
| Motor 1 | Front Left | OUT1, OUT2 | Shares with Motor 3 |
| Motor 2 | Front Right | OUT3, OUT4 | Shares with Motor 4 |
| Motor 3 | Back Left | OUT1, OUT2 | Shares with Motor 1 |
| Motor 4 | Back Right | OUT3, OUT4 | Shares with Motor 2 |

### How to Wire Each Motor Pair

**Left Side (FL + BL):**
1. Connect Motor 1 wires to OUT1 and OUT2
2. Connect Motor 3 wires to OUT1 and OUT2 (same polarity)
3. If motors spin opposite directions, swap Motor 3 wires

**Right Side (FR + BR):**
1. Connect Motor 2 wires to OUT3 and OUT4
2. Connect Motor 4 wires to OUT3 and OUT4 (same polarity)
3. If motors spin opposite directions, swap Motor 4 wires

**Testing Direction:**
- If forward makes robot go backward, swap BOTH wires on that channel
- If robot pulls to one side going forward, check wheel alignment

---

## Power Supply Guide

### Battery Options

| Battery Type | Voltage | Capacity | Notes |
|--------------|---------|----------|-------|
| 2S LiPo | 7.4V | 2000-5000mAh | Good balance of power/weight |
| 3S LiPo | 11.1V | 2000-5000mAh | More power, faster motors |
| AA Pack | 9-12V | Varies | Simple, readily available |

### Power Distribution

```
Battery ────────────────────────────────────────┐
                                                 │
         ┌───────────────────────────────────────┤
         │                                       │
         ▼                                       ▼
    L298N +12V                             L298N GND
         │                                       │
         │              ┌────────────────────────┤
         │              │                         │
         ▼              ▼                         ▼
      L298N +5V ───► ESP32 VIN      ESP32 GND ◄─┘
         │
         └──► Powers ESP32 from battery (optional)
```

### Critical: Common Ground!

**All GND connections must be connected together:**
- Battery negative (-)
- L298N GND
- ESP32 GND
- HC-SR04 GND

```
Battery (-) ──┐
              ├──► Common GND Bus
L298N GND ────┤
              │
ESP32 GND ────┤
              │
HC-SR04 GND ─┘
```

---

## Code Pin Definitions

```cpp
// Ultrasonic Sensor
#define TRIG_PIN  5
#define ECHO_PIN  4

// L298N Motor Driver
#define LEFT_IN1    26    // Left channel direction
#define LEFT_IN2    27    // Left channel direction
#define LEFT_ENA    14    // Left channel PWM
#define RIGHT_IN3   33    // Right channel direction
#define RIGHT_IN4   32    // Right channel direction
#define RIGHT_ENB   12    // Right channel PWM

// WiFi Settings
const char* AP_SSID = "PiggieRobot";
const char* AP_PASSWORD = "12345678";
```

---

## Testing Checklist

### Before Powering On:
- [ ] All GNDs connected together (common ground)
- [ ] No loose wires touching each other
- [ ] Battery voltage is 7-12V
- [ ] HC-SR04 mounted facing downward
- [ ] Motors securely mounted to chassis

### After Uploading Code:
- [ ] Serial Monitor shows startup message
- [ ] AP IP Address: 192.168.4.1 is displayed
- [ ] WiFi "PiggieRobot" appears on phone
- [ ] Can connect to WiFi (password: 12345678)
- [ ] Can open http://192.168.4.1 in browser
- [ ] Motor buttons respond on web page
- [ ] Ultrasonic readings appear on web page

### Motor Testing:
- [ ] Forward button moves robot forward
- [ ] Backward button moves robot backward
- [ ] Left/Right buttons turn robot
- [ ] Stop button stops all motors
- [ ] Speed slider changes motor speed

---

## Troubleshooting

| Problem | Possible Cause | Solution |
|---------|----------------|----------|
| Motors don't spin | GND not connected | Connect ESP32 GND to L298N GND |
| Motors spin wrong direction | Polarity reversed | Swap the two motor wires for that side |
| ESP32 won't boot | Insufficient power | Power ESP32 separately via USB |
| Can't find WiFi hotspot | ESP32 not running | Check Serial Monitor for errors |
| Sensor shows 0/-1 | Not connected | Check TRIG/ECHO wiring |
| Robot pulls to one side | Motor speed difference | Adjust wheel alignment or check friction |
| Robot goes backward instead | Motor polarity flipped | Swap BOTH wires on both sides |

---

## Quick Start Summary

1. **Wire ultrasonic sensor**: TRIG→GPIO5, ECHO→GPIO4, VCC→5V, GND→GND
2. **Wire L298N**: IN1→GPIO26, IN2→GPIO27, ENA→GPIO14, IN3→GPIO33, IN4→GPIO32, ENB→GPIO12
3. **Wire motors**: FL+BL to OUT1/OUT2, FR+BR to OUT3/OUT4
4. **Connect power**: Battery to L298N +12V/GND, GND to ESP32 GND
5. **Upload code** to ESP32
6. **Connect phone** to "PiggieRobot" WiFi (password: 12345678)
7. **Open browser** to http://192.168.4.1
8. **Drive and detect cracks!**

---

## Movement Controls Reference

| Web Button | Keyboard | Left Side | Right Side | Result |
|------------|----------|-----------|------------|--------|
| ↑ | W / ↑ | Forward | Forward | Move Forward |
| ↓ | S / ↓ | Backward | Backward | Move Backward |
| ← | A / ← | Backward | Forward | Turn Left |
| → | D / → | Forward | Backward | Turn Right |
| ↺ | Q | Backward | Forward | Spin Left |
| ↻ | E | Forward | Backward | Spin Right |
| STOP | Space | Stop | Stop | Stop All |
