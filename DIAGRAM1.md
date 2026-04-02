1️⃣ Core Components (ECU Brain)
Component	Description	Notes / Alternatives
ESP32-S3 Dev Module	Main MCU	ESP32-WROOM-32D, ESP32-S3 DevKit
Voltage Regulator	12 V → 5 V, then 5 V → 3.3 V for ESP32	Use LM2596 buck converter (12 V → 5 V) + AMS1117-3.3V or ESP32 onboard LDO
Decoupling Capacitors	0.1 µF ceramic + 10 µF electrolytic	Close to ESP32 3.3 V pin for stable voltage
TVS Diode	12 V transient protection	15 V TVS diode (SMBJ15A) to protect against voltage spikes
2️⃣ Inputs (from switches, sensors, and optional stand/IMU)

All inputs must be protected from 12 V spikes using resistors and clamping diodes:

Input	Notes / Suggested Circuit
All switches (LEFT/RIGHT/HAZARD/HIGHBEAM/CLUTCH/BRAKES)	Series resistor 1–2 kΩ + 3.3 V pull-up internal to ESP32
Stand sensor (optional)	Same as switches
Gear switches	Use 1–2 kΩ series resistor; internal pull-ups
Wheel / RPM sensors	Use voltage divider or opto-isolator if sensor outputs >3.3 V
Optional IMU (BMI160)	I²C, 3.3 V logic; add 4.7 kΩ pull-ups for SDA/SCL

Example protection circuit for switch input:

12V switch ----[2kΩ]----+----> ESP32 GPIO
                         |
                        3.3V
                         |
                        GND

Optional Schottky diode from GPIO to 3.3 V for overvoltage protection.

3️⃣ Outputs (logic signals only)

The ECU does not drive high-current loads directly:

Output	Notes
LEFT_BLINKER, RIGHT_BLINKER, HAZARD, HIGH_BEAM, BRAKE, DRL, STARTER	Drive relay module or logic-level MOSFET. Maximum MCU pin current ~40 mA.
Shift-light RGB LED	Use series resistor (220–330 Ω per channel).
4️⃣ Relay / Fuse Box

High-current circuits switched externally:

Load	Notes
Lights, starter	Use 12 V automotive relays SPST/SPDT (5–10 A rated).
Fuses	5–10 A per lighting circuit.
Flyback diodes	Across relay coils for protection.
5️⃣ Optional IMU (Smart Blinker / Lane detection)
Component	Notes
BMI160 6-axis	3.3 V I²C, optional for lane-change detection.
4.7 kΩ pull-ups	SDA/SCL lines.
6️⃣ Connectors / Project Box
Item	Notes
Screw terminal blocks	For bike wire connections (lights, switches)
Nylon standoffs	Mount PCB securely
Weatherproof project box	Keep ECU safe from water and dust
7️⃣ High-Level Schematic Overview
12 V → 3.3 V Protection and MCU Supply
[MOTORCYCLE 12V BATTERY]
          |
          +----[LM2596 Buck 12→5V]----+
                                         |
                                         +----[AMS1117-3.3V / LDO]----> 3.3V ESP32 VCC
                                         |
                                         +----[TVS 15V diode to GND]
Switch Input Example (LEFT BLINKER)
12V SWITCH -----[2kΩ]----+----> ESP32 GPIO
                          |
                        3.3V (pull-up)
                          |
                         GND
Output Example (LEFT BLINKER RELAY)
ESP32 GPIO ----[330Ω]----> Opto-Isolator IN ----> Relay Drive ----> 12V BLINKER LIGHT

Use flyback diode across relay coil: cathode to 12 V, anode to driver.

Wheel/RPM Sensors
Sensor Signal ----[Voltage Divider / Opto-Isolator]----> ESP32 GPIO

Protect from voltage spikes.

Optional filter capacitor 100 nF.