/* SPDX-License-Identifier: GPL-3.0-only */
#include "platform.c"

void setup(void);
void loop(void);
void audio(int32_t *out,int frames);

#include <stddef.h>
size_t strlen(const char *s) { return str_len(s); }
char *strcpy(char *dest,const char *src) {
    char *out=dest;
    do { *out++=*src; } while(*src++);
    return dest;
}
char *strchr(const char *s,int ch) {
    for(;*s && *s!=ch;s++) {}
    return *s==ch?(char *)s:0;
}
uint32_t maestro_lock(void) { return irq_save(); }
void maestro_unlock(uint32_t flags) { irq_restore(flags); }
uint32_t maestro_buttons(uint32_t *released) { return fm1_input_edges(released); }
int32_t maestro_encoder(unsigned id) { return fm1_enc_take(id); }
/* platform_poll already applied the K1 detents to the audio volume. */
int maestro_read_master(unsigned *percent) {
    *percent=((unsigned)smk_master*100u+511u)/1023u;
    int turned=smk_master_turned;
    smk_master_turned=0;
    return turned;
}
void maestro_led(unsigned id,int level) { fm1_led_key(id,level==2); }
static uint8_t velocity[37];
uint64_t maestro_key_snapshot(uint64_t *held) {
    uint32_t flags=irq_save();
    uint64_t down=maestro_key_edges;
    maestro_key_edges=0;
    *held=fm1_in.keys;
    if(down) for(unsigned i=0;i<37;i++) velocity[i]=fm1_in.key_vel[i];
    irq_restore(flags);
    return down;
}
unsigned maestro_velocity(unsigned key) { return key<37?velocity[key]:100; }

const char *maestro_unused_analog(void) {
    static const char *const pads[]={"PAD 1","PAD 2","PAD 3","PAD 4","PAD 5","PAD 6","PAD 7","PAD 8",
        "PAD 9","PAD 10","PAD 11","PAD 12","PAD 13","PAD 14","PAD 15","PAD 16"};
    static const char *const names[]={"FADER 1","FADER 2","FADER 3","FADER 4","PITCH","MOD","PEDAL"};
    static int previous[7],initialized;
    const char *name=0;
    for(int event;(event=smk_pad_take())>=0;) if(event&255) name=pads[(unsigned)event>>8];
    if(fm1_in.frames<300) return name;
    for(unsigned i=0;i<7;i++) {
        int value=i<4?fm1_in.fader[i]:i<6?fm1_in.wheel[i-4]>>3:fm1_in.pedal>>3;
        int delta=value-previous[i];
        if(!initialized || delta>4 || delta< -4) {
            if(initialized) name=names[i];
            previous[i]=value;
        }
    }
    initialized=1;
    return name;
}

/* Keep the previous frame in RAM. A changed eight-row strip is sent in the
   panel's wire byte order. DMA always finishes before that strip is reused. */
void maestro_display(unsigned x,unsigned y,unsigned w,unsigned h,const uint16_t *pixels,unsigned count) {
    static uint16_t previous[240*240] __attribute__((section(".pool")));
    static uint16_t wire[8*240] __attribute__((aligned(4)));
    static int initialized;
    if(x || y || w!=240 || h!=240 || count!=240*240) return;
    for(unsigned row=0;row<240;row+=8) {
        unsigned offset=row*240;
        if(initialized && !memcmp(previous+offset,pixels+offset,sizeof wire)) continue;
        lcd_sync();
        for(unsigned i=0;i<8*240;i++) {
            uint16_t value=pixels[offset+i];
            previous[offset+i]=value;
            wire[i]=(uint16_t)((value>>8)|(value<<8));
        }
        lcd_blit(0,row,240,8,wire);
    }
    lcd_sync();
    initialized=1;
}

#include "favorites.c"
static volatile int audio_ready;
static void app_audio(int32_t *out,uint32_t frames) {
    if(!audio_ready) return;
    audio(out,(int)frames);
    for(unsigned i=0;i<2*frames;i++) out[i] >>= 8; /* lesson Q23 -> platform Q15 */
}
static void app_main(void) {
    smk_pad_events=1;
    setup();
    audio_ready=1;
    for(;;) { platform_poll(); loop(); }
}
