# STM32 Project Setup

## Requirements

- STM32CubeIDE
- STM32CubeProgrammer (usually bundled)
- Cheetah Board
- J-Link programmer to flash code via SWD

---

#  Download and install STM32CubeIDE

Follow instructions from the STM32 website.

# Opening the Project

## 1. Clone the repository

```bash
git clone https://github.com/nokia/Wearables-BatteryFree-Frontend.git
```

## 2. Open STM32CubeIDE

Launch STM32CubeIDE.

## 3. Import the project

Go to:

```text
File → Open Projects from File System
```

Select the repository folder.

Alternatively:

```text
File → Import → Existing Projects into Workspace
```

---

# Building the Firmware

Open the project and click:

```text
Project → Build Project
```

Or press:

```text
Ctrl + B
```

The compiled firmware will appear in:

```text
Debug/
```

or

```text
Release/
```

---

# Flashing the Board

## 1. Connect the STM32 board

Connect via USB using the J-LINK port.

## 2. Start debugging

Click:

```text
Run → Debug
```

STM32CubeIDE will:
- build the project
- flash the firmware
- start the debugger

---

# Regenerating Code from .ioc

If the project uses STM32CubeMX configuration:

1. Open the `.ioc` file
2. Modify peripherals/pins/clocks
3. Click:

```text
Project → Generate Code
```

---

# Cleaning the Build

Inside STM32CubeIDE:

```text
Project → Clean
```

Then rebuild.

---

# Notes

- Do not commit `Debug/` or `Release/`
- The `.ioc` file is required for CubeMX regeneration
- Linker scripts (`*.ld`) must be included
- Startup assembly files must be included