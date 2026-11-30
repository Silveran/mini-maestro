/* Captions for the instrument LCD and the note to play. */
enum { FRENCH, ENGLISH, LANGUAGE_COUNT };
enum { FINAL_BOSS_LEVEL=4 };
enum Section {
    SECTION_NONE, INTRO, VERSE, CHORUS, BRIDGE, ENDING, THEME_A, THEME_B, THEME_C, SECTION_COUNT
};

struct Captions {
    const char *modes[MODE_COUNT], *notes[12], *sections[SECTION_COUNT], *difficulty[FINAL_BOSS_LEVEL];
    const char *listen, *well_played, *from_memory, *your_rhythm, *retry, *your_turn, *played, *to_play;
    const char *stop_song, *stop_phrase, *finished;
    const char *instructions[MODE_COUNT], *controls[3];
    const char *mode_guide[MODE_COUNT], *play_a_key, *next_mode;
    const char *unused_control, *master_volume;
    const char *select_song, *save_favorite, *save_error, *click[2];
    const char *sounds[SOUND_COUNT], *backings[BACKING_COUNT];
};

static const struct Captions captions[LANGUAGE_COUNT]={
    [FRENCH]={
        .difficulty={"DÉCOUVERTE","EN PROGRÈS","PETIT DÉFI","BOSS FINAL"},
        .modes={"JEU LIBRE","À L'OREILLE","LUCIOLES","EN RYTHME"},
        .notes={"DO","DO#","RE","RE#","MI","FA","FA#","SOL","SOL#","LA","LA#","SI"},
        .sections={0,"INTRO","COUPLET","REFRAIN","PONT","FIN","THEME A","THEME B","THEME C"},
        .listen="ECOUTE...", .well_played="BIEN JOUE", .from_memory="DE MEMOIRE",
        .your_rhythm="A TON RYTHME", .retry="RÉESSAIE", .your_turn="A TOI",
        .played="TU AS JOUÉ", .to_play="À JOUER",
        .stop_song="PLAY POUR ARRETER", .stop_phrase="ARP POUR ARRETER",
        .finished="AIR TERMINE - REC POUR REJOUER",
        .instructions={[FREE]="ARP POUR REECOUTER LA PHRASE",[WAIT]="RETROUVE LA NOTE À L'OREILLE",
                       [HINT]="SUIS LA TOUCHE SUR L'ÉCRAN",[FAKE]="CHAQUE TOUCHE JOUE LA BONNE NOTE"},
        .mode_guide={
            [FREE]="TU JOUES DE\nMÉMOIRE.\nCHAQUE TOUCHE\nSONNE LIBREMENT,\nSANS CORRECTION.",
            [WAIT]="TU ENTENDS CHAQUE\nESSAI.\nSI TU TE TROMPES,\nL'ÉCRAN AFFICHE\n\"RÉESSAIE\".\nL'AIR ATTEND QUE\nTU TROUVES LA\nBONNE NOTE.",
            [HINT]="SUIS LA TOUCHE\nVERTE SUR L'ÉCRAN.\nLES AUTRES RESTENT\nMUETTES. JOUE LA\nBONNE NOTE POUR\nVOIR LA SUIVANTE.",
            [FAKE]="TU TAPES SUR LES\nTOUCHES DE TON\nCHOIX. CHAQUE\nAPPUI JOUE LA\nPROCHAINE NOTE DE\nL'AIR.\nC'EST TOI QUI\nDONNES LE RYTHME."
        },
        .play_a_key="JOUE UNE NOTE", .next_mode="SCALE  MODE SUIVANT",
        .unused_control="SANS FONCTION",
        .master_volume="VOLUME GÉNÉRAL",
        .select_song="K2 AIR", .save_favorite="BT FAVORI", .save_error="BT ÉCHEC",
        .click={"FX MÉTRONOME OFF","FX MÉTRONOME ON"},
        .sounds={"PIANO","CARILLON","MARIMBA","SYNTHÉ"}, .backings={"SOLO","BASSE","BASSE+BATT."},
        .controls={"PLAY  BOUCLE       ARP  PHRASE","REC   REJOUER      SEQ  SUIVANTE",
                   "K5 TEMPO   SCALE MODE   GLOBE FR/EN"}
    },
    [ENGLISH]={
        .difficulty={"DISCOVERY","NEXT STEP","CHALLENGE","FINAL BOSS"},
        .modes={"FREE PLAY","BY EAR","FIREFLIES","IN RHYTHM"},
        .notes={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},
        .sections={0,"INTRO","VERSE","CHORUS","BRIDGE","ENDING","THEME A","THEME B","THEME C"},
        .listen="LISTEN...", .well_played="WELL PLAYED", .from_memory="FROM MEMORY",
        .your_rhythm="YOUR RHYTHM", .retry="TRY AGAIN", .your_turn="YOUR TURN",
        .played="YOU PLAYED", .to_play="PLAY",
        .stop_song="PRESS PLAY TO STOP", .stop_phrase="PRESS ARP TO STOP",
        .finished="SONG COMPLETE - PRESS REC TO REPLAY",
        .instructions={[FREE]="PRESS ARP TO HEAR THE PHRASE",[WAIT]="FIND THE NOTE BY EAR",
                       [HINT]="FOLLOW THE KEY ON SCREEN",[FAKE]="ANY KEY PLAYS THE NEXT NOTE"},
        .mode_guide={
            [FREE]="PLAY FROM MEMORY.\nEVERY KEY PLAYS\nITS OWN NOTE, JUST\nAS YOU PLAY IT.",
            [WAIT]="YOU HEAR EACH TRY.\nIF YOU MISS, THE\nSCREEN SAYS\n\"TRY AGAIN\".\nTHE SONG WAITS FOR\nTHE RIGHT NOTE.",
            [HINT]="FOLLOW THE GREEN\nKEY ON THE SCREEN.\nOTHER KEYS STAY\nSILENT. PLAY THE\nRIGHT NOTE TO SEE\nTHE NEXT ONE.",
            [FAKE]="TAP ANY KEYS YOU\nLIKE. EACH TAP\nPLAYS THE NEXT\nNOTE OF THE SONG.\nYOU SET THE BEAT."
        },
        .play_a_key="PRESS A PIANO KEY", .next_mode="SCALE  NEXT MODE",
        .unused_control="NOT USED",
        .master_volume="MASTER VOLUME",
        .select_song="K2 SONG", .save_favorite="BT FAVORITE", .save_error="BT FAILED",
        .click={"FX METRONOME OFF","FX METRONOME ON"},
        .sounds={"PIANO","MUSIC BOX","MARIMBA","SYNTH"}, .backings={"SOLO","BASS","BASS+DRUMS"},
        .controls={"PLAY  LOOP SONG    ARP  PHRASE","REC   REPLAY       SEQ  NEXT PHRASE",
                   "K5 TEMPO   SCALE MODE   GLOBE FR/EN"}
    }
};
