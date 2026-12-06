#include "gcn_exi_3ds.h"
#include "gcn_boot_log.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

enum { CARD_BYTES=0x80000,CARD_SECTOR=0x2000 };
enum { CARD_ID=0x00,CARD_READ=0x52,CARD_INT=0x81,CARD_STATUS=0x83,CARD_READ_ID=0x85,CARD_WAKE=0x87,CARD_SLEEP=0x88,CARD_CLEAR=0x89,CARD_ERASE=0xf1,CARD_PROGRAM=0xf2,CARD_CHIP_ERASE=0xf4 };
enum { CARD_UNLOCKED=0x40,CARD_SLEEPING=0x20,CARD_ERASE_ERR=0x10,CARD_PROGRAM_ERR=0x08,CARD_READY=1 };
static uint8_t card_image[CARD_BYTES];
static void put16be(uint8_t *p,uint16_t v) { p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v; }
static void card_checksum(const uint8_t *p,size_t n,uint16_t *sum,uint16_t *inverse) {
    uint32_t s=0,inv=0;for(size_t i=0;i+1<n;i+=2){uint16_t w=(uint16_t)((p[i]<<8)|p[i+1]);s+=w;inv+=(uint16_t)~w;}
    *sum=(uint16_t)s;*inverse=(uint16_t)inv;if(*sum==0xffff)*sum=0;if(*inverse==0xffff)*inverse=0;
}
static void card_format(uint8_t *d) {
    const size_t block=0x2000;uint16_t s,inv;memset(d,0xff,CARD_BYTES);memset(d,0,0x26);
    put16be(d+0x20,0);put16be(d+0x22,4);put16be(d+0x24,0);
    uint64_t t=(uint64_t)(time(NULL)-946684800)*40500000ull;if(!t)t=1;uint64_t r=t;
    for(unsigned i=0;i<12;i++){r=(r*1103515245ull+12345ull)>>16;d[i]=(uint8_t)r;r=((r*1103515245ull+12345ull)>>16)&0x7fff;}
    for(unsigned i=0;i<8;i++)d[12+i]=(uint8_t)(t>>(56-8*i));
    memset(d+20,0,12);
    card_checksum(d,0x1fc,&s,&inv);put16be(d+0x1fc,s);put16be(d+0x1fe,inv);
    for(unsigned k=0;k<2;k++){uint8_t *p=d+block*(1+k);memset(p,0xff,block);put16be(p+0x1ffa,(uint16_t)k);card_checksum(p,0x1ffc,&s,&inv);put16be(p+0x1ffc,s);put16be(p+0x1ffe,inv);}
    for(unsigned k=0;k<2;k++){uint8_t *p=d+block*(3+k);memset(p,0,block);put16be(p+4,(uint16_t)k);put16be(p+6,(uint16_t)(CARD_BYTES/block-5));put16be(p+8,4);card_checksum(p+4,block-4,&s,&inv);put16be(p,s);put16be(p+2,inv);}
}
static int card_save(MkddExi *e) {
    if(!e->card_data||!e->card_dirty)return 1;
    char temp[160];snprintf(temp,sizeof temp,"%s.tmp",e->card_path);
    FILE *f=fopen(temp,"wb");if(!f)return 0;
    size_t n=fwrite(e->card_data,1,e->card_size,f);int ok=n==e->card_size&&fflush(f)==0;if(fclose(f)!=0)ok=0;
    if (ok && rename(temp,e->card_path)!=0) {
        /* SD devoptab need not report EEXIST for an occupied destination. */
        char backup[160];
        snprintf(backup,sizeof backup,"%s.bak",e->card_path);
        struct stat existing;
        ok=stat(e->card_path,&existing)==0;
        if (ok) {
            if (remove(backup)!=0 && errno!=ENOENT) ok=0;
            if (ok && rename(e->card_path,backup)!=0) ok=0;
            if (ok && rename(temp,e->card_path)!=0) {
                (void)rename(backup,e->card_path);
                ok=0;
            }
        }
    }
    if(ok)e->card_dirty=0;
    return ok;
}
static void card_init(MkddExi *e) {
    e->card_data=card_image;e->card_size=CARD_BYTES;e->card_status=CARD_UNLOCKED|CARD_READY;e->card_interrupt_enabled=1;
    snprintf(e->card_path,sizeof e->card_path,"sdmc:/3ds/mkdd/saves/memcard_a.raw");
    (void)mkdir("sdmc:/3ds",0777);(void)mkdir("sdmc:/3ds/mkdd",0777);(void)mkdir("sdmc:/3ds/mkdd/saves",0777);
    char temp[160];snprintf(temp,sizeof temp,"%s.tmp",e->card_path);
    FILE *f=fopen(e->card_path,"rb");size_t n=f?fread(e->card_data,1,e->card_size,f):0;if(f)fclose(f);
    if(n!=e->card_size){f=fopen(temp,"rb");n=f?fread(e->card_data,1,e->card_size,f):0;if(f)fclose(f);if(n==e->card_size)(void)rename(temp,e->card_path);}
    if(n!=e->card_size){
        struct stat st;int base_exists=stat(e->card_path,&st)==0;int temp_exists=stat(temp,&st)==0;
        if(base_exists||temp_exists){mkdd_boot_log("Invalid or unreadable GameCube memory-card file; preserving it and disabling saves");e->card_data=NULL;return;}
        card_format(e->card_data);e->card_dirty=1;
        if(!card_save(e)){mkdd_boot_log("Could not create SD memory card at sdmc:/3ds/mkdd/saves/memcard_a.raw; saves unavailable");e->card_data=NULL;}
    } else mkdd_boot_log("Loaded GameCube memory card: sdmc:/3ds/mkdd/saves/memcard_a.raw");
}
static void card_select(MkddExi *e) { e->card_pos=0;e->card_command=0;e->card_addr=0;e->card_program_size=0; }
static int card_deselect(MkddExi *e) {
    int irq=0;
    if(e->card_command==CARD_ERASE&&e->card_pos>=3){uint32_t a=e->card_addr&~(CARD_SECTOR-1u)&(e->card_size-1u);memset(e->card_data+a,0xff,CARD_SECTOR);e->card_dirty=1;irq=1;}
    else if(e->card_command==CARD_PROGRAM&&e->card_pos>=5&&e->card_program_size){uint32_t a=e->card_addr&(e->card_size-1u);for(uint32_t i=0;i<e->card_program_size;i++)e->card_data[(a&~127u)|((a+i)&127u)]=e->card_program[i];e->card_dirty=1;irq=1;}
    else if(e->card_command==CARD_CHIP_ERASE){memset(e->card_data,0xff,e->card_size);e->card_dirty=1;irq=1;}
    if (irq && !card_save(e)) {
        /* Complete the command with an error so the guest CARD library can
           report it instead of waiting indefinitely for an EXI interrupt. */
        e->card_status |= e->card_command == CARD_PROGRAM
            ? CARD_PROGRAM_ERR : CARD_ERASE_ERR;
        mkdd_boot_log("Could not write GameCube save data to SD card");
    }
    card_select(e);
    return irq && e->card_interrupt_enabled;
}
static uint8_t card_exchange(MkddExi *e,uint8_t in,int reading) {
    uint8_t out=0xff;if(!e->card_pos){e->card_command=in;if(in==CARD_CLEAR)e->card_status&=(uint8_t)~(CARD_ERASE_ERR|CARD_PROGRAM_ERR);if(in==CARD_WAKE)e->card_status&=(uint8_t)~CARD_SLEEPING;if(in==CARD_SLEEP)e->card_status|=CARD_SLEEPING;e->card_pos++;return out;}
    switch(e->card_command){
    case CARD_ID:if(e->card_pos>=2)out=(uint8_t)(4u>>(24-8*((e->card_pos-2)&3)));break;
    case CARD_STATUS:out=e->card_status;break;
    case CARD_READ_ID:out=e->card_pos==1?0xc2:e->card_pos==2?0x21:0;break;
    case CARD_INT:if(e->card_pos==1)e->card_interrupt_enabled=in&1;break;
    case CARD_READ:if(e->card_pos<=4){if(e->card_pos==1)e->card_addr=(uint32_t)(in&3)<<17;else if(e->card_pos==2)e->card_addr|=(uint32_t)in<<9;else if(e->card_pos==3)e->card_addr|=(uint32_t)(in&3)<<7;else e->card_addr|=in&127;}else if(reading){out=e->card_data[e->card_addr&(e->card_size-1u)];e->card_addr++;}break;
    case CARD_ERASE:if(e->card_pos==1)e->card_addr=(uint32_t)(in&3)<<17;if(e->card_pos==2)e->card_addr|=(uint32_t)in<<9;break;
    case CARD_PROGRAM:if(e->card_pos<=4){if(e->card_pos==1)e->card_addr=(uint32_t)(in&3)<<17;else if(e->card_pos==2)e->card_addr|=(uint32_t)in<<9;else if(e->card_pos==3)e->card_addr|=(uint32_t)(in&3)<<7;else e->card_addr|=in&127;}else if(e->card_program_size<128)e->card_program[e->card_program_size++]=in;break;
    default:break;}
    e->card_pos++;return out;
}
static void update(MkddExi *e) {
    int pending=0;for (unsigned i=0;i<3;i++) { uint32_t c=e->channel[i].csr;
        if (((c&3)==3)||((c&12)==12)||((c&0xc00)==0xc00)) pending=1; }
    if (e->irq) e->irq(e->opaque,pending);
}
void mkdd_exi_init(MkddExi *e,mkdd_gcn_memory *memory,void (*irq)(void *,int),void *opaque) {
    memset(e,0,sizeof(*e));e->memory=memory;e->irq=irq;e->opaque=opaque;
    e->sram[0x13]=0x2c;e->sram[0x3a]=e->sram[0x3b]=0xff;
    uint16_t sum=0,inv=0;for (unsigned i=0xc;i<0x14;i+=2) {
        uint16_t v=(uint16_t)((unsigned)e->sram[i]<<8|e->sram[i+1]);sum+=v;inv+=(uint16_t)~v;
    }
    e->sram[0]=sum>>8;e->sram[1]=sum;e->sram[2]=inv>>8;e->sram[3]=inv;
    card_init(e);
}
void mkdd_exi_flush_card(MkddExi *e) { if(e)(void)card_save(e); }
static unsigned selected(uint32_t csr) { unsigned cs=(csr>>7)&7;return cs&1?0:cs&2?1:cs&4?2:3; }
static uint8_t exchange(MkddExi *e,unsigned ch,unsigned dev,uint8_t in,int reading) {
    if(ch==0&&dev==0&&e->card_data)return card_exchange(e,in,reading);
    if (ch!=0 || dev!=1) return 0xff;
    if (!e->ipl_command) { e->ipl_addr=(e->ipl_addr<<8)|in;if (++e->ipl_pos==4) { e->ipl_command=1;e->ipl_pos=0; }return 0; }
    uint32_t addr=e->ipl_addr&0x7fffffffu;int write=!!(e->ipl_addr&0x80000000u);uint8_t out=0;
    if ((addr&0x7fffff00u)==0x20000100u) {
        uint32_t offset=((addr-0x20000100u)>>6)+e->ipl_pos;
        if (offset<64) { if (write) e->sram[offset]=in;else out=e->sram[offset]; }
    } else if ((addr&0x7fffff00u)==0x20000000u && !write && e->ipl_pos<4) {
        time_t now=time(NULL);uint32_t rtc=now>946684800?(uint32_t)(now-946684800):0;
        out=(uint8_t)(rtc>>(24-8*e->ipl_pos));
    }
    e->ipl_pos++;return out;
}
int mkdd_exi_read(MkddExi *e,uint32_t off,uint32_t *value) {
    if (!e || !value || (off&3) || off>=0x3c) return 0;
    MkddExiChannel *c=&e->channel[off/0x14];
    switch (off%0x14) { case 0:*value=(c->csr&~0x1000u)|((off/0x14==0&&e->card_data)?0x1000u:0);return 1;case 4:*value=c->mar;return 1;
    case 8:*value=c->len;return 1;case 12:*value=c->cr;return 1;case 16:*value=c->data;return 1;default:return 0; }
}
int mkdd_exi_write(MkddExi *e,uint32_t off,uint32_t value) {
    if (!e || (off&3) || off>=0x3c) return 0;
    unsigned ch=off/0x14;MkddExiChannel *c=&e->channel[ch];
    switch (off%0x14) {
    case 0: {
        unsigned old=selected(c->csr);uint32_t keep=c->csr&(0x2|0x8|0x800|0x2000);
        keep&=~(value&(0x2|0x8|0x800));c->csr=(value&~(0x2u|0x8u|0x800u|0x1000u))|keep;
        unsigned now=selected(c->csr);
        if (ch==0 && old!=now) {
            if(old==0&&e->card_data&&card_deselect(e))c->csr|=2;
            if(now==0&&e->card_data)card_select(e);
            e->ipl_addr=e->ipl_pos=0;e->ipl_command=0;
        }
        update(e);return 1;
    }
    case 4:c->mar=value&0x03ffffe0;return 1;case 8:c->len=value&0x03ffffe0;return 1;
    case 16:c->data=value;return 1;
    case 12: {
        c->cr=value&0x3f;if (!(value&1)) return 1;
        unsigned dev=selected(c->csr),rw=(c->cr>>2)&3;
        if (c->cr&2) {
            uint8_t *p=c->len?mkdd_gcn_memory_resolve(e->memory,c->mar,c->len):NULL;
            if (c->len && !p) return 0;
            for (uint32_t i=0;i<c->len;i++) { uint8_t out=exchange(e,ch,dev,rw==1?p[i]:0,rw!=1);if (rw==0) p[i]=out; }
            c->mar+=c->len;c->len=0;
        } else {
            unsigned n=((c->cr>>4)&3)+1;uint32_t result=0;
            for (unsigned i=0;i<n;i++) { uint8_t in=rw?(uint8_t)(c->data>>(24-8*i)):0;result|=(uint32_t)exchange(e,ch,dev,in,rw!=1)<<(24-8*i); }
            if (rw!=1) c->data=result;
        }
        c->cr&=~1u;c->csr|=8;update(e);return 1;
    }
    default:return 0;
    }
}
