# the blinky example -- a minimal SST application on the FreeRTOS port
CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -g

CORE    := ../../../../src
PORT    := ../../../../ports/freertos
HSM     := ../../../../3rd_party/sm_hsm
FREERTOS := ../../../../3rd_party/FreeRTOS-Kernel
FREERTOS_POSIX := $(FREERTOS)/portable/ThirdParty/GCC/Posix
INC     := -I. -I../../../../include -I$(PORT) -I$(HSM)/include \
           -I$(FREERTOS)/include -I$(FREERTOS_POSIX) -I$(FREERTOS_POSIX)/utils
OUT     := build

APP_SRC := main.c bsp.c blinky.c
CORE_SRC := $(CORE)/sst_task.c $(CORE)/sst_equeue.c $(CORE)/sst_evt.c \
            $(CORE)/sst_time_evt.c \
            $(CORE)/sst_task_attrs.c $(CORE)/sst_time_evt_attrs.c
PORT_SRC := $(PORT)/sst_port.c
HSM_SRC  := $(HSM)/src/sm_hsm.c
TRACER_SRC := $(HSM)/src/sm_tracer.c
FREERTOS_SRC := $(FREERTOS)/tasks.c $(FREERTOS)/list.c \
                $(FREERTOS_POSIX)/port.c $(FREERTOS_POSIX)/utils/wait_for_event.c
SRC := $(APP_SRC) $(CORE_SRC) $(PORT_SRC) $(HSM_SRC) $(TRACER_SRC) $(FREERTOS_SRC)

.PHONY: all run clean
all: $(OUT)/blinky

$(OUT):
	mkdir -p $(OUT)

$(OUT)/blinky: $(SRC) $(wildcard *.h) | $(OUT)
	$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=200809L $(INC) -pthread -o $@ $(SRC)

run: $(OUT)/blinky
	$(OUT)/blinky

clean:
	rm -rf $(OUT)
