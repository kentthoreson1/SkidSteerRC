# SkidSteerRC – Mechanical Concept Drawings

| | |
|---|---|
| **Status** | Concept v0.1. A starting layout to argue about, **not** a build drawing. Nothing is cut or bought yet |
| **Source of numbers** | Supplier pictures of the wheel, motor and battery (the three listing images the owner supplied), plus the choices below |
| **Tags used in the drawings** | **(S)** = from a supplier drawing. **(A)** = assumed design choice, change it if you like. **(E)** = estimate, check it on the real part |

The drawings are plain SVG files. Click a picture to open it full size.

## 1. The layout in one paragraph

Four wheels, two motors, one battery. Each side of the car has **one motor that drives both wheels on that side**
with a single chain loop (motor sprocket on top, a wheel sprocket at the front and one at the back). Steering is done
by running the two sides at different speeds (skid steer), as in [architecture.md](architecture.md#31-layout-assumption).
The two motors sit **back to back in the middle** with their shafts pointing out to the left and right. The battery
sits **on a tray above the motors**. The controller, fuses and contactors live in the **front bay**; the ESP32, DC-DC
converter and E-stop live in the **rear bay**, as far from the motor controller as the car allows.

| Overall size | Value |
|---|---|
| Length | 644 mm (A) |
| Width | 584 mm (A) |
| Height (top of battery) | 317 mm (A) |
| Wheelbase | 420 mm (A) |
| Track (tire centre to tire centre) | 426 mm (A) |
| Ground clearance under the deck | 89 mm (A) |

## 2. Drawings

### Top view
[![Top view](images/mechanical-top-view.svg)](images/mechanical-top-view.svg)

### Side view (cut-away)
The right tires and right side rail are removed so the chain can be seen.

[![Side view](images/mechanical-side-view.svg)](images/mechanical-side-view.svg)

### Section across the middle
[![Section at the middle](images/mechanical-front-section.svg)](images/mechanical-front-section.svg)

### Parts (wheel, motor, battery, controller)
[![Parts sheet](images/mechanical-parts.svg)](images/mechanical-parts.svg)

## 3. The parts

| Part | Size and facts | Source |
|---|---|---|
| Wheel (4) | 8 x 2 in (200 x 50) tire, 190 mm overall diameter, 50 mm wide, 10 mm axle, 146 mm axle end to axle end. Sprocket 115 mm outside diameter bolted to one side, about 41 mm from the tire centreline | (S) / (E) |
| Motor (2) | 1000 W, 48 V. Body 150 mm long, 181 mm overall with shaft and rear boss. Shaft 12 mm, 25 mm long, 11-tooth sprocket, 6.35 mm pitch (#25 chain). Hat-shaped foot 120 x 72 mm, holes 101 x 56 mm, 4 x 8.5 mm. Shaft centre is 59.5 mm above the underside of the foot | (S) |
| Battery (1) | 48 V 13 Ah lithium-ion e-bike pack with BMS, 14.2 x 3.5 x 4.2 in = 361 x 89 x 107 mm, slide-on mounting plate, full charge 54.6 V | (S) |
| Motor controller | Lunox dual H-bridge. **Size is a placeholder (about 110 x 110 mm): measure it** | (A) |
| Electronics (fuses, K1, K2, DC-DC, buck, ESP32 box, fan, E-stop) | Placeholder boxes. Only their *positions* are a decision, see [wiring.md](wiring.md) for what each one is | (A) |

## 4. Drivetrain

| Item | Value |
|---|---|
| Chain | #25 (6.35 mm pitch), one loop per side around three sprockets |
| Reduction | about 54 / 11 = **4.9 to 1** (E). The wheel sprocket tooth count (54) is counted from the picture: **count the real teeth** |
| Chain length | about 1.18 m, about 187 links per side (E, from the drawing geometry) |
| Motor position | Shaft 59.5 mm above the wheel axle line, so the motor foot sits on the deck at axle height |
| Chain tension | **TBD.** Not drawn. Options: slotted axle holes, or a spring idler on the slack side |
| Chain guard | **TBD.** The bottom chain run is 40 mm above the ground. It needs a guard (fingers and ground clutter) |

Top speed is `wheel rpm x 0.597 m` and wheel rpm is `motor rpm / 4.9`. The motor's no-load rpm is not in the
supplier pictures (**TBD, VERIFY**). Example only: if it were 3300 rpm, the car would reach about 6.7 m/s (about
15 mph) with the max-speed setting at 100 %. That is fast for a 12-year-old driver, so once the real rpm is known,
decide the default of the max-speed setting on purpose (see
[software-architecture.md](software-architecture.md)).

## 5. Fit checks done on paper

These are checks of the drawing numbers. Nothing has been built.

| Check | Result |
|---|---|
| Tires vs. motors | Tire inner edge is 115 mm from the middle along the car, motor bodies reach 47.5 mm. Clear. Also the tires are 188 mm or more out sideways, the motors end at 158 mm |
| Chain plane vs. tire | Chain plane is 172 mm out, the tire starts at 188 mm. 16 mm gap (a **tight** fit, check the real sprocket thickness) |
| Chain vs. battery | Chain top run is at about 166 mm high, battery bottom is at 210 mm. Clear |
| Motor shaft vs. wheel sprocket plane | Both at 172 mm out, so the chain runs straight (no twist). Wheel sprocket offset 41 mm is an estimate (E) |
| Motor feet vs. deck | Foot spans 55 to 127 mm out, the deck is 130 mm half-width. The motor body overhangs the deck edge by about 30 mm |
| Battery tray posts vs. equipment | Posts are at 185 mm along and 100 mm out. Equipment boxes are placed around them |
| Antenna | ESP32 box is at the far rear corner, plastic lid. At least 0.3 m from the motor controller |

## 6. Open mechanical decisions

1. **Frame:** the drawing uses a flat deck, two outer side rails and front and rear bumper bars. Thickness, material
   and how it is joined (bolts or welds) are not designed.
2. **Chain tensioner and guard** (see above).
3. **Axle support:** each axle is held at the outer end by the side rail and at the inner end by a bearing block.
   Bearings or bushings are not chosen.
4. **Battery position:** on top is simple but high. Moving it to the rear bay would lower the centre of mass but needs a
   longer car. Decide after the first weighing.
5. **Mechanical brake:** none, see risk R9 in [architecture.md](architecture.md#7-risks).
6. **Motor body diameter:** the supplier drawing is not clear (about 90 to 95 mm). Measure it with calipers.
7. **Motor foot position:** the 46.5 mm label on the supplier drawing is ambiguous. Check on the real motor.
8. **Weights:** no weights were given. Weigh the battery, motors and wheels, then recompute the centre of mass.
9. **Weather:** nothing here is waterproof. The battery is IP65 (S), the rest is not.

## 7. Changing the drawings

The SVG files are text. All sizes are in millimetres in the drawing's own scale, and the drawing notes use the same
tags as this page. If a real part is a different size, change the drawing **and** the table above in the same change,
as with the other documents.
