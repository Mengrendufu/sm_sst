//============================================================================
// Super-Simple Tasker (SST/C) SST_LOG2 fallback (CLZ_LOG2)
//
// Copyright (C) 2005-2023 Quantum Leaps, <state-machine.com>.
//
// SPDX-License-Identifier: MIT
//
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.
//============================================================================
#ifndef SST_CLZ_H_
#define SST_CLZ_H_

#include <stdint.h>

#include "sst_port.h" // SST_LOG2 and SST_MAX_TASK

// SST_LOG2(bitmask) returns the position (1..SST_MAX_TASK) of the highest set
// bit within the configured SST task priority range, which is also the
// priority of the highest-priority set member. The bits above SST_MAX_TASK
// are ignored, so the argument needs no range check.
//
// A port that can do better (e.g. the CLZ instruction of ARMv7-M+) defines
// SST_LOG2 in its own "sst_port.h". The portable implementation below is only
// the fallback for the ports that do not provide one.
#ifndef SST_LOG2

static inline uint8_t SST_log2_(uint32_t x) {
    // look-up table for log2(0..15)
    static uint8_t const log2LUT[16] = {
        0U, 1U, 2U, 2U, 3U, 3U, 3U, 3U,
        4U, 4U, 4U, 4U, 4U, 4U, 4U, 4U
    };
    uint8_t n = 0U;
    uint32_t tmp;

    // ignore the bits above the configured # of SST task priorities
#if (SST_MAX_TASK <= 8U)
    x &= 0xFFU;
#elif (SST_MAX_TASK <= 16U)
    x &= 0xFFFFU;
#endif

    // NOTE: only the scan steps needed for SST_MAX_TASK are generated
#if (SST_MAX_TASK > 16U)
    tmp = (x >> 16U);
    if (tmp != 0U) { // x > 2^16?
        n += 16U;
        x = tmp;
    }
#endif

#if (SST_MAX_TASK > 8U)
    tmp = (x >> 8U);
    if (tmp != 0U) { // x > 2^8?
        n += 8U;
        x = tmp;
    }
#endif

    tmp = (x >> 4U);
    if (tmp != 0U) { // x > 2^4?
        n += 4U;
        x = tmp;
    }

    // x is guaranteed to be in the 0..15 range for the look-up
    return (uint8_t)(n + log2LUT[x]);
}

#define SST_LOG2(x_) SST_log2_((uint32_t)(x_))

#endif // SST_LOG2

#endif // SST_CLZ_H_
