# VariPad

A custom 9-key macro pad with rotary encoder and OLED display, built around the ESP32-S3.

## Hardware

- **MCU:** ESP32-S3 (16MB flash, 2MB OPI PSRAM)
- **Keys:** 9 mechanical switches (3x3 grid)
- **Encoder:** Rotary encoder with push-button for layer switching
- **Display:** 128x64 SSD1306 OLED (I2C)
- **Connection:** USB-C (native USB HID)
- **PCB:** Designed in KiCad 10

## Layers

The encoder button cycles through three layers:

| Layer | Name | Keys | Encoder |
|-------|------|------|---------|
| 1 | **DEV** | Claude Code shortcuts, git commands, VS Code terminal toggle | Scroll terminal history |
| 2 | **VARIGATE** | Business Central links, Azure portal, script launchers | Volume control |
| 3 | **FOCUS** | Teams meeting controls, Pomodoro timer, screenshot, lock screen | Brightness control |

## Firmware

Built with PlatformIO and the Arduino framework.

### Build

```bash
cd varipad
pio run
```

### Flash

```bash
cd varipad
pio run -t upload
```

### Dependencies

- Adafruit SSD1306
- Adafruit GFX Library

## Project Structure

```
├── varipad.kicad_pcb    # PCB layout
├── varipad.kicad_sch    # Schematic
├── varipad.kicad_pro    # KiCad project
└── varipad/             # PlatformIO firmware
    └── src/main.cpp
```

## License

All rights reserved.
