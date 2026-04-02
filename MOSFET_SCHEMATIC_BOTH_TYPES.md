# Complete MOSFET Schematics - Ground Switch vs 12V Switch

## Schematic 1: GROUND SWITCH Configuration (Active LOW)

### Circuit Diagram - Ground Switch

```
┌──────────────────────────────────────────────────────────────────────────┐
│                    GROUND SWITCH INDICATOR LIGHT CIRCUIT                 │
│                         (Most common - Japanese bikes)                   │
└──────────────────────────────────────────────────────────────────────────┘

                             12V Battery (+)
                                   │
                          ┌────────┴────────┐
                          │                 │
                      [Fuse 10A]       [Bulk Cap]
                          │            100µF, 12V
                          │                 │
                          └────────┬────────┘
                                   │
                    ┌──────────────┴──────────────┐
                    │                             │
              ┌─────────────┐              ┌──────────┐
              │             │              │          │
         [Indicator]   [1N4007 Diode]  [Source Cap]
          Light Bulb    (Flyback)       100nF, 10V
             (12V)         │
              │            │
              └────────┬────┘
                       │
    Gate ◄─────────────┤
       │               │
   [100Ω]          Drain  N-Channel
       │          MOSFET
       │         (2N7000)
    ┌──┴───┐           │
    │      │      [10kΩ Pull-down]
    │   [100nF Gate Cap]   │
    │ (noise filter)   ├───┘
    │      │           │
    │      └───────┬───┘
    │              │
    │           Source
    │              │
    └───────────[Startup check point]
         │
    GPIO from ESP32
    (e.g., GPIO 13)
         │
    ┌────┴──────────────────────────────┐
    │                                    │
    │  GPIO LOW (0V)  → MOSFET OFF       │
    │  ├─ Gate = 0V                     │
    │  ├─ MOSFET not conducting         │
    │  └─ Light connected to +12V       │
    │     **LIGHT ON** ✓                │
    │                                    │
    │  GPIO HIGH (3.3V) → MOSFET ON     │
    │  ├─ Gate = 3.3V                   │
    │  ├─ MOSFET conducting             │
    │  ├─ Drain pulls toward 0V         │
    │  └─ Light pulled to GND (0V)      │
    │     **LIGHT OFF** ✗               │
    │                                    │
    │  ⚠️ LOGIC IS INVERTED!            │
    │  GPIO HIGH = Light OFF            │
    │  GPIO LOW = Light On              │
    │                                    │
    └────────────────────────────────────┘

                          Voltage Test Points
                    ─────────────────────────────
                    Point A (Light Wire):
                    ├─ Light OFF: 12V
                    ├─ Light ON: 0V (pulled to GND)
                    └─ Voltage DROPS to turn ON

                    Point B (MOSFET Gate):
                    ├─ Light OFF: 0V (pulled down)
                    ├─ Light ON: 0V (pulled down)
                    └─ Gate stays LOW

                    Point C (MOSFET Source):
                    ├─ Connected to GND
                    └─ Reference point

                    Point D (MOSFET Drain):
                    ├─ Light OFF: 12V (connected)
                    ├─ Light ON: 0V (grounded)
                    └─ Voltage FOLLOWS drain
```

### Component Values - Ground Switch

```
┌─────────────────────────────────────────────────────────────┐
│ GROUND SWITCH CIRCUIT - COMPONENT LIST                      │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│ MOSFET Selection:                                           │
│ ├─ Small indicator (< 1A): 2N7000 (TO-92) - $0.40         │
│ ├─ Medium light (3-5A): 2N7000 or ZVN2110                │
│ └─ Large light (10A+): IRF540 (TO-220) - $3.00           │
│                                                             │
│ Gate Drive Circuit:                                         │
│ ├─ [100Ω] Gate resistor, 1/4W, 5% (protects GPIO)        │
│ ├─ [10kΩ] Pull-down resistor, 1/4W, 5% (ensures OFF)     │
│ ├─ [100nF] Gate cap, 10V ceramic (noise filter)           │
│ └─ [100nF] Source cap, 10V ceramic (stability)            │
│                                                             │
│ Load Protection:                                            │
│ ├─ [1N4007] Flyback diode (across load, reverse biased)   │
│ │  └─ Anode → Load positive side                          │
│ │  └─ Cathode → GND / Source                              │
│ └─ [10-15A] Fuse (between battery + and load)             │
│                                                             │
│ Power:                                                      │
│ ├─ [100µF] Bulk capacitor, 12V (filtering)                │
│ └─ Wire: 18-20 AWG for low current loads                  │
│         14-16 AWG for medium loads (3-5A)                 │
│         12-14 AWG for high loads (10A+)                   │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### Truth Table - Ground Switch

```
┌────────────────────────────────────────────────────────────┐
│ GROUND SWITCH TRUTH TABLE                                  │
├──────────────┬──────────┬────────────┬─────────┬───────────┤
│ GPIO Signal  │ Gate(V)  │ MOSFET     │ Drain   │ Light     │
│              │          │ State      │ Voltage │ Status    │
├──────────────┼──────────┼────────────┼─────────┼───────────┤
│ LOW (0V)     │ 0V       │ OFF        │ 12V     │ ON ✓      │
│              │          │ (blocking) │ (float) │           │
├──────────────┼──────────┼────────────┼─────────┼───────────┤
│ HIGH (3.3V)  │ 3.3V     │ ON         │ 0V      │ OFF ✗     │
│              │          │ (saturated)│ (GND)   │           │
├──────────────┼──────────┼────────────┼─────────┼───────────┤
│ FLOAT        │ 0V       │ OFF        │ 12V     │ ON ✓      │
│ (no input)   │ (pulled) │ (blocking) │         │           │
└──────────────┴──────────┴────────────┴─────────┴───────────┘

CONTROL LOGIC (INVERTED - Important!):
  • To turn Light ON:  Set GPIO LOW (0V)
  • To turn Light OFF: Set GPIO HIGH (3.3V)
  • DEFAULT (no control): Light is ON (safe for warning lights)
```

### Code Example - Ground Switch

```cpp
class GroundSwitchIndicator : public ILight {
private:
  MOSFETLight* mosfet;
  bool inverted_state = false;

public:
  GroundSwitchIndicator(uint8_t gpio_pin) {
    mosfet = new MOSFETLight(gpio_pin, false);
    // Note: PWM not recommended for ground switches
  }

  void on() override {
    // Light ON: Pull GPIO LOW (MOSFET OFF)
    mosfet->off();  // <-- INVERTED!
    inverted_state = true;
  }

  void off() override {
    // Light OFF: Set GPIO HIGH (MOSFET ON)
    mosfet->on();   // <-- INVERTED!
    inverted_state = false;
  }

  void setBrightness(uint8_t pwm) override {
    // Ground switches don't support brightness well
    // Just use on/off
    if (pwm > 127) {
      on();
    } else {
      off();
    }
  }

  bool isOn() const override {
    // Remember: logic is inverted!
    return !mosfet->isOn();
  }

  uint8_t getBrightness() const override {
    return isOn() ? 255 : 0;
  }

  bool isPWMCapable() const override {
    return false;  // Ground switches don't support PWM well
  }

  void update() override {
    // No timing logic needed
  }
};
```

---

## Schematic 2: 12V SWITCH Configuration (Active HIGH)

### Circuit Diagram - 12V Switch

```
┌──────────────────────────────────────────────────────────────────────────┐
│                    12V SWITCH INDICATOR LIGHT CIRCUIT                    │
│                   (Less common - Some European/Modern bikes)             │
└──────────────────────────────────────────────────────────────────────────┘

                             12V Battery (+)
                                   │
                          ┌────────┴────────┐
                          │                 │
                      [Fuse 10A]       [Bulk Cap]
                          │            100µF, 12V
                          │                 │
                          └────────┬────────┘
                                   │
                                   │
                    ┌──────────────┴──────────────┐
                    │                             │
                    │  [100nF Gate Cap]           │
                    │  (noise filter)             │
                    │      │                      │
                Drain ────┬┴─────────┐            │
                    │               │            │
            N-Channel       [Indicator]       [Source Cap]
            MOSFET           Light Bulb       100nF, 10V
               │              (12V)               │
            Gate ◄──────────[100Ω]────────┐      │
               │                          │      │
        [10kΩ Pull-down]                  │      │
               │                          │      │
               └──────────────┬───────────┘      │
                              │                  │
            [Startup check point]                │
                              │                  │
            GPIO from ESP32   │                  │
            (e.g., GPIO 43)   │                  │
                              │                  │
            ┌─────────────────┴──────────────┐   │
            │                                │   │
            │                      [1N4007]─┴───┘
            │                      (Flyback Diode)
            │                             │
            │              Source ────────┘
            │                 │
            │              GND
            │
            │
        ┌───┴──────────────────────────────────┐
        │                                       │
        │  GPIO LOW (0V) → MOSFET OFF           │
        │  ├─ Gate = 0V (pulled down)           │
        │  ├─ MOSFET not conducting            │
        │  ├─ No connection to 12V             │
        │  └─ Light disconnected (open)        │
        │     **LIGHT OFF** ✓                  │
        │                                       │
        │  GPIO HIGH (3.3V) → MOSFET ON        │
        │  ├─ Gate = 3.3V                      │
        │  ├─ MOSFET conducting                │
        │  ├─ Drain connected to +12V          │
        │  └─ Light connected to +12V          │
        │     **LIGHT ON** ✓                   │
        │                                       │
        │  ✓ LOGIC IS NORMAL (not inverted!)   │
        │  GPIO HIGH = Light ON                │
        │  GPIO LOW = Light OFF                │
        │                                       │
        └───────────────────────────────────────┘

                          Voltage Test Points
                    ─────────────────────────────
                    Point A (Light Wire):
                    ├─ Light OFF: 0V (floating)
                    ├─ Light ON: 12V
                    └─ Voltage RISES to turn ON

                    Point B (MOSFET Gate):
                    ├─ Light OFF: 0V (pulled down)
                    ├─ Light ON: 3.3V
                    └─ Gate RISES when turning ON

                    Point C (MOSFET Drain):
                    ├─ Light OFF: floating (high impedance)
                    ├─ Light ON: 12V
                    └─ Drain FOLLOWS +12V when ON

                    Point D (MOSFET Source):
                    ├─ Connected to GND
                    └─ Reference point
```

### Component Values - 12V Switch

```
┌─────────────────────────────────────────────────────────────┐
│ 12V SWITCH CIRCUIT - COMPONENT LIST                         │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│ MOSFET Selection:                                           │
│ ├─ Small indicator (< 1A): 2N7000 (TO-92) - $0.40         │
│ ├─ Medium light (3-5A): 2N7000 or ZVN2110                │
│ ├─ Large light (10A+): IRF540 (TO-220) - $3.00           │
│ └─ Extra large (> 15A): IRF640 (TO-220) - $4.00          │
│                                                             │
│ Gate Drive Circuit:                                         │
│ ├─ [100Ω] Gate resistor, 1/4W, 5% (protects GPIO)        │
│ ├─ [10kΩ] Pull-down resistor, 1/4W, 5% (ensures OFF)     │
│ ├─ [100nF] Gate cap, 10V ceramic (noise filter)           │
│ └─ [100nF] Source cap, 10V ceramic (stability)            │
│                                                             │
│ Load Protection:                                            │
│ ├─ [1N4007] Flyback diode (across load, reverse biased)   │
│ │  └─ Anode → +12V side                                   │
│ │  └─ Cathode → GND / Load return                         │
│ └─ [10-15A] Fuse (between battery + and load)             │
│                                                             │
│ Power:                                                      │
│ ├─ [100µF] Bulk capacitor, 12V (filtering)                │
│ └─ Wire: Same sizing as ground switch                      │
│         18-20 AWG for low current                          │
│         14-16 AWG for medium current                       │
│         12-14 AWG for high current                         │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### Truth Table - 12V Switch

```
┌────────────────────────────────────────────────────────────┐
│ 12V SWITCH TRUTH TABLE                                     │
├──────────────┬──────────┬────────────┬─────────┬───────────┤
│ GPIO Signal  │ Gate(V)  │ MOSFET     │ Drain   │ Light     │
│              │          │ State      │ Voltage │ Status    │
├──────────────┼──────────┼────────────┼─────────┼───────────┤
│ LOW (0V)     │ 0V       │ OFF        │ Float   │ OFF ✓     │
│              │          │ (blocking) │ (high Z)│           │
├──────────────┼──────────┼────────────┼─────────┼───────────┤
│ HIGH (3.3V)  │ 3.3V     │ ON         │ 12V     │ ON ✓      │
│              │          │ (saturated)│ (source)│           │
├──────────────┼──────────┼────────────┼─────────┼───────────┤
│ FLOAT        │ 0V       │ OFF        │ Float   │ OFF ✓     │
│ (no input)   │ (pulled) │ (blocking) │         │           │
└──────────────┴──────────┴────────────┴─────────┴───────────┘

CONTROL LOGIC (NORMAL - Standard!):
  • To turn Light ON:  Set GPIO HIGH (3.3V)
  • To turn Light OFF: Set GPIO LOW (0V)
  • DEFAULT (no control): Light is OFF (safe for non-critical lights)
```

### Code Example - 12V Switch

```cpp
class TwelveVoltSwitchIndicator : public ILight {
private:
  MOSFETLight* mosfet;

public:
  TwelveVoltSwitchIndicator(uint8_t gpio_pin, bool pwm_capable = false) {
    mosfet = new MOSFETLight(gpio_pin, pwm_capable);
    // Note: PWM can work for 12V switches (brightness control possible)
  }

  void on() override {
    // Light ON: Set GPIO HIGH (MOSFET ON)
    mosfet->on();  // <-- NORMAL (not inverted)
  }

  void off() override {
    // Light OFF: Set GPIO LOW (MOSFET OFF)
    mosfet->off();  // <-- NORMAL (not inverted)
  }

  void setBrightness(uint8_t pwm) override {
    // 12V switches CAN support PWM brightness
    mosfet->setBrightness(pwm);
  }

  bool isOn() const override {
    return mosfet->isOn();  // Direct (not inverted)
  }

  uint8_t getBrightness() const override {
    return mosfet->getBrightness();
  }

  bool isPWMCapable() const override {
    return true;  // 12V switches support PWM well
  }

  void update() override {
    mosfet->update();
  }
};
```

---

## Side-by-Side Schematic Comparison

### Gate Drive Circuit Detail

```
BOTH TYPES USE SAME GATE DRIVE:
════════════════════════════════

    GPIO Output (3.3V logic)
         │
         [100Ω resistor]  ← Protects GPIO from overcurrent
         │
    ┌────┴────┐
    │         │
    │      [100nF cap]  ← Noise filtering
    │         │
    │    Gate │ MOSFET
    │         │
    └────┬────┤
         │    │
    [10kΩ]    │
    Pull-down │
         │    │
        GND  Source


DIFFERENCE IS IN LOAD CIRCUIT:
═════════════════════════════

GROUND SWITCH:              12V SWITCH:
───────────────             ──────────

12V ─[Load]                12V ─ Drain
    │                          │
    └─ Drain                    │
    │                      [Load]
    │                           │
    └─ Source ─ GND            └─ Source ─ GND

Light ON:                  Light ON:
└─ Drain pulls to GND      └─ Drain connects to 12V
```

---

## Flyback Diode Orientation

### CRITICAL: Diode Polarity

```
BOTH configurations need SAME protection principle:
Flyback diodes prevent voltage spikes from inductive loads (relays, solenoids)

CORRECT ORIENTATION:
═══════════════════

    Load (Relay/Indicator)
         │
      ──┴──
      │    │  Relay coil
      ├────┤  (inductive)
      │    │
    ┌─┴────┴─┐
    │  1N4007 │  Cathode (stripe)
    │  Diode  │  ↑ Points toward Source/GND
    └─┬────┬─┘
      │    │
      GND  Source

Why?
When MOSFET turns OFF:
├─ Current stops flowing through relay coil
├─ Collapsing magnetic field creates voltage spike (backEMF)
├─ Spike can be 50-200V (destroying MOSFET!)
├─ 1N4007 provides "escape path" for that energy
└─ Diode dissipates energy as heat (harmless)

WRONG orientation:
└─ Diode blocks spike
└─ Spike destroys MOSFET instantly
```

---

## Protection Summary

```
┌─────────────────────────────────────────────────────────────┐
│ COMPLETE PROTECTION CIRCUIT (Both types use same)            │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│ LAYER 1: Input Protection (GPIO side)                       │
│ ├─ [100Ω] Gate resistor                                     │
│ │  └─ Limits gate current to ~33mA max (safe for GPIO)     │
│ ├─ [100nF] Gate capacitor                                   │
│ │  └─ Filters high-frequency noise                         │
│ └─ [10kΩ] Pull-down resistor                                │
│    └─ Ensures MOSFET stays OFF if GPIO floating             │
│                                                             │
│ LAYER 2: Output Protection (Load side)                      │
│ ├─ [1N4007] Flyback diode                                   │
│ │  └─ Dissipates inductive spike energy                     │
│ ├─ [100µF] Bulk capacitor                                   │
│ │  └─ Stabilizes 12V supply during switching                │
│ └─ [10-15A] Fuse                                            │
│    └─ Disconnects circuit on short-circuit                  │
│                                                             │
│ LAYER 3: Switch Protection (MOSFET itself)                  │
│ ├─ RDS_on rating (2N7000: 10Ω, IRF540: 0.044Ω)            │
│ │  └─ Determines heat dissipation at rated current         │
│ ├─ Thermal rating                                           │
│ │  └─ Heatsink required for high current                    │
│ └─ Gate threshold voltage (2.5V)                            │
│    └─ 3.3V GPIO will definitely turn on                     │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

---

## Quick Selection Chart

```
┌─────────────────────────────────────────────────────────────┐
│ WHICH CIRCUIT FOR YOUR MOTORCYCLE?                          │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│ TEST PROCEDURE:                                             │
│ ──────────────                                              │
│                                                             │
│ 1. Locate dashboard indicator light (check engine, etc.)    │
│ 2. Measure voltage with multimeter at connector:            │
│    ├─ With light OFF: _____ V                              │
│    └─ With light ON: _____ V                               │
│                                                             │
│ 3. Check the pattern:                                       │
│    ├─ Drops from 12V → 0V?  = GROUND SWITCH ✓             │
│    │  └─ Use Schematic 1 (inverted logic)                  │
│    │                                                       │
│    └─ Rises from 0V → 12V?  = 12V SWITCH ✓               │
│       └─ Use Schematic 2 (normal logic)                    │
│                                                             │
│ 4. Confirm with visual check:                              │
│    ├─ 2 wires at light connector = likely ground switch    │
│    └─ 1 wire (+ shared GND) = likely 12V switch            │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

---

## PCB Layout Comparison

### Ground Switch PCB Layout

```
GND Plane (bottom layer)
─────────────────────────────

    ┌─────────────────────────────────┐
    │         12V Power Rail          │
    │                                 │
    │  Fuse─Bulk Cap───[12V]          │
    │         │                       │
    │       [Load]                    │
    │         │                       │
    │      Drain (MOSFET)             │
    │         │ ← Keep trace SHORT    │
    │      N-Channel MOSFET           │
    │         │                       │
    │      Gate─[100Ω]─[GPIO]         │
    │         │                       │
    │      [100nF]                    │
    │         │                       │
    │      Source                     │
    │         │                       │
    │    [10kΩ Pull]                  │
    │         │                       │
    │ ━━━━━━━━GND PLANE━━━━━━━━━━     │
    │ (large copper pour for return)  │
    │                                 │
    └─────────────────────────────────┘
```

### 12V Switch PCB Layout

```
GND Plane (bottom layer)
─────────────────────────────

    ┌─────────────────────────────────┐
    │         12V Power Rail          │
    │                                 │
    │  Fuse─Bulk Cap───[12V]          │
    │         │         │             │
    │         │      Drain (MOSFET)   │
    │         │         │             │
    │         │      [Load] ← keep    │
    │         │         │   short     │
    │         │      [1N4007]         │
    │         │         │             │
    │         └────┬─────┘             │
    │         │                        │
    │      N-Channel MOSFET            │
    │      Gate─[100Ω]─[GPIO]         │
    │         │                       │
    │      [100nF]                    │
    │         │                       │
    │      Source                     │
    │         │                       │
    │    [10kΩ Pull]                  │
    │         │                       │
    │ ━━━━━━━━GND PLANE━━━━━━━━━━     │
    │ (large copper pour for return)  │
    │                                 │
    └─────────────────────────────────┘
```

---

## Summary Table

```
┌──────────────────────────────────────────────────────────────┐
│ FINAL DECISION TABLE                                         │
├────────────────────┬────────────────┬────────────────────────┤
│ Parameter          │ Ground Switch  │ 12V Switch             │
├────────────────────┼────────────────┼────────────────────────┤
│ Light voltage OFF  │ 12V            │ 0V                     │
│ Light voltage ON   │ 0V             │ 12V                    │
│ Logic type         │ INVERTED       │ NORMAL                 │
│ Code complexity    │ COMPLEX        │ SIMPLE                 │
│ Common in          │ Japanese bikes │ European bikes         │
│ Default state      │ Light ON       │ Light OFF              │
│ PWM support        │ Limited        │ Full                   │
│ Brightness control │ Difficult      │ Easy                   │
│ Safety factor      │ High (warn on) │ Low (off by default)  │
└────────────────────┴────────────────┴────────────────────────┘
```

---

## Next Steps

1. **Print both schematics** (or have them on screen)
2. **Test your motorcycle** to determine which type
3. **Report findings** with voltage measurements
4. **Use the appropriate schematic** for your build
5. **Implement corresponding code** (with or without inversion)

**Once you know your type, let me know which schematic you'll be building!**
