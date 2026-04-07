# RoboSumo 2024

Arduino IDE sketch for an ESP32-based sumo robot using:

- 3x HC-SR04 ultrasonic sensors
- 2x TA6586 H-bridge motor drivers
- 2 drive motors
- 1 start button
- 3 status LEDs
- 1 2S Li-ion battery pack

The main sketch is [`sumoFinal.ino`](./sumoFinal.ino).

## Overview

This robot is a simple ultrasonic-chasing sumo bot. It waits for a button press, pauses for 5 seconds, then starts scanning with three HC-SR04 sensors:

- left sensor
- front sensor
- right sensor

Based on which sensor sees an opponent inside the detection range, the robot:

- drives straight forward
- steers left or right
- drives diagonally forward-left or forward-right
- keeps pushing in the last detected direction if the opponent is briefly lost

This sketch does not use edge sensors. As written, it is purely opponent-seeking based on ultrasonic distance readings.

## Pin Assignments

### Ultrasonic sensors

Sensor order in the code is:

- index `0` = left
- index `1` = front
- index `2` = right

| Function | ESP32 pin | Notes |
| --- | --- | --- |
| Left HC-SR04 `TRIG` | `GPIO13` | Output |
| Left HC-SR04 `ECHO` | `GPIO14` | Input |
| Front HC-SR04 `TRIG` | `GPIO27` | Output |
| Front HC-SR04 `ECHO` | `GPIO25` | Input |
| Right HC-SR04 `TRIG` | `GPIO33` | Output |
| Right HC-SR04 `ECHO` | `GPIO35` | Input-only GPIO, good for echo input |

### LEDs

LED order matches the sensor direction:

| LED | ESP32 pin | Meaning in motion logic |
| --- | --- | --- |
| Left LED | `GPIO18` | Left target / left-biased motion |
| Center LED | `GPIO19` | Forward target / attack |
| Right LED | `GPIO32` | Right target / right-biased motion |

### Start button

| Function | ESP32 pin | Logic |
| --- | --- | --- |
| Start button | `GPIO17` | Active LOW |

The code uses `pinMode(buttonPin, INPUT)`, not `INPUT_PULLUP`, so the button must have an external pull-up arrangement. Typical wiring:

- one side of the button to `GND`
- the other side to `GPIO17`
- a pull-up resistor from `GPIO17` to `3.3V`

When the button is pressed, `GPIO17` goes LOW and the 5-second start delay begins.

### Motor driver inputs

Each motor is controlled by one TA6586 driver channel or board. The sketch uses two control pins per motor:

| Motor | Driver input | ESP32 pin |
| --- | --- | --- |
| Left motor | `L_IN1` | `GPIO23` |
| Left motor | `L_IN2` | `GPIO22` |
| Right motor | `R_IN1` | `GPIO4` |
| Right motor | `R_IN2` | `GPIO16` |

The sketch does not control a separate `EN`, `STBY`, or `PWM` pin. If your TA6586 board exposes enable/standby pins, they must already be wired so the driver stays enabled.

## Wiring Guide

### 1. Power

Use a common ground across the whole robot:

- ESP32 `GND`
- both TA6586 driver grounds
- battery negative
- all sensor grounds

Power notes:

- A 2S Li-ion pack is about `7.4V nominal` and `8.4V fully charged`.
- Do not feed raw 2S battery voltage into an ESP32 `3.3V` pin.
- Power the ESP32 through a proper regulator or through the board input that is designed for it.
- Power the motor drivers from the motor supply side recommended by your specific TA6586 module.

### Important HC-SR04 note

Classic HC-SR04 modules usually drive `ECHO` at `5V`. ESP32 GPIOs are not 5V tolerant.

That means the safest wiring is:

- sensor `TRIG` from ESP32 output directly to the HC-SR04 `TRIG`
- sensor `ECHO` back to the ESP32 through a voltage divider or level shifter

If your ultrasonic module is a 3.3V-safe variant, follow that module's specs, but do not assume a standard HC-SR04 echo pin is safe on ESP32 without level shifting.

### 2. Ultrasonic sensors

For each HC-SR04:

- `VCC` to the appropriate sensor supply
- `GND` to common ground
- `TRIG` to its assigned ESP32 trigger pin
- `ECHO` to its assigned ESP32 echo pin through level shifting if needed

Physical placement should match the code assumptions:

- left sensor points left-front
- front sensor points straight ahead
- right sensor points right-front

### 3. LEDs

Each LED should be wired with a current-limiting resistor.

Typical wiring:

- ESP32 GPIO pin -> resistor -> LED anode
- LED cathode -> `GND`

If your LEDs are wired the opposite way, the logic in the sketch would need to be inverted.

### 4. Motor drivers and motors

For each side:

- connect the motor driver's logic inputs to the ESP32 pins listed above
- connect that driver's motor output terminals to the corresponding DC motor
- connect the driver motor power input to the motor supply
- connect driver ground to common ground

The code expects this motor orientation:

- positive drive on `L_IN1` and zero on `L_IN2` should move the left motor forward
- positive drive on `R_IN1` and zero on `R_IN2` should move the right motor forward

If the robot moves backward or turns the wrong way, swap that motor's wires or invert the relevant input logic in code.

## What the Code Does

### Startup sequence

1. The ESP32 boots and initializes sensors, LEDs, and motor pins.
2. Motors are stopped.
3. The robot waits for the start button.
4. When the button is pressed, it waits 5 seconds.
5. After the delay, the main detection loop begins.

This 5-second delay is useful in sumo so you can place the robot on the ring and release it before motion starts.

### Distance sampling

Every cycle, the sketch triggers all three ultrasonic sensors one after another and stores the measured distances in centimeters.

Relevant constants:

- `SOUND_SPEED = 0.034`
- `DETECTION_THRESHOLD = 30.0`
- `sampleInterval = 100`

`sampleInterval` is `100 ms`, even though the comment in the sketch says `1 second`.

### Motion decisions

The robot compares all three measured distances to `DETECTION_THRESHOLD`.

Behavior as written:

- all three sensors detect target: go straight forward
- front + left detect target: drive diagonally forward-left
- front + right detect target: drive diagonally forward-right
- front only: go straight forward
- left only: steer left toward the target
- right only: steer right toward the target
- no current detection: continue with a fallback based on the last sensor that saw the opponent

### Last-seen fallback strategy

If the robot loses the opponent for a moment:

- last seen on left: spin left
- last seen in front: keep driving forward
- last seen on right: spin right
- nothing ever detected yet: default to forward

This gives the robot a simple "memory" and prevents it from stopping when the reading drops out briefly.

## Motor Behaviors

All movement functions are implemented by changing the PWM values on the motor input pins.

### Forward

- left motor forward at `maxPWM`
- right motor forward at `maxPWM`

Used for direct attack.

### Left steer

- left motor slower
- right motor faster

Used when the left sensor sees the opponent.

### Right steer

- left motor faster
- right motor slower

Used when the right sensor sees the opponent.

### Spin left / spin right

One motor goes forward while the other reverses. These moves are used when the robot is searching back toward the last seen opponent position.

### Diagonal attack

The `moveNorthWest()` and `moveNorthEast()` functions reduce one side and keep the other side faster, creating an angled forward push.

## LED Behavior

The three LEDs act mainly as direction/status indicators:

- left LED: left-biased movement
- center LED: forward attack
- right LED: right-biased movement
- left + right LED together: spin indication

There is also a function named `adjustLEDsBasedOnDistance()` that maps the front distance to LED brightness, but in normal operation the movement functions immediately write their own LED states afterward. So the motion-state LED behavior is what you will usually observe.

## Tuning for Better Performance

The most useful variables to tune are below.

### 1. Detection distance

File value:

```cpp
#define DETECTION_THRESHOLD 30.0
```

What it changes:

- higher value: robot reacts sooner, from farther away
- lower value: robot ignores more distant or noisy readings

Practical tuning:

- increase it if the bot notices opponents too late
- decrease it if it turns or attacks on false detections

Reasonable test range:

- `20` to `60` cm depending on sensor angle, arena size, and opponent size

### 2. Base speed limit

File value:

```cpp
const int maxPWM = 255 / 3;
```

That evaluates to `85`.

What it changes:

- all main movement speeds scale from this value
- higher value: more aggressive pushes, faster reactions
- lower value: smoother control, less wheelspin, less current draw

Practical tuning:

- if the robot is too slow to reach the opponent, raise `maxPWM`
- if it overshoots or loses traction, lower it

### 3. Turn sharpness

These functions define how hard the robot steers:

- `moveLeft()`
- `moveRight()`
- `moveNorthWest()`
- `moveNorthEast()`
- `spinLeft()`
- `spinRight()`

Examples from the current sketch:

- gentle steer uses `maxPWM / 5` on the slower side
- diagonal attack uses `maxPWM / 3` on the slower side
- spin uses reverse at `maxPWM / 2`

Practical tuning:

- make the slower wheel even slower for a sharper turn
- make the slower wheel faster for smoother arcs
- increase reverse speed in spins if reacquisition is too sluggish

### 4. Sensor update interval

File value:

```cpp
const unsigned long sampleInterval = 100;
```

What it changes:

- lower value: more frequent decision updates
- higher value: slower reactions, but less sensor activity

Practical tuning:

- try `50` to `150` ms
- if readings get unstable, do not only lower the interval; also consider sensor placement and crosstalk

Implementation note:

- the code uses `pulseIn()` without a timeout argument, so if an echo is missed the loop can block longer than the nominal interval

### 5. LED brightness

File value:

```cpp
int ledBrightness = 2;
```

This can also be changed live through the Serial Monitor by sending a number from `0` to `255`.

Important detail:

- the comment in the sketch says the default is max brightness
- the actual value is `2`, which is very dim

This setting does not affect robot movement, only the status LEDs.

### 6. Start delay

The robot uses a hardcoded `5000 ms` wait after the button press.

Change it if your competition rules require a different delay:

```cpp
while (millis() - buttonPressTime < 5000) {
```

## How to Run

### 1. Open in Arduino IDE

Open [`sumoFinal.ino`](./sumoFinal.ino) in Arduino IDE.

### 2. Select ESP32 support

Make sure the ESP32 board package is installed in Arduino IDE, then select your correct ESP32 board and serial port.

### 3. Upload

Upload the sketch to the ESP32.

The sketch does not require extra third-party libraries.

### 4. Optional: open Serial Monitor

Open Serial Monitor at:

```text
115200 baud
```

You will see distance readings for all three sensors and startup messages.

You can also type a value from `0` to `255` into Serial Monitor to adjust `ledBrightness` during runtime.

### 5. Start the robot

1. Power the robot.
2. Place it in the arena.
3. Press the start button.
4. The robot waits 5 seconds.
5. The robot begins scanning and attacking.

## Competition Strategy Notes

The current strategy is simple and aggressive:

- attack immediately when the front sensor sees a target
- bias toward whichever side sensor sees the opponent
- keep pushing in the last seen direction instead of stopping

This makes the robot easy to tune and fast to react, but there are limits:

- no white-line edge detection
- ultrasonic sensors can misread angled surfaces
- sequential HC-SR04 triggering can produce noisy readings if sensors are mounted too close or aimed poorly

For best performance, tune with the real chassis, wheel traction, battery voltage, and sensor angles used in competition.

## Suggested Physical Setup Checks

Before testing, verify:

- all grounds are common
- each HC-SR04 echo line is safe for ESP32 voltage
- forward motor direction is correct on both sides
- left and right sensors are physically mounted in the same order assumed by the code
- the button is really active LOW
- the robot can survive full battery voltage on the chosen power path

## Files

- [`sumoFinal.ino`](./sumoFinal.ino): main Arduino sketch
- `README.md`: wiring, operation, and tuning notes
