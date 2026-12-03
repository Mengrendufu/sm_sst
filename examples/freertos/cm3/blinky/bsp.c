//============================================================================
#include <stdint.h>

#include "stm32f1xx.h"

#include "sst.h"
#include "dbc_assert.h"
#include "sm_port.h"
#include "bsp.h"

// Fault reporting ===========================================================
#if !defined(DBC_DISABLE) || \
    !defined(SM_DBC_DISABLE) || !defined(FREERTOS_DBC_DISABLE)

static void BSP_flushAssertByte_(uint8_t * const chksum, uint8_t const byte) {
    *chksum = (uint8_t)(*chksum + byte);
    SM_Tracer_escFlush(byte);
}

#define BSP_TRACE_ASSERT_SEQ 233U // fixed seq marks an assertion frame
#define BSP_TRACE_ASSERT_MODULE_MAX 16U // cap for the module name
static void BSP_emitAssert_(char const * const module, int const label) {
    uint8_t chksum = 0U;
    uint32_t const labelBits = (uint32_t)label;
    char const * file = module;
    uint8_t moduleLen = 0U;

    // __FILE__ expands to the whole relative path, which does not fit the
    // frame; report the file name only.
    for (char const * p = module; *p != '\0'; ++p) {
        if ((*p == '/') || (*p == '\\')) {
            file = p + 1;
        }
    }

    while (
        (moduleLen < BSP_TRACE_ASSERT_MODULE_MAX) &&
        (file[moduleLen] != '\0')
    ) {
        ++moduleLen;
    }

    SM_Tracer_flushByte_(0x7EU); // frame flag
    BSP_flushAssertByte_(&chksum, BSP_TRACE_ASSERT_SEQ);
    BSP_flushAssertByte_(&chksum, 0U); // RecID 0: assertion
    BSP_flushAssertByte_(&chksum, (uint8_t)(4U + moduleLen));
    BSP_flushAssertByte_(&chksum, (uint8_t)(labelBits >> 24U));
    BSP_flushAssertByte_(&chksum, (uint8_t)(labelBits >> 16U));
    BSP_flushAssertByte_(&chksum, (uint8_t)(labelBits >> 8U));
    BSP_flushAssertByte_(&chksum, (uint8_t)labelBits);
    for (uint8_t i = 0U; i < moduleLen; ++i) {
        BSP_flushAssertByte_(&chksum, (uint8_t)file[i]);
    }
    SM_Tracer_escFlush((uint8_t)~chksum);
    SM_Tracer_flushByte_(0x7EU); // frame flag

    // Wait until the closing flag has left the shift register.
    while ((USART1->SR & USART_SR_TC) == 0U) {
    }
}

static
SST_NORETURN
void BSP_fault_(char const * const module, int const label) {
    // Mask all interrupts; the fault is unrecoverable.
    __disable_irq();

    // Report the failed module and label, then reset the system.
    BSP_emitAssert_(module, label);
    NVIC_SystemReset();
}

#endif /* !defined(DBC_DISABLE) || \
          !defined(SM_DBC_DISABLE) || !defined(FREERTOS_DBC_DISABLE) */

//============================================================================
#ifndef DBC_DISABLE
DBC_NORETURN
void DBC_fault_handler(char const * const module, int const label) {
    BSP_fault_(module, label);
}
#endif // ndef DBC_DISABLE

#ifndef SM_DBC_DISABLE
SM_NORETURN
void SM_onAssert(char const * const module, int const label) {
    BSP_fault_(module, label);
}
#endif // ndef SM_DBC_DISABLE

#ifndef FREERTOS_DBC_DISABLE
SST_NORETURN
void vApplicationAssert(char const * const module, int const label) {
    BSP_fault_(module, label);
}
#endif // ndef FREERTOS_DBC_DISABLE

// BSP init ==================================================================
#define BSP_CPU_CLOCK_HZ 72000000U
#define BSP_UART_BAUD    115200U

//============================================================================
_Static_assert(configTICK_RATE_HZ >= BSP_TICKS_PER_SEC &&
               (configTICK_RATE_HZ % BSP_TICKS_PER_SEC) == 0U,
        "The FreeRTOS tick rate must be a multiple of the SST tick rate");

static void BSP_clockInit_(void) {
    // Start the 8 MHz HSE crystal and wait until it is stable.
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0U) {
    }

    // Two flash wait states and prefetch for 72 MHz HCLK.
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    // AHB /1, APB1 /2 (36 MHz), APB2 /1 (72 MHz), PLL = HSE x9.
    RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 |
                RCC_CFGR_PPRE2_DIV1 | RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;

    // Start the PLL and wait for lock.
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) {
    }

    // Select the PLL as SYSCLK and wait until it is the active source.
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }
    SystemCoreClockUpdate();
}

static void BSP_gpioInit_(void) {
    // Enable the GPIOA, GPIOB and USART1 clocks; the read-back delays the
    // first peripheral access until the clock is live.
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN |
                    RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;

    // PB5: 2 MHz push-pull output; the LED is active low, start it off.
    GPIOB->CRL = (GPIOB->CRL & ~(GPIO_CRL_MODE5 | GPIO_CRL_CNF5)) |
                 GPIO_CRL_MODE5;
    BSP_ledOff();

    // PA9: USART1 TX, 2 MHz alternate-function push-pull output.
    GPIOA->CRH = (GPIOA->CRH & ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9)) |
                 GPIO_CRH_MODE9 | GPIO_CRH_CNF9_1;
}

static void BSP_usart1Init_(void) {
    // Disable USART1, program the baud-rate divider (72 MHz / 115200),
    // then enable the transmitter and the peripheral.
    USART1->CR1 = 0U;
    USART1->BRR = BSP_CPU_CLOCK_HZ / BSP_UART_BAUD;
    USART1->CR1 = USART_CR1_TE | USART_CR1_UE;
}

void BSP_init(void) {
    BSP_clockInit_();
    BSP_gpioInit_();
    BSP_usart1Init_();

    struct SM_Tracer_Frame {
        void *sto[(SM_TRACER_LEN - 1U) / sizeof(void *) + 1U];
    };
    static struct SM_Tracer_Frame l_tracerPool[16U];
    static void *l_tracerQueue[16U];

    SM_Tracer_ctor(&SM_Tracer_inst,
                   (void *)l_tracerPool, sizeof(l_tracerPool),
                   (unsigned char)sizeof(l_tracerPool[0]),
                   (void *)l_tracerQueue,
                   (unsigned char)(sizeof(l_tracerQueue) / sizeof(l_tracerQueue[0])));
}

//............................................................................
void BSP_ledOn(void) {
    // BRR: writing 1 resets PB5, which turns the active-low LED on.
    GPIOB->BRR = GPIO_BRR_BR5;
    SM_TRACE_BEGIN(10, 0)
    SM_TRACE_END(10)
}

void BSP_ledOff(void) {
    // BSRR: writing 1 sets PB5, which turns the active-low LED off.
    GPIOB->BSRR = GPIO_BSRR_BS5;
    SM_TRACE_BEGIN(11, 0)
    SM_TRACE_END(11)
}

//============================================================================
void SM_Tracer_flushByte_(unsigned char byte_) {
    // Wait for the transmit data register to empty, then load the next byte.
    while ((USART1->SR & USART_SR_TXE) == 0U) {
    }
    USART1->DR = byte_;
}

//============================================================================
void SST_Kernel_onStart(void) {
    // this demo enables no interrupts of its own; the
    // FreeRTOS SysTick is started by the kernel itself
}

void SST_Kernel_onIdle(void) {
    SM_Tracer_idle(&SM_Tracer_inst);
}

//============================================================================
void vApplicationIdleHook(void) {
    SST_Kernel_onIdle();
}

void vApplicationTickHook(void) {
    static uint32_t l_ticks = 0U;
    SST_Woken woken = 0U;

    if (++l_ticks == (configTICK_RATE_HZ / BSP_TICKS_PER_SEC)) {
        l_ticks = 0U;
        SST_TimeEvt_tickFromISR(&woken);
    }

    SST_PORT_YIELD_FROM_ISR_(&woken);
}
