# Hardware Components

## Implemented in current firmware

- ESP32-WROOM-32 development board, dual core Xtensa LX6 up to 240 MHz, 4 MB flash
- GPS module on UART2, 9600 baud
- 2x IBT-2 BTS7960 motor drivers, 6 to 27 V motor supply, up to 43 A peak, PWM up to 25 kHz
- 2x 795 DC motors with propellers
- WiFi station mode web control interface

## Power system design

- 2x 30 Wp solar panels
- Solar charge controller, 10 to 20 A
- 12 V 20 Ah battery bank
- 5 to 10 A fuse, 20 A DC MCB, waterproof toggle switch
- High power busbar, AWG14 motor wiring, low ESR bulk and local decoupling capacitors
- 5 V 5 A regulator module with LC filter for logic power
- TPS5430 or TPS5450 buck converter module, 5.5 to 36 V input, 3 A or 5 A output depending on variant

## Planned subsystems

- TDS sensor
- pH sensor
- Water temperature sensor
- Automatic feeder, 28BYJ-48 stepper motor
- LoRa telemetry module, SX1278 at 433 MHz, SPI interface, up to +20 dBm transmit power

Planned parts are listed for the roadmap. They are not driven by the current sketch and should not be read as finished features.
