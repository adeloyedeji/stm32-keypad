# NUCLEO-F401RE keypad lock (STM32CubeIDE project)

Bare-metal firmware for the NUCLEO-F401RE with a **2004A 20x4 LCD on an I2C backpack (PCF8574)**, a **0.96" 128x64 OLED (SSD1306)** and a **4x4 membrane keypad**.

## What it does

1. **Finds the display.** On power-up it searches the I2C bus for the LCD backpack. It tries 0x27 and 0x3F first, then the rest of the PCF8574 address ranges. If nothing answers, the green LED LD2 blinks fast and it retries every second. The serial log explains what to check.
2. **Hardware detection view.** After a boot splash with a progress bar, one screen fills in line by line:
   ```
   === HW DETECTION ===
   MCU  F401RE 512KB  ✓    <- read from the chip's ID and flash-size registers
   LCD 0x27  OLED 0x3C✓    <- the I2C addresses that answered (the OLED is optional: "OLED --")
   KPD  press a key...      <- then: "KPD  4x4 key5 R2C2 ✓"
   ```
   All 8 keypad lines are checked for shorts. A fault shows `!! KEYPAD  FAULT !!` / `KPD Col C2 stuck LOW` until it is fixed. A membrane keypad is just switches, so the first key press is what confirms it. The screen shows the row and column of that press, which also confirms your wiring.
3. **6-character PIN prompt.** Each key you press appears for 0.6 s and then turns into `*`.
   * `0-9`, `A-D` are PIN characters. `*` = delete, `#` = clear.
   * The PIN is checked automatically after the 6th character.
4. **Correct PIN** shows `ACCESS GRANTED`, then the **home page** (LD2 turns on). `A` status + uptime · `B` system info · `C` help · `D` lock.
   The **OLED switches on only now**. It shows the system uptime (since power-up or reset) in large digits, plus how long the lock has been open, and updates every second. It switches off and is wiped again when you press `D`, at every PIN prompt, and on restart.
5. **Wrong PIN** shows `WRONG PIN / 2 tries left`. After **3 wrong tries** it shows `!! TOO MANY TRIES !!`, counts down 5 s with the backlight flashing, and resets the board, back to step 1.

The default PIN is **`1234AB`**. Change it in `Core/Inc/config.h`, along with the reveal time, the number of tries, the countdown and a fixed I2C address if you want one.

---

## Wiring (16 wires)

![wiring](docs/wiring.png)

| From | To |
|---|---|
| Nucleo CN6 **+5V** (pin 5) | breadboard red **+** rail |
| Nucleo CN6 **GND** (pin 6) | breadboard blue **−** rail |

### LCD backpack (4 pins, use the names printed on the backpack)

| Backpack | Connect to | Nucleo header | STM32 |
|---|---|---|---|
| **GND** | GND rail | | |
| **VCC** | +5V rail | | |
| **SDA** | **D14** (labelled SDA) | CN5 pin 9 | PB9 |
| **SCL** | **D15** (labelled SCL) | CN5 pin 10 | PB8 |

D14 and D15 are the two pins at the top of the CN5 header, above AREF and GND.

### 0.96" OLED (4 pins: GND, VCC, SCL, SDA) on its own I2C bus

| OLED | Connect to | Nucleo header | STM32 |
|---|---|---|---|
| **GND** | GND rail | | |
| **VCC** | **3V3** | CN6 pin 4 | |
| **SCL** | **D7** | CN9 pin 8 | PA8 (I2C3_SCL) |
| **SDA** | **D5** | CN9 pin 6 | PB4 (I2C3_SDA) |

**Do not** connect the OLED to the LCD's SDA/SCL (D14/D15), and do not power it from 5 V. The LCD backpack pulls its bus up to 5 V, and the OLED controller is a 3.3 V chip. So the OLED gets a separate bus (I2C3, ~380 kHz) at 3.3 V. If your OLED is a 1.3" SH1106 type and the picture is shifted by 2 pixels, set `OLED_COL_OFFSET` to `2` in `config.h`.

### 4x4 keypad (8-pin ribbon, pin 1 = leftmost with the keys facing you)

| Keypad pin | Line | Connect to | Nucleo header | STM32 |
|---|---|---|---|---|
| 1 | Row 1 (1 2 3 A) | **D9** | CN5 pin 2 | PC7 |
| 2 | Row 2 (4 5 6 B) | **D10** | CN5 pin 3 | PB6 |
| 3 | Row 3 (7 8 9 C) | **D11** | CN5 pin 4 | PA7 |
| 4 | Row 4 (* 0 # D) | **D12** | CN5 pin 5 | PA6 |
| 5 | Col 1 (1 4 7 *) | **A0** | CN8 pin 1 | PA0 |
| 6 | Col 2 (2 5 8 0) | **A1** | CN8 pin 2 | PA1 |
| 7 | Col 3 (3 6 9 #) | **A2** | CN8 pin 3 | PA4 |
| 8 | Col 4 (A B C D) | **A3** | CN8 pin 4 | PB0 |

### Troubleshooting
* **Backlight on, but blank or a row of solid blocks:** turn the blue contrast pot on the backpack with a small screwdriver. This is the most common problem.
* **LD2 blinking fast and nothing on screen:** the board cannot find the LCD on I2C. Check that SDA and SCL are not swapped, and check VCC and GND. The serial log (below) says the same.
* **No backlight at all:** the jumper on the backpack's 2-pin "LED" header must be fitted.
* **Pressing `1` shows `D`:** the keypad ribbon is reversed, so flip the 8 wires end to end.
* The backpack pulls SDA/SCL up to 5 V. That is safe: PB8/PB9 are 5 V tolerant (FT in the STM32F401 datasheet).
* **OLED stays dark after the correct PIN:** the detection screen shows `OLED --` and the log says `no OLED on D7/D5`. Check that SCL goes to D7 and SDA to D5 (not swapped), VCC to 3V3, and GND. The lock still works without the OLED.

---

## Import into STM32CubeIDE
1. **File → Import… → General → Existing Projects into Workspace → Next**.
2. **Select root directory:** browse to this `keypad_lock` folder. `keypad_lock` appears ticked under *Projects*.
3. Leave **Copy projects into workspace** *unticked* to work on these files directly, or tick it to work on a copy into your workspace. → **Finish**.
4. **Project → Build Project** (hammer icon). Output goes to `Debug/keypad_lock.elf`.
5. Plug in the Nucleo and choose **Run → Debug As → STM32 C/C++ Application**. Accept the default ST-LINK settings in the dialog. Press **Resume (F8)** to run.

If CubeIDE asks to migrate or update the toolchain or project, accept it. The project has no `.ioc` file and does not use Hardware Abstraction Library (HAL), so CubeMX code generation is not involved. To get a `.bin`/`.hex` as well: **Project → Properties → C/C++ Build → Settings → MCU Post build outputs**, tick *Convert to binary/Intel Hex*.

### Without CubeIDE
* `make` builds `build/keypad_lock.elf/.hex/.bin` with the same compiler flags as CubeIDE (needs `arm-none-eabi-gcc`). Header changes trigger a rebuild of the files that include them.
* `make flash` programs the board with STM32CubeProgrammer's CLI. If `STM32_Programmer_CLI` is not on `PATH`, it uses the copy bundled with STM32CubeIDE (newest version). To use another copy: `make flash PROGRAMMER=/path/to/STM32_Programmer_CLI`.
* `make test` builds and runs the three host-side tests under AddressSanitizer (needs `gcc`): screens/state machine (62 checks), LCD driver against a simulated HD44780 (28), and OLED driver against a simulated SSD1306 (12; it also prints the OLED screen as ASCII art).
* `make clean` removes `build/` and the CubeIDE `Debug/` output.
* Or drag `prebuilt/keypad_lock.bin` onto the **NODE_F401RE** USB drive that the Nucleo shows on your Mac.

### Serial log
Open the ST-LINK virtual COM port at **115200 8N1** (`screen /dev/tty.usbmodem* 115200`). It shows the I2C search, detection and login events. Typed characters are never logged.

---

## Files

```
.project / .cproject          STM32CubeIDE project (Debug + Release)
STM32F401RETX_FLASH.ld        linker script (512 KB flash, 96 KB RAM)
Core/Inc/config.h             PIN, timings, I2C address  <- edit this
Core/Inc/board.h              hardware interface used by the app
Core/Inc/stm32f401_regs.h     register addresses (from RM0368)
Core/Src/main.c               init + main loop
Core/Src/app.c                screens and state machine
Core/Src/lcd.c                20x4 HD44780 over PCF8574, custom glyphs
Core/Src/i2c.c                I2C1 (LCD, PB8/PB9) + I2C3 (OLED, PA8/PB4), with timeouts
Core/Src/oled.c               SSD1306 128x64 driver: frame buffer, sends only changed pages
Core/Src/font5x7.c            5x7 font (generated by tools/make_font.py)
Core/Src/keypad.c             4x4 scan, 25 ms debounce, line fault check
Core/Src/board.c              SysTick, delays, LED, UART log, reset
Core/Src/syscalls.c           newlib stubs
Core/Startup/startup_stm32f401retx.s   vector table + reset handler
tests/test_app.c              host test of screens/state machine (not built by CubeIDE)
tests/test_lcd.c              host test of the LCD driver against a simulated HD44780
tests/test_oled.c             host test of the OLED driver against a simulated SSD1306
tools/                        generators for the font, wiring diagram and .cproject
docs/wiring.svg|png           wiring diagram
prebuilt/                     ready-to-flash .bin/.hex/.elf
Makefile                      command-line build (optional)
```

The CPU runs on the 16 MHz internal HSI oscillator, the reset default. The LCD bus runs at 100 kHz and the OLED bus at about 380 kHz.
