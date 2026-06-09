[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/-Aqmdadn)

# Temperature Monitoring and Cooling Control System

A microcontroller-based embedded system for real-time temperature monitoring and intelligent fan control. This project implements a state machine-driven application on the STM32F4 microcontroller with support for temperature sensing, fan PWM control, and LCD display.

<img width="679" height="500" alt="project3" src="https://github.com/user-attachments/assets/3a5da2d3-2921-47f6-adcb-8d602997d7e2" />

## Features

- **Real-time Temperature Monitoring**: ADC-based temperature measurement using LM35 sensor
- **Intelligent Cooling Control**: State machine-driven fan PWM control with three operational states:
  - **IDLE**: Temperature below 25°C, fan off
  - **COOLING**: Temperature between 25–40°C, fan variable speed
  - **OVERHEAT**: Temperature at or above 40°C, fan at maximum
- **Live Display**: 16x2 LCD display for real-time status and temperature readings
- **Modular Architecture**: Clean abstraction layers for GPIO, ADC, PWM, Timers, and RCC
- **Hardware Abstraction Layer**: Utilizes STM32 HAL and STM32-base for portable, reusable code

## Hardware Requirements

- **MCU**: STM32F4 Series (STM32F401/F405/F407, etc.)
- **Temperature Sensor**: LM35 Precision Celsius Temperature Sensor (PA0 - ADC input)
- **Fan Control**: PWM output on PA6 (Timer 3, Channel 1)
- **Display**: 16x2 LCD module connected to GPIOD pins
- **System Clock**: 16 MHz HSI or external crystal

### Pin Mapping

| Function         | Port | Pin | Purpose          |
|------------------|------|-----|------------------|
| Temperature ADC  | A    | 0   | LM35 sensor      |
| Fan PWM          | A    | 6   | TIM3_CH1 (AF2)   |
| Alarm LED        | D    | 8   | Overheat indicator |
| LCD RS           | D    | 12  | Register Select  |
| LCD EN           | D    | 13  | Enable           |
| LCD D4-D7        | D    | 4-7 | Data Lines       |

## Project Structure

```
├── src/              # Main application source
│   └── main.c        # Application entry point and peripheral setup
├── AppSm/            # Application State Machine
│   ├── AppSm.c
│   └── AppSm.h
├── drivers/          # Hardware abstraction layer (HAL)
│   ├── Adc/          # Analog-to-Digital Converter driver
│   ├── Gpio/         # General Purpose I/O driver
│   ├── Lcd1602/      # 16x2 LCD driver
│   ├── Nvic/         # Nested Vectored Interrupt Controller
│   ├── Pwm/          # PWM control driver
│   ├── Rcc/          # Reset and Clock Control driver
│   └── Timer/        # Timer peripheral driver
├── include/          # Common header files and type definitions
├── cmake/            # CMake configuration modules
├── STM32-base/       # STM32 base library (linker scripts, startup code)
├── STM32-base-STM32Cube/  # STM32Cube HAL libraries
├── CMakeLists.txt    # CMake build configuration
└── cooling_task3.pdsprj  # Proteus design file
```

## Software Requirements

- **ARM Embedded Toolchain**: arm-none-eabi-gcc and related tools
- **CMake**: Version 3.30 or later
- **Ninja**: Build generator (or Make)
- **STM32CubeMX** (optional): For hardware configuration

## Building the Project

### 1. Configure CMake
```bash
cd build
cmake -G "Ninja" -DCMAKE_BUILD_TYPE=Release ..
```

### 2. Build the Executable
```bash
ninja
```

This generates:
- `stm32-template.elf` – ELF executable for debugging
- `stm32-template.hex` – HEX file for flashing
- `stm32-template.bin` – BIN file for flashing

### 3. Clean Build
```bash
ninja clean
```

## Flashing the Firmware

Using **STM32CubeProgrammer** (ST-Link):
```bash
STM32_Programmer_CLI -c port=SWD -d build/stm32-template.hex
```

Or using **OpenOCD**:
```bash
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "program build/stm32-template.elf verify reset exit"
```

## Operation Flow

1. **Initialization**: Clocks, GPIO, ADC, PWM, and Timer peripherals are configured
2. **ADC Sampling**: Temperature sensor (LM35) continuously sampled at regular intervals
3. **Temperature Conversion**: Raw 12-bit ADC value converted to Celsius
4. **State Machine**: Current temperature triggers state transitions (Idle → Cooling → Overheat)
5. **Fan Control**: PWM duty cycle adjusted based on current state
6. **Display Update**: LCD shows current temperature and system state
7. **Alarm Indication**: Overheat state triggers alarm LED on PD8

## Temperature Thresholds

| Threshold | Condition | Action |
|-----------|-----------|--------|
| T < 25°C  | IDLE      | Fan off (PWM = 0%) |
| 25°C ≤ T < 40°C | COOLING | Fan proportional (0–100% PWM) |
| T ≥ 40°C  | OVERHEAT  | Fan max (100% PWM), Alarm LED on |

## Driver API Overview

### GPIO Driver
```c
Gpio_Init(GPIO_Port, Pin, Mode, PullConfig);
Gpio_SetPinSpeed(GPIO_Port, Pin, Speed);
Gpio_SetAltFunction(GPIO_Port, Pin, AltFunc);
```

### ADC Driver
```c
Adc_Init(AdcInstance);
Adc_StartConversion(AdcInstance);
uint16 value = Adc_GetConversionResult(AdcInstance);
```

### PWM Driver
```c
Pwm_InitTimer(TimerInstance, Frequency, Resolution);
Pwm_SetDutyCycle(TimerInstance, Channel, DutyCycle);
```

### LCD Driver
```c
Lcd1602_Init();
Lcd1602_SendString(Row, Col, "Text");
```

## Debugging

Connect an ST-Link V2 debugger to the SWD pins:
- **SWCLK**: PA14
- **SWDIO**: PA13
- **GND**: Ground
- **3.3V**: Power (if needed)

Use GDB or a debugger frontend (e.g., VS Code with Cortex-Debug extension):
```bash
arm-none-eabi-gdb build/stm32-template.elf
```

## License

This project uses the STM32Cube HAL, which is provided under the BSD 3-Clause license. See `STM32-base-STM32Cube/LICENCE` for details.

## References

- [STM32F4 Reference Manual](https://www.st.com/resource/en/reference_manual/dm00031020-stm32f405-415-stm32f407-417-stm32f427-437-and-stm32f429-439-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf)
- [LM35 Datasheet](https://www.ti.com/lit/ds/symlink/lm35.pdf)
- [STM32-base GitHub](https://github.com/STM32-base/STM32-base)
- [CMake STM32 Toolchain Guide](https://cmake.org/cmake/help/latest/manual/cmake-toolchains.7.html)
