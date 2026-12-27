# Closed-Loop-DC-Motor-Speed-Regulator

# Closed-Loop DC Motor Speed Regulator

An interrupt-driven **PI (Proportional-Integral) closed-loop DC motor speed controller** built for the **Arduino Uno (ATmega328P)** and simulated in **Tinkercad Circuits**. The system measures rotational speed from a built-in DC Motor with Encoder (`416 RPM` max rating) via hardware interrupts on `INT0` (Pin 2), computes speed error at a fixed 10 Hz sample rate, and drives the motor through an **L293D H-bridge** using `analogWrite()` PWM to hold a target RPM set by a 10 kΩ potentiometer.

![Tinkercad Wiring Diagram](Closed-Loop%20DC%20Motor%20Speed%20Regulator.png)

---

## Features

- **Interrupt-Driven Speed Sensing (`INT0`):** Captures falling-edge encoder pulses asynchronously in a minimal ISR (`pulseCount++`) with atomic `noInterrupts()`/`interrupts()` reads every 100 ms.
- **Discrete PI Control with Anti-Windup:** Reduces steady-state speed error under load while clamping the integral accumulator to prevent saturation overshoot.
- **Real-Time Serial Telemetry:** Streams CSV data (`Setpoint,Measured_RPM,PWM`) at `115200` baud for live plotting in the Arduino Serial Plotter or data logging.

---

## Hardware & Wiring

### Bill of Materials
| Component | Quantity | Notes |
|---|---|---|
| Arduino Uno R3 (ATmega328P) | 1 | `D2` (`INT0`) and `D9` (PWM) |
| L293D Motor Driver IC | 1 | Dual H-bridge (logic `5V`, motor `9V–12V`) |
| DC Motor with Encoder | 1 | `416 RPM` Tinkercad model |
| 10 kΩ Potentiometer | 1 | Analog target RPM setpoint (`A0`) |
| External DC Power Supply | 1 | Set to `9.00 V` (to overcome L293D ~1.4–2 V drop) |
| Breadboard & Jumper Wires | — | Shared common ground is required |

### Pinout Mapping
| Component Pin | Arduino Pin | Function |
|---|---|---|
| Encoder `Output A` | **`D2` (`INT0`)** | Hardware interrupt pulse input |
| L293D `Pin 1` (`Enable 1,2`) | **`D9`** | PWM motor speed control |
| L293D `Pin 2` (`Input 1`) | **`D7`** | Direction control (`HIGH`) |
| L293D `Pin 7` (`Input 2`) | **`D8`** | Direction control (`LOW`) |
| L293D `Pin 16` (`Vcc1`) & Encoder `VCC` | **`5V`** | Logic supply |
| L293D `Pin 8` (`Vcc2`) | **External `+9V`** | Motor supply (isolated from Arduino `5V`) |
| L293D `Pins 4, 5, 12, 13` & External `-` | **`GND`** | Common ground reference |
| Potentiometer Wiper (middle pin) | **`A0`** | Target RPM setpoint (`0–416 RPM`) |

---

## Control Loop Architecture

1. **Pulse Counting (`INT0`):** Every falling edge increments a `volatile unsigned long pulseCount`.
2. **RPM Calculation ($\Delta t = 0.1\text{ s}$):**
   $$\text{RPM} = \frac{\text{pulses}}{\text{SLOTS\_PER\_REV}} \times \frac{60}{\Delta t}$$
3. **PI Control Law:**
   $$u(t) = K_p \cdot e(t) + K_i \sum e(t)\,\Delta t$$
   - Starting gains: `Kp = 0.08`, `Ki = 0.15`
   - Integral term is clamped between `0` and `PWM_TOP / Ki` for anti-windup.
4. **Actuation:** Output `u(t)` is constrained to `[0, 799]` and mapped to `[0, 255]` via `analogWrite()` for Tinkercad compatibility.

---

## Simulation Verification (Tinkercad)

- **Supply Voltage:** `9.00 V` (at `5.00 V`, the L293D voltage drop left the motor stalled at `~1 mA` idle current).
- **Measured Running Load:** `9.00 V`, `345 mA`, `264 rpm` live shaft speed.
- **Calibration:** Open the Serial Monitor at `115200` baud and adjust `SLOTS_PER_REV` until `Measured_RPM` matches the Tinkercad motor label:
  $$\text{New SLOTS\_PER\_REV} = 140 \times \frac{\text{Serial Measured\_RPM}}{\text{Tinkercad Motor RPM}}$$

---

## Getting Started

1. Clone this repository:
   ```bash
   git clone [https://github.com/ShailenN1/Closed-Loop-DC-Motor-Speed-Regulator.git](https://github.com/ShailenN1/Closed-Loop-DC-Motor-Speed-Regulator.git)
   ```
2. Open `motor_pi_tinkercad.ino` in the Arduino IDE or paste its contents into Tinkercad Circuits under **Code → Text**.
3. Power the L293D motor rail with `9V–12V`, start the simulation, and open the **Serial Plotter** at **`115200` baud**.
4. Adjust the potentiometer and tune `Kp` (response speed) and `Ki` (steady-state error removal).

---

## Repository Structure

```text
Closed-Loop-DC-Motor-Speed-Regulator/
├── Closed-Loop DC Motor Speed Regulator.png   # Running Tinkercad circuit (9V, 345 mA, 264 rpm)
├── motor_pi_tinkercad.ino                     # analogWrite() PI speed controller validated in Tinkercad
└── README.md
```
