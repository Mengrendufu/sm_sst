# the blinky example -- a minimal SST application on the POSIX port
CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -g

CORE    := ../../../src
PORT    := ../../../ports/posix
INC     := -I. -I../../../include -I$(PORT)
OUT     := build

APP_SRC := main.c blinky.c bsp.c
CORE_SRC := $(CORE)/sst_task.c $(CORE)/sst_kernel.c $(CORE)/sst_equeue.c \
            $(CORE)/sst_evt.c $(CORE)/sst_mpool.c $(CORE)/sst_time_evt.c \
            $(CORE)/sst_pubsub.c $(CORE)/sst_task_attrs.c \
            $(CORE)/sst_evt_attrs.c $(CORE)/sst_pubsub_attrs.c \
            $(CORE)/sst_time_evt_attrs.c
PORT_SRC := $(PORT)/sst_port.c

.PHONY: all run clean
all: $(OUT)/blinky

$(OUT):
	mkdir -p $(OUT)

$(OUT)/blinky: $(APP_SRC) $(CORE_SRC) $(PORT_SRC) | $(OUT)
	$(CC) $(CFLAGS) $(INC) -pthread -o $@ $(APP_SRC) $(CORE_SRC) $(PORT_SRC)

run: $(OUT)/blinky
	$(OUT)/blinky

clean:
	rm -rf $(OUT)
