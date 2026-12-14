# EcoSort: Pan-Tilt Waste Sorting Mechanism

🇹🇷 [Türkçe sürüm](README.tr.md)

A custom-designed, 3D-printed pan-tilt mechanism driven by an STM32 microcontroller that routes waste into one of four compartments. It is the motion-control unit of **EcoSort**, a vision-based waste sorting system.

[![Watch the demo](https://img.youtube.com/vi/lybplBNGlkQ/hqdefault.jpg)](https://youtube.com/shorts/lybplBNGlkQ)

▶️ **[Watch the mechanism in action](https://youtube.com/shorts/lybplBNGlkQ)**
- **To view a video of the mechanism, visit: https://youtube.com/shorts/Kmis3968g-Q?si=oxwkbyOPEoT07ArG

# pan-tilt-mechanism

- **A pan-tilt servo motor control system was developed using the HAL library on an STM32 microcontroller.
- **The mechanism’s 3D model was designed in Fusion 360 and fabricated using a 3D printer.
- **High-torque MG996R servo motors were utilized.
- **A command-line interface was implemented via UART, allowing the user to control the servo angles.
- **Timer/PWM configuration and a command acknowledgment protocol (ACK) were developed and integrated.

## Highlights

- **End-to-end build:** mechanical design, 3D printing, power and wiring, embedded firmware
- **Hardware PWM:** TIM1 generates 50 Hz servo signals with 1 µs timer resolution
- **Controlled motion:** degree-by-degree stepping, with per-axis delays tuned to limit jitter
- **UART command protocol:** fixed-length frames, acknowledgement by echo, duplicate-command rejection
- **Command-line interface:** manual control of servo angles from a serial terminal

## System overview

```mermaid
flowchart LR
    CAM[Camera] --> PC["PC: Python<br/>YOLOv11n-cls"]
    PC -- UART --> MCU[STM32F103C8T6]
    MCU -- PWM --> SERVO[2x MG996R]
    SERVO --> MECH[Pan-tilt mechanism]
```

On the PC side, a YOLOv11n classification model, trained on about 7,000 images, identifies the waste and sends the matching compartment command. **This repository covers the mechanism and embedded firmware**; the vision model will be published separately.

## Hardware

| Component       | Details                                   |
|-----------------|-------------------------------------------|
| Microcontroller | STM32F103C8T6 (Blue Pill), 16 MHz         |
| Actuators       | 2x MG996R high-torque servo               |
| Power           | 5 V / 3 A adapter for servos and board    |
| Decoupling      | 1000 µF capacitor                         |
| Mechanics       | Designed in Fusion 360, 3D printed        |

### Pinout

| Pin  | Function                   |
|------|----------------------------|
| PA8  | Pan servo (TIM1_CH1)       |
| PA9  | Tilt servo (TIM1_CH2)      |
| PA2  | USART2 TX                  |
| PA3  | USART2 RX                  |
| PC13 | Status LED (ready / busy)  |

All grounds must be common, including the USB-UART adapter.

## Communication protocol

115200 baud, 8N1. Each frame is 10 bytes: a 6-character command, a 3-character ACK code and `\n`, for example `BOLME1abc\n`.

| Command  | Compartment | Pan  | Tilt |
|----------|-------------|------|------|
| `BOLME1` | 1           | 45°  | 45°  |
| `BOLME2` | 2           | 135° | 45°  |
| `BOLME3` | 3           | 45°  | 135° |
| `BOLME4` | 4           | 135° | 135° |

1. The mechanism moves to the compartment and waits 3 s for the item to drop.
2. It returns home (90°, 90°).
3. The board echoes the frame to confirm completion.

If the last processed frame arrives again (for example, after a lost ACK), the board does not move; it replies with `ack` followed by the frame.

## Command-line interface

Send `ECOCMDxyz` (`xyz` is the ACK code) to enter manual mode. Every input ends with `\n`.

| Command  | Description                               |
|----------|-------------------------------------------|
| `PANACI` | Set pan angle (three digits, e.g. `045`)  |
| `TLTACI` | Set tilt angle (three digits, e.g. `135`) |
| `HOME00` | Return to home position                   |
| `EXIT00` | Leave manual mode                         |

Type `EXT` to leave an angle prompt.

## Repository structure

```
Core/                  Application source and headers
Drivers/               STM32 HAL and CMSIS
hardware/stl/          3D-printable parts
EcoSort_DemoV1.ioc     STM32CubeMX configuration
```

## Getting started

1. Print the parts in `hardware/stl/` and assemble the mechanism.
2. Import the project into STM32CubeIDE.
3. Build and flash with an ST-Link.
4. Open a serial terminal at 115200 baud and send a command.

## Roadmap

- Interrupt/DMA-based UART reception
- Non-blocking servo motion
- Publishing the vision model in its own repository
