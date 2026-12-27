# SkidSteerRC

A large, high-power skid-steer RC vehicle driven by an **ESP32** and a dual-channel
brushed-DC motor controller (Lunox), powered from a **48 V** battery with two **1000 W / 48 V**
motors. The driver interface is a **web page hosted by the ESP32** and used from a phone browser.

> **Status:** Firmware v0.2 written and builds (`pio run` in `firmware/`). Not yet tested on hardware or phones.
> No hardware has been built yet.

## Documentation

| Document | Purpose |
|----------|---------|
| [AGENTS.md](AGENTS.md) | **Rules for AI sessions** and coding style for the kids' code. Read first |
| [docs/architecture.md](docs/architecture.md) | Mechanical, electrical and software overview, safety design, open questions |
| [docs/software-architecture.md](docs/software-architecture.md) | Software design: safety rules, messages, files, settings, test checklist |
| [docs/software-guide.md](docs/software-guide.md) | Kids' guide: "where do I change X?" |
| [docs/flashing.md](docs/flashing.md) | Installing PlatformIO and flashing the ESP32 |
| [docs/wiring.md](docs/wiring.md) | Full wiring schematic ([SVG](docs/images/wiring-schematic.svg)), netlist, ESP32 pin map, bring-up order |
| [docs/motor-controller.md](docs/motor-controller.md) | Lunox dual motor controller interface notes (from the vendor datasheet image) |

## Repository layout

```
SkidSteerRC/
├── AGENTS.md        Rules for AI sessions and kid-friendly coding style
├── docs/            Architecture, wiring, software design, guides
├── firmware/        ESP32 firmware (PlatformIO, src/*.cpp)
├── hardware/        Wiring diagrams, BOM, schematics       - not yet created
└── mechanical/      Chassis / drivetrain drawings, CAD     - not yet created
```

## Safety

This vehicle uses a 48 V, multi-kilowatt-class power system. Battery short circuits, motor stalls
and loss of control are all hazardous. Read the safety design in
[docs/architecture.md](docs/architecture.md#6-safety-architecture) before powering anything.
