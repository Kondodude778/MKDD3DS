#pragma once
#include <stdint.h>
#include "recomp.h"
/* Experimental virtual clock; the handler must resume the interrupted guest
   context and may not return normally. */
typedef void (*MkddGuestInterrupt)(CPU *,uint32_t);
typedef void (*MkddGuestClockEvent)(void *,uint64_t);
void mkdd_guest_set_interrupt_handler(MkddGuestInterrupt handler);
void mkdd_guest_clock_schedule(uint64_t due,MkddGuestClockEvent event,void *opaque);
uint64_t mkdd_guest_clock_ticks(void);
void mkdd_guest_clock_reset(void);
void mkdd_guest_irq_set(int pending);
uint32_t mkdd_guest_clock_read_spr(uint32_t spr);
int mkdd_guest_clock_write_spr(uint32_t spr,uint32_t value);
