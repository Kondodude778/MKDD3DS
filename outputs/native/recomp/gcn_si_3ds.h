#pragma once
#include <stdint.h>
typedef struct {
    uint32_t output[4],poll,csr,status,exilk;uint8_t buffer[128];
    uint16_t buttons;uint8_t stick_x,stick_y,c_x,c_y,trig_l,trig_r;int connected;
    void (*irq)(void *,int);void *opaque;
} MkddSi;
void mkdd_si_init(MkddSi *,void (*)(void *,int),void *);
int mkdd_si_read(MkddSi *,uint32_t,uint32_t *);
int mkdd_si_write(MkddSi *,uint32_t,uint32_t);
void mkdd_si_poll(MkddSi *);
