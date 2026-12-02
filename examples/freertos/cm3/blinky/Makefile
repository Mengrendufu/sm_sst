# the blinky example -- a minimal SST application on FreeRTOS/ARM Cortex-M3
CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
SIZE    := arm-none-eabi-size

MCUFLAGS := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Werror -g \
           -ffunction-sections -fdata-sections
LDFLAGS := $(MCUFLAGS) --specs=nano.specs --specs=nosys.specs \
           -Wl,--gc-sections

CORE    := ../../../../src
PORT    := ../../../../ports/freertos
HSM     := ../../../../3rd_party/sm_hsm
FREERTOS := ../../../../3rd_party/FreeRTOS-Kernel
FREERTOS_CM3 := $(FREERTOS)/portable/GCC/ARM_CM3
CMSIS_CORE := ../../../../3rd_party/CMSIS_6
CMSIS_DEVICE := ../../../../3rd_party/cmsis-device-f1
LINKER  := $(CMSIS_DEVICE)/Source/Templates/gcc/linker/STM32F103XE_FLASH.ld
OUT     := build

INC     := -I. -I../../../../include -I$(PORT) -I$(HSM)/include \
           -I$(FREERTOS)/include -I$(FREERTOS_CM3) \
           -I$(CMSIS_CORE)/CMSIS/Core/Include -I$(CMSIS_DEVICE)/Include

APP_SRC := main.c bsp.c blinky.c
CORE_SRC := $(CORE)/sst_task.c $(CORE)/sst_equeue.c $(CORE)/sst_evt.c \
            $(CORE)/sst_time_evt.c \
            $(CORE)/sst_task_attrs.c $(CORE)/sst_time_evt_attrs.c
PORT_SRC := $(PORT)/sst_port.c
HSM_SRC  := $(HSM)/src/sm_hsm.c
TRACER_SRC := $(HSM)/src/sm_tracer.c
FREERTOS_SRC := $(FREERTOS)/tasks.c $(FREERTOS)/list.c $(FREERTOS_CM3)/port.c
CMSIS_SRC := $(CMSIS_DEVICE)/Source/Templates/system_stm32f1xx.c \
             $(CMSIS_DEVICE)/Source/Templates/gcc/startup_stm32f103xe.s
SRC := $(APP_SRC) $(CORE_SRC) $(PORT_SRC) $(HSM_SRC) $(TRACER_SRC) \
       $(FREERTOS_SRC) $(CMSIS_SRC)

.PHONY: all clean
all: $(OUT)/blinky.hex

$(OUT):
	mkdir -p $(OUT)

$(OUT)/blinky.elf: $(SRC) $(wildcard *.h) $(LINKER) | $(OUT)
	$(CC) $(CFLAGS) $(MCUFLAGS) -DSTM32F103xE $(INC) \
	    -T$(LINKER) -Wl,-Map=$(OUT)/blinky.map $(LDFLAGS) -o $@ $(SRC)
	$(SIZE) $@

$(OUT)/blinky.hex: $(OUT)/blinky.elf
	$(OBJCOPY) -O ihex $< $@

clean:
	rm -rf $(OUT)
