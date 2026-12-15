# Command-line build for the NUCLEO-F401RE keypad lock.
# Uses the same compiler/linker flags as the STM32CubeIDE project.
#   make            -> build/keypad_lock.elf / .hex / .bin
#   make flash      -> program with STM32CubeProgrammer CLI (ST-LINK)
#   make test       -> run the host-side logic test (needs gcc)

TARGET  = keypad_lock
BUILD   = build
CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

C_SRCS = $(wildcard Core/Src/*.c)
S_SRCS = Core/Startup/startup_stm32f401retx.s

CPU     = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS    = -DNUCLEO_F401RE -DSTM32 -DSTM32F4 -DSTM32F401RETx
CFLAGS  = $(CPU) $(DEFS) -std=gnu11 -Os -g3 -Wall -Wextra \
          -ffunction-sections -fdata-sections --specs=nano.specs -ICore/Inc
ASFLAGS = $(CPU) -g3 -x assembler-with-cpp --specs=nano.specs
LDFLAGS = $(CPU) -T STM32F401RETX_FLASH.ld --specs=nosys.specs --specs=nano.specs \
          -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--gc-sections -static \
          -Wl,--start-group -lc -lm -Wl,--end-group

OBJS = $(patsubst %.c,$(BUILD)/%.o,$(C_SRCS)) $(patsubst %.s,$(BUILD)/%.o,$(S_SRCS))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin
	$(SIZE) $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(BUILD)/$(TARGET).hex
	STM32_Programmer_CLI -c port=SWD -w $< -v -rst

test:
	@mkdir -p $(BUILD)
	gcc -std=c11 -Wall -Wextra -ICore/Inc -o $(BUILD)/test_app tests/test_app.c Core/Src/app.c
	./$(BUILD)/test_app

clean:
	rm -rf $(BUILD)

.PHONY: all flash test clean
