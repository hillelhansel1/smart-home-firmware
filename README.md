# Smart Home Firmware

A modular smart-home controller written in C and ported to the STM32C031. The Wokwi demo shows how GPIO interrupts trigger two independent state machines: one for motion-activated lighting and one for smoke-triggered sprinkler control.

**Status:** Both control paths were verified in Wokwi on a simulated NUCLEO-C031C6. The firmware has not been validated on a physical board.

## Run the STM32 demo

**Requirements:** VS Code with PlatformIO and Wokwi for VS Code set up.

```bash
git clone --branch stm32-platform https://github.com/hillelhansel1/smart-home-firmware.git
cd smart-home-firmware
pio run -e nucleo_c031c6
```

Open the repository folder in VS Code and run **Wokwi: Start Simulator** from the Command Palette. The repository includes the circuit in `diagram.json` and the firmware paths in `wokwi.toml`. See the [Wokwi PlatformIO setup guide](https://docs.wokwi.com/vscode/platformio) if you need help with the extension.

| Input | Output | What to look for |
| --- | --- | --- |
| Motion switch | Yellow LED (light) | Turns on when motion is detected and stays on for 4 seconds after motion clears. |
| Smoke switch | Red LED (sprinkler) | Turns on after 2 seconds of continuous smoke and stays on for 5 seconds after smoke clears. |

Try both switches together: the light can respond while the smoke controller is still confirming its input.

## Architecture

```text
GPIO input → EXTI interrupt → pending event → Room_Update()
                                              ↓
                                      controller state machine
                                              ↓
                                          GPIO output
```

The interrupt callback records the event. The main loop calls `Room_Update()` to process events and advance the controllers. The controllers use elapsed time from the SysTick-backed clock instead of blocking delays, so each controller can keep running while the other waits.

- **`drivers/` and `system/`** contain platform-specific GPIO and timing code. The STM32 GPIO implementation uses EXTI; the host implementation uses simulated GPIO registers and callbacks.
- **`devices/`** wraps sensors and actuators. **`controllers/`** defines their behavior. **`house/`** wires them together at the room and house levels.
- Rooms store devices and controllers in fixed-size arrays without dynamic allocation.

## Host tests

On Windows with GCC on your PATH, run the component and integration test script from the repository root:

```powershell
.\tests\run_tests.bat
```

The host tests use simulated GPIO and a controllable test clock. Climate control is implemented in the host code but is not part of the STM32 demo. Bringing up the firmware on a physical board and adding a hardware temperature sensor are future work.
