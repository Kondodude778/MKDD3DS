// The BAA itself is released after init. Only SE00 offsets and the parsed
// track events survive. No game heap allocations during a button press.
struct CueNote {
    unsigned id,tick,gate,velocity,volume,offset,bytes,count,loop,end,rate,target,gain,attack,hold,decay,sustain,release;
};
static constexpr CueNote cueNotes[]={
#include "cue_notes.inc"
};
static s16 cueWave[89728],cueMix[204000];
extern "C" void ddPlayCue(const s16 *,unsigned,unsigned);
static unsigned renderCue(unsigned id,const Set &set){
    unsigned count=0,previous=~0u;
    for(auto &note:cueNotes){
        if(note.id!=id)continue;
        if(!note.count||note.count>89728||note.offset>set.bytes||note.bytes>set.bytes-note.offset||
           ((note.count+15)/16)*9>note.bytes||note.end>note.count||
           (note.end&&note.loop>=note.end))return 0;
        if(note.offset!=previous){
            decodeJas(cueWave,note.count,set.data+note.offset);
            previous=note.offset;
        }
        // JASTrack's initial tempo and timebase are 120 and 48.
        unsigned first=note.tick*32000/96,last=(note.tick+note.gate)*32000/96;
        if(last>204000||first>=last)return 0;
        if(last>count){
            __builtin_memset(cueMix+count,0,(last-count)*sizeof(s16));
            count=last;
        }
        // JASTrack::gateOn sweeps in semitones from the previous key.
        // Evaluate the exponential only once per note. The channel envelope
        // runs in 80-sample DSP updates with a 48000/DAC time increment.
        unsigned phase=0,step=note.rate;
        float pitch=float(step);
        float ratio=note.target==note.rate?1.f:
            __builtin_powf(float(note.target)/pitch,80.f/(last-first));
        float velocity=note.velocity/127.f;
        float volume=velocity*velocity*(note.volume/127.f)*(note.gain/4096.f);
        int gain=0;
        for(unsigned j=first;j<last;j++){
            if((j-first)%80==0){
                float time=((j-first)/80+1)*1.5f;
                float sustain=note.sustain/32768.f;
                float env=1.f;
                if(time<note.attack)env=time/note.attack;
                else if(time>=note.attack+note.hold){
                    float age=time-note.attack-note.hold;
                    env=age<note.decay?1.f+(sustain-1.f)*age/note.decay:sustain;
                }
                gain=int(volume*env*16384.f);
                step=unsigned(pitch+.5f);
                pitch*=ratio;
            }
            unsigned ix=phase/32000;
            while(note.end&&ix>=note.end){
                phase-=(note.end-note.loop)*32000;
                ix=phase/32000;
            }
            if(ix>=note.count)break;
            int value=int(cueWave[ix])*gain/16384;
            if(last-j<64 && !(id==0x4008b && note.end) && id!=0x20066)value=value*int(last-j)/64;
            value+=cueMix[j];
            cueMix[j]=value>32767?32767:value< -32768?-32768:value;
            phase+=step;
        }
    }
    return count;
}
