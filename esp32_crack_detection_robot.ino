/*
 * ESP32 Crack Detection Robot with Web Control
 *
 * Hardware Setup:
 * - Ultrasonic Sensor: TRIG_PIN -> GPIO 5, ECHO_PIN -> GPIO 4
 * - L298N Motor Driver (single driver for 4 motors):
 *
 *   Left Motors (Front Left + Back Left) - Channel A:
 *     IN1 -> GPIO 26, IN2 -> GPIO 27, ENA -> GPIO 14 (PWM)
 *
 *   Right Motors (Front Right + Back Right) - Channel B:
 *     IN3 -> GPIO 33, IN4 -> GPIO 32, ENB -> GPIO 12 (PWM)
 *
 * - Motors are wired in parallel: M1+M3 on OUT1/OUT2, M2+M4 on OUT3/OUT4
 *
 * - WiFi hotspot is hosted on ESP32 (no router needed)
 */

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

// ============= CONFIGURATION =============
// WiFi Access Point Settings (ESP32 hosts its own WiFi)
const char* AP_SSID = "PiggieRobot";      // Name of the WiFi hotspot
const char* AP_PASSWORD = "12345678";     // Password (min 8 chars)

// Ultrasonic Sensor Pins
#define TRIG_PIN  5
#define ECHO_PIN  4

// L298N Motor Driver Pins
// Left Channel (Front Left + Back Left motors)
#define LEFT_IN1    26
#define LEFT_IN2    27
#define LEFT_ENA    14   // PWM for speed control

// Right Channel (Front Right + Back Right motors)
#define RIGHT_IN3   33
#define RIGHT_IN4   32
#define RIGHT_ENB   12   // PWM for speed control

// Motor PWM Settings
#define PWM_FREQ      5000
#define PWM_RES       8

// Crack Detection Thresholds
#define CRACK_THRESHOLD_LOW    -5.0   // cm below baseline = crack
#define CRACK_THRESHOLD_HIGH   5.0    // cm above baseline = bump
// =========================================

WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

float baseline = 0;
float currentDeviation = 0;
bool crackDetected = false;
String crackStatus = "Calibrating...";
String crackMessage = "Initializing...";

unsigned long lastSensorUpdate = 0;
unsigned long lastCalibration = 0;

// ============= MOTOR CONTROL FUNCTIONS =============
void initMotors() {
  // Left channel pins
  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);
  pinMode(LEFT_ENA, OUTPUT);

  // Right channel pins
  pinMode(RIGHT_IN3, OUTPUT);
  pinMode(RIGHT_IN4, OUTPUT);
  pinMode(RIGHT_ENB, OUTPUT);

  // Setup PWM
  ledcSetup(0, PWM_FREQ, PWM_RES);   // Channel 0 for left
  ledcSetup(1, PWM_FREQ, PWM_RES);   // Channel 1 for right
  ledcAttachPin(LEFT_ENA, 0);
  ledcAttachPin(RIGHT_ENB, 1);

  // Stop all motors
  stopAll();
}

void setLeftMotor(int speed, bool forward) {
  if (speed == 0) {
    digitalWrite(LEFT_IN1, LOW);
    digitalWrite(LEFT_IN2, LOW);
    ledcWrite(0, 0);
  } else if (forward) {
    digitalWrite(LEFT_IN1, HIGH);
    digitalWrite(LEFT_IN2, LOW);
    ledcWrite(0, speed);
  } else {
    digitalWrite(LEFT_IN1, LOW);
    digitalWrite(LEFT_IN2, HIGH);
    ledcWrite(0, speed);
  }
}

void setRightMotor(int speed, bool forward) {
  if (speed == 0) {
    digitalWrite(RIGHT_IN3, LOW);
    digitalWrite(RIGHT_IN4, LOW);
    ledcWrite(1, 0);
  } else if (forward) {
    digitalWrite(RIGHT_IN3, HIGH);
    digitalWrite(RIGHT_IN4, LOW);
    ledcWrite(1, speed);
  } else {
    digitalWrite(RIGHT_IN3, LOW);
    digitalWrite(RIGHT_IN4, HIGH);
    ledcWrite(1, speed);
  }
}

void stopAll() {
  setLeftMotor(0, false);
  setRightMotor(0, false);
}

// Movement functions
void moveForward(int speed = 180) {
  setLeftMotor(speed, true);
  setRightMotor(speed, true);
}

void moveBackward(int speed = 180) {
  setLeftMotor(speed, false);
  setRightMotor(speed, false);
}

void turnLeft(int speed = 150) {
  setLeftMotor(speed, false);   // Left side backward
  setRightMotor(speed, true);   // Right side forward
}

void turnRight(int speed = 150) {
  setLeftMotor(speed, true);    // Left side forward
  setRightMotor(speed, false);  // Right side backward
}

void spinLeft(int speed = 150) {
  setLeftMotor(speed, false);   // Left side backward
  setRightMotor(speed, true);   // Right side forward
}

void spinRight(int speed = 150) {
  setLeftMotor(speed, true);    // Left side forward
  setRightMotor(speed, false);  // Right side backward
}
// ============================================

// ============= ULTRASONIC SENSOR =============
float measureDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return (duration * 0.0343) / 2.0;
}

void calibrateBaseline() {
  float total = 0;
  int count = 0;
  long start = millis();

  crackStatus = "Calibrating...";
  crackMessage = "Please wait, calibrating sensor...";

  while (millis() - start < 2000) {
    float d = measureDistance();
    if (d > 0 && d < 100) {
      total += d;
      count++;
    }
    delay(50);
  }

  if (count > 0) {
    baseline = total / count;
    crackStatus = "Active";
    crackMessage = "Calibration complete. Monitoring...";
    Serial.print("Baseline calibrated to: ");
    Serial.print(baseline);
    Serial.println(" cm");
  } else {
    baseline = 10.0;
    crackStatus = "Error";
    crackMessage = "Calibration failed. Using default baseline.";
  }
}

void updateCrackDetection() {
  float dist = measureDistance();

  if (dist < 0 || dist > 100) {
    return;
  }

  currentDeviation = dist - baseline;

  if (currentDeviation < CRACK_THRESHOLD_LOW) {
    crackDetected = true;
    crackStatus = "CRACK DETECTED!";
    crackMessage = "Crack detected! Depth: " + String(abs(currentDeviation), 1) + " cm";
  } else if (currentDeviation > CRACK_THRESHOLD_HIGH) {
    crackDetected = true;
    crackStatus = "BUMP DETECTED!";
    crackMessage = "Bump detected! Height: " + String(currentDeviation, 1) + " cm";
  } else {
    crackDetected = false;
    crackStatus = "Clear";
    crackMessage = "Surface appears normal. Deviation: " + String(currentDeviation, 1) + " cm";
  }

  Serial.print("Baseline:0 ");
  Serial.print("Deviation:");
  Serial.println(currentDeviation);
}
// ============================================

// ============= WEBSERVER =============
void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Crack Detection Robot</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%);
            min-height: 100vh;
            color: #fff;
            padding: 20px;
        }

        .container {
            max-width: 1000px;
            margin: 0 auto;
        }

        h1 {
            text-align: center;
            margin-bottom: 30px;
            font-size: 2rem;
            text-shadow: 0 2px 10px rgba(0,0,0,0.3);
        }

        .main-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 20px;
            margin-bottom: 20px;
        }

        @media (max-width: 768px) {
            .main-grid {
                grid-template-columns: 1fr;
            }
        }

        .panel {
            background: rgba(255,255,255,0.1);
            border-radius: 15px;
            padding: 20px;
            backdrop-filter: blur(10px);
            border: 1px solid rgba(255,255,255,0.2);
        }

        .panel h2 {
            margin-bottom: 15px;
            font-size: 1.3rem;
            display: flex;
            align-items: center;
            gap: 10px;
        }

        .status-display {
            text-align: center;
            padding: 30px;
            border-radius: 10px;
            margin-bottom: 15px;
            transition: all 0.3s;
        }

        .status-clear {
            background: linear-gradient(135deg, #00b894 0%, #00cec9 100%);
        }

        .status-crack {
            background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%);
            animation: pulse 1s infinite;
        }

        .status-calibrating {
            background: linear-gradient(135deg, #f39c12 0%, #e67e22 100%);
        }

        @keyframes pulse {
            0%, 100% { transform: scale(1); }
            50% { transform: scale(1.02); }
        }

        .status-text {
            font-size: 2rem;
            font-weight: bold;
            margin-bottom: 10px;
        }

        .status-message {
            font-size: 1rem;
            opacity: 0.9;
        }

        .sensor-data {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            gap: 10px;
            margin-top: 15px;
        }

        .data-box {
            background: rgba(0,0,0,0.2);
            padding: 10px;
            border-radius: 8px;
            text-align: center;
        }

        .data-label {
            font-size: 0.8rem;
            opacity: 0.7;
            margin-bottom: 5px;
        }

        .data-value {
            font-size: 1.2rem;
            font-weight: bold;
        }

        .control-grid {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            gap: 10px;
            max-width: 300px;
            margin: 0 auto;
        }

        .control-btn {
            padding: 20px;
            border: none;
            border-radius: 10px;
            font-size: 1.5rem;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.2s;
            background: rgba(255,255,255,0.2);
            color: #fff;
            user-select: none;
            -webkit-user-select: none;
            touch-action: manipulation;
        }

        .control-btn:hover {
            background: rgba(255,255,255,0.3);
            transform: scale(1.05);
        }

        .control-btn:active, .control-btn.active {
            background: rgba(255,255,255,0.4);
            transform: scale(0.95);
        }

        .control-btn.stop {
            background: #e74c3c;
            grid-column: 2;
        }

        .control-btn.stop:hover {
            background: #c0392b;
        }

        .speed-control {
            margin: 20px 0;
            text-align: center;
        }

        .speed-control label {
            display: block;
            margin-bottom: 10px;
            font-size: 1rem;
        }

        .speed-control input {
            width: 100%;
            max-width: 250px;
            height: 30px;
            border-radius: 5px;
            cursor: pointer;
        }

        .log-panel {
            margin-top: 20px;
        }

        .log-container {
            background: rgba(0,0,0,0.3);
            border-radius: 10px;
            padding: 15px;
            height: 200px;
            overflow-y: auto;
            font-family: monospace;
            font-size: 0.85rem;
        }

        .log-entry {
            margin-bottom: 5px;
            padding: 5px;
            border-radius: 3px;
        }

        .log-crack {
            background: rgba(231, 76, 60, 0.3);
            border-left: 3px solid #e74c3c;
        }

        .log-info {
            border-left: 3px solid #3498db;
        }

        .log-time {
            color: #95a5a6;
            font-size: 0.75rem;
        }

        .connection-status {
            position: fixed;
            top: 10px;
            right: 10px;
            padding: 8px 15px;
            border-radius: 20px;
            font-size: 0.85rem;
            display: flex;
            align-items: center;
            gap: 5px;
        }

        .connected {
            background: #27ae60;
        }

        .disconnected {
            background: #e74c3c;
        }

        .indicator {
            width: 8px;
            height: 8px;
            border-radius: 50%;
            background: #fff;
        }

        .indicator.blink {
            animation: blink 1s infinite;
        }

        @keyframes blink {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.3; }
        }

        .motor-diagram {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 10px;
            margin-top: 20px;
        }

        .motor-side {
            background: rgba(0,0,0,0.2);
            padding: 15px;
            border-radius: 10px;
            text-align: center;
        }

        .motor-side h3 {
            margin-bottom: 10px;
            font-size: 0.9rem;
        }

        .motor-indicator {
            width: 40px;
            height: 40px;
            border-radius: 50%;
            margin: 0 auto;
            background: #555;
            transition: all 0.3s;
        }

        .motor-indicator.forward {
            background: #27ae60;
            box-shadow: 0 0 20px #27ae60;
        }

        .motor-indicator.backward {
            background: #e67e22;
            box-shadow: 0 0 20px #e67e22;
        }
    </style>
</head>
<body>
    <div class="connection-status connected" id="connectionStatus">
        <div class="indicator blink"></div>
        <span>Connected</span>
    </div>

    <div class="container">
        <h1>🤖 ESP32 Crack Detection Robot</h1>

        <div class="main-grid">
            <!-- Crack Detection Panel -->
            <div class="panel">
                <h2>🔍 Crack Detection</h2>
                <div class="status-display status-clear" id="statusDisplay">
                    <div class="status-text" id="statusText">Initializing...</div>
                    <div class="status-message" id="statusMessage">Please wait...</div>
                </div>
                <div class="sensor-data">
                    <div class="data-box">
                        <div class="data-label">Baseline</div>
                        <div class="data-value" id="baseline">--</div>
                    </div>
                    <div class="data-box">
                        <div class="data-label">Deviation</div>
                        <div class="data-value" id="deviation">--</div>
                    </div>
                    <div class="data-box">
                        <div class="data-label">Detection Count</div>
                        <div class="data-value" id="detectionCount">0</div>
                    </div>
                </div>

                <div class="log-panel">
                    <h2>📋 Detection Log</h2>
                    <div class="log-container" id="logContainer">
                        <div class="log-entry log-info">
                            <span class="log-time">System</span> - Waiting for data...
                        </div>
                    </div>
                </div>
            </div>

            <!-- Motor Control Panel -->
            <div class="panel">
                <h2>🎮 Motor Controls</h2>

                <div class="speed-control">
                    <label>Motor Speed: <span id="speedValue">180</span></label>
                    <input type="range" id="motorSpeed" min="50" max="255" value="180">
                </div>

                <div class="motor-diagram">
                    <div class="motor-side">
                        <h3>Left Side</h3>
                        <div class="motor-indicator" id="leftMotor"></div>
                        <p>FL + BL Motors</p>
                    </div>
                    <div class="motor-side">
                        <h3>Right Side</h3>
                        <div class="motor-indicator" id="rightMotor"></div>
                        <p>FR + BR Motors</p>
                    </div>
                </div>

                <div class="control-grid">
                    <button class="control-btn" id="btnForward"
                            onmousedown="sendCommand('forward')"
                            onmouseup="stopAll()"
                            onmouseleave="stopAll()"
                            ontouchstart="sendCommand('forward')"
                            ontouchend="stopAll()">↑</button>
                    <button class="control-btn" id="btnSpinLeft"
                            onmousedown="sendCommand('spinLeft')"
                            onmouseup="stopAll()"
                            onmouseleave="stopAll()"
                            ontouchstart="sendCommand('spinLeft')"
                            ontouchend="stopAll()">↺</button>
                    <button class="control-btn" id="btnSpinRight"
                            onmousedown="sendCommand('spinRight')"
                            onmouseup="stopAll()"
                            onmouseleave="stopAll()"
                            ontouchstart="sendCommand('spinRight')"
                            ontouchend="stopAll()">↻</button>
                    <button class="control-btn" id="btnLeft"
                            onmousedown="sendCommand('left')"
                            onmouseup="stopAll()"
                            onmouseleave="stopAll()"
                            ontouchstart="sendCommand('left')"
                            ontouchend="stopAll()">←</button>
                    <button class="control-btn stop" onclick="stopAll()">STOP</button>
                    <button class="control-btn" id="btnRight"
                            onmousedown="sendCommand('right')"
                            onmouseup="stopAll()"
                            onmouseleave="stopAll()"
                            ontouchstart="sendCommand('right')"
                            ontouchend="stopAll()">→</button>
                    <button class="control-btn" id="btnBackward"
                            onmousedown="sendCommand('backward')"
                            onmouseup="stopAll()"
                            onmouseleave="stopAll()"
                            ontouchstart="sendCommand('backward')"
                            ontouchend="stopAll()">↓</button>
                    <button class="control-btn" onclick="calibrateSensor()">🔄</button>
                    <button class="control-btn" onclick="clearLog()">🗑️</button>
                </div>

                <p style="text-align: center; margin-top: 15px; font-size: 0.85rem; opacity: 0.7;">
                    Keyboard: WASD or Arrows | Q/E: Spin | Space: Stop
                </p>
            </div>
        </div>
    </div>

    <script>
        let ws;
        let motorSpeed = 180;
        let detectionCount = 0;

        function connect() {
            ws = new WebSocket('ws://' + window.location.hostname + ':81/');

            ws.onopen = function() {
                console.log('Connected');
                updateConnectionStatus(true);
            };

            ws.onclose = function() {
                console.log('Disconnected');
                updateConnectionStatus(false);
                setTimeout(connect, 2000);
            };

            ws.onmessage = function(event) {
                const data = JSON.parse(event.data);
                handleSensorUpdate(data);
            };
        }

        function updateConnectionStatus(connected) {
            const statusEl = document.getElementById('connectionStatus');
            if (connected) {
                statusEl.className = 'connection-status connected';
                statusEl.innerHTML = '<div class="indicator blink"></div><span>Connected</span>';
            } else {
                statusEl.className = 'connection-status disconnected';
                statusEl.innerHTML = '<div class="indicator"></div><span>Reconnecting...</span>';
            }
        }

        function handleSensorUpdate(data) {
            document.getElementById('baseline').textContent = data.baseline.toFixed(1) + ' cm';
            document.getElementById('deviation').textContent = data.deviation.toFixed(2) + ' cm';

            const statusDisplay = document.getElementById('statusDisplay');
            const statusText = document.getElementById('statusText');
            const statusMessage = document.getElementById('statusMessage');

            statusDisplay.className = 'status-display';

            if (data.crackDetected) {
                statusDisplay.classList.add('status-crack');
                statusText.textContent = data.status;
                statusMessage.textContent = data.message;
                detectionCount++;
                document.getElementById('detectionCount').textContent = detectionCount;
                addLog(data.message, 'crack');
            } else if (data.status === 'Calibrating...') {
                statusDisplay.classList.add('status-calibrating');
                statusText.textContent = data.status;
                statusMessage.textContent = data.message;
            } else {
                statusDisplay.classList.add('status-clear');
                statusText.textContent = data.status;
                statusMessage.textContent = data.message;
            }
        }

        function addLog(message, type) {
            const container = document.getElementById('logContainer');
            const entry = document.createElement('div');
            entry.className = 'log-entry log-' + type;
            const time = new Date().toLocaleTimeString();
            entry.innerHTML = `<span class="log-time">${time}</span> - ${message}`;
            container.insertBefore(entry, container.firstChild);
            if (container.children.length > 50) {
                container.removeChild(container.lastChild);
            }
        }

        function clearLog() {
            document.getElementById('logContainer').innerHTML = '';
        }

        function setButtonActive(id, active) {
            const btn = document.getElementById(id);
            if (active) {
                btn.classList.add('active');
            } else {
                btn.classList.remove('active');
            }
        }

        function sendCommand(cmd) {
            const speed = document.getElementById('motorSpeed').value;
            const msg = { type: 'command', action: cmd, speed: parseInt(speed) };
            ws.send(JSON.stringify(msg));
        }

        function stopAll() {
            const msg = { type: 'command', action: 'stop' };
            ws.send(JSON.stringify(msg));
            // Clear all active button states
            ['btnForward', 'btnBackward', 'btnLeft', 'btnRight', 'btnSpinLeft', 'btnSpinRight'].forEach(id => {
                setButtonActive(id, false);
            });
            document.getElementById('leftMotor').className = 'motor-indicator';
            document.getElementById('rightMotor').className = 'motor-indicator';
        }

        function calibrateSensor() {
            const msg = { type: 'command', action: 'calibrate' };
            ws.send(JSON.stringify(msg));
            addLog('Manual calibration triggered...', 'info');
        }

        document.getElementById('motorSpeed').addEventListener('input', function() {
            document.getElementById('speedValue').textContent = this.value;
            motorSpeed = parseInt(this.value);
        });

        // Keyboard controls
        document.addEventListener('keydown', function(e) {
            if (e.repeat) return;
            switch(e.key) {
                case 'ArrowUp':
                case 'w':
                case 'W':
                    setButtonActive('btnForward', true);
                    document.getElementById('leftMotor').className = 'motor-indicator forward';
                    document.getElementById('rightMotor').className = 'motor-indicator forward';
                    sendCommand('forward');
                    break;
                case 'ArrowDown':
                case 's':
                case 'S':
                    setButtonActive('btnBackward', true);
                    document.getElementById('leftMotor').className = 'motor-indicator backward';
                    document.getElementById('rightMotor').className = 'motor-indicator backward';
                    sendCommand('backward');
                    break;
                case 'ArrowLeft':
                case 'a':
                case 'A':
                    setButtonActive('btnLeft', true);
                    document.getElementById('leftMotor').className = 'motor-indicator backward';
                    document.getElementById('rightMotor').className = 'motor-indicator forward';
                    sendCommand('left');
                    break;
                case 'ArrowRight':
                case 'd':
                case 'D':
                    setButtonActive('btnRight', true);
                    document.getElementById('leftMotor').className = 'motor-indicator forward';
                    document.getElementById('rightMotor').className = 'motor-indicator backward';
                    sendCommand('right');
                    break;
                case 'q':
                case 'Q':
                    setButtonActive('btnSpinLeft', true);
                    document.getElementById('leftMotor').className = 'motor-indicator backward';
                    document.getElementById('rightMotor').className = 'motor-indicator forward';
                    sendCommand('spinLeft');
                    break;
                case 'e':
                case 'E':
                    setButtonActive('btnSpinRight', true);
                    document.getElementById('leftMotor').className = 'motor-indicator forward';
                    document.getElementById('rightMotor').className = 'motor-indicator backward';
                    sendCommand('spinRight');
                    break;
                case ' ':
                    e.preventDefault();
                    stopAll();
                    break;
            }
        });

        document.addEventListener('keyup', function(e) {
            switch(e.key) {
                case 'ArrowUp':
                case 'w':
                case 'W':
                case 'ArrowDown':
                case 's':
                case 'S':
                case 'ArrowLeft':
                case 'a':
                case 'A':
                case 'ArrowRight':
                case 'd':
                case 'D':
                case 'q':
                case 'Q':
                case 'e':
                case 'E':
                    stopAll();
                    break;
            }
        });

        connect();
    </script>
</body>
</html>
  )rawliteral";

  server.send(200, "text/html", html);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_TEXT) {
    String msg = (char *)payload;

    if (msg.indexOf("\"type\":\"command\"") >= 0) {
      int speedStart = msg.indexOf("\"speed\":") + 8;
      int speedEnd = msg.indexOf(",", speedStart);
      if (speedEnd == -1) speedEnd = msg.indexOf("}", speedStart);
      int speed = msg.substring(speedStart, speedEnd).toInt();

      int actionStart = msg.indexOf("\"action\":\"") + 10;
      int actionEnd = msg.indexOf("\"", actionStart);
      String action = msg.substring(actionStart, actionEnd);

      if (action == "forward") moveForward(speed);
      else if (action == "backward") moveBackward(speed);
      else if (action == "left") turnLeft(speed);
      else if (action == "right") turnRight(speed);
      else if (action == "spinLeft") spinLeft(speed);
      else if (action == "spinRight") spinRight(speed);
      else if (action == "stop") stopAll();
      else if (action == "calibrate") calibrateBaseline();
    }
  }
}

void sendSensorUpdate() {
  String json = "{";
  json += "\"baseline\":" + String(baseline, 2) + ",";
  json += "\"deviation\":" + String(currentDeviation, 2) + ",";
  json += "\"crackDetected\":" + String(crackDetected ? "true" : "false") + ",";
  json += "\"status\":\"" + crackStatus + "\",";
  json += "\"message\":\"" + crackMessage + "\"";
  json += "}";

  webSocket.broadcastTXT(json);
}

// ============================================

void setup() {
  Serial.begin(115200);

  // Initialize ultrasonic pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Initialize motors
  initMotors();

  // Start WiFi Access Point
  Serial.println("========================================");
  Serial.println("  ESP32 Crack Detection Robot");
  Serial.println("========================================\n");
  Serial.println("Starting WiFi Access Point...");
  Serial.print("SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Password: ");
  Serial.println(AP_PASSWORD);

  WiFi.softAP(AP_SSID, AP_PASSWORD);

  IPAddress IP = WiFi.softAPIP();
  Serial.print("\nAP IP Address: ");
  Serial.println(IP);
  Serial.println("\n========================================");
  Serial.println("INSTRUCTIONS:");
  Serial.println("1. Connect your phone/computer to '" + String(AP_SSID) + "'");
  Serial.println("2. Open browser and go to: http://" + IP.toString());
  Serial.println("========================================\n");

  // Setup web server
  server.on("/", handleRoot);
  server.onNotFound(handleNotFound);
  server.begin();

  // Setup WebSocket
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  // Calibrate sensor
  calibrateBaseline();
}

void loop() {
  server.handleClient();
  webSocket.loop();

  unsigned long currentMillis = millis();

  // Update crack detection every 50ms
  if (currentMillis - lastSensorUpdate >= 50) {
    updateCrackDetection();
    lastSensorUpdate = currentMillis;
  }

  // Send sensor updates via WebSocket every 100ms
  if (currentMillis - lastCalibration >= 100) {
    sendSensorUpdate();
    lastCalibration = currentMillis;
  }
}
