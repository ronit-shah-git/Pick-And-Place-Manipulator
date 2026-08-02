/*
 * ============================================================================
 *  ESP32 Robot Arm Controller
 * ============================================================================
 *  A 5-servo robotic arm controlled over WiFi from a phone/browser.
 *
 *  Files:
 *    RobotArm.ino  - control logic, networking, setup/loop  (this file)
 *    webpage.h     - the browser UI (HTML/CSS/JS)
 *
 *  Features:
 *    - ESP32 runs as its own WiFi access point (no router needed).
 *    - Web page with sliders drives each joint in real time via WebSocket.
 *    - Record a sequence of movements, then play it back automatically.
 *    - Reset returns every joint to its home position smoothly.
 *
 *  Hardware:
 *    Joint     GPIO
 *    -------   ----
 *    Shoulder  13
 *    Elbow     12
 *    Roll      26
 *    Pitch     25
 *    Gripper   27
 *
 *  Libraries: WiFi, AsyncTCP, ESPAsyncWebServer, ESP32Servo
 * ============================================================================
 */

#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>
#include <vector>
#include "webpage.h"   // provides: const char* htmlHomePage

// ----------------------------------------------------------------------------
//  Configuration
// ----------------------------------------------------------------------------
namespace Config {
  const char* AP_SSID     = "RobotArm";     // WiFi network the ESP32 creates
  const char* AP_PASSWORD = "12345678";     // WiFi password (min 8 chars)

  const uint16_t HTTP_PORT      = 80;
  const uint8_t  SERVO_MIN      = 0;        // degrees
  const uint8_t  SERVO_MAX      = 180;      // degrees

  const uint16_t RESET_STEP_MS  = 20;       // delay per degree when resetting
  const uint16_t PLAY_STEP_MS   = 50;       // delay per degree moving to start
  const uint16_t PLAY_START_MS  = 2000;     // pause before replaying the sequence

  const bool     LOOP_PLAYBACK  = false;    // true = repeat until Play turned off
}

// ----------------------------------------------------------------------------
//  Servo definitions
//  The name here MUST match the slider id in webpage.h.
// ----------------------------------------------------------------------------
struct ServoJoint {
  Servo   servo;
  uint8_t pin;
  String  name;
  uint8_t homePosition;
};

std::vector<ServoJoint> joints = {
  { Servo(), 13, "Shoulder", 90 },
  { Servo(), 12, "Elbow",    90 },
  { Servo(), 26, "Roll",     90 },
  { Servo(), 25, "Pitch",    90 },
  { Servo(), 27, "Gripper",  90 },
};

// ----------------------------------------------------------------------------
//  Recording state
// ----------------------------------------------------------------------------
struct RecordedStep {
  int           jointIndex;
  int           value;
  unsigned long delayMs;   // time waited since the previous step
};

std::vector<RecordedStep> recordedSteps;

bool          isRecording   = false;
bool          isPlaying     = false;
unsigned long lastStepMs    = 0;

// ----------------------------------------------------------------------------
//  Web server + WebSocket
// ----------------------------------------------------------------------------
AsyncWebServer server(Config::HTTP_PORT);
AsyncWebSocket ws("/RobotArmInput");

// Forward declarations
void sendCurrentState();
void moveServo(int jointIndex, int value);
void resetServos();
void playRecordedSteps();

// ----------------------------------------------------------------------------
//  Helpers
// ----------------------------------------------------------------------------

// Find a joint by its name. Returns -1 if not found.
int jointIndexByName(const String& name) {
  for (size_t i = 0; i < joints.size(); i++) {
    if (joints[i].name == name) return (int)i;
  }
  return -1;
}

// Push the current state of every joint and button to all connected clients.
void sendCurrentState() {
  for (const auto& joint : joints) {
    ws.textAll(joint.name + "," + String(joint.servo.read()));
  }
  ws.textAll(String("Record,") + (isRecording ? "ON" : "OFF"));
  ws.textAll(String("Play,")   + (isPlaying   ? "ON" : "OFF"));
}

// Move one servo, recording the step if recording is active.
void moveServo(int jointIndex, int value) {
  if (jointIndex < 0 || jointIndex >= (int)joints.size()) return;
  value = constrain(value, Config::SERVO_MIN, Config::SERVO_MAX);

  if (isRecording) {
    // The first recorded frame stores the home/starting pose of every joint.
    if (recordedSteps.empty()) {
      for (size_t i = 0; i < joints.size(); i++) {
        recordedSteps.push_back({ (int)i, joints[i].servo.read(), 0 });
      }
    }
    unsigned long now = millis();
    recordedSteps.push_back({ jointIndex, value, now - lastStepMs });
    lastStepMs = now;
  }

  joints[jointIndex].servo.write(value);
}

// Smoothly drive every joint back to its home position.
void resetServos() {
  isPlaying   = false;
  isRecording = false;
  recordedSteps.clear();

  for (auto& joint : joints) {
    int pos    = joint.servo.read();
    int target = joint.homePosition;
    while (pos != target) {
      pos += (pos > target) ? -1 : 1;
      joint.servo.write(pos);
      ws.textAll(joint.name + "," + String(pos));
      delay(Config::RESET_STEP_MS);
    }
  }

  sendCurrentState();
}

// Replay the recorded sequence. Called from loop() while isPlaying is true.
void playRecordedSteps() {
  const size_t HOME_FRAMES = joints.size();  // first N frames = starting pose

  if (recordedSteps.size() <= HOME_FRAMES) {
    isPlaying = false;
    sendCurrentState();
    return;
  }

  // 1) Ease each joint into its recorded starting pose.
  for (size_t i = 0; i < HOME_FRAMES && isPlaying; i++) {
    const RecordedStep& step = recordedSteps[i];
    int pos = joints[step.jointIndex].servo.read();
    while (pos != step.value && isPlaying) {
      pos += (pos > step.value) ? -1 : 1;
      joints[step.jointIndex].servo.write(pos);
      ws.textAll(joints[step.jointIndex].name + "," + String(pos));
      delay(Config::PLAY_STEP_MS);
    }
  }

  delay(Config::PLAY_START_MS);

  // 2) Replay the recorded movements with their original timing.
  for (size_t i = HOME_FRAMES; i < recordedSteps.size() && isPlaying; i++) {
    const RecordedStep& step = recordedSteps[i];
    delay(step.delayMs);
    joints[step.jointIndex].servo.write(step.value);
    ws.textAll(joints[step.jointIndex].name + "," + String(step.value));
  }

  // Stop after one pass unless looping is enabled.
  if (!Config::LOOP_PLAYBACK) {
    isPlaying = false;
    sendCurrentState();
  }
}

// ----------------------------------------------------------------------------
//  WebSocket message handling
// ----------------------------------------------------------------------------
void handleCommand(const String& key, int value) {
  if (key == "Record") {
    isRecording = (value != 0);
    if (isRecording) {
      recordedSteps.clear();
      lastStepMs = millis();
    }
  } else if (key == "Play") {
    isPlaying = (value != 0);
  } else if (key == "Reset") {
    resetServos();
  } else {
    // Any other key is treated as a joint name.
    moveServo(jointIndexByName(key), value);
  }
}

void onWebSocketEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                      AwsEventType type, void* arg, uint8_t* data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("Client #%u connected from %s\n",
                    client->id(), client->remoteIP().toString().c_str());
      sendCurrentState();
      break;

    case WS_EVT_DISCONNECT:
      Serial.printf("Client #%u disconnected\n", client->id());
      break;

    case WS_EVT_DATA: {
      AwsFrameInfo* info = (AwsFrameInfo*)arg;
      if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
        String msg;
        msg.reserve(len);
        for (size_t i = 0; i < len; i++) msg += (char)data[i];

        int comma = msg.indexOf(',');
        if (comma < 0) break;
        String key   = msg.substring(0, comma);
        String value = msg.substring(comma + 1);
        Serial.printf("Key[%s] Value[%s]\n", key.c_str(), value.c_str());

        handleCommand(key, value.toInt());
      }
      break;
    }

    default:
      break;
  }
}

// ----------------------------------------------------------------------------
//  HTTP handlers
// ----------------------------------------------------------------------------
void handleRoot(AsyncWebServerRequest* request) {
  request->send_P(200, "text/html", htmlHomePage);
}

void handleNotFound(AsyncWebServerRequest* request) {
  request->send(404, "text/plain", "File Not Found");
}

// ----------------------------------------------------------------------------
//  Setup & loop
// ----------------------------------------------------------------------------
void attachServos() {
  for (auto& joint : joints) {
    joint.servo.attach(joint.pin);
    joint.servo.write(joint.homePosition);
  }
}

void setup() {
  Serial.begin(115200);
  attachServos();

  WiFi.softAP(Config::AP_SSID, Config::AP_PASSWORD);
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.onNotFound(handleNotFound);

  ws.onEvent(onWebSocketEvent);
  server.addHandler(&ws);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  ws.cleanupClients();
  if (isPlaying) {
    playRecordedSteps();
  }
}
