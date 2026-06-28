# SENTINEL — Wiring Reference

Complete pin-level connection map for the Arduino UNO R3 build.

---

## Traffic LEDs

| LED | Arduino Pin | Resistor | Connection |
|---|---|---|---|
| Red | D2 | 220 Ω | Anode → 220 Ω → D2. Cathode → GND rail. |
| Yellow | D3 | 220 Ω | Anode → 220 Ω → D3. Cathode → GND rail. |
| Green | D4 | 220 Ω | Anode → 220 Ω → D4. Cathode → GND rail. |

**Current per LED:** (5 V − Vf) / 220 Ω — Red ≈ 13.6 mA, Yellow ≈ 13.1 mA, Green ≈ 12.7 mA. Well within the ATmega328P's 40 mA per-pin limit.

---

## Active Buzzer (2N2222 Driver Circuit)

The 5 V active buzzer draws approximately 30 mA continuously. This exceeds the ATmega328P's safe output current. A 2N2222 NPN transistor acts as a low-side switch so the MCU pin only sources the small base current (~5 mA), while the buzzer draws from the 5 V rail through the collector.

```
5V rail ──────────────── Buzzer (+)
                              │
                         Buzzer (−)
                              │
                         Collector (C)
                              │
                         2N2222
                              │
                          Base (B) ──── 1 kΩ ──── D5
                              │
                         10 kΩ (base pull-down)
                              │
                            GND
                              │
                         Emitter (E) ── GND rail
```

| 2N2222 Pin | Connected to |
|---|---|
| Emitter (E) | GND rail |
| Base (B) | D5 via 1 kΩ resistor |
| Collector (C) | Buzzer negative terminal |
| — | 10 kΩ from Base to GND (pull-down — keeps buzzer silent at boot) |
| — | Buzzer positive terminal to 5 V rail |

**Use an active buzzer only.** An active buzzer contains its own oscillator and produces sound from a DC signal. A passive buzzer requires a PWM frequency signal and will not work with this circuit without rewriting the buzzer code.

**Verify 2N2222 orientation.** The TO-92 package pinout (flat face toward you, legs down) is Emitter / Base / Collector left to right — but verify against your specific component's datasheet, as some variants differ.

---

## TTP223 Capacitive Touch Sensor

| TTP223 Pin | Connected to |
|---|---|
| VCC | Arduino 5 V pin |
| GND | GND rail |
| SIG | D6 |

No pull-up or pull-down resistor is needed. The TTP223 output is a push-pull driver that actively drives HIGH or LOW.

---

## 74HC595 Shift Register

| 74HC595 Pin | Label | Connected to |
|---|---|---|
| 14 | SER (serial data) | D9 |
| 11 | SRCLK (shift clock) | D7 |
| 12 | RCLK (latch clock) | D8 |
| 13 | OE (output enable) | GND rail (active-LOW — tie LOW to enable outputs) |
| 10 | SRCLR (shift clear) | 5 V rail (active-LOW — tie HIGH to disable clear) |
| 16 | VCC | 5 V rail |
| 8 | GND | GND rail |
| 9 | QH' (serial out) | Not connected (only needed for daisy-chaining) |
| 15, 1–7 | QA–QH (parallel outputs) | 3641AS segment pins — see table below |

**100 nF decoupling capacitor:** place one 100 nF ceramic capacitor between VCC (pin 16) and GND (pin 8), physically as close to the IC as possible on the breadboard. This suppresses switching noise that can cause segment corruption or erratic output.

**OE and SRCLR must be hardwired.** If OE is left floating or tied HIGH, all outputs are disabled and the display will show nothing. If SRCLR is tied LOW, the shift register clears continuously and no data is ever latched.

---

## 3641AS 4-Digit 7-Segment Display

### Step 0 — Identify CC or CA before wiring

The 3641AS is sold in both Common Cathode (CC) and Common Anode (CA) variants under the same part number. Wiring the wrong type will produce no output. Test first:

1. Take a coin cell (CR2032 or similar 3 V source) and a 1 kΩ resistor.
2. Connect coin cell positive (+) through the 1 kΩ resistor to **pin 6** of the display.
3. Connect coin cell negative (−) to **pin 1**.
4. If a segment lights: **Common Cathode**. Follow the CC tables below.
5. If nothing lights: swap connections (pin 6 to negative, pin 1 to positive through 1 kΩ). If a segment now lights: **Common Anode**. Follow the CA tables below.

Set the flag at the top of `sentinel.ino` to match:
```cpp
#define COMMON_CATHODE true   // true for CC, false for CA
```

---

### Segment Wiring — Common Cathode

To light a segment: drive its line HIGH via the 74HC595.
To enable a digit: pull its common LOW.

| Segment | 74HC595 Output | 3641AS Pin |
|---|---|---|
| a | QA (pin 15) | Pin 11 |
| b | QB (pin 1) | Pin 7 |
| c | QC (pin 2) | Pin 4 |
| d | QD (pin 3) | Pin 2 |
| e | QE (pin 4) | Pin 1 |
| f | QF (pin 5) | Pin 10 |
| g | QG (pin 6) | Pin 5 |
| dp | QH (pin 7) | Pin 3 |

### Digit Common Pins — Common Cathode

| Digit | 3641AS Pin | Arduino Pin | Active state |
|---|---|---|---|
| DIG1 (leftmost) | Pin 12 | D13 | LOW = digit ON |
| DIG2 | Pin 9 | D12 | LOW = digit ON |
| DIG3 (tens) | Pin 8 | D11 | LOW = digit ON |
| DIG4 (ones, rightmost) | Pin 6 | D10 | LOW = digit ON |

**DIG1 and DIG2 (D13, D12) are driven permanently HIGH** in this build — the countdown never exceeds 99 seconds so only the tens and ones digits are active. D13 shares the onboard LED; it will flicker faintly with DIG1 activity — this is cosmetic only.

---

### Segment Wiring — Common Anode

To light a segment: drive its line LOW via the 74HC595 (active-LOW).
To enable a digit: drive its common HIGH.

| Segment | 74HC595 Output | 3641AS Pin |
|---|---|---|
| a | QA (pin 15) | Pin 11 |
| b | QB (pin 1) | Pin 7 |
| c | QC (pin 2) | Pin 4 |
| d | QD (pin 3) | Pin 2 |
| e | QE (pin 4) | Pin 1 |
| f | QF (pin 5) | Pin 10 |
| g | QG (pin 6) | Pin 5 |
| dp | QH (pin 7) | Pin 3 |

### Digit Common Pins — Common Anode

| Digit | 3641AS Pin | Arduino Pin | Active state |
|---|---|---|---|
| DIG1 (leftmost) | Pin 12 | D13 | HIGH = digit ON |
| DIG2 | Pin 9 | D12 | HIGH = digit ON |
| DIG3 (tens) | Pin 8 | D11 | HIGH = digit ON |
| DIG4 (ones, rightmost) | Pin 6 | D10 | HIGH = digit ON |

---

## HC-SR04 Ultrasonic Sensor

| HC-SR04 Pin | Connected to |
|---|---|
| VCC | Arduino 5 V pin |
| TRIG | A1 (used as digital output, mapped as D15 in firmware) |
| ECHO | A2 (used as digital input, mapped as D16 in firmware) |
| GND | GND rail |

**Why A1/A2:** all of D0–D13 are consumed by the LEDs, buzzer driver, shift register, digit lines, and touch sensor. The ATmega328P analog pins A0–A5 can be used as digital I/O — A1 becomes the TRIG output and A2 becomes the ECHO input, freeing the full digital bus for everything else.

**ECHO voltage:** the HC-SR04 outputs a 5 V ECHO pulse. The ATmega328P's I/O pins are 5 V tolerant, so A2 handles this safely. If you port this project to a 3.3 V board, add a voltage divider (10 kΩ / 20 kΩ) on the ECHO line before connecting it.

**Sonar timeout:** the firmware uses a 20 ms `pulseIn()` timeout. At 343 m/s, this covers distances up to approximately 343 cm — well beyond the sensor's reliable range of 300 cm. Readings that time out return 999 cm (no obstacle).

---

## LDR (Light Dependent Resistor)

The LDR and a 1 kΩ fixed resistor form a voltage divider between 5 V and GND. The mid-point is read by A0.

```
5V rail
   │
  LDR
   │
   ├──── A0 (analog read)
   │
  1 kΩ
   │
 GND rail
```

| LDR Connection | Connected to |
|---|---|
| One leg | 5 V rail |
| Other leg | A0 and one end of 1 kΩ resistor |
| Other end of 1 kΩ | GND rail |

**How it works:** as ambient light increases, LDR resistance drops, pulling A0 voltage higher (toward 5 V). As light decreases (night), LDR resistance rises, pulling A0 voltage lower (toward 0 V). The firmware reads A0 as a 0–1023 ADC value. When it drops below 50, night mode arms.

**LDR is non-polarized** — either leg can go to 5 V or to A0. Orientation does not matter.

**Note on A0 sampling:** the firmware discards the first `analogRead()` on A0 and uses the second. This is a standard ATmega328P practice — the ADC multiplexer requires one dummy read to settle after switching channels.

---

## Arduino UNO R3 — Pin Summary

| Pin | Function | Connected to |
|---|---|---|
| D2 | Digital output | Red LED via 220 Ω |
| D3 | Digital output | Yellow LED via 220 Ω |
| D4 | Digital output | Green LED via 220 Ω |
| D5 | Digital output | 2N2222 base via 1 kΩ |
| D6 | Digital input | TTP223 SIG |
| D7 | Digital output | 74HC595 SRCLK |
| D8 | Digital output | 74HC595 RCLK |
| D9 | Digital output | 74HC595 SER |
| D10 | Digital output | 3641AS DIG4 (ones) |
| D11 | Digital output | 3641AS DIG3 (tens) |
| D12 | Digital output | 3641AS DIG2 (driven HIGH, unused) |
| D13 | Digital output | 3641AS DIG1 (driven HIGH, unused) |
| A0 | Analog input | LDR voltage divider mid-point |
| A1 (D15) | Digital output | HC-SR04 TRIG |
| A2 (D16) | Digital input | HC-SR04 ECHO |
| D0, D1 | Not connected | Reserved for Serial TX/RX debugging |
| 5V | Power output | TTP223 VCC, HC-SR04 VCC, 74HC595 VCC, LDR divider, buzzer (+) |
| GND | Ground reference | All component GND connections |
