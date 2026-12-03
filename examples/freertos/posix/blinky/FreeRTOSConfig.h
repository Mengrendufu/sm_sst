//============================================================================
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

//============================================================================
#define configUSE_PREEMPTION                 1
#define configTICK_RATE_HZ                    1000U
#define configMAX_PRIORITIES                  5U
#define configMINIMAL_STACK_SIZE             256U
#define configTICK_TYPE_WIDTH_IN_BITS         TICK_TYPE_WIDTH_32_BITS
#define configSUPPORT_STATIC_ALLOCATION      1
#define configSUPPORT_DYNAMIC_ALLOCATION     0
#define configKERNEL_PROVIDED_STATIC_MEMORY   1
#define configUSE_TASK_NOTIFICATIONS         1
#define configUSE_IDLE_HOOK                   1
#define configUSE_TICK_HOOK                   1
#define configUSE_TIMERS                      0
#define INCLUDE_xTaskGetSchedulerState       1
#define INCLUDE_vTaskSuspend                 1

// FreeRTOS assertion ========================================================
// #define FREERTOS_DBC_DISABLE

//............................................................................
#ifndef FREERTOS_DBC_DISABLE

    void vApplicationAssert(char const * module, int label);

    #define configASSERT(expr_) do { \
        if (!(expr_)) { \
            vApplicationAssert(__FILE__, __LINE__); \
        } \
    } while (0)

//............................................................................
#else // def FREERTOS_DBC_DISABLE

    #define configASSERT(expr_) do { \
        if( !( expr_ ) ) \
        { \
            taskDISABLE_INTERRUPTS(); \
            for( ; ; ) \
            ; \
        } \
    } while (0)

#endif // ndef FREERTOS_DBC_DISABLE

#endif // FREERTOS_CONFIG_H
