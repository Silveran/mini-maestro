/* SPDX-License-Identifier: GPL-3.0-only */
/* Two records with a generation number. An erased or previously owned sector
   may receive a new record. Foreign data is never erased. The previous
   committed copy stays readable through an interrupted write. */
struct StoredFavorites { uint32_t magic,version,serial,data[2],check; };
enum { FILE_MAGIC=0x464D4D53, FILE_VERSION=1 };
static uint32_t fav_check(const struct StoredFavorites *r) {
    uint32_t crc=~0u;
    const uint8_t *p=(const uint8_t *)r;
    for(unsigned i=0;i<sizeof(*r)-4;i++) {
        crc^=p[i];
        for(unsigned b=0;b<8;b++) crc=(crc>>1)^(0xEDB88320u & (0u-(crc&1u)));
    }
    return ~crc;
}
static int owned(const struct StoredFavorites *r) {
    return r->magic==FILE_MAGIC && r->version==FILE_VERSION;
}
static int newest(const struct StoredFavorites r[2]) {
    int a=owned(&r[0]) && r[0].check==fav_check(&r[0]);
    int b=owned(&r[1]) && r[1].check==fav_check(&r[1]);
    if(!a) return b?1:-1;
    return b && (int32_t)(r[1].serial-r[0].serial)>0?1:0;
}
static int fav_read(struct StoredFavorites r[2]) {
    return flash_ok && !st_read(FAV_A,&r[0],sizeof r[0]) && !st_read(FAV_B,&r[1],sizeof r[1]);
}
static int sector_blank(uint32_t addr) {
    uint8_t chunk[64];
    for(unsigned i=0;i<4096;i+=sizeof chunk) {
        if(st_read(addr+i,chunk,sizeof chunk)) return 0;
        for(unsigned j=0;j<sizeof chunk;j++) if(chunk[j]!=0xff) return 0;
    }
    return 1;
}
int maestro_load(unsigned slot,void *data,unsigned size) {
    struct StoredFavorites r[2];
    if(slot || size!=sizeof r[0].data || !fav_read(r)) return -1;
    int id=newest(r);
    if(id<0) return -1;
    memcpy(data,r[id].data,size);
    return (int)size;
}
int maestro_save(unsigned slot,const void *data,unsigned size) {
    struct StoredFavorites r[2],next={.magic=FILE_MAGIC,.version=FILE_VERSION},verify;
    if(slot || size!=sizeof next.data || !fav_read(r)) return -1;
    int old=newest(r);
    next.serial=old<0?1:r[old].serial+1;
    memcpy(next.data,data,size);next.check=fav_check(&next);
    for(int i=0;i<2;i++) {
        if(i==old) continue;
        uint32_t addr=i?FAV_B:FAV_A,took;
        if(owned(&r[i])) { if(fl_erase4k(addr,&took)) return -1; }
        else if(!sector_blank(addr)) continue;
        if(fl_write(addr,(const uint8_t *)&next,sizeof next) || st_read(addr,&verify,sizeof verify)) return -1;
        return memcmp(&next,&verify,sizeof next)?-1:0;
    }
    return -1;
}
