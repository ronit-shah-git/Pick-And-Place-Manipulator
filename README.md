# ESP32 Wireless Robot Arm

A 5 servo robotic arm you control from your phone over WiFi. The ESP32 makes its own WiFi hotspot and serves a web page with sliders. Drag a slider and the joint moves in real time. You can also record a sequence of moves and play it back on its own.

<p align="center">
  <img src="docs/01_overview_ai_generated.png" width="90%" alt="Project overview">
</p>

> **Note:** The image above is **AI generated for visual purposes only**. It shows the general idea of the project, not the exact hardware. See the real build photo further down.

---

## Features

- **WiFi access point** built into the ESP32, so no router is needed.
- **Live control** of 5 joints from a phone browser using sliders.
- **WebSocket link** for instant, two way updates with no page reloads.
- **Record and Play**, capture a set of moves and replay them with the original timing.
- **Reset** button that walks every joint smoothly back to its home angle.

---

## How It Works

The ESP32 boots, starts its WiFi hotspot, and hosts a small web page. Your phone connects to that page. Every slider move is sent to the ESP32 as a short `name,value` message over a WebSocket. The ESP32 moves the matching servo, and, if recording is on, saves the move with its timing.

```mermaid
flowchart TD
    A([Start]) --> B[Initialize ESP32 and servos]
    B --> C[Start WiFi hotspot and web page]
    C --> D{WebSocket message received?}
    D -- No --> E[Handle playback if active]
    D -- Yes --> F[Read command: joint, Record, Play or Reset]
    F --> G{Recording on?}
    G -- Yes --> H[Save move with timing]
    G -- No --> I[Move servo]
    H --> I
    I --> J{Play pressed?}
    J -- Yes --> K[Replay recorded steps]
    J -- No --> L{Reset pressed?}
    K --> L
    L -- Yes --> M[Move all joints home]
    L -- No --> D
    E --> D
    M --> D
```

<p align="center">
  <img src="docs/02_flowchart.png" width="320" alt="Program flow">
  <br>
  <em>Original program flow sketch</em>
</p>

---

## Web Interface

The control page loads automatically when you open the ESP32 address in a browser. Sliders set each joint from 0 to 180 degrees. The Record and Play buttons turn green when active, and Reset sends every joint home.

<p align="center">
  <img src="docs/03_web_ui.png" width="300" alt="Web control interface">
</p>

---

## Hardware

<p align="center">
  <img src="docs/04_hardware.png" width="70%" alt="Assembled robot arm">
</p>

The arm uses five hobby servos wired to the ESP32. Give the servos their own 5V supply with enough current, since powering them from the ESP32 board can cause resets.

| Joint    | ESP32 GPIO |
|----------|:----------:|
| Shoulder | 13         |
| Elbow    | 12         |
| Roll     | 26         |
| Pitch    | 25         |
| Gripper  | 27         |

**You will need:**

- ESP32 dev board
- 5 servo motors (SG90, MG90S, or similar)
- A separate 5V power supply for the servos
- A 3D printed or built arm frame
- Jumper wires and a breadboard

---

## Software Setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and add ESP32 board support.
2. Install these libraries from the Library Manager:
   - `ESP32Servo`
   - `ESPAsyncWebServer`
   - `AsyncTCP`
3. Open `RobotArm.ino`. Keep `webpage.h` in the same folder.
4. Select your ESP32 board and port, then upload.

---

## Using It

1. On your phone, connect to the WiFi network **RobotArm** (password `12345678`).
2. Open a browser and go to **192.168.4.1**.
3. Drag the sliders to move the arm.
4. Tap **Record**, make some moves, tap Record again to stop.
5. Tap **Play** to replay them. Tap **Reset** any time to return home.

You can change the network name, password, and timing in the `Config` block at the top of `RobotArm.ino`.

---

## Project Files

```
PickAndPlace/
├── RobotArm.ino      Control logic, networking, setup and loop
├── webpage.h         The browser UI (HTML, CSS, JavaScript)
├── README.md         This file
└── docs/             Images used in this README
```

---

## Notes

- Playback and reset pause the arm while they run, so new commands wait until the motion finishes. This matches the simple design and is fine for normal use.
- To make the arm repeat a recording on a loop, set `LOOP_PLAYBACK` to `true` in the config block.
