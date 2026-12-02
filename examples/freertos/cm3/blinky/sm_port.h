//============================================================================
#ifndef SM_PORT_H_
#define SM_PORT_H_

//============================================================================
#include <stdbool.h>

#include "FreeRTOS.h"
#include "task.h"

#include "sst_helpers.h"

#define SMT_CRITICAL_SECTION_ENTRY() taskENTER_CRITICAL()
#define SMT_CRITICAL_SECTION_EXIT()  taskEXIT_CRITICAL()
#define SM_TRACER_LEN 8

#include "sm_assert.h"
#include "sm_tracer.h"
#include "sm_hsm.h"

#endif // SM_PORT_H_
