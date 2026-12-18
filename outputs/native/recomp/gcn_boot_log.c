#include "gcn_boot_log.h"
#include <3ds.h>
#include <stdio.h>
static const char *path="sdmc:/3ds/mkdd/boot.log";
static LightLock log_lock;
static bool log_lock_ready;
void mkdd_log_startup_scene(uint32_t address,uint32_t argument) {
    static unsigned samples;
    static uint32_t last_scene;
    if(__atomic_exchange_n(&last_scene,address,__ATOMIC_RELAXED)==address)return;
    if (__atomic_fetch_add(&samples,1,__ATOMIC_RELAXED)>=32) return;
    const char *scene;
    switch (address) {
    case 0x80140DD0u: scene="PrintDvdError init"; break;
    case 0x801D2290u: scene="ErrorViewApp call"; break;
    case 0x801CF914u: scene="LogoApp call"; break;
    case 0x801CFFF8u: scene="LogoApp movie player"; break;
    default: scene="SceneTitle draw"; break;
    }
    char line[96];
    snprintf(line,sizeof line,"Guest startup scene: %s r3=%08lX",scene,(unsigned long)argument);
    mkdd_boot_log(line);
}
void mkdd_boot_log_reset(void) {
    LightLock_Init(&log_lock);log_lock_ready=true;LightLock_Lock(&log_lock);
    FILE *f=fopen(path,"w");if (f) { fputs("Experimental runtime startup\n",f);fclose(f); }
    LightLock_Unlock(&log_lock);
}
void mkdd_boot_log(const char *message) {
    if (!message) return;
    if (!log_lock_ready) { FILE *f=fopen(path,"a");if (f) { fprintf(f,"%s\n",message);fclose(f); }return; }
    LightLock_Lock(&log_lock);
    FILE *f=fopen(path,"a");if (f) { fprintf(f,"%s\n",message);fclose(f); }
    LightLock_Unlock(&log_lock);
}
