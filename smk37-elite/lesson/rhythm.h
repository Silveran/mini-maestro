/* Sample-clocked backing and click. No samples or extra melody voices needed. */
enum { BEAT_UNITS=60*FM1_AUDIO_RATE };
static unsigned bass_root, transport_epoch, practice_active;
static uint32_t practice_until;

static void follow_bass(unsigned pitch) {
    /* Use the tonic, subdominant or dominant below the accepted melody note. */
    static const uint8_t bass_degree[12]={0,7,7,0,0,5,7,0,5,5,7,7};
    unsigned tonic=library[song].tonic;
    bass_root=(tonic+bass_degree[(pitch+12-tonic)%12])%12;
}
struct Rhythm {
    unsigned units, beat, epoch, running;
    uint32_t bass_phase, bass_inc, drum_phase, click_phase, noise;
    int bass_gain, drum_gain, click_gain;
};
static struct Rhythm rhythm;

static void mix_rhythm(int32_t *out,int count) {
    struct Rhythm *r=&rhythm;
    unsigned band=(listening || practice_active)?backing:SOLO;
    if(!band && !metronome) {
        r->running=0;
        r->bass_gain=r->drum_gain=r->click_gain=0;
        return;
    }
    if(!r->running || r->epoch!=transport_epoch) {
        r->epoch=transport_epoch;
        r->running=1;
        r->units=BEAT_UNITS;
        r->beat=0;
    }
    if(band==SOLO) r->bass_gain=0;
    if(band!=BAND) r->drum_gain=0;
    if(!metronome) r->click_gain=0;
    unsigned bpm=tempos[song];
    for(int i=0;i<count;i++) {
        if(r->units>=BEAT_UNITS) {
            r->units-=BEAT_UNITS;
            if(band) {
                unsigned fifth=(r->beat&1u)?7:0;
                /* increments[60-LOW] is C4. Shift two octaves down for the bass. */
                r->bass_inc=increments[60-LOW+bass_root+fifth]>>2;
                r->bass_phase=0; r->bass_gain=12000;
            }
            if(band==BAND) { r->drum_phase=0; r->drum_gain=13000; }
            if(metronome) { r->click_phase=0; r->click_gain=14500; }
            ++r->beat;
        }
        r->units+=bpm;
        int mix=out[2*i];
        if(r->bass_gain>0) {
            r->bass_phase+=r->bass_inc;
            mix+=(sine[r->bass_phase>>24]*r->bass_gain)>>5;
            r->bass_gain-=1+(r->bass_gain>>12);
        }
        if(r->drum_gain>0) {
            int wave;
            if(r->beat&1u) {
                r->drum_phase+=5100000u+400u*(unsigned)r->drum_gain;
                wave=sine[r->drum_phase>>24];
            } else {
                r->noise=r->noise*1664525u+1013904223u;
                wave=(int)(r->noise>>21)-1024;
            }
            mix+=(wave*r->drum_gain)>>5;
            r->drum_gain-=1+(r->drum_gain>>10);
        }
        if(r->click_gain>0) {
            r->click_phase+=160696000u;
            mix+=(sine[r->click_phase>>24]*r->click_gain)>>5;
            r->click_gain-=1+(r->click_gain>>7);
        }
        if(mix>FM1_AUDIO_MAX) mix=FM1_AUDIO_MAX;
        if(mix< -FM1_AUDIO_MAX) mix= -FM1_AUDIO_MAX;
        out[2*i]=out[2*i+1]=mix;
    }
}
