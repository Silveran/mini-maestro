/* Mini Maestro board interface. Button numbers follow the SMK matrix. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef MAESTRO_HOST_TEST
#define MAESTRO_POOL
#else
#define MAESTRO_POOL __attribute__((section(".pool")))
#endif
enum { FM1_BTN_OCT_DOWN=4, FM1_BTN_OCT_UP, FM1_BTN_ARP, FM1_BTN_LFO, FM1_BTN_SCL,
       FM1_BTN_ENV, FM1_BTN_GLO, FM1_BTN_SAVE, FM1_BTN_HOME, FM1_BTN_EDIT,
       FM1_BTN_FX, FM1_BTN_SEQ, FM1_BTN_PLAY, FM1_BTN_REC };
enum { FM1_ENC_SELECT=1, FM1_ENC_ALGORITHM, FM1_ENC_PRESETS,
       FM1_ENC_KNOB1, FM1_ENC_KNOB2, FM1_ENC_KNOB3, FM1_ENC_KNOB4 };
enum { FM1_AUDIO_RATE=44100, FM1_AUDIO_MAX=8388607, FM1_NOTE_KEYS=37 };
enum { FM1_LED_OFF, FM1_LED_MID, FM1_LED_ON };
uint64_t maestro_key_snapshot(uint64_t *held);
unsigned maestro_velocity(unsigned key);
uint32_t maestro_lock(void);
void maestro_unlock(uint32_t flags);
uint32_t maestro_buttons(uint32_t *released);
int32_t maestro_encoder(unsigned encoder);
int maestro_read_master(unsigned *percent);
void maestro_led(unsigned id,int level);
void maestro_display(unsigned x,unsigned y,unsigned w,unsigned h,const uint16_t *pixels,unsigned count);
int maestro_load(unsigned slot,void *data,unsigned size);
int maestro_save(unsigned slot,const void *data,unsigned size);
const char *maestro_unused_analog(void);
#define fm1_input_edges maestro_buttons
#define fm1_enc_take maestro_encoder
#define fm1_led_level maestro_led
#define fm1_lcd_blit maestro_display
#define fm1_store_load maestro_load
#define fm1_store_save maestro_save
size_t strlen(const char *s);
char *strcpy(char *dest,const char *src);
char *strchr(const char *s,int ch);
