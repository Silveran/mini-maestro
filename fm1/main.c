/* Mini Maestro, a melody trainer for the M-VAVE FM-1 and FM-1 Studio. */
#include "fm1.h"
#include <string.h>
#include "sound_table.h"
#include "letters.h"

#define BIT(n) (1u << (n))
enum { FREE, WAIT, HINT, FAKE, MODE_COUNT };
enum { PIANO, MUSIC_BOX, MARIMBA, SYNTH, SOUND_COUNT };
enum { SOLO, BASS, BAND, BACKING_COUNT };
#include "language.h"
enum { SILENT, ONE_PHRASE, WHOLE_SONG };
enum { LOW=53, VOICES=6, DEMO_ID=27, REST=255 };
enum { BG=0x0906, WHITE=0xff9b, MINT=0x6f37, DIM=0xa596, AMBER=0xfce8, BAR=0x21ca };
struct Beat { uint8_t pitch, ticks; };
struct Phrase { const struct Beat *notes; unsigned count; enum Section section; };
struct Song { const char *title[LANGUAGE_COUNT]; const struct Phrase *phrases; unsigned count, bpm, ticks_per_beat, difficulty, tonic, favorite_id; };
#define SECTION(a,name) {a, sizeof(a)/sizeof((a)[0]), name}
#define PHRASE(a) SECTION(a,SECTION_NONE)
static const struct Beat j1[]={{60,2},{62,2},{64,2},{60,2}};
static const struct Beat j2[]={{64,2},{65,2},{67,4}};
static const struct Beat j3[]={{67,1},{69,1},{67,1},{65,1},{64,2},{60,2}};
static const struct Beat j4[]={{60,2},{55,2},{60,4}};
static const struct Phrase jacques[]={PHRASE(j1),PHRASE(j1),PHRASE(j2),PHRASE(j2),
                                        PHRASE(j3),PHRASE(j3),PHRASE(j4),PHRASE(j4)};
static const struct Beat l1[]={{60,2},{60,2},{60,2},{62,2},{64,4},{62,4}};
static const struct Beat l2[]={{60,2},{64,2},{62,2},{62,2},{60,8}};
static const struct Beat l3[]={{62,2},{62,2},{62,2},{62,2},{57,4},{57,4}};
static const struct Beat l4[]={{62,2},{60,2},{59,2},{57,2},{55,8}};
static const struct Phrase lune[]={PHRASE(l1),PHRASE(l2),PHRASE(l1),PHRASE(l2),
                                   PHRASE(l3),PHRASE(l4),PHRASE(l1),PHRASE(l2)};
static const struct Beat o1[]={{64,2},{64,2},{65,2},{67,2},{67,2},{65,2},{64,2},{62,2}};
static const struct Beat o2[]={{60,2},{60,2},{62,2},{64,2},{64,3},{62,1},{62,4}};
static const struct Beat o3[]={{60,2},{60,2},{62,2},{64,2},{62,3},{60,1},{60,4}};
/* Middle four bars of Beethoven's theme, transposed to C major.
 * Melody reference: Mutopia, BeethovenLv/ode/ode.ly, soprano. */
static const struct Beat bridge1[]={{62,2},{62,2},{64,2},{60,2},{62,2},{64,1},{65,1},{64,2},{60,2}};
static const struct Beat bridge2[]={{62,2},{64,1},{65,1},{64,2},{62,2},{60,2},{62,2},{55,4}};
static const struct Phrase ode[]={PHRASE(o1),PHRASE(o2),PHRASE(o1),PHRASE(o3),
                                  PHRASE(bridge1),PHRASE(bridge2),PHRASE(o1),PHRASE(o3)};
#include "repertoire.h"
#include "elise.h"
#include "bourdon.h"
#define SONG(fr,en,phrases,bpm,grid,stars,key,id) {{[FRENCH]=fr,[ENGLISH]=en},phrases,sizeof(phrases)/sizeof((phrases)[0]),bpm,grid,stars,key,id}
/* The left side of the LCD holds up to 14 title characters per line. */
static const struct Song library[]={
    SONG("FRÈRE JACQUES","ARE YOU\nSLEEPING?",jacques,86,2,1,0,0),
    SONG("AU CLAIR\nDE LA LUNE","BY THE LIGHT\nOF THE MOON",lune,82,2,1,0,1),
    SONG("ODE À LA JOIE","ODE TO JOY",ode,88,2,1,0,2),
    SONG("LA LETTRE\nÀ ÉLISE","FÜR ELISE",elise,72,24,3,9,6),
    SONG("ENTRÉE DES\nGLADIATEURS","ENTRY OF THE\nGLADIATORS",cirque,144,2,3,0,10),
    SONG("THE\nENTERTAINER","THE\nENTERTAINER",saloon,88,4,2,0,11),
    SONG("AH ! VOUS\nDIRAI-JE MAMAN","TWINKLE,\nLITTLE STAR",etoile,116,1,1,0,12),
    SONG("SUR LE PONT\nD'AVIGNON","ON THE BRIDGE\nOF AVIGNON",avignon,112,2,1,7,13),
    SONG("JINGLE BELLS","JINGLE BELLS",jingle,125,2,1,0,14),
    SONG("OH! SUSANNA","OH! SUSANNA",susanna,134,2,1,7,15),
    SONG("DRUNKEN SAILOR","DRUNKEN SAILOR",marins,154,2,1,4,16),
    SONG("L'ANTRE DU ROI\nDE LA MONTAGNE","IN THE HALL OF\nTHE MTN KING",grieg,97,2,2,11,17),
    SONG("SUR LES FLOTS","OVER THE WAVES",valse,154,4,2,0,18),
    SONG("FRENCH CANCAN","INFERNAL GALOP",cancan,142,2,2,7,19),
    SONG("GUILLAUME TELL","WILLIAM TELL",cavalerie,132,4,3,0,20),
    SONG("LE VOL DU\nBOURDON","FLIGHT OF THE\nBUMBLEBEE",bourdon,120,4,FINAL_BOSS_LEVEL,4,21)
};
/* favorite_id stays with its arrangement if the preset order changes. */
static uint32_t favorites;
static unsigned save_failed, metronome, backing, timbre;
static unsigned language=ENGLISH;
static unsigned song, phrase, step, mode=HINT, done;
static unsigned missed_note=REST;
enum { MIN_BPM=30, MAX_BPM=240 };
static unsigned tempos[sizeof library / sizeof library[0]];
static unsigned listening, demo_phrase, demo_step, demo_gate;
static unsigned dirty, showing_splash, showing_mode_guide;
static const char *unused_control_name;
static uint32_t notice_since;
static unsigned master_percent,master_position;
static int showing_volume;
static volatile uint32_t frames;
static uint32_t due, beat_end, held, order;
static const struct Phrase *part(void) { return &library[song].phrases[phrase]; }

#include "rhythm.h"

/* A key owns its voice until release. Fake changes the sounding pitch only. */
struct Voice { uint32_t phase, increment, age, started; int owner, envelope, releasing; unsigned sound; };
static struct Voice voices[VOICES];
static void release_voice(int owner) {
    for(unsigned i=0;i<VOICES;i++) if(voices[i].owner==owner) {
        voices[i].owner=-1;
        voices[i].releasing=1;
    }
}
static void start_voice(int owner,unsigned pitch,unsigned sound) {
    release_voice(owner);
    unsigned best=0;
    for(unsigned i=0;i<VOICES;i++) {
        if(!voices[i].increment) { best=i; break; }
        if(voices[i].envelope<voices[best].envelope ||
           (voices[i].envelope==voices[best].envelope && voices[i].started<voices[best].started)) best=i;
    }
    voices[best]=(struct Voice){.owner=owner,.sound=sound,.increment=increments[pitch-LOW],.started=++order};
}
/* The main loop publishes one aligned word per key. Only the audio interrupt
 * changes voices. Keeping the attack counter when a key is released also
 * preserves taps that start and finish between two audio blocks. */
enum { GATE=1u, PITCH_SHIFT=1, PITCH_MASK=31u, SOUND_SHIFT=6,
       ATTACK_UNIT=256u, PAYLOAD_MASK=ATTACK_UNIT-1 };
static volatile uint32_t key_command[DEMO_ID+1];
static uint32_t played_command[DEMO_ID+1];

static void note_on(unsigned owner,unsigned pitch) {
    uint32_t attack=(key_command[owner] & ~PAYLOAD_MASK)+ATTACK_UNIT;
    key_command[owner]=attack | (timbre<<SOUND_SHIFT) | ((pitch-LOW)<<PITCH_SHIFT) | GATE;
}
static void note_off(unsigned owner) {
    key_command[owner] &= ~GATE;
}
static void apply_key_commands(void) {
    for(unsigned owner=0;owner<=DEMO_ID;owner++) {
        uint32_t cmd=key_command[owner];
        uint32_t change=cmd^played_command[owner];
        if(!change) continue;
        if(change & ~PAYLOAD_MASK) {
            unsigned pitch=LOW+((cmd>>PITCH_SHIFT)&PITCH_MASK);
            start_voice((int)owner,pitch,(cmd&PAYLOAD_MASK)>>SOUND_SHIFT);
        }
        if(!(cmd&GATE)) release_voice((int)owner);
        played_command[owner]=cmd;
    }
}
void audio(int32_t *out,int count) {
    apply_key_commands();
    for(int i=0;i<count;i++) {
        int mix=0;
        for(unsigned v=0;v<VOICES;v++) {
            struct Voice *p=&voices[v];
            if(!p->increment) continue;
            if(p->age<120) p->envelope+=220;
            else if(p->releasing) p->envelope-=1+(p->envelope>>9);
            else if(p->sound==MARIMBA) p->envelope-=1+(p->envelope>>11);
            else if(p->sound==MUSIC_BOX) p->envelope-=1+(p->envelope>>13);
            else if(p->sound==PIANO && p->envelope>5200) p->envelope-=1+(p->envelope>>14);
            if(p->envelope<=0) { p->increment=0; continue; }
            p->phase+=p->increment; p->age++;
            unsigned x=p->phase>>24;
            int wave=sine[x];
            switch(p->sound) {
                case MUSIC_BOX: wave+=sine[(5*x)&255]/2+sine[(8*x)&255]/5; break;
                case MARIMBA: wave+=sine[(4*x)&255]/3; break;
                case SYNTH: wave+=sine[(3*x)&255]/3+sine[(5*x)&255]/5+sine[(7*x)&255]/7; break;
                default: wave+=sine[(2*x)&255]/4+sine[(3*x)&255]/10; break;
            }
            mix+=(wave*p->envelope)>>5;
        }
        if(mix>FM1_AUDIO_MAX) mix=FM1_AUDIO_MAX;
        if(mix< -FM1_AUDIO_MAX) mix= -FM1_AUDIO_MAX;
        out[2*i]=out[2*i+1]=mix;
    }
    mix_rhythm(out,count);
    frames+=(uint32_t)count;
}
static void stop_listen(void) {
    practice_active=0;
    note_off(DEMO_ID); listening=SILENT; demo_gate=0; dirty=1;
}
/* Rests have a duration in the demonstration; they never require a key press. */
static void seek_playable_step(void) {
    for(;;) {
        const struct Phrase *p=part();
        while(step<p->count && p->notes[step].pitch==REST) ++step;
        if(step<p->count) return;
        if(phrase+1==library[song].count) { done=1; return; }
        ++phrase;
        step=0;
    }
}
static void reset_phrase(void) {
    stop_listen();
    for(int i=0;i<(int)FM1_NOTE_KEYS;i++) note_off(i);
    missed_note=REST;
    step=done=0; seek_playable_step(); dirty=1;
}
static void toggle_listen(unsigned scope) {
    if(listening==scope) { stop_listen(); return; }
    stop_listen();
    for(int i=0;i<(int)FM1_NOTE_KEYS;i++) note_off(i);
    ++transport_epoch;
    bass_root=library[song].tonic;
    demo_phrase=(scope==WHOLE_SONG)?0:phrase;
    missed_note=REST;
    demo_step=demo_gate=0; due=frames; listening=scope; dirty=1;
}
/* Keep the elapsed fraction of the note or rest when the dial moves. */
static uint32_t retime(uint32_t deadline,unsigned old_bpm,unsigned new_bpm) {
    int32_t remaining=(int32_t)(deadline-frames);
    if(remaining<=0) return deadline;
    return frames+(uint32_t)remaining*old_bpm/new_bpm;
}
static void adjust_tempo(int32_t clicks) {
    int old_bpm=(int)tempos[song];
    if(clicks>MAX_BPM-old_bpm) clicks=MAX_BPM-old_bpm;
    if(clicks<MIN_BPM-old_bpm) clicks=MIN_BPM-old_bpm;
    if(!clicks) return;
    unsigned new_bpm=(unsigned)(old_bpm+clicks);
    if(listening && demo_step) {
        due=retime(due,old_bpm,new_bpm);
        beat_end=retime(beat_end,old_bpm,new_bpm);
    }
    tempos[song]=new_bpm;
    dirty=1;
}
static void demo_tick(void) {
    if(!listening || (int32_t)(frames-due)<0) return;
    const struct Song *current=&library[song];
    if(demo_gate) {
        note_off(DEMO_ID);
        demo_gate=0;
        due=beat_end;
        return;
    }
    if(demo_step==current->phrases[demo_phrase].count) {
        if(listening==ONE_PHRASE) {
            stop_listen();
            return;
        }
        demo_phrase=(demo_phrase+1)%current->count;
        demo_step=0;
        if(!demo_phrase) ++transport_epoch;
        dirty=1;
    }
    struct Beat beat=current->phrases[demo_phrase].notes[demo_step++];
    uint32_t duration=FM1_AUDIO_RATE*60u*beat.ticks/(tempos[song]*current->ticks_per_beat);
    beat_end=due+duration;
    if(beat.pitch==REST) {
        due=beat_end;
    } else {
        /* At fast tempos even a thirty-second note needs time to sound. */
        uint32_t gap=duration/2;
        if(gap>FM1_AUDIO_RATE/20) gap=FM1_AUDIO_RATE/20;
        follow_bass(beat.pitch);
        note_on(DEMO_ID,beat.pitch);
        demo_gate=1;
        due=beat_end-gap;
    }
}
static void strike(unsigned k) {
    if(listening) stop_listen();
    unsigned pitch=LOW+k;
    if(mode!=FREE) {
        if(done) return;
        unsigned target=part()->notes[step].pitch;
        if(mode==FAKE) pitch=target;
        if(pitch==target) {
            missed_note=REST;
            ++step; seek_playable_step();
        } else {
            missed_note=pitch;
        }
        dirty=1;
    }
    if(missed_note==REST) {
        follow_bass(pitch);
        if(!practice_active && !metronome) ++transport_epoch;
        practice_active=1;
        practice_until=frames+2u*BEAT_UNITS/tempos[song];
    } else if(mode==HINT) {
        note_off((int)k);
        return;
    }
    note_on((int)k,pitch);
}
static uint16_t screen[240*240];
static void rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t color) {
    for(unsigned j=y;j<y+h;j++) for(unsigned i=x;i<x+w;i++) screen[240*j+i]=color;
}
static void label(unsigned x,unsigned y,const char *s,unsigned size,uint16_t color) {
    unsigned left=x;
    while(*s) {
        unsigned c=(unsigned char)*s++;
        if(c=='\n') { x=left; y+=10*size; continue; }
        if(x+5*size>240 || y+7*size>240) continue;
        /* UTF-8 capitals used in song titles; draw accents above the base letter. */
        if(c==0xc3 && *s) {
            unsigned tail=(unsigned char)*s++;
            if(tail==0x9c) {
                c='U';
                if(y>=2*size) {
                    rect(x+size,y-2*size,size,size,color);
                    rect(x+3*size,y-2*size,size,size,color);
                }
            } else if(tail==0x80 || tail==0x88 || tail==0x89) {
                c=tail==0x80?'A':'E';
                if(y>=2*size) {
                    rect(x+(tail==0x89?3:1)*size,y-2*size,size,size,color);
                    rect(x+2*size,y-size,size,size,color);
                }
            } else continue;
        }
        if(c<32 || c>90) continue;
        for(unsigned row=0;row<7;row++)
            for(unsigned col=0;col<5;col++)
                if(letters[c-32][row] & (16u>>col)) rect(x+col*size,y+row*size,size,size,color);
        x+=6*size;
    }
}
static char *write_count(char *out,unsigned n) {
    if(n>=10) out=write_count(out,n/10);
    *out++=(char)('0'+n%10);
    return out;
}
static void draw_splash(void) {
    rect(0,0,240,240,BG);
    label(86,52,"MINI",3,MINT);
    label(38,86,"MAESTRO",4,WHITE);
    /* A single octave, drawn into the same buffer as the song screen. */
    for(unsigned k=0;k<7;k++) rect(65+16*k,145,14,37,k==0?MINT:WHITE);
    for(unsigned k=0;k<6;k++) {
        if(k!=2) rect(75+16*k,145,9,23,BG);
    }
    fm1_lcd_blit(0,0,240,240,screen,240*240);
}
/* Update the keyboard at every note edge, independently of LCD repaints. */
static void sync_key_light(void) {
    static unsigned lit=REST;
    unsigned pitch=REST;
    if(listening==WHOLE_SONG && demo_gate)
        pitch=library[song].phrases[demo_phrase].notes[demo_step-1].pitch;
    else if(listening==SILENT && mode==HINT && !done)
        pitch=part()->notes[step].pitch;
    if(pitch==lit) return;
    if(lit!=REST) fm1_led_level(FM1_KEY_NOTE0+(lit-LOW),FM1_LED_OFF);
    if(pitch!=REST) fm1_led_level(FM1_KEY_NOTE0+(pitch-LOW),FM1_LED_ON);
    lit=pitch;
}
static void draw_attempt_note(unsigned x,unsigned pitch,const char *caption,uint16_t color) {
    char name[8];
    strcpy(name,captions[language].notes[pitch%12]);
    *write_count(name+strlen(name),pitch/12-1)=0;
    label(x,126,caption,1,WHITE);
    label(x,137,name,2,color);
}
static void draw_prompt(const struct Captions *ui) {
    if(missed_note!=REST) {
        rect(11,89,218,32,AMBER);
        label(18,97,"X",3,BG);
        label(48,97,ui->retry,3,BG);
        draw_attempt_note(11,missed_note,ui->played,AMBER);
        if(mode==HINT) draw_attempt_note(125,part()->notes[step].pitch,ui->to_play,MINT);
        return;
    }
    const char *message=ui->your_turn;
    if(listening) message=ui->listen;
    else if(done) message=ui->well_played;
    else if(mode==HINT) message=ui->notes[part()->notes[step].pitch%12];
    else if(mode==FREE) message=ui->from_memory;
    else if(mode==FAKE) message=ui->your_rhythm;
    label(11,98,message,3,WHITE);

    const char *hint=ui->instructions[mode];
    if(listening==WHOLE_SONG) hint=ui->stop_song;
    else if(listening==ONE_PHRASE) hint=ui->stop_phrase;
    else if(done) hint=ui->finished;
    label(11,135,hint,1,DIM);
}
/* One record per project; the tag includes the format version. */
enum { FAVORITES_TAG=0x31464D4D };
struct FavoriteRecord { uint32_t tag, songs; };
static void toggle_favorite(void) {
    struct FavoriteRecord next={FAVORITES_TAG,favorites^BIT(library[song].favorite_id)};
    save_failed=fm1_store_save(0,&next,sizeof next)!=0;
    if(!save_failed) favorites=next.songs;
    dirty=1;
}
static void draw_practice(const struct Captions *ui,const char *volume_text) {
    const struct Phrase *p=part();
    draw_prompt(ui);
    /* The bar spans the whole air; each segment is one phrase. */
    if(!listening && mode!=FREE) {
        for(unsigned i=0;i<library[song].count;i++) {
            unsigned left=11+i*218/library[song].count;
            unsigned width=11+(i+1)*218/library[song].count-left-1;
            rect(left,155,width,6,BAR);
            if(i<phrase) rect(left,155,width,6,MINT);
            else if(i==phrase) rect(left,155,width*step/p->count,6,MINT);
        }
    }
    label(11,167,ui->select_song,1,WHITE);
    label(125,167,"PRESETS",1,DIM);
    label(173,167,ui->sounds[timbre],1,WHITE);
    label(11,179,"ALGO",1,DIM);
    label(41,179,ui->backings[backing],1,WHITE);
    label(125,179,"SCL  MODE",1,WHITE);
    label(11,191,save_failed?ui->save_error:ui->save_favorite,1,save_failed?AMBER:WHITE);
    if(favorites&BIT(library[song].favorite_id)) label(104,191,"*",1,AMBER);
    label(125,191,ui->click[metronome],1,metronome?MINT:WHITE);
    for(unsigned row=0;row<2;row++) label(11,203+12*row,ui->controls[row],1,WHITE);
    label(11,227,"MASTER",1,DIM);
    label(55,227,volume_text,1,WHITE);
    label(96,227,ui->controls[2],1,WHITE);
}
static void draw_song_header(const struct Captions *ui) {
    const char *title=library[song].title[language];
    label(8,strchr(title,'\n')?5:13,title,2,WHITE);
    /* Four compact stars fit beside the two-line title on the 240-pixel LCD. */
    static const uint16_t star[]={16,16,56,511,254,124,124,108,68};
    unsigned difficulty=library[song].difficulty;
    unsigned scale=difficulty==FINAL_BOSS_LEVEL?1:2;
    unsigned spacing=difficulty==FINAL_BOSS_LEVEL?15:20;
    unsigned top=13-4*scale;
    for(unsigned i=0;i<difficulty;i++) {
        for(unsigned row=0;row<9;row++) for(unsigned col=0;col<9;col++)
            if(star[row]&(1u<<col)) rect(177+spacing*i+scale*col,top+scale*row,scale,scale,AMBER);
    }
    label(177,28,ui->difficulty[difficulty-1],1,WHITE);
    unsigned shown=listening?demo_phrase:phrase;
    char line[18]="PHRASE ";
    char *next=write_count(line+7,shown+1);
    *next++='/';
    *write_count(next,library[song].count)=0;
    label(11,42,line,1,DIM);
    const char *section=ui->sections[library[song].phrases[shown].section];
    if(section) label(127,42,section,1,DIM);
    rect(11,53,218,2,BAR);
}
static void redraw(void) {
    const struct Captions *ui=&captions[language];
    rect(0,0,240,240,BG);
    if(!showing_mode_guide) draw_song_header(ui);
    unsigned mode_y=showing_mode_guide?11:67;
    label(11,mode_y,ui->modes[mode],2,MINT);
    char tempo_text[8];
    strcpy(write_count(tempo_text,tempos[song])," BPM");
    label(229-12*(unsigned)strlen(tempo_text),mode_y,tempo_text,2,WHITE);
    char volume_text[5];
    strcpy(write_count(volume_text,master_percent),"%");
    if(showing_mode_guide) {
        rect(11,30,218,2,BAR);
        label(11,36,ui->mode_guide[mode],2,WHITE);
        rect(11,196,218,2,BAR);
        label(11,205,ui->play_a_key,2,MINT);
        label(11,228,ui->next_mode,1,WHITE);
    } else {
        draw_practice(ui,volume_text);
    }
    if(unused_control_name || showing_volume) {
        rect(0,190,240,50,BG);
        rect(11,196,218,2,BAR);
        if(showing_volume) {
            label(11,203,ui->master_volume,2,WHITE);
            label(229-12*(unsigned)strlen(volume_text),203,volume_text,2,MINT);
            rect(11,225,218,8,BAR);
            rect(11,225,(218u*master_percent+50u)/100u,8,MINT);
        } else {
            label(11,202,unused_control_name,2,MINT);
            label(11,221,ui->unused_control,2,WHITE);
        }
    }
    fm1_led_level(FM1_BTN_SAVE,(favorites&BIT(library[song].favorite_id))?FM1_LED_ON:FM1_LED_MID);
    fm1_led_level(FM1_BTN_FX,metronome?FM1_LED_ON:FM1_LED_MID);
    fm1_lcd_blit(0,0,240,240,screen,240*240);
    fm1_led_level(FM1_BTN_PLAY,listening==WHOLE_SONG?FM1_LED_ON:FM1_LED_MID);
    fm1_led_level(FM1_BTN_ARP,listening==ONE_PHRASE?FM1_LED_ON:FM1_LED_MID);
    dirty=0;
}
void setup(void) {
    struct FavoriteRecord stored;
    favorites=0;
    if(fm1_store_load(0,&stored,sizeof stored)==(int)sizeof stored && stored.tag==FAVORITES_TAG)
        favorites=stored.songs;
    for(unsigned i=0;i<sizeof library / sizeof library[0];i++) tempos[i]=library[i].bpm;
    for(unsigned i=0;i<VOICES;i++) voices[i].owner=-1;
    fm1_led_level(FM1_BTN_SCL,FM1_LED_MID); fm1_led_level(FM1_BTN_HOME,FM1_LED_MID);
    fm1_led_level(FM1_BTN_REC,FM1_LED_MID); fm1_led_level(FM1_BTN_SEQ,FM1_LED_MID);
    sync_key_light();
    showing_mode_guide=0;
    unused_control_name=0;
    master_position=fm1_master();
    master_percent=(master_position*100u+511u)/1023u;
    showing_volume=0;
    showing_splash=1;
    draw_splash();
}
static unsigned dial_selection(unsigned current, int count, int32_t clicks, int shortcut) {
    return ((int)current + (clicks % count) + count + shortcut) % count;
}
static const char *take_unused_controls(uint32_t *buttons) {
    static const char *const button_names[]={
        [FM1_BTN_OCT_DOWN]="OCT-", [FM1_BTN_OCT_UP]="OCT+",
        [FM1_BTN_ENV]="ENV", [FM1_BTN_LFO]="LFO", [FM1_BTN_EDIT]="EDIT"
    };
    static const char *const knob_names[]={"KNOB 2","KNOB 3","KNOB 4"};
    const char *name=0;
    for(unsigned i=0;i<sizeof button_names/sizeof button_names[0];i++) {
        if((*buttons & BIT(i)) && button_names[i]) {
            name=button_names[i];
            *buttons &= ~BIT(i);
        }
    }
    for(unsigned i=0;i<sizeof knob_names/sizeof knob_names[0];i++) {
        if(fm1_enc_take(FM1_ENC_KNOB2+i)) name=knob_names[i];
    }
    return name;
}
/* MASTER is an ADC control. Ignore small fluctuations around the last position. */
static void update_control_notice(const char *unused,int dismiss) {
    unsigned raw=fm1_master();
    unsigned distance=raw>master_position?raw-master_position:master_position-raw;
    unsigned percent=(raw*100u+511u)/1023u;
    int turned=percent!=master_percent &&
        (distance>=8 || percent==0 || percent==100);
    if(turned) {
        master_position=raw;
        master_percent=percent;
        unused=0;
    }
    if(turned || unused) {
        notice_since=frames;
    } else if((showing_volume || !dismiss) && frames-notice_since<2u*FM1_AUDIO_RATE) {
        return;
    }
    if(turned || unused!=unused_control_name || showing_volume!=turned) {
        unused_control_name=unused;
        showing_volume=turned;
        dirty=1;
    }
}
void loop(void) {
    uint32_t buttons=fm1_input_edges(0);
    const char *unused=take_unused_controls(&buttons);
    unsigned next_song=dial_selection(song, sizeof library / sizeof library[0],
        fm1_enc_take(FM1_ENC_SELECT), !!(buttons & BIT(FM1_BTN_HOME)));
    unsigned next_mode=(mode+!!(buttons&BIT(FM1_BTN_SCL)))%MODE_COUNT;
    unsigned next_sound=dial_selection(timbre,SOUND_COUNT,fm1_enc_take(FM1_ENC_PRESETS),0);
    unsigned next_backing=dial_selection(backing,BACKING_COUNT,fm1_enc_take(FM1_ENC_ALGORITHM),0);
    if(next_sound!=timbre || next_backing!=backing) {
        showing_mode_guide=0;
        timbre=next_sound;
        backing=next_backing;
        dirty=1;
    }
    if(buttons&BIT(FM1_BTN_GLO)) { language=(language+1)%LANGUAGE_COUNT; dirty=1; }
    if(buttons&BIT(FM1_BTN_FX)) { metronome=!metronome; dirty=1; }
    if(next_song!=song || next_mode!=mode) {
        if(next_song!=song) { phrase=0; save_failed=0; ++transport_epoch; }
        showing_mode_guide=(next_mode!=mode);
        song=next_song;
        mode=next_mode;
        reset_phrase();
    }
    if(buttons&BIT(FM1_BTN_SAVE)) toggle_favorite();
    adjust_tempo(fm1_enc_take(FM1_ENC_KNOB1));
    if(buttons&BIT(FM1_BTN_SEQ)) { phrase=(phrase+1)%library[song].count; reset_phrase(); }
    if(buttons&BIT(FM1_BTN_REC)) { if(done) phrase=0; reset_phrase(); }
    if(buttons&BIT(FM1_BTN_PLAY)) toggle_listen(WHOLE_SONG);
    if(buttons&BIT(FM1_BTN_ARP)) toggle_listen(ONE_PHRASE);
    uint32_t down=fm1_input_note_edges(), now=fm1_in.notes;
    if(showing_mode_guide && (down || (buttons & ~(BIT(FM1_BTN_SCL)|BIT(FM1_BTN_GLO))))) {
        showing_mode_guide=0;
        dirty=1;
    }
    for(unsigned k=0;k<FM1_NOTE_KEYS;k++) {
        if(down&BIT(k)) strike(k);
        if(((held|down)&BIT(k)) && !(now&BIT(k))) note_off((int)k);
    }
    held=now;
    update_control_notice(unused,down || buttons || dirty);
    if(!held && (int32_t)(frames-practice_until)>=0) practice_active=0;
    demo_tick();
    sync_key_light();
    if(showing_splash && (frames>=FM1_AUDIO_RATE || down || buttons || dirty)) {
        showing_splash=0;
        dirty=1;
    }
    if(dirty) redraw();
}
