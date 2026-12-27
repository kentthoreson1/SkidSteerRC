# Lunox Dual Motor Controller – Interface Notes

Source: vendor datasheet image ([motor-controller.png](images/motor-controller.png)).
Items marked **VERIFY** are not stated (or are cut off) in the image and must be confirmed against the
physical board silkscreen / vendor documentation before wiring.

![Lunox motor controller](images/motor-controller.png)

## Summary

| Parameter | Value (per datasheet image) | Notes |
|-----------|-----------------------------|-------|
| Type | Dual-channel H-bridge, brushed DC (Motor A + Motor B) | Each channel independently controlled |
| Power input | 12 V – 48 V ("ultra-wide") | **VERIFY**: absolute max. A fully charged 13S Li-ion pack is 54.6 V (see architecture risk R1) |
| Motor rated current | up to 100 A per channel | Treat as marketing figure; derate for heatsinking and cable |
| Motor peak current | Motor B: up to 260 A. Motor A: text cut off | **VERIFY** (likely identical) |
| Logic isolation | 10 MHz high-speed optocoupler between control and drive boards | Control side needs its own **5 V supply** from the host |
| Logic levels | 5 V or 3.3 V microcontroller compatible | ESP32 GPIOs (3.3 V) can drive directly |
| PWM input | `PA` (Motor A), `PB` (Motor B) – max 60 kHz | Max duty cycle 98 % |
| Direction inputs | `A1`/`A2` (Motor A), `B1`/`B2` (Motor B) | Truth table below |
| Feedback outputs | Drive current detection output, supply voltage detection output | Scaling/pins **VERIFY** |
| Onboard logic power | Wide-input converter chip (12–48 V) for drive-side logic | |
| Indicators | Drive power LED, Motor A turn LED, Motor B turn LED | Useful for bring-up |
| Thermal | Large MOSFET heatsink; high-current MOSFETs underneath | Needs airflow at sustained load |

## Direction truth table (per channel)

| A1 | A2 | Result |
|----|----|--------|
| 0 | 0 | **Brake** |
| 1 | 0 | Forward |
| 0 | 1 | Reverse |
| 1 | 1 | Not specified – **VERIFY**; firmware must never output it |

Speed is set by PWM duty on `PA` (`PB` for Motor B), 0–98 %. Motor B follows the same scheme with `B1`/`B2`.

## Control-board connections

| Signal | Direction | ESP32 side | Notes |
|--------|-----------|------------|-------|
| 5 V (opto supply) | ESP32 side → controller | 5 V from onboard DC-DC | Required by the isolated version |
| GND (control common) | – | ESP32 GND | "G" control board common ground pin |
| `PA`, `PB` | in | LEDC PWM outputs | ~20 kHz initial (inaudible, within 60 kHz limit) |
| `A1`,`A2`,`B1`,`B2` | in | GPIO outputs | Pull-downs → default to Brake |
| Current detect | out | ADC input | Conditioning for 3.3 V range **VERIFY** |
| Voltage detect | out | ADC input | Conditioning for 3.3 V range **VERIFY** |

## Bring-up checklist

- [ ] Read silkscreen labels and confirm pin names/order against this document.
- [ ] Measure current/voltage detect output scaling with a known load and supply voltage.
- [ ] Confirm absolute maximum input voltage with the seller (or measure capacitor/MOSFET ratings).
- [ ] Bench-test at 12–24 V with no motors, then with unloaded motors, before connecting the full 48 V pack.
- [ ] Confirm behavior of A1=A2=1.
