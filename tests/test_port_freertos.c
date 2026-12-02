#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "sst.h"

static SST_Task task_;
static SST_Evt const *queue_[4U];
static StackType_t stack_[configMINIMAL_STACK_SIZE];
static SST_Task subscriber_;
static SST_Evt const *subscriberQueue_[2U];
static StackType_t subscriberStack_[configMINIMAL_STACK_SIZE];
static SST_SubscrSet subscriptions_[7U];
static StaticTask_t driverTask_;
static StackType_t driverStack_[configMINIMAL_STACK_SIZE];
static TaskHandle_t driver_;
static bool irqArmed_;
static bool publicationDispatched_;
static unsigned dispatched_;

static SST_Evt const evt1_ = SST_EVT_INITIALIZER(1);
static SST_Evt const evt2_ = SST_EVT_INITIALIZER(2);
static SST_Evt const evt3_ = SST_EVT_INITIALIZER(3);
static SST_Evt const evt4_ = SST_EVT_INITIALIZER(4);
static SST_Evt const evt5_ = SST_EVT_INITIALIZER(5);
static SST_Evt const evt6_ = SST_EVT_INITIALIZER(6);

void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "[DBC] %s:%d\n", module, label);
    abort();
}

void SST_Kernel_onStart(void) {
    // the port contract requires this application callback; the test
    // drives the scheduler directly and never runs the kernel
}

static void handlerInit(SST_Task * const me, SST_Evt const * const e) {
    SST_Task_post(me, e);
    SST_Task_postLIFO(me, &evt1_);
}

static void checkPublication(uint8_t const otherPrio) {
    taskENTER_CRITICAL();
    if (!publicationDispatched_) {
        // The first subscriber to run must see the other event queued.
        assert(SST_Task_getQueueUse(otherPrio) == 1U);
        publicationDispatched_ = true;
    }
    taskEXIT_CRITICAL();
}

static void handlerDispatch(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    ++dispatched_;
    assert(e->sig == dispatched_);
    if (e == &evt6_) {
        checkPublication(2U);
    }
    (void)xTaskNotifyGive(driver_);
}

static void subscriberInit(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

static void subscriberDispatch(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    assert(e == &evt6_);
    checkPublication(1U);
    (void)xTaskNotifyGive(driver_);
}

// Use the simulator's real tick interrupt, not a task calling an ISR API.
void vApplicationTickHook(void) {
    if (irqArmed_) {
        irqArmed_ = false;
        SST_Woken woken = 0U;
        SST_Task_postFromISR(&task_, &evt4_, &woken);
        assert(woken != 0U);
        SST_Task_postFromISR(&task_, &evt5_, &woken);
        assert(woken != 0U);
        // The kernel's tick handler processes the pending yield.
    }
}

static void expectDispatch(void) {
    uint32_t const count = ulTaskNotifyTake(pdFALSE, pdMS_TO_TICKS(1000U));
    assert(count != 0U);
}

static void driverThread(void *arg) {
    (void)arg;
    expectDispatch();
    expectDispatch();

    SST_LockKey const outer = SST_Kernel_lock((SST_TaskPrio)1U);
    SST_LockKey const inner = SST_Kernel_lock((SST_TaskPrio)1U);
    assert((outer != (SST_LockKey)0) && (inner != (SST_LockKey)0));
    assert(inner != outer);
    SST_Task_post(&task_, &evt3_);
    assert(SST_Task_getQueueUse(1U) == 1U);
    SST_Kernel_unlock(inner);
    assert(SST_Task_getQueueUse(1U) == 1U);
    SST_Kernel_unlock(outer);
    expectDispatch();

    taskENTER_CRITICAL();
    irqArmed_ = true;
    taskEXIT_CRITICAL();
    expectDispatch();
    expectDispatch();

    SST_PubSub_publish(&evt6_);
    expectDispatch();
    expectDispatch();

    puts("freertos port: startup, queue order, ISR wake-up and scheduler lock passed");
    exit(EXIT_SUCCESS);
}

int main(void) {
    SST_Task_ctor(&task_, handlerInit, handlerDispatch);
    SST_Task_setStack(&task_, stack_, ARRAY_NELEM(stack_));
    SST_Task_start(&task_, SST_PRIO(1U, 3U), queue_, ARRAY_NELEM(queue_), &evt2_);

    SST_Task_ctor(&subscriber_, subscriberInit, subscriberDispatch);
    SST_Task_setStack(&subscriber_, subscriberStack_, ARRAY_NELEM(subscriberStack_));
    SST_Task_start(&subscriber_, SST_PRIO(2U, 2U), subscriberQueue_,
                   ARRAY_NELEM(subscriberQueue_), NULL);

    SST_PubSub_init(subscriptions_, ARRAY_NELEM(subscriptions_));
    SST_PubSub_subscribe(&task_, evt6_.sig);
    SST_PubSub_subscribe(&subscriber_, evt6_.sig);

    driver_ = xTaskCreateStatic(driverThread, "driver",
                                ARRAY_NELEM(driverStack_), NULL, 1U,
                                driverStack_, &driverTask_);
    assert(driver_ != NULL);
    vTaskStartScheduler();
    return EXIT_FAILURE;
}
