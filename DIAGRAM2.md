1️⃣ What a Pull-Up Resistor Means

A pull-up resistor is a resistor connected between a GPIO (or any input pin) and a positive voltage (here 3.3 V for ESP32).

Its purpose:

Ensures the pin reads HIGH (logic 1) when the switch is open (not pressed).

When the switch is pressed and connects the pin to GND, the pin reads LOW (logic 0).

Protects against floating pins, which can randomly fluctuate if left unconnected.

Diagram Example: Switch with Pull-Up
3.3V
  |
 [10kΩ]  <- pull-up resistor
  |
  +-----> ESP32 GPIO (reads HIGH when switch open)
  |
 SWITCH
  |
 GND

When the switch is pressed, the GPIO is connected directly to GND → reads LOW.

When open, the resistor pulls it up to 3.3 V → reads HIGH.

2️⃣ Recommended Protections for 12 V Motorcycle Inputs

Motorcycle switches and sensors often see 12–14 V spikes, which can destroy ESP32 pins. To safely connect a 12 V signal:

A. Series Resistor + Pull-Up + Clamping Diode
12V Switch Output
       |
      [1–2kΩ]  <- series resistor limits current
       |
       +-----> ESP32 GPIO
       |
      |>|  <- Schottky diode to 3.3V (clamp voltage)
       |
      3.3V

How it works:

Series resistor limits the current if a higher voltage reaches the pin.

Schottky diode clamps voltage to ~3.3 V (forward voltage ~0.3 V).

ESP32 sees safe logic HIGH/LOW levels.

B. Optional TVS Diode for Extra Spike Protection

TVS diodes protect against high-energy voltage spikes. Place it from GPIO to GND:

12V Switch Output
       |
      [1–2kΩ]
       |
       +-----> ESP32 GPIO
       |
      TVS Diode
       |
      GND

The TVS diode does nothing during normal operation.

If voltage spikes above ~5–6 V, the diode clamps it and protects the MCU.

C. Wheel/RPM Sensor Protection (Higher Frequency Signals)
Sensor Signal
       |
      [1kΩ series resistor]
       |
       +-----> ESP32 GPIO
       |
      100nF capacitor  <- optional low-pass filter
       |
      GND

Series resistor + capacitor filters noise from mechanical sensors.

3️⃣ Recommended Protection for Outputs

Since the ECU does not drive high current, outputs go through optocouplers / MOSFET / relay modules:

ESP32 GPIO
   |
 [330Ω resistor]  <- limits current to LED/Opto
   |
   |---> LED inside optocoupler
        |
       GND
   |
   Relay MOSFET driver
        |
       12V LOAD (Blinker, Brake, etc)

Flyback diode across relay coil prevents voltage spikes from back-EMF.

✅ Summary of Protections:

Protection Type	Purpose
Pull-up resistor	Keeps input HIGH when switch open, prevents floating
Series resistor	Limits current from 12 V spikes to GPIO
Schottky diode	Clamps voltage to safe 3.3 V
TVS diode	Absorbs high-energy spikes, protects MCU
Capacitor on sensors	Filters noise from pulse/wheel sensors
Optocoupler / Relay	Isolates ECU from high-current loads
Flyback diode	Protects output drivers from relay coil spikes

If you want, I can draw a full schematic diagram showing all protections on every input and output, ready to include in your PCB layout.

Do you want me to make that schematic next?