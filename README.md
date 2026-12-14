# VanaBoat

ESP32 robotic boat prototype for vannamei shrimp ponds, built to bring water monitoring to the pond instead of sending samples to a lab and waiting days for results.

This repository contains the current working firmware: web based remote control with smooth dual motor drive, live GPS position with last known location fallback, and a configurable control layout. Water quality sensing, automatic feeding, and autonomous navigation are documented as planned milestones below, not claimed as finished.

![VanaBoat prototype, PVC catamaran hull with solar panel and twin propellers](docs/images/vanaboat-prototype.jpg)

## Design

Catamaran hull from two PVC pipe pontoons with a wooden cross frame and flat deck. The design carries a feed tank with discharge chute, equipment boxes, battery, and two solar panels, driven by twin propellers. Design renders:

![VanaBoat hull frame](docs/images/vanaboat-hull-frame.jpg)

![VanaBoat side design view](docs/images/vanaboat-design-side.jpg)

## Implemented in this firmware

- **Web remote control** served directly by the ESP32, touch friendly direction pad for phone browsers
- **Dead man safety timeout**: motors stop automatically if no control command arrives for 400 ms, so a dropped connection does not leave the boat driving itself
- **Smooth motor ramping**: PWM slews in small steps every 15 ms, direction reversal passes through zero, minimum PWM avoids motor stall buzz
- **Configurable button mapping**: speed and direction per motor for each direction button, editable from the web page for tuning on the water
- **GPS tracking** over UART with TinyGPSPlus: live fix, satellite count, last known position with age when the fix is lost, and a Google Maps link
- **Non blocking GPS parsing** capped per loop iteration so serial bursts never stall motor control

## Wiring

| Function | ESP32 pin |
| --- | --- |
| Left motor RPWM | GPIO21 |
| Left motor LPWM | GPIO22 |
| Right motor RPWM | GPIO32 |
| Right motor LPWM | GPIO33 |
| GPS TX to ESP32 RX | GPIO25 |
| GPS RX from ESP32 TX | GPIO4 |

Motor drivers are IBT-2 BTS7960 modules driving two 795 DC motors with propellers. PWM runs at 1 kHz, 8 bit, using the ESP32 Arduino core 2.x LEDC API.

## Power architecture

From the project line diagram: two 30 Wp solar panels feed a 10 to 20 A solar charge controller and a 12 V 20 Ah battery bank, protected by a 5 to 10 A fuse and a 20 A DC MCB with a waterproof toggle switch. A high power busbar with low ESR bulk capacitance (2200 uF 35 V plus 0.1 uF) feeds both IBT-2 motor drivers over AWG14, each driver with local 470 uF plus 0.1 uF decoupling. Logic power comes from a 5 V 5 A regulator module through an LC filter, with local decoupling at each ESP32. The full design splits control across three ESP32 devkits. This repository contains the drive and GPS unit firmware. Draft reference firmware for the other two units is included under `firmware/` and marked as draft in each file header, to be replaced by the original unit firmware when it is recovered.

![VanaBoat twin propellers and solar deck](docs/images/vanaboat-propellers.jpg)

Implemented and planned parts are separated in [hardware/components.md](hardware/components.md).

## Configuration

Set your pond side WiFi credentials at the top of `VanaBoat.ino`:

```cpp
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

The boat joins that network in station mode and prints its IP address on the serial monitor. Open that IP in a phone browser on the same network to drive it. Library required: TinyGPSPlus.

## Draft unit firmware

- `firmware/esp32-b-sensing/` reads pH and TDS on ADC1 pins with median filtering, DS18B20 water temperature, temperature compensated TDS, and one JSON line per sample over serial. Calibration constants are placeholders and every output line carries `"calibrated":false` until bench calibration with buffer solutions is done.
- `firmware/esp32-c-feeder/` drives the 28BYJ-48 feeder stepper non blocking, with scheduled portions, a manual feed button, coil release after each portion, and optional SX1278 LoRa feed command behind a compile flag.

Both are reference drafts, not field tested firmware, and are labeled that way in code and here.

## Honest limitations

- Station mode only. The boat needs an existing WiFi network at the pond, and startup blocks until it connects. An access point fallback mode is the obvious next step for field use.
- The control page has no authentication. Anyone on the same network can drive the boat.
- Button configuration lives in RAM and resets on reboot. NVS persistence is planned.
- Motor speed values from the web form are not clamped server side yet.
- GPS accuracy and update rate depend on the module and sky view. Last known position is shown with its age so stale data is never presented as live.

## Roadmap

- Access point fallback when pond WiFi is unavailable
- TDS, pH, and water temperature sensing with calibration procedure
- Automatic feeder with a 28BYJ-48 stepper mechanism
- LoRa telemetry for longer range than WiFi
- Waypoint navigation using the existing GPS feed
- NVS persistence for control configuration, server side input clamping, and page authentication

## Status

Catamaran prototype assembled with solar power system, remote control, and GPS. Sensing, feeding, and autonomy are in development and will be documented here as each subsystem is proven, with photos and test results.
