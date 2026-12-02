# Super-Simple Tasker (SST/C) -- host contract tests
CC      ?= gcc
WIN32_CC ?= x86_64-w64-mingw32-gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -g
INC     := -I../include -I. -Iports
SRC     := ../src
OUT     := build
FREERTOS := ../3rd_party/FreeRTOS-Kernel
FREERTOS_POSIX := $(FREERTOS)/portable/ThirdParty/GCC/Posix

TESTS := test_helpers test_mpool test_equeue test_evt test_task test_services \
         test_priority test_isr test_port_contract test_port_posix

.PHONY: all check run win32 freertos clean
all: run

# the SST core must stay free of the third-party components: the examples
# and the applications combine them, the core never references them
check:
	@if grep -rn 'sm_hsm\|SM_[A-Za-z]\|3rd_party' ../src ../include >/dev/null; then \
	    echo "FAIL: ../src or ../include references a third-party component"; \
	    grep -rn 'sm_hsm\|SM_[A-Za-z]\|3rd_party' ../src ../include; \
	    exit 1; \
	else \
	    echo "ok: the SST core is free of third-party components"; \
	fi

run: check $(addprefix $(OUT)/,$(TESTS))
	@for t in $(TESTS); do echo "== $$t"; ./$(OUT)/$$t || exit 1; done

$(OUT):
	mkdir -p $(OUT)

# header-only helper macros
$(OUT)/test_helpers: test_helpers.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -o $@ $^

# L0: no event pools needed
$(OUT)/test_mpool: test_mpool.c $(SRC)/sst_mpool.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -o $@ $^

# L1: event pools enabled to cover the reference counter
$(OUT)/test_equeue: test_equeue.c $(SRC)/sst_equeue.c $(SRC)/sst_evt.c \
                    $(SRC)/sst_mpool.c $(SRC)/sst_evt_attrs.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -DSST_EVT_POOL_NUM=2 -o $@ $^

$(OUT)/test_evt: test_evt.c $(SRC)/sst_evt.c $(SRC)/sst_mpool.c \
                 $(SRC)/sst_equeue.c $(SRC)/sst_evt_attrs.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -DSST_EVT_POOL_NUM=2 -o $@ $^

# L2: task and kernel only
$(OUT)/test_task: test_task.c bsp_stub.c $(SRC)/sst_task.c \
                  $(SRC)/sst_equeue.c $(SRC)/sst_kernel.c \
                  $(SRC)/sst_task_attrs.c ports/sst_port.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -o $@ $^

# L3: the AO services on top of the core
$(OUT)/test_services: test_services.c bsp_stub.c $(SRC)/sst_task.c \
    $(SRC)/sst_kernel.c \
    $(SRC)/sst_equeue.c $(SRC)/sst_evt.c $(SRC)/sst_mpool.c \
    $(SRC)/sst_time_evt.c $(SRC)/sst_defer.c $(SRC)/sst_pubsub.c \
    $(SRC)/sst_task_attrs.c $(SRC)/sst_evt_attrs.c \
    $(SRC)/sst_pubsub_attrs.c $(SRC)/sst_time_evt_attrs.c \
    ports/sst_port.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -DSST_EVT_POOL_NUM=2 -o $@ $^

# composite task priority contract
$(OUT)/test_priority: priority/test_priority.c $(SRC)/sst_task.c \
                      $(SRC)/sst_equeue.c $(SRC)/sst_task_attrs.c \
                      ports/sst_port.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -I. -o $@ $^

# ISR-side APIs (USE_ISR_API=1)
$(OUT)/test_isr: test_isr.c bsp_stub.c $(SRC)/sst_task.c \
    $(SRC)/sst_kernel.c \
    $(SRC)/sst_equeue.c $(SRC)/sst_evt.c $(SRC)/sst_mpool.c \
    $(SRC)/sst_time_evt.c $(SRC)/sst_pubsub.c $(SRC)/sst_task_attrs.c \
    $(SRC)/sst_evt_attrs.c $(SRC)/sst_pubsub_attrs.c \
    $(SRC)/sst_time_evt_attrs.c ports/sst_port.c | $(OUT)
	$(CC) $(CFLAGS) $(INC) -DSST_EVT_POOL_NUM=2 -DUSE_ISR_API=1 \
	    -o $@ $^

# port contract (mock wake-up object, no real blocking)
$(OUT)/test_port_contract: test_port_contract.c bsp_stub.c \
    $(SRC)/sst_task.c \
    $(SRC)/sst_kernel.c $(SRC)/sst_equeue.c $(SRC)/sst_evt.c \
    $(SRC)/sst_mpool.c $(SRC)/sst_task_attrs.c $(SRC)/sst_evt_attrs.c \
    ports/mock/sst_port.c | $(OUT)
	$(CC) $(CFLAGS) -Iports/mock $(INC) -o $@ $^

# the POSIX port: one pthread per task
$(OUT)/test_port_posix: test_port_posix.c $(SRC)/sst_task.c \
    $(SRC)/sst_kernel.c $(SRC)/sst_equeue.c $(SRC)/sst_evt.c \
    $(SRC)/sst_mpool.c $(SRC)/sst_time_evt.c $(SRC)/sst_pubsub.c \
    $(SRC)/sst_task_attrs.c $(SRC)/sst_evt_attrs.c \
    $(SRC)/sst_pubsub_attrs.c $(SRC)/sst_time_evt_attrs.c \
    ../ports/posix/sst_port.c | $(OUT)
	$(CC) $(CFLAGS) -I../ports/posix -pthread $(INC) -o $@ $^

# the Win32 port test is separate from the default host suite
win32: $(OUT)/test_port_win32.exe

$(OUT)/test_port_win32.exe: test_port_win32.c $(SRC)/sst_task.c \
    $(SRC)/sst_equeue.c $(SRC)/sst_pubsub.c $(SRC)/sst_task_attrs.c \
    $(SRC)/sst_pubsub_attrs.c ../ports/win32/sst_port.c | $(OUT)
	$(WIN32_CC) $(CFLAGS) -I../ports/win32 $(INC) -o $@ $^

# Exercise the SST port against the actual FreeRTOS POSIX simulator.
freertos: $(OUT)/test_port_freertos
	$(OUT)/test_port_freertos

$(OUT)/test_port_freertos: test_port_freertos.c $(SRC)/sst_task.c \
    $(SRC)/sst_equeue.c $(SRC)/sst_task_attrs.c $(SRC)/sst_pubsub.c \
    $(SRC)/sst_pubsub_attrs.c ../ports/freertos/sst_port.c \
    $(FREERTOS)/tasks.c $(FREERTOS)/list.c $(FREERTOS_POSIX)/port.c \
    $(FREERTOS_POSIX)/utils/wait_for_event.c | $(OUT)
	$(CC) $(CFLAGS) -D_POSIX_C_SOURCE=200809L \
	    -I../ports/freertos -I$(FREERTOS)/include \
	    -I$(FREERTOS_POSIX) -I$(FREERTOS_POSIX)/utils $(INC) -pthread -o $@ $^

clean:
	rm -rf $(OUT)
