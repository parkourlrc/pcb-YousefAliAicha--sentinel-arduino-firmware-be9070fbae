# SENTINEL — Realistic Traffic-Light FSM v1.0

![License](https://img.shields.io/badge/license-MIT-blue)
![Platform](https://img.shields.io/badge/platform-Arduino-orange)
![Board](https://img.shields.io/badge/board-Arduino%20UNO%20R3-blue)
![Diagnostics](https://img.shields.io/badge/diagnostics-Serial-green)

A real-time, highly responsive traffic-light finite state machine built on the **Arduino UNO R3 (ATmega328P)**[cite: 2]. As detailed in `sentinel.ino`, the system manages a 3-LED traffic junction, an active audio alert buzzer, and an asynchronous multiplexed 7-segment countdown display—all integrated with smart, dynamic overrides for both pedestrians and automated night-time traffic[cite: 2].

---

## Features

**Hardware Engine**

- **Asynchronous Multiplex Display** — Utilizes a non-blocking 2ms time-slice multiplexing algorithm via a 74HC595 shift register[cite: 2]. It alternates segment data dynamically onto the counter digits without using CPU-freezing delays[cite: 2].
- **Dynamic 3-LED Cluster** — Drives Red, Yellow, and Green LEDs with custom end-of-stage warning blink states during transitions[cite: 2].
- **Rhythmic Audio Alert Engine** — Powered by an active buzzer to deliver structural audio cues that scale in frequency and pacing based on pedestrian state urgency[cite: 2].

**Automation Logic**

- **Smart Night Intervention** — When ambient light levels drop below the dark threshold ($LDR < 50$), automated car detection activates during Red cycles[cite: 2]. If a vehicle approaches the ultrasonic sensor ($\le 20\text{ cm}$) and idles for 2 full seconds, the system cuts the Red phase short, warns cross-traffic with an accelerated flash, and grants a Green light[cite: 2].
- **Pedestrian Cross-Walk Preemption** — A capacitive TTP223 touch sensor schedules immediate or queued safe-passage priority windows[cite: 2]. If triggered when Red time is $\le 15\text{ s}$, it overrides standard cycles to enforce a synchronized 10-second crossing period paired with distinct rhythmic audio pacing[cite: 2].

**Serial Diagnostics** (Operating at 9600 Baud)[cite: 2]

| Command   | Effect                                                                                              |
| :-------- | :-------------------------------------------------------------------------------------------------- |
| `L` / `l` | Force immediate LDR analog sweep and print light level[cite: 2]                                     |
| `D` / `d` | Print the absolute latest sonar absolute distance log (cm)[cite: 2]                                 |
| `S` / `s` | Stream a diagnostic engine snapshot (FSM state, elapsed/remaining time, sensor parameters)[cite: 2] |

---

## Hardware Requirements

| Component                         | Quantity | Notes                                                     |
| :-------------------------------- | :------- | :-------------------------------------------------------- |
| Arduino UNO R3                    | 1        | ATmega328P based main MCU[cite: 2]                        |
| Traffic LEDs (Red, Yellow, Green) | 1 each   | Standard signaling indicators[cite: 2]                    |
| Active Buzzer                     | 1        | Audio alert engine[cite: 2]                               |
| TTP223 Touch Sensor Module        | 1        | Pedestrian cross-request trigger[cite: 2]                 |
| 74HC595 Shift Register            | 1        | Handles 7-segment data path expansion[cite: 2]            |
| 4-Digit 7-Segment Display         | 1        | Common Cathode multiplexed configuration[cite: 2]         |
| HC-SR04 Ultrasonic Sensor         | 1        | Vehicle presence detection[cite: 2]                       |
| Light Dependent Resistor (LDR)    | 1        | Ambient night-mode light sensing[cite: 2]                 |
| 1 kΩ Resistor                     | 1        | Pull-down resistor bridging LDR Signal to Ground[cite: 2] |

---

## Wiring

A complete hardware layout map is documented directly inside `sentinel.ino`[cite: 2].

Quick summary of the digital and analog architecture mapping[cite: 2]:

| Arduino Pin | Connected to                                                |
| :---------- | :---------------------------------------------------------- |
| D2          | Red Traffic LED[cite: 2]                                    |
| D3          | Yellow Traffic LED[cite: 2]                                 |
| D4          | Green Traffic LED[cite: 2]                                  |
| D5          | Active Buzzer (I/O Signal)[cite: 2]                         |
| D6          | TTP223 Touch Sensor Input[cite: 2]                          |
| D7          | 74HC595 Shift Register Clock (SRCLK)[cite: 2]               |
| D8          | 74HC595 Latch Clock (RCLK)[cite: 2]                         |
| D9          | 74HC595 Serial Data Input (SER)[cite: 2]                    |
| D10         | 7-Segment Digit Line 4 (DIG4 - Ones Column)[cite: 2]        |
| D11         | 7-Segment Digit Line 3 (DIG3 - Tens Column)[cite: 2]        |
| D12–D13     | 7-Segment Digit Lines 1 & 2 (Driven HIGH - Unused)[cite: 2] |
| A0          | LDR Signal (Analog Input Voltage Divider)[cite: 2]          |
| A1 (D15)    | HC-SR04 Ultrasonic Trigger (TRIG)[cite: 2]                  |
| A2 (D16)    | HC-SR04 Ultrasonic Echo (ECHO)[cite: 2]                     |
| GND / 5V    | Common Ground & power distribution rails[cite: 2]           |

---

## Software Setup

### 1. Prerequisites

- [Arduino IDE 2.x](https://www.arduino.cc/en/software)
- No specialized external libraries are required! The code runs completely bare-metal utilizing built-in structural commands like `pulseIn()` and standard hardware definitions for optimal execution speeds[cite: 2].

### 2. Flashing the Board

1. Open `sentinel.ino` in your Arduino IDE[cite: 2].
2. Select _Tools → Board → Arduino Uno_.
3. Select the active COM port under _Tools → Port_.
4. Click **Upload**.

On system initialization, the system executes a rapid **Hardware Self-Test**, firing all indicators, displaying diagnostic layouts across the 7-segment array, and chirping the audio buzzer before launching natively into `STATE_RED`[cite: 2].

---

## How It Works

As outlined in `README.md` for our companion network systems[cite: 1], our firmware emphasizes non-blocking state loops. `sentinel.ino` follows this paradigm by replacing heavy hardware block commands and loop freezes with lightweight millisecond interval matrices gated by time-slice tracking (`millis()`)[cite: 2].

**Data & State Topology:**

```text
[LDR Light Sweep]
        │
        ▼
[Night Mode Threshold?]
        │
        ▼
[Engage HC-SR04 Sonar Tracking]
        │
        ├─────────────────────────────────────────┐
        │                                         │
[TTP223 Touch Sensor]                             │
        │                                         │
        ▼                                         │
[Pedestrian Request?]                             │
        │                                         │
        ▼                                         │
[Pre-empt / Queue FSM Window]                     │
        │                                         │
        └──────────────────────┬──────────────────┘
                               ▼
                 [State Transition Evaluation]
                               │
                               ▼
                  [Dynamic Actuator Steps]
                               │
                               ▼
                  [Non-Blocking Multiplex]
```

### State Engine Control Rules

- **STATE_RED** — Standard 30-second cycle ($DURATION\_RED = 30000\text{ ms}$)[cite: 5, 15]. If night mode is engaged and tripped by a vehicle override, the subsequent cycle scales down to a 25-second window ($DURATION\_RED\_NIGHT = 25000\text{ ms}$)[cite: 5, 15, 81]. It continuously evaluates pedestrian touch inputs, manages queue flags, and monitors vehicle idle states via the ultrasonic sensor[cite: 5, 95, 100].
- **STATE_GREEN** — Standard 25-second window ($DURATION\_GREEN = 25000\text{ ms}$)[cite: 6, 15]. If activated following a night-mode vehicle trigger, it runs a shortened 10-second cross-traffic phase ($DURATION\_GREEN\_NIGHT = 10000\text{ ms}$)[cite: 16, 83]. Enforces a brief dual-tone confirmation beep upon entry[cite: 6, 71, 110].
- **STATE_YELLOW** — Strict, fixed 5-second structural buffer zone ($DURATION\_YELLOW = 5000\text{ ms}$) helping prevent unexpected overlapping transition crashes[cite: 7, 16, 85].

---

## License

MIT License — see [LICENSE](LICENSE) for full terms.
