TARGET    = fc401
BUILD_DIR = build

CXX_SRCS  = src/main.cpp
LDSCRIPT  = linker/STM32F411CE_FLASH.ld

PREFIX    = arm-none-eabi-
CC        = $(PREFIX)gcc
CXX       = $(PREFIX)g++
CP        = $(PREFIX)objcopy
SZ        = $(PREFIX)size
OD        = $(PREFIX)objdump

MCU       = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

CXX_FLAGS = $(MCU) -DSTM32F411xE -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter \
            -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti

LDFLAGS   = $(MCU) -T$(LDSCRIPT) -nostartfiles -nodefaultlibs \
            -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections \
            -Wl,--start-group -lc -lm -lgcc -lnosys -Wl,--end-group

OBJS      = $(addprefix $(BUILD_DIR)/,$(notdir $(CXX_SRCS:.cpp=.o)))

all: $(BUILD_DIR)/$(TARGET).bin $(BUILD_DIR)/$(TARGET).hex

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) -c $(CXX_FLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(CP) -O binary $< $@

$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	$(CP) -O ihex $< $@

disasm: $(BUILD_DIR)/$(TARGET).elf
	$(OD) -s -j .isr_vector $<
	$(OD) -d -S $< > $(BUILD_DIR)/$(TARGET).lst

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all disasm clean
