#pragma once
#include <stdint.h>
typedef struct {
    uint16_t regs[32],control,token;
    void (*irq)(void *,int token,int finish);void *opaque;
} MkddPe;
void mkdd_pe_init(MkddPe *,void (*)(void *,int,int),void *);
int mkdd_pe_read16(MkddPe *,uint32_t,uint16_t *);
int mkdd_pe_write16(MkddPe *,uint32_t,uint16_t);
/* Signal only when the relevant GPU work has actually completed. */
void mkdd_pe_signal_token(MkddPe *,uint16_t,int);
void mkdd_pe_signal_finish(MkddPe *);
