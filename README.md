# SkidSteerRC

A large, high-power skid-steer RC vehicle driven by an **ESP32** and a dual-channel
brushed-DC motor controller (Lunox), powered from a **48 V** battery with two **1000 W / 48 V**
motors. The driver interface is a **web page hosted by the ESP32** and used from a phone browser.

> **Status:** Documentation / architecture phase. No firmware or hardware has been built yet.

## Documentation

| Document | Purpose |
|----------|---------|
| [docs/architecture.md](docs/architecture.md) | Mechanical, electrical and software architecture, safety design, open questions |
| [docs/wiring.md](docs/wiring.md) | Full wiring schematic ([SVG](docs/images/wiring-schematic.svg)), netlist, ESP32 pin map, bring-up order |
| [docs/motor-controller.md](docs/motor-controller.md) | Lunox dual motor controller interface notes (from the vendor datasheet image) |

## Planned repository layout

```
SkidSteerRC/
├── docs/            Architecture and hardware notes (this phase)
├── firmware/        ESP32 firmware (PlatformIO)            - not yet created
├── firmware/data/   Web UI served from LittleFS            - not yet created
├── hardware/        Wiring diagrams, BOM, schematics       - not yet created
└── mechanical/      Chassis / drivetrain drawings, CAD     - not yet created
```

## Safety

This vehicle uses a 48 V, multi-kilowatt-class power system. Battery short circuits, motor stalls
and loss of control are all hazardous. Read the safety design in
[docs/architecture.md](docs/architecture.md#6-safety-architecture) before powering anything.
