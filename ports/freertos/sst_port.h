//============================================================================
// Super-Simple Tasker (SST/C) FreeRTOS port
//
// SPDX-License-Identifier: MIT
//============================================================================
#ifndef SST_PORT_H_
#define SST_PORT_H_

//............................................................................
// no-return annotation for functions that never return
#ifndef SST_NORETURN
    #if defined(__GNUC__)
        #define SST_NORETURN __attribute__((noreturn))
    #elif defined(_MSC_VER)
        #define SST_NORETURN __declspec(noreturn)
    #else
        #define SST_NORETURN _Noreturn
    #endif
#endif // SST_NORETURN

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "sst_config.h"

//............................................................................
#if !defined(SST_LOG2) && defined(__has_builtin) && \
    defined(__ARM_FEATURE_CLZ) && (__ARM_FEATURE_CLZ == 1)

    #if __has_builtin(__builtin_clz)
        #define SST_LOG2(x_) ((uint8_t)(32 - __builtin_clz((unsigned)(x_))))
    #endif // __has_builtin(__builtin_clz)

#endif // defined(SST_LOG2) && defined(__has_builtin) && ......

#ifndef USE_ISR_API
#define USE_ISR_API 1
#endif

//............................................................................
// lo: SST registry priority; hi: FreeRTOS priority
typedef uint16_t SST_TaskPrio;
typedef uint8_t SST_LockKey;

#define SST_SCHED_STAT            SST_LockKey schedLockKey_;
#define SST_SCHED_LOCK(ceiling_)  \
    ((void)(schedLockKey_ = SST_Kernel_lock(ceiling_)))
#define SST_SCHED_UNLOCK()        SST_Kernel_unlock(schedLockKey_)

#define SST_PRIO(sst_, freertos_) \
    ((SST_TaskPrio)(((uint16_t)(freertos_) << 8U) | (uint16_t)(sst_)))

#define SST_PORT_TASK_ATTR \
    TaskHandle_t thread; \
    StaticTask_t osTask; \
    StackType_t *stack; \
    configSTACK_DEPTH_TYPE stackDepth;

#define SST_PORT_TASK_OPER \
    void SST_Task_setStack(SST_Task * const me, StackType_t * const stack, \
                          configSTACK_DEPTH_TYPE const stackDepth);

//............................................................................
#define SST_PORT_CRIT_STAT
#define SST_PORT_CRIT_ENTRY() taskENTER_CRITICAL()
#define SST_PORT_CRIT_EXIT()  taskEXIT_CRITICAL()

#define SST_PORT_CRIT_STAT_ISR      UBaseType_t critIsrSta_;
#define SST_PORT_CRIT_ENTRY_ISR()   ((void)(critIsrSta_ = taskENTER_CRITICAL_FROM_ISR()))
#define SST_PORT_CRIT_EXIT_ISR()    taskEXIT_CRITICAL_FROM_ISR(critIsrSta_)

// The notification is a binary wake-up; the SST queue stores the events.
#define SST_TASK_NOTIFY_(me_) \
    (void)xTaskNotify((me_)->thread, 1U, eSetBits)

#define SST_TASK_WAIT_(me_)                                   \
    do {                                                      \
        while (SST_EQueue_isEmpty(&(me_)->eQueue)) {            \
            taskEXIT_CRITICAL();                              \
            (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);     \
            taskENTER_CRITICAL();                             \
        }                                                     \
    } while (0)

#if (USE_ISR_API == 1)
#define SST_TASK_NOTIFY_FROM_ISR_(me_, pxWoken_) \
    do { \
        BaseType_t woken_ = pdFALSE; \
        (void)xTaskNotifyFromISR((me_)->thread, 1U, eSetBits, &woken_); \
        if (woken_ != pdFALSE) { \
            *(pxWoken_) = 1U; \
        } \
    } while (0)

#define SST_PORT_YIELD_FROM_ISR_(pxWoken_) \
    portYIELD_FROM_ISR((*(pxWoken_) != 0U) ? pdTRUE : pdFALSE)
#endif // (USE_ISR_API == 1)

#endif // SST_PORT_H_
