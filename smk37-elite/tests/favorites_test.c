#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#define FAV_A 0xEE000u
#define FAV_B 0xEF000u
static int flash_ok=1,partial;
static uint8_t storage[8192];
static int st_read(uint32_t a,void *p,unsigned n) {assert(a>=FAV_A && a+n<=FAV_B+4096);memcpy(p,storage+(a-FAV_A),n);return 0;}
static int fl_write(uint32_t a,const uint8_t *p,unsigned n) {
    assert(a==FAV_A||a==FAV_B);if(partial)n=partial;
    for(unsigned i=0;i<n;i++) storage[a-FAV_A+i]&=p[i];
    return partial?-1:0;
}
static int fl_erase4k(uint32_t a,uint32_t *t) {assert(a==FAV_A||a==FAV_B);*t=0;memset(storage+(a-FAV_A),255,4096);return 0;}
#include "../board/src/favorites.c"
int main(void){
    unsigned songs[2]={0x31464d4d,1},temp[2]={0};
    memset(storage,255,sizeof storage);
    assert(maestro_load(0,temp,8)<0 && !maestro_save(0,songs,8));
    assert(maestro_load(0,temp,8)==8 && !memcmp(temp,songs,8));
    songs[1]=3;partial=12;assert(maestro_save(0,songs,8)<0);
    assert(maestro_load(0,temp,8)==8 && temp[1]==1);
    partial=0;assert(!maestro_save(0,songs,8) && maestro_load(0,temp,8)==8 && temp[1]==3);
    memset(storage,255,sizeof storage);storage[49]=0x31;storage[5000]=0x42;
    assert(maestro_save(0,songs,8)<0 && storage[49]==0x31 && storage[5000]==0x42);
    puts("Favorite records: persistent read, write interruption, retry, foreign data preservation passed");
}
