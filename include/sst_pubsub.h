//============================================================================
// Super-Simple Tasker (SST/C) publish-subscribe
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
#ifndef SST_PUBSUB_H_
#define SST_PUBSUB_H_

#include <stdint.h>

#include "sst_evt.h"
#include "sst_task.h"

typedef uint32_t SST_SubscrSet;

void SST_PubSub_init(SST_SubscrSet * const subscrSto, 
                     SST_Signal const maxPubSig);
void SST_PubSub_subscribe(SST_Task const * const me, SST_Signal const sig);
void SST_PubSub_unsubscribe(SST_Task const * const me, SST_Signal const sig);
void SST_PubSub_publish(SST_Evt const * const e);

#if (USE_ISR_API == 1)
void SST_PubSub_publishFromISR(SST_Evt const * const e,
                               SST_Woken * const pxWoken);
#endif // (USE_ISR_API == 1)

#endif // SST_PUBSUB_H_
