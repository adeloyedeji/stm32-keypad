# Command-line build for the NUCLEO-F401RE keypad lock.
# Uses the same compiler/linker flags as the STM32CubeIDE project.
#   make            -> build/keypad_lock.elf / .hex / .bin
#   make flash      -> program with STM32CubeProgrammer CLI (ST-LINK)
#   make test       -> run the host-side tests under AddressSanitizer (needs gcc)
#   make clean      -> remove build/ and the CubeIDE Debug/ output

TARGET  = keypad_lock
BUILD   = build
CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size
HOSTCC  = gcc

# STM32CubeProgrammer CLI. Uses the copy bundled with STM32CubeIDE (newest
# version) when it is not on PATH. Override with: make flash PROGRAMMER=/path/to/STM32_Programmer_CLI
CUBEPROG_BUNDLED := $(lastword $(sort $(wildcard /Applications/STM32CubeIDE.app/Contents/Eclipse/plugins/com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.*/tools/bin/STM32_Programmer_CLI)))
PROGRAMMER ?= $(if $(CUBEPROG_BUNDLED),$(CUBEPROG_BUNDLED),STM32_Programmer_CLI)

C_SRCS = $(wildcard Core/Src/*.c)
S_SRCS = Core/Startup/startup_stm32f401retx.s

CPU     = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS    = -DNUCLEO_F401RE -DSTM32 -DSTM32F4 -DSTM32F401RETx -DDEBUG
DEPFLAGS = -MMD -MP
CFLAGS  = $(CPU) $(DEFS) -std=gnu11 -Os -g3 -Wall -Wextra \
          -ffunction-sections -fdata-sections $(DEPFLAGS) --specs=nano.specs -ICore/Inc
ASFLAGS = $(CPU) -g3 -x assembler-with-cpp --specs=nano.specs
LDFLAGS = $(CPU) -T STM32F401RETX_FLASH.ld --specs=nosys.specs --specs=nano.specs \
          -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--gc-sections -static \
          -Wl,--start-group -lc -lm -Wl,--end-group

TEST_CFLAGS = -std=c11 -Wall -Wextra -g -fsanitize=address -fno-omit-frame-pointer -ICore/Inc

OBJS = $(patsubst %.c,$(BUILD)/%.o,$(C_SRCS)) $(patsubst %.s,$(BUILD)/%.o,$(S_SRCS))
TESTS = $(BUILD)/test_app $(BUILD)/test_lcd $(BUILD)/test_oled

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin
	$(SIZE) $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: %.c | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(BUILD)/$(TARGET).hex
	$(PROGRAMMER) -c port=SWD -w $< -v -rst

$(BUILD)/test_app: tests/test_app.c Core/Src/app.c | $(BUILD)
	$(HOSTCC) $(TEST_CFLAGS) -o $@ $^

$(BUILD)/test_lcd: tests/test_lcd.c Core/Src/lcd.c | $(BUILD)
	$(HOSTCC) $(TEST_CFLAGS) -o $@ $^

$(BUILD)/test_oled: tests/test_oled.c Core/Src/oled.c Core/Src/font5x7.c | $(BUILD)
	$(HOSTCC) $(TEST_CFLAGS) -o $@ $^

test: $(TESTS)
	@for t in $(TESTS); do echo "== $$t"; ./$$t || exit 1; done

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD) Debug

.PHONY: all flash test clean

-include $(OBJS:.o=.d)
