/*
 * webpage.h
 * ---------
 * The phone/browser UI for the Robot Arm, stored in flash (PROGMEM).
 * Kept separate so the control logic in RobotArm.ino stays readable.
 *
 * NOTE: each slider id (Gripper, Pitch, Roll, Elbow, Shoulder) must match
 * a joint name in RobotArm.ino.
 */

#pragma once
#include <Arduino.h>

const char* htmlHomePage PROGMEM = R"HTMLHOMEPAGE(
<!DOCTYPE html>
<html>
  <head>
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
    <style>
    input[type=button] {
      background-color:red;color:white;border-radius:30px;width:100%;height:40px;font-size:20px;text-align:center;
    }
    .noselect {
      -webkit-touch-callout: none; -webkit-user-select: none; -khtml-user-select: none;
      -moz-user-select: none; -ms-user-select: none; user-select: none;
    }
    .slidecontainer { width: 100%; }
    .slider {
      -webkit-appearance: none; width: 100%; height: 20px; border-radius: 5px;
      background: #d3d3d3; outline: none; opacity: 0.7;
      -webkit-transition: .2s; transition: opacity .2s;
    }
    .slider:hover { opacity: 1; }
    .slider::-webkit-slider-thumb {
      -webkit-appearance: none; appearance: none; width: 40px; height: 40px;
      border-radius: 50%; background: red; cursor: pointer;
    }
    .slider::-moz-range-thumb {
      width: 40px; height: 40px; border-radius: 50%; background: red; cursor: pointer;
    }
    </style>
  </head>
  <body class="noselect" align="center" style="background-color:white">
    <h2 style="color: teal;text-align:center;">Robot Arm Control</h2>
    <table id="mainTable" style="width:400px;margin:auto;table-layout:fixed" CELLSPACING=10>
      <tr/><tr/><tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Gripper:</b></td>
        <td colspan=2><div class="slidecontainer">
          <input type="range" min="0" max="180" value="90" class="slider" id="Gripper" oninput='sendButtonInput("Gripper",value)'>
        </div></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Pitch:</b></td>
        <td colspan=2><div class="slidecontainer">
          <input type="range" min="0" max="180" value="90" class="slider" id="Pitch" oninput='sendButtonInput("Pitch",value)'>
        </div></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Roll:</b></td>
        <td colspan=2><div class="slidecontainer">
          <input type="range" min="0" max="180" value="90" class="slider" id="Roll" oninput='sendButtonInput("Roll",value)'>
        </div></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Elbow:</b></td>
        <td colspan=2><div class="slidecontainer">
          <input type="range" min="0" max="180" value="90" class="slider" id="Elbow" oninput='sendButtonInput("Elbow",value)'>
        </div></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Shoulder:</b></td>
        <td colspan=2><div class="slidecontainer">
          <input type="range" min="0" max="180" value="90" class="slider" id="Shoulder" oninput='sendButtonInput("Shoulder",value)'>
        </div></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Record:</b></td>
        <td><input type="button" id="Record" value="OFF" ontouchend='onclickButton(this)'></td><td></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Play:</b></td>
        <td><input type="button" id="Play" value="OFF" ontouchend='onclickButton(this)'></td><td></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left;font-size:25px"><b>Reset:</b></td>
        <td><input type="button" id="Reset" value="RESET" onclick='onclickResetButton()' ontouchend='onclickResetButton()'></td><td></td>
      </tr>
    </table>

    <script>
      var wsUrl = "ws:\/\/" + window.location.hostname + "/RobotArmInput";
      var socket;

      function initWebSocket() {
        socket = new WebSocket(wsUrl);
        socket.onopen    = function(event){};
        socket.onclose   = function(event){ setTimeout(initWebSocket, 2000); };
        socket.onmessage = function(event) {
          var kv = event.data.split(",");
          var el = document.getElementById(kv[0]);
          if (!el) return;
          el.value = kv[1];
          if (el.id == "Record" || el.id == "Play") {
            el.style.backgroundColor = (el.value == "ON" ? "green" : "red");
            enableDisable(el);
          }
        };
      }

      function sendButtonInput(key, value) {
        socket.send(key + "," + value);
      }

      function onclickButton(button) {
        button.value = (button.value == "ON") ? "OFF" : "ON";
        button.style.backgroundColor = (button.value == "ON" ? "green" : "red");
        sendButtonInput(button.id, (button.value == "ON") ? 1 : 0);
        enableDisable(button);
      }

      function onclickResetButton() {
        sendButtonInput("Reset", "1");
      }

      function enableDisable(button) {
        if (button.id == "Play") {
          var state = (button.value == "ON") ? "none" : "auto";
          ["Gripper","Pitch","Roll","Elbow","Shoulder","Record"].forEach(function(id){
            document.getElementById(id).style.pointerEvents = state;
          });
        }
        if (button.id == "Record") {
          document.getElementById("Play").style.pointerEvents =
            (button.value == "ON") ? "none" : "auto";
        }
      }

      window.onload = initWebSocket;
      document.getElementById("mainTable").addEventListener("touchend", function(e){ e.preventDefault(); });
    </script>
  </body>
</html>
)HTMLHOMEPAGE";
