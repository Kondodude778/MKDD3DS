#include "gcn_audio_mixer.h"
#include <string.h>
static int16_t read16(const uint8_t *p) {
    uint16_t v=(uint16_t)((uint16_t)p[0]<<8|p[1]);
    return (int16_t)(v<0x8000 ? (int32_t)v : (int32_t)v-65536);
}
static void put16(uint8_t *p,int32_t v) {
    if (v>32767) v=32767;
    if (v< -32768) v=-32768;
    uint16_t s=(uint16_t)v;p[0]=(uint8_t)(s>>8);p[1]=(uint8_t)s;
}
void mkdd_audio_mixer_init(MkddAudioMixer *m, MkddAi *ai, MkddDtk *dtk, MkddAudioSink sink, void *opaque, uint32_t rate) {
    memset(m,0,sizeof(*m));m->ai=ai;m->dtk=dtk;m->sink=sink;m->opaque=opaque;m->output_rate=rate;m->sample_index=28;
}
int mkdd_audio_mixer_sink(void *opaque,const uint8_t *pcm,size_t frames) {
    MkddAudioMixer *m=opaque;
    if (!m || !m->ai || !m->dtk || !m->sink || !pcm || !frames || !m->output_rate) return 0;
    if (!(m->ai->control&1) || !m->dtk->playing) return m->sink(m->opaque,pcm,frames);
    while (frames>MKDD_MIX_MAX_FRAMES) {
        if (!mkdd_audio_mixer_sink(m,pcm,MKDD_MIX_MAX_FRAMES)) return 0;
        pcm+=MKDD_MIX_MAX_FRAMES*4u;
        frames-=MKDD_MIX_MAX_FRAMES;
    }
    MkddDtk saved=*m->dtk; uint32_t phase=m->phase,index=m->sample_index,generation=m->generation;
    int16_t prior[56];memcpy(prior,m->decoded,sizeof(prior));
    if (m->generation!=m->dtk->generation) { m->generation=m->dtk->generation;m->phase=0;m->sample_index=28; }
    uint32_t source_rate=(m->ai->control&2)?48000:32000;
    /* Constant rate across a buffer. Split whole steps and carry once. */
    const uint32_t step=source_rate/m->output_rate;
    const uint32_t rem=source_rate%m->output_rate;
    int vl=m->ai->volume&255,vr=(m->ai->volume>>8)&255;
    for (size_t i=0;i<frames;i++) {
        while (m->sample_index>=28 && m->dtk->playing) {
            if (!mkdd_dtk_decode(m->dtk,m->decoded)) break;
            m->sample_index-=28;
        }
        int left=read16(pcm+4*i),right=read16(pcm+4*i+2);
        if (m->dtk->playing && m->sample_index<28) {
            left+=m->decoded[2*m->sample_index]*vl/255;
            right+=m->decoded[2*m->sample_index+1]*vr/255;
            m->sample_index+=step;
            if(m->phase>=m->output_rate-rem) {
                m->phase-=m->output_rate-rem;
                ++m->sample_index;
            } else m->phase+=rem;
        }
        put16(m->output+4*i,left);put16(m->output+4*i+2,right);
    }
    if (m->sink(m->opaque,m->output,frames)) return 1;
    *m->dtk=saved;m->phase=phase;m->sample_index=index;m->generation=generation;memcpy(m->decoded,prior,sizeof(prior));return 0;
}
