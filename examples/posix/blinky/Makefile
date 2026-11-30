# the blinky example -- a minimal SST application on the POSIX port
CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -g

CORE    := ../../../src
PORT    := ../../../ports/posix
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
all: $(OUT)/blinky

$(OUT):
	mkdir -p $(OUT)

$(OUT)/blinky: $(APP_SRC) $(CORE_SRC) $(PORT_SRC) $(HSM_SRC) | $(OUT)
	$(CC) $(CFLAGS) $(INC) -pthread -o $@ $(APP_SRC) $(CORE_SRC) \
	    $(PORT_SRC) $(HSM_SRC)

run: $(OUT)/blinky
	$(OUT)/blinky

clean:
	rm -rf $(OUT)
