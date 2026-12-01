# the blinky example -- a minimal SST application on the Win32 port
CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -g

CORE    := ../../../src
PORT    := ../../../ports/win32
HSM     := ../../../3rd_party/sm_hsm
INC     := -I. -I../../../include -I$(PORT) -I$(HSM)/include
OUT     := build

APP_SRC := main.c bsp.c blinky.c
CORE_SRC := $(CORE)/sst_task.c $(CORE)/sst_kernel.c $(CORE)/sst_equeue.c \
            $(CORE)/sst_evt.c $(CORE)/sst_mpool.c $(CORE)/sst_time_evt.c \
            $(CORE)/sst_pubsub.c $(CORE)/sst_task_attrs.c \
            $(CORE)/sst_evt_attrs.c $(CORE)/sst_pubsub_attrs.c \
            $(CORE)/sst_time_evt_attrs.c
PORT_SRC := $(PORT)/sst_port.c
HSM_SRC  := $(HSM)/src/sm_hsm.c

.PHONY: all run clean
all: $(OUT)/blinky.exe

$(OUT):
	mkdir -p $(OUT)

$(OUT)/blinky.exe: $(APP_SRC) $(CORE_SRC) $(PORT_SRC) $(HSM_SRC) | $(OUT)
	$(CC) $(CFLAGS) $(INC) -o $@ $(APP_SRC) $(CORE_SRC) \
	    $(PORT_SRC) $(HSM_SRC)

run: $(OUT)/blinky.exe
	$(OUT)/blinky.exe

clean:
	rm -rf $(OUT)
