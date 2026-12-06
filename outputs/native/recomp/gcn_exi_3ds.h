#pragma once
#include "gcn_memory_3ds.h"
#include <stdint.h>
typedef struct { uint32_t csr,mar,len,cr,data; } MkddExiChannel;
typedef struct {
    MkddExiChannel channel[3];mkdd_gcn_memory *memory;
    uint8_t sram[64];uint32_t ipl_addr,ipl_pos;int ipl_command;
    uint8_t *card_data;uint32_t card_size,card_addr,card_pos;
    uint8_t card_command,card_status;uint8_t card_program[128];uint32_t card_program_size;
    int card_dirty,card_interrupt_enabled;
    char card_path[128];
    void (*irq)(void *,int);void *opaque;
} MkddExi;
/* EXI IPL/SRAM plus a file-backed 4-Mbit GameCube memory card. */
void mkdd_exi_init(MkddExi *,mkdd_gcn_memory *,void (*)(void *,int),void *);
void mkdd_exi_flush_card(MkddExi *);
int mkdd_exi_read(MkddExi *,uint32_t,uint32_t *);
int mkdd_exi_write(MkddExi *,uint32_t,uint32_t);
