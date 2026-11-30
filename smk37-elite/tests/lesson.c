#define MAESTRO_HOST_TEST 1
/* Exercise the actual Elite lesson with button edges and all 37 physical key bits. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../lesson/main.c"

static uint64_t pressed,keys;
static unsigned buttons,level=100;
static unsigned knob_volume=71;
static int knob_turned;
static int clicks[8];
static int32_t pcm[512];
uint32_t maestro_lock(void) { return 0; }
void maestro_unlock(uint32_t f) { assert(f==0); }
unsigned maestro_velocity(unsigned key) { assert(key<37);return level; }
uint32_t maestro_buttons(uint32_t *r) { (void)r;unsigned n=buttons;buttons=0;return n; }
int32_t maestro_encoder(unsigned id) { assert(id<8);int n=clicks[id];clicks[id]=0;return n; }
int maestro_read_master(unsigned *percent) {
    *percent=knob_volume;
    int moved=knob_turned;knob_turned=0;return moved;
}
uint64_t maestro_key_snapshot(uint64_t *held_keys) { *held_keys=keys;uint64_t n=pressed;pressed=0;return n; }
const char *maestro_unused_analog(void) { return 0; }
void maestro_led(unsigned id,int value) { assert(id<18 && value>=0 && value<=2); }
void maestro_display(unsigned x,unsigned y,unsigned w,unsigned h,const uint16_t *p,unsigned n) {
    assert(p && !x && !y && w==240 && h==240 && n==240*240);
}
/* Two favorites from 0.2, one surviving song and one retired song. */
static const struct FavoriteRecord legacy={FAVORITES_TAG,BIT(6)|BIT(3)};
int maestro_load(unsigned slot,void *dst,unsigned size) {
    assert(slot==0 && size==sizeof legacy);
    memcpy(dst,&legacy,size);
    return (int)size;
}
int maestro_save(unsigned slot,const void *data,unsigned size) { assert(!slot && data && size==8);return 0; }
static void press(unsigned id) { buttons=1u<<id;loop(); }
static void turn(unsigned id,int n) { clicks[id]=n;loop(); }
static void key(unsigned pitch) { keys=pressed=UINT64_C(1)<<(pitch-LOW);loop(); }
static void release(void) { keys=0;loop(); }
static void expected_pixel(unsigned pitch) {
    static const unsigned black[]={0,1,0,1,0,0,1,0,1,0,1,0};
    unsigned whites=0;
    for(unsigned k=0;k<37;k++) {
        unsigned sharp=black[k%12];
        unsigned x=sharp?10+10*whites:14+10*whites;
        unsigned y=sharp?170:187;
        assert(screen[y*240+x]==(pitch==k+LOW?MINT:(sharp?BG:WHITE)));
        whites+=!sharp;
    }
}
static unsigned voice(unsigned owner,unsigned pitch) {
    unsigned found=0;for(unsigned i=0;i<VOICES;i++)
        found+=voices[i].owner==(int)owner && voices[i].increment==increments[pitch-LOW];
    return found;
}
static void expect_text(unsigned x,unsigned y,const char *s,unsigned scale,uint16_t ink) {
    for(;*s;s++,x+=6*scale) {
        assert(x+5*scale<=240);
        for(unsigned row=0;row<7;row++) for(unsigned col=0;col<5;col++) {
            int on=letters[(unsigned char)*s-32][row] & (16u>>col);
            assert(screen[(y+row*scale)*240+x+col*scale]==(on?ink:BG));
        }
    }
}
static void move_volume(unsigned percent) {
    knob_volume=percent;knob_turned=1;loop();
    assert(showing_volume && master_percent==percent && !unused_control_name);
    char text[5];snprintf(text,sizeof text,"%u%%",percent);
    expect_text(229-12*(unsigned)strlen(text),203,text,2,MINT);
    for(unsigned i=0;i<218;i++)
        assert(screen[228*240+11+i]==(i<(218*percent+50)/100?MINT:BAR));
}
static void test_volume(void) {
    expect_text(11,227,"K1 VOL",1,DIM);
    expect_text(53,227,"71%",1,WHITE);
    assert(letters['%'-32][0] && letters['%'-32][6]);
    turn(FM1_ENC_KNOB2,1);
    assert(unused_control_name && !showing_volume);
    frames=UINT32_MAX-1000;
    move_volume(0);expect_text(11,203,"VOLUME G",2,WHITE);
    expected_pixel(60);
    move_volume(50);
    press(FM1_BTN_GLO);expect_text(11,203,"MASTER VOLUME",2,WHITE);
    press(FM1_BTN_GLO);
    move_volume(100);
    frames+=2*FM1_AUDIO_RATE-1;loop();assert(showing_volume);
    move_volume(100);
    frames+=2*FM1_AUDIO_RATE-1;loop();assert(showing_volume);
    frames++;loop();assert(!showing_volume);
    expect_text(53,227,"100%",1,WHITE);
    press(FM1_BTN_SCL);move_volume(45);assert(showing_mode_guide);
    frames+=2*FM1_AUDIO_RATE;loop();assert(showing_mode_guide && !showing_volume);
    press(FM1_BTN_PLAY);assert(listening==WHOLE_SONG);
    uint32_t next=due;
    move_volume(71);assert(listening==WHOLE_SONG && due==next && demo_step==1);
    turn(FM1_ENC_KNOB2,1);assert(!showing_volume && unused_control_name);
    press(FM1_BTN_PLAY);
    while(mode!=HINT) press(FM1_BTN_SCL);
    press(FM1_BTN_REC);assert(lit_pitch==60 && !showing_mode_guide);
}
int main(void) {
    setup();loop();assert(showing_splash && !dirty);frames=44100;loop();
    assert(!showing_splash && mode==HINT && lit_pitch==60);
    assert(language==ENGLISH);
    expect_text(8,5,"ARE YOU",2,WHITE);
    expect_text(8,25,"SLEEPING?",2,WHITE);
    expect_text(11,67,"FIREFLIES",2,MINT);
    press(FM1_BTN_GLO);
    assert(language==FRENCH && song==0 && mode==HINT);
    expect_text(11,67,"LUCIOLES",2,MINT);
    expected_pixel(60);
    key(84);audio(pcm,256);assert(missed_note==84 && !step && !order);
    for(unsigned i=0;i<512;i++)assert(pcm[i]==0);
    release();key(60);assert(step==1 && lit_pitch==62 && voice(12,60));release();
    press(FM1_BTN_SCL);assert(showing_mode_guide && mode==FAKE);
    key(84);assert(voice(36,60) && step==1 && !showing_mode_guide);release();
    press(FM1_BTN_SCL);
    for(unsigned pitch=48;pitch<=84;pitch++) {
        key(pitch);assert(voice(pitch-48,pitch)==1);
        release();assert(!voice(pitch-48,pitch));
    }
    press(FM1_BTN_SCL);key(84);assert(mode==WAIT && voice(36,84) && !step && missed_note==84);release();
    static const unsigned counts[]={32,44,62,582,36,77,42,67,51,54,64,76,41,47,39,868};
    static const unsigned favorite_ids[]={0,1,2,6,10,11,12,13,14,15,16,17,18,19,20,21};
    const unsigned song_count=sizeof library/sizeof library[0];
    assert(song_count==sizeof counts/sizeof counts[0]);
    assert(song_count==sizeof favorite_ids/sizeof favorite_ids[0]);
    assert(favorites==legacy.songs && letters['!'-32][6]);
    for(unsigned s=0;s<song_count;s++) {
        assert(song==s);
        const struct Song *entry=&library[s];
        assert(entry->favorite_id==favorite_ids[s]);
        assert(!!(favorites & BIT(entry->favorite_id))==(s==3));
        assert(entry->difficulty>=1 && entry->difficulty<=FINAL_BOSS_LEVEL && entry->tonic<12);
        assert(entry->ticks_per_beat && entry->bpm>=MIN_BPM && entry->bpm<=MAX_BPM);
        if(s==15) {
            assert(entry->difficulty==FINAL_BOSS_LEVEL && entry->bpm==120 && entry->ticks_per_beat==4);
            assert(entry->count==31 && entry->tonic==4 && entry->phrases[0].notes[0].pitch==83);
            unsigned total_ticks=0;
            for(unsigned ph=0;ph<entry->count;ph++)
                for(unsigned n=0;n<entry->phrases[ph].count;n++) total_ticks+=entry->phrases[ph].notes[n].ticks;
            assert(total_ticks==113*8);
            expect_text(177,28,"BOSS FINAL",1,WHITE);
            for(unsigned i=0;i<4;i++) assert(screen[9*240+181+15*i]==AMBER);
            press(FM1_BTN_GLO);expect_text(177,28,"FINAL BOSS",1,WHITE);press(FM1_BTN_GLO);
            turn(FM1_ENC_KNOB1,-200);assert(tempos[s]==30);
            turn(FM1_ENC_KNOB1,90);assert(tempos[s]==120);
            press(FM1_BTN_SAVE);assert(favorites==(legacy.songs|BIT(21)));
            press(FM1_BTN_SAVE);assert(favorites==legacy.songs);
        }
        for(unsigned l=0;l<LANGUAGE_COUNT;l++) {
            unsigned cols=0,rows=1;
            for(const unsigned char *p=(const unsigned char *)entry->title[l];*p;p++) {
                if(*p=='\n') { assert(cols && cols<=14); cols=0; rows++; }
                else if((*p & 0xc0)!=0x80) { cols++; }
            }
            assert(cols && cols<=14 && rows<=2);
        }
        for(unsigned m=0;m<4;m++) {
            while(mode!=m)press(FM1_BTN_SCL);
            while(phrase)press(FM1_BTN_SEQ);
            press(FM1_BTN_REC);
            if(m!=FREE) {
                unsigned hits=0;
                while(!done) {
                    unsigned target=part()->notes[step].pitch;
                    if(m==HINT) {assert(lit_pitch==target);expected_pixel(target);}
                    key(m==FAKE?84:target);release();assert(++hits<1000);
                }
                assert(hits==counts[s]);
            }
            press(FM1_BTN_PLAY);
            const struct Song *t=&library[s];
            for(unsigned pass=0;pass<2;pass++) for(unsigned ph=0;ph<t->count;ph++) {
                const struct Phrase *p=&t->phrases[ph];
                for(unsigned n=0;n<p->count;n++){
                    assert(p->notes[n].ticks>0 && (p->notes[n].pitch==REST ||
                           (p->notes[n].pitch>=LOW && p->notes[n].pitch<LOW+FM1_NOTE_KEYS)));
                    assert(listening==WHOLE_SONG && demo_phrase==ph && demo_step==n+1);
                    assert(lit_pitch==p->notes[n].pitch);
                    if(demo_gate){frames=due;loop();assert(lit_pitch==REST);}
                    frames=due;loop();
                }
            }
            press(FM1_BTN_PLAY);
        }
        turn(FM1_ENC_SELECT,1);
    }
    assert(song==0);
    for(unsigned l=0;l<2;l++) {
        const struct Captions *ui=&captions[language];
        for(unsigned m=0;m<4;m++){
            unsigned cols=0,rows=1;
            for(const unsigned char *p=(const unsigned char *)ui->mode_guide[m];*p;p++){
                if(*p=='\n'){assert(cols<=18);cols=0;rows++;}
                else if((*p&0xc0)!=0x80)cols++;
            }
            assert(cols<=18 && rows<=8);
        }
        press(FM1_BTN_GLO);
    }
    press(FM1_BTN_SAVE);assert(favorites==(legacy.songs|BIT(0)) && !save_failed);
    press(FM1_BTN_FX);turn(FM1_ENC_PRESETS,2);turn(FM1_ENC_ALGORITHM,2);turn(FM1_ENC_KNOB1,11);
    assert(metronome && timbre==MARIMBA && backing==BAND && tempos[0]==97);
    turn(FM1_ENC_KNOB2,1);assert(!strcmp(unused_control_name,"K6"));
    while(mode!=HINT)press(FM1_BTN_SCL);
    press(FM1_BTN_REC);
    test_volume();
    puts("37 keys, 16 songs x 4 modes, playback loops, keyboard, volume readout, bar, timer and both languages passed");
}
