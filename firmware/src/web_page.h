// web_page.h - the drive page that the phone shows.
//
// It is plain HTML, CSS and JavaScript in one file, in three labelled parts:
//   /* LOOK */         the CSS: colours and sizes
//   <!-- SCREEN -->    the HTML: what is on the screen
//   // BRAINS          the JavaScript: what the page does
// Change this file when you want to: change the look, the buttons, or what the page does.
//
// RULES: no frameworks, no outside files (the car has no internet). The page connects its WebSocket to
// location.hostname (never a fixed address). Letting go of a slider sends D,0,0 at once. A hidden page lets go.
// The max speed limit is ALSO applied on the car, so nothing in this page can make the car go faster.

#ifndef WEB_PAGE_H
#define WEB_PAGE_H

const char DRIVE_PAGE[] PROGMEM = R"drivepage(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>SkidSteerRC</title>

<style>
/* LOOK ---------------------------------------------------------------------------------------------------- */

/* Stop the phone from zooming, scrolling and selecting text while fingers are on the sliders. */
html, body {
  margin: 0;
  padding: 0;
  width: 100%;
  height: 100%;
  overflow: hidden;
  position: fixed;
  overscroll-behavior: none;
  touch-action: none;
  -webkit-user-select: none;
  user-select: none;
  -webkit-touch-callout: none;
  -webkit-tap-highlight-color: transparent;
  font-family: sans-serif;
}

body {
  background: #1b1b1f;
  color: white;
}

#topBar {
  display: flex;
  align-items: center;
  justify-content: space-between;
  height: 64px;
  padding: 0 10px;
  box-sizing: border-box;
  background: #2a2a30;
}

.top-group {
  display: flex;
  align-items: center;
}

#connectionLight {
  width: 18px;
  height: 18px;
  border-radius: 50%;
  background: red;
  margin-right: 8px;
}

#connectionText, #batteryText, #stateText {
  font-size: 18px;
  margin-right: 14px;
}

.big-button {
  min-width: 80px;
  height: 48px;
  margin-left: 8px;
  font-size: 18px;
  font-weight: bold;
  color: white;
  border: none;
  border-radius: 10px;
}

#powerButton { background: #2e7d32; min-width: 130px; }
#stopButton { background: #c62828; min-width: 110px; }
#settingsButton { background: #555555; min-width: 56px; }

#driveArea {
  position: absolute;
  top: 64px;
  left: 0;
  right: 0;
  bottom: 0;
  display: flex;
  justify-content: space-between;
  padding: 10px 8%;
  box-sizing: border-box;
}

.slider-column {
  width: 30%;
  height: 100%;
  display: flex;
  flex-direction: column;
  align-items: center;
}

.slider-track {
  position: relative;
  flex: 1;
  width: 100%;
  background: #33363d;
  border-radius: 20px;
  touch-action: none;
}

.slider-middle-line {
  position: absolute;
  left: 0;
  right: 0;
  top: 50%;
  height: 3px;
  background: #777777;
}

.slider-handle {
  position: absolute;
  left: 50%;
  top: 50%;
  width: 90%;
  height: 70px;
  transform: translate(-50%, -50%);
  background: #1e88e5;
  border-radius: 16px;
  pointer-events: none;
}

.slider-label {
  font-size: 20px;
  padding: 6px;
}

#banner {
  display: none;
  position: absolute;
  top: 64px;
  left: 0;
  right: 0;
  padding: 8px;
  text-align: center;
  font-size: 20px;
  background: #c62828;
  z-index: 5;
}

#turnPhoneHint {
  display: none;
  position: absolute;
  top: 64px;
  left: 0;
  right: 0;
  padding: 8px;
  text-align: center;
  font-size: 18px;
  background: #ef6c00;
  z-index: 4;
}

@media (orientation: portrait) {
  #turnPhoneHint { display: block; }
}

#settingsScreen {
  display: none;
  position: absolute;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background: rgba(0, 0, 0, 0.92);
  z-index: 10;
  flex-direction: column;
  align-items: center;
  justify-content: center;
}

#maxSpeedText {
  font-size: 26px;
  margin-bottom: 20px;
}

#maxSpeedSlider {
  width: 70%;
  height: 40px;
  margin-bottom: 24px;
}

#saveButton { background: #2e7d32; }
#cancelButton { background: #555555; }
</style>
</head>

<body>
<!-- SCREEN --------------------------------------------------------------------------------------------- -->

<div id="topBar">
  <div class="top-group">
    <div id="connectionLight"></div>
    <div id="connectionText">Connecting...</div>
    <div id="batteryText">-- V</div>
    <div id="stateText">--</div>
  </div>
  <div class="top-group">
    <button id="powerButton" class="big-button">POWER ON</button>
    <button id="stopButton" class="big-button">STOP</button>
    <button id="settingsButton" class="big-button">&#9881;</button>
  </div>
</div>

<div id="banner"></div>
<div id="turnPhoneHint">Turn your phone sideways</div>

<div id="driveArea">
  <div class="slider-column">
    <div class="slider-track" id="leftTrack">
      <div class="slider-middle-line"></div>
      <div class="slider-handle" id="leftHandle"></div>
    </div>
    <div class="slider-label">LEFT</div>
  </div>
  <div class="slider-column">
    <div class="slider-track" id="rightTrack">
      <div class="slider-middle-line"></div>
      <div class="slider-handle" id="rightHandle"></div>
    </div>
    <div class="slider-label">RIGHT</div>
  </div>
</div>

<div id="settingsScreen">
  <div id="maxSpeedText">Max speed: 30 %</div>
  <input type="range" id="maxSpeedSlider" min="10" max="100" value="30">
  <div>
    <button id="saveButton" class="big-button">Save</button>
    <button id="cancelButton" class="big-button">Cancel</button>
  </div>
</div>

<script>
// BRAINS --------------------------------------------------------------------------------------------------

// Settings you can change.
var SEND_EVERY_MS = 100;        // how often the sliders are sent. Do not make this bigger than 150!
var RECONNECT_MS = 1000;        // how long to wait before trying to connect again
var LOW_BATTERY_VOLTS = 42;     // below this many volts the battery number turns orange
var HANDLE_HEIGHT_PX = 70;      // must match .slider-handle height in LOOK
var LOWEST_MAX_SPEED = 10;      // the Settings slider cannot go lower (the car checks this too)

// Things the page remembers.
var socket = null;              // the live line to the car
var socketIsOpen = false;
var carIsBusy = false;          // true if the car said another phone is driving
var leftValue = 0;              // left slider, -100 to +100
var rightValue = 0;             // right slider, -100 to +100
var leftPointerId = -1;         // which finger holds the left slider (-1 = none)
var rightPointerId = -1;        // which finger holds the right slider (-1 = none)
var powerStateName = "OFF";     // OFF, STARTING, ON, ERROR or ESTOP
var settingsIsOpen = false;

// Short name for finding something on the page.
function byId(elementId) {
  return document.getElementById(elementId);
}

// ---- Talking to the car ----

// Sends a text message to the car, but only if the line is open.
function sendText(text) {
  if (socketIsOpen) {
    socket.send(text);
  }
}

// Sends the two slider positions. This also tells the car "I am still here".
function sendDriveMessage() {
  sendText("D," + leftValue + "," + rightValue);
}

// Opens the live line to the car. The address is the one this page came from (never typed in by hand).
function connectToCar() {
  socket = new WebSocket("ws://" + location.hostname + ":81");
  socket.onopen = onSocketOpen;
  socket.onclose = onSocketClose;
  socket.onmessage = onSocketMessage;
}

function onSocketOpen() {
  socketIsOpen = true;
  carIsBusy = false;
  showConnection();
}

// The line closed. Let go of the sliders, and try again in a moment. The sliders must be touched again.
function onSocketClose() {
  socketIsOpen = false;
  releaseBothSliders();
  showConnection();
  setTimeout(connectToCar, RECONNECT_MS);
}

// A message from the car: BUSY, or a status like T,ON,51.8,30
function onSocketMessage(event) {
  var text = event.data;

  if (text == "BUSY") {
    carIsBusy = true;
    socket.close();
    return;
  }

  if (text.indexOf("T,") == 0) {
    var parts = text.split(",");
    showPowerState(parts[1]);
    showBattery(parseFloat(parts[2]));
    showMaxSpeed(parseInt(parts[3]));
  }
}

// ---- Showing things on the screen ----

// The connection light and the red banner.
function showConnection() {
  if (socketIsOpen) {
    byId("connectionLight").style.background = "#43a047";
    byId("connectionText").textContent = "Connected";
  } else if (carIsBusy) {
    byId("connectionLight").style.background = "#ef6c00";
    byId("connectionText").textContent = "Busy";
  } else {
    byId("connectionLight").style.background = "red";
    byId("connectionText").textContent = "Reconnecting";
  }
  showBanner();
}

// The red banner at the top: connection problems, E-stop, power-on errors.
function showBanner() {
  var banner = byId("banner");
  var message = "";

  if (!socketIsOpen && carIsBusy) {
    message = "Another phone is driving. Waiting...";
  } else if (!socketIsOpen) {
    message = "Reconnecting... touch the sliders again after it connects";
  } else if (powerStateName == "ESTOP") {
    message = "E-STOP is pressed. Release it to continue.";
  } else if (powerStateName == "ERROR") {
    message = "Power on failed. Press POWER OFF, then try again.";
  }

  if (message == "") {
    banner.style.display = "none";
  } else {
    banner.textContent = message;
    banner.style.display = "block";
  }
}

// The power state word and the POWER button.
function showPowerState(stateName) {
  powerStateName = stateName;
  var stateText = byId("stateText");
  var powerButton = byId("powerButton");

  if (stateName == "ON") {
    stateText.textContent = "ON";
    stateText.style.color = "#66bb6a";
  } else if (stateName == "STARTING") {
    stateText.textContent = "STARTING...";
    stateText.style.color = "#ffa726";
  } else if (stateName == "ERROR") {
    stateText.textContent = "ERROR";
    stateText.style.color = "#ef5350";
  } else if (stateName == "ESTOP") {
    stateText.textContent = "E-STOP";
    stateText.style.color = "#ef5350";
  } else {
    stateText.textContent = "OFF";
    stateText.style.color = "#bbbbbb";
  }

  if (stateName == "OFF") {
    powerButton.textContent = "POWER ON";
    powerButton.style.background = "#2e7d32";
  } else {
    powerButton.textContent = "POWER OFF";
    powerButton.style.background = "#757575";
  }
  showBanner();
}

// The battery voltage. It turns orange when it is low.
function showBattery(volts) {
  var batteryText = byId("batteryText");
  batteryText.textContent = volts.toFixed(1) + " V";
  if (volts < LOW_BATTERY_VOLTS) {
    batteryText.style.color = "#ffa726";
  } else {
    batteryText.style.color = "white";
  }
}

// The car tells us the saved max speed. Do not change the slider while someone is using Settings.
function showMaxSpeed(maxSpeed) {
  if (!settingsIsOpen) {
    byId("maxSpeedSlider").value = maxSpeed;
    byId("maxSpeedText").textContent = "Max speed: " + maxSpeed + " %";
  }
}

// ---- The sliders ----

// Which side is this slider? Returns "left" or "right".
function getSideOf(trackElement) {
  if (trackElement.id == "leftTrack") {
    return "left";
  }
  return "right";
}

function getPointerId(side) {
  if (side == "left") {
    return leftPointerId;
  }
  return rightPointerId;
}

function setPointerId(side, pointerId) {
  if (side == "left") {
    leftPointerId = pointerId;
  } else {
    rightPointerId = pointerId;
  }
}

function setValue(side, value) {
  if (side == "left") {
    leftValue = value;
  } else {
    rightValue = value;
  }
}

function getValue(side) {
  if (side == "left") {
    return leftValue;
  }
  return rightValue;
}

// Moves the blue handle to match the slider value.
function showSlider(side) {
  var track = byId(side + "Track");
  var handle = byId(side + "Handle");
  var trackHeight = track.getBoundingClientRect().height;
  var usableHeight = trackHeight - HANDLE_HEIGHT_PX;

  // +100 is the top, -100 is the bottom.
  var fromTop = (100 - getValue(side)) / 200;
  var handleCenter = HANDLE_HEIGHT_PX / 2 + fromTop * usableHeight;
  handle.style.top = (handleCenter / trackHeight * 100) + "%";
}

// A finger is at this height on the slider: work out the value.
function moveSlider(side, fingerY) {
  var track = byId(side + "Track");
  var trackBox = track.getBoundingClientRect();
  var usableHeight = trackBox.height - HANDLE_HEIGHT_PX;
  var fromTop = (fingerY - trackBox.top - HANDLE_HEIGHT_PX / 2) / usableHeight;

  var value = Math.round((0.5 - fromTop) * 200);
  if (value > 100) {
    value = 100;
  }
  if (value < -100) {
    value = -100;
  }
  setValue(side, value);
  showSlider(side);
}

// A slider snaps back to zero when it is let go.
function letGoOfSlider(side) {
  setValue(side, 0);
  setPointerId(side, -1);
  showSlider(side);
}

// Puts both handles where they belong (used when the screen size changes).
function redrawSliders() {
  showSlider("left");
  showSlider("right");
}

// Lets go of both sliders (used when the page is hidden, the line closes, or STOP is pressed).
function releaseBothSliders() {
  letGoOfSlider("left");
  letGoOfSlider("right");
}

// Let go of everything, and tell the car straight away.
function stopDriving() {
  releaseBothSliders();
  sendDriveMessage();
}

function onSliderDown(event) {
  var track = event.currentTarget;
  var side = getSideOf(track);
  if (getPointerId(side) != -1) {
    return;   // another finger already holds this slider
  }
  setPointerId(side, event.pointerId);
  track.setPointerCapture(event.pointerId);
  moveSlider(side, event.clientY);
  event.preventDefault();
}

function onSliderMove(event) {
  var side = getSideOf(event.currentTarget);
  if (event.pointerId != getPointerId(side)) {
    return;
  }
  moveSlider(side, event.clientY);
}

// The finger lifted (or the phone took the touch away): let go and tell the car at once.
function onSliderUp(event) {
  var side = getSideOf(event.currentTarget);
  if (event.pointerId != getPointerId(side)) {
    return;
  }
  letGoOfSlider(side);
  sendDriveMessage();
}

// ---- Buttons ----

function pressPower() {
  if (powerStateName == "OFF") {
    sendText("P,1");
  } else {
    sendText("P,0");
  }
}

// STOP reacts the moment a finger touches it (no waiting for the finger to lift).
function pressStop(event) {
  event.preventDefault();
  sendText("X");
  stopDriving();
}

function openSettings() {
  settingsIsOpen = true;
  byId("settingsScreen").style.display = "flex";
}

function closeSettings() {
  settingsIsOpen = false;
  byId("settingsScreen").style.display = "none";
}

function saveSettings() {
  var newMaxSpeed = parseInt(byId("maxSpeedSlider").value);
  if (newMaxSpeed < LOWEST_MAX_SPEED) {
    newMaxSpeed = LOWEST_MAX_SPEED;
  }
  sendText("S," + newMaxSpeed);
  closeSettings();
}

function onMaxSpeedSliderMoved() {
  byId("maxSpeedText").textContent = "Max speed: " + byId("maxSpeedSlider").value + " %";
}

// ---- Letting go when the page goes away ----

// If the page is hidden (screen locked, app switched), let go of everything.
function onPageHiddenOrBlurred() {
  if (document.hidden || !document.hasFocus()) {
    stopDriving();
  }
}

// Stops the phone from scrolling, pull-to-refresh, pinch zoom, and the long-press menu.
function stopPhoneDefaults(event) {
  if (!settingsIsOpen) {
    event.preventDefault();
  }
}

// ---- Start-up ----

function startPage() {
  var sliderNames = ["leftTrack", "rightTrack"];
  for (var number = 0; number < sliderNames.length; number++) {
    var track = byId(sliderNames[number]);
    track.addEventListener("pointerdown", onSliderDown);
    track.addEventListener("pointermove", onSliderMove);
    track.addEventListener("pointerup", onSliderUp);
    track.addEventListener("pointercancel", onSliderUp);
    track.addEventListener("lostpointercapture", onSliderUp);
  }

  byId("stopButton").addEventListener("pointerdown", pressStop);
  byId("powerButton").addEventListener("click", pressPower);
  byId("settingsButton").addEventListener("click", openSettings);
  byId("saveButton").addEventListener("click", saveSettings);
  byId("cancelButton").addEventListener("click", closeSettings);
  byId("maxSpeedSlider").addEventListener("input", onMaxSpeedSliderMoved);

  document.addEventListener("visibilitychange", onPageHiddenOrBlurred);
  window.addEventListener("blur", onPageHiddenOrBlurred);
  window.addEventListener("pagehide", stopDriving);
  window.addEventListener("resize", redrawSliders);
  document.addEventListener("touchmove", stopPhoneDefaults, { passive: false });
  document.addEventListener("gesturestart", stopPhoneDefaults);
  document.addEventListener("contextmenu", stopPhoneDefaults);

  releaseBothSliders();
  setInterval(sendDriveMessage, SEND_EVERY_MS);
  connectToCar();
}

startPage();
</script>
</body>
</html>
)drivepage";

#endif
