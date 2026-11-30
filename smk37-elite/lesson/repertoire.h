/* Monophonic learning arrangements. See REPERTOIRE.txt for sources and scope.
 * Each event holds a MIDI pitch (or REST) and its duration in ticks. */

/* L’Entrée des gladiateurs */
static const struct Beat cirque_montee[]={
    {67,1},{68,1},{69,1},{70,1},{71,1},{72,1},{73,1},{74,1},
    {75,1},{76,1},{77,1},{78,1},{79,1},{80,1},{81,1},{83,1},
};
static const struct Beat cirque_appel[]={
    {84,2},{83,2},{82,1},{83,1},{82,1},{81,1},{80,2},{79,2},
    {78,2},{79,2},
};
static const struct Beat cirque_reponse[]={
    {81,2},{80,2},{79,1},{80,1},{79,1},{78,1},{77,2},{76,2},
    {75,2},{76,2},
};
static const struct Phrase cirque[]={
    SECTION(cirque_montee,INTRO),
    SECTION(cirque_appel,THEME_A),
    SECTION(cirque_reponse,THEME_A),
};

/* The Entertainer */
static const struct Beat saloon_appel[]={
    {62,1},{63,1},{64,1},{72,2},{64,1},{72,2},{64,1},{72,6},
    {72,1},{74,1},{75,1},{76,1},{72,1},{74,1},{76,2},{71,1},
    {74,2},{72,6},
};
static const struct Beat saloon_reponse[]={
    {62,1},{63,1},{64,1},{72,2},{64,1},{72,2},{64,1},
    {72,7},{69,1},{67,1},{66,1},{69,1},{72,1},{76,2},{74,1},
    {72,1},{69,1},{74,6},
};
static const struct Beat saloon_reprise[]={
    {62,1},{63,1},{64,1},{72,2},{64,1},{72,2},{64,1},{72,6},
    {72,1},{74,1},{75,1},{76,1},{72,1},{74,1},{76,2},{71,1},
    {74,2},{72,6},{72,1},{74,1},
};
static const struct Beat saloon_cadence[]={
    {76,1},{72,1},{74,1},{76,2},{72,1},{74,1},{72,1},{76,1},
    {72,1},{74,1},{76,2},{72,1},{74,1},{72,1},{76,1},{72,1},
    {74,1},{76,2},{71,1},{74,2},{72,8},
};
static const struct Phrase saloon[]={
    SECTION(saloon_appel,THEME_A),
    SECTION(saloon_reponse,THEME_A),
    SECTION(saloon_reprise,THEME_A),
    SECTION(saloon_cadence,ENDING),
};

/* Ah ! vous dirai-je, maman */
static const struct Beat etoile_debut[]={
    {60,1},{60,1},{67,1},{67,1},{69,1},{69,1},{67,2},
};
static const struct Beat etoile_suite[]={
    {65,1},{65,1},{64,1},{64,1},{62,1},{62,1},{60,2},
};
static const struct Beat etoile_milieu[]={
    {67,1},{67,1},{65,1},{65,1},{64,1},{64,1},{62,2},
};
static const struct Phrase etoile[]={
    SECTION(etoile_debut,THEME_A),
    SECTION(etoile_suite,THEME_A),
    SECTION(etoile_milieu,THEME_B),
    SECTION(etoile_milieu,THEME_B),
    SECTION(etoile_debut,THEME_A),
    SECTION(etoile_suite,THEME_A),
};

/* Sur le pont d’Avignon */
static const struct Beat avignon_ronde[]={
    {67,1},{67,1},{67,2},{69,1},{69,1},{69,2},{71,1},{72,1},
    {74,1},{67,1},{66,1},{67,1},{69,1},{62,1},
};
static const struct Beat avignon_retour[]={
    {67,1},{67,1},{67,2},{69,1},{69,1},{69,2},{71,1},{72,1},
    {74,1},{67,1},{69,1},{66,1},{67,3},
};
static const struct Beat avignon_danse[]={
    {67,1},{67,1},{67,1},{67,1},{67,1},{69,2},{67,1},{REST,1},
    {67,1},{67,1},{67,1},{67,1},{69,2},{67,2},
};
static const struct Phrase avignon[]={
    SECTION(avignon_ronde,CHORUS),
    SECTION(avignon_retour,CHORUS),
    SECTION(avignon_danse,VERSE),
    SECTION(avignon_ronde,CHORUS),
    SECTION(avignon_retour,CHORUS),
};

/* Jingle Bells */
static const struct Beat jingle_cloches[]={
    {64,2},{64,2},{64,4},{64,2},{64,2},{64,4},{64,2},{67,2},
    {60,2},{62,2},{64,8},
};
static const struct Beat jingle_suspension[]={
    {65,2},{65,2},{65,2},{65,2},{65,2},{64,2},{64,2},{64,1},
    {64,1},{64,2},{62,2},{62,2},{64,2},{62,4},{67,4},
};
static const struct Beat jingle_fin[]={
    {65,2},{65,2},{65,2},{65,2},{65,2},{64,2},{64,2},{64,1},
    {64,1},{67,2},{67,2},{65,2},{62,2},{60,8},
};
static const struct Phrase jingle[]={
    SECTION(jingle_cloches,CHORUS),
    SECTION(jingle_suspension,CHORUS),
    SECTION(jingle_cloches,CHORUS),
    SECTION(jingle_fin,CHORUS),
};

/* Oh! Susanna */
static const struct Beat susanna_depart[]={
    {67,1},{69,1},{71,2},{74,2},{74,3},{76,1},{74,2},{71,2},
    {67,3},{69,1},{71,2},{71,2},{69,2},{67,2},
};
static const struct Beat susanna_retour[]={
    {69,6},{67,1},{69,1},{71,2},{74,2},{74,3},{76,1},{74,2},
    {71,2},{67,3},{69,1},{71,2},{71,2},{69,2},{69,2},{67,6},
};
static const struct Beat susanna_appel[]={
    {REST,2},{72,4},{72,4},{76,2},{76,4},{REST,2},
    {74,2},{74,2},{71,2},{67,2},{69,4},{REST,2},
};
static const struct Beat susanna_fin[]={
    {67,1},{69,1},{71,2},{74,2},{74,3},{76,1},{74,2},{71,2},
    {67,3},{69,1},{71,2},{71,2},{69,2},{69,2},{67,6},
};
static const struct Phrase susanna[]={
    SECTION(susanna_depart,VERSE),
    SECTION(susanna_retour,VERSE),
    SECTION(susanna_appel,CHORUS),
    SECTION(susanna_fin,CHORUS),
};

/* Drunken Sailor */
static const struct Beat marins_appel[]={
    {71,2},{71,1},{71,1},{71,2},{71,1},{71,1},{71,2},{64,2},
    {67,2},{71,2},{69,2},{69,1},{69,1},{69,2},{69,1},{69,1},
    {69,2},{62,2},{66,2},{69,2},
};
static const struct Beat marins_reponse[]={
    {71,2},{71,1},{71,1},{71,2},{71,1},{71,1},{71,2},{73,2},
    {74,2},{76,2},{74,2},{71,2},{69,2},{66,2},{64,6},
};
static const struct Beat marins_hisse[]={
    {REST,2},{71,3},{71,1},{71,2},{71,2},{71,2},{64,2},{67,2},
    {71,2},{69,3},{69,1},{69,2},{69,2},{69,2},{62,2},{66,2},
    {69,2},
};
static const struct Beat marins_retour[]={
    {71,3},{71,1},{71,2},{71,2},{71,2},{73,2},{74,2},{76,2},
    {74,2},{71,2},{69,2},{66,2},{64,6},{REST,2},
};
static const struct Phrase marins[]={
    SECTION(marins_appel,VERSE),
    SECTION(marins_reponse,VERSE),
    SECTION(marins_hisse,CHORUS),
    SECTION(marins_retour,CHORUS),
};

/* Dans l’antre du roi de la montagne */
static const struct Beat grieg_marche[]={
    {59,1},{61,1},{62,1},{64,1},{66,1},{62,1},{66,2},{65,1},
    {61,1},{65,2},{64,1},{60,1},{64,2},
};
static const struct Beat grieg_reponse[]={
    {59,1},{61,1},{62,1},{64,1},{66,1},{62,1},{66,1},{71,1},
    {69,1},{66,1},{62,1},{66,1},{69,4},
};
static const struct Beat grieg_second_appel[]={
    {54,1},{56,1},{58,1},{59,1},{61,1},{58,1},{61,2},{62,1},
    {58,1},{62,2},{61,1},{58,1},{61,2},
};
static const struct Beat grieg_seconde_reponse[]={
    {54,1},{56,1},{58,1},{59,1},{61,1},{58,1},{61,2},{62,1},
    {58,1},{62,2},{61,4},
};
static const struct Beat grieg_cadence[]={
    {59,1},{61,1},{62,1},{64,1},{66,1},{62,1},{66,1},{71,1},
    {66,1},{62,1},{66,1},{71,1},{59,4},
};
static const struct Phrase grieg[]={
    SECTION(grieg_marche,THEME_A),
    SECTION(grieg_reponse,THEME_A),
    SECTION(grieg_second_appel,THEME_B),
    SECTION(grieg_seconde_reponse,THEME_B),
    SECTION(grieg_marche,THEME_A),
    SECTION(grieg_cadence,ENDING),
};

/* Sur les flots */
static const struct Beat valse_balancement[]={
    {66,4},{69,4},{71,4},{73,4},{74,4},{71,4},{73,4},{74,4},
    {71,4},{73,10},{REST,2},
};
static const struct Beat valse_retour[]={
    {73,4},{74,4},{75,4},{78,4},{76,4},{74,4},{73,2},{71,2},
    {71,4},{73,4},{69,11},
};
static const struct Beat valse_reprise[]={
    {REST,1},{66,4},{69,4},{71,4},{73,4},{74,4},{71,4},{73,4},
    {74,4},{71,4},{73,10},{REST,2},
};
static const struct Beat valse_fin[]={
    {73,4},{76,4},{81,4},{81,4},{76,4},{73,4},{73,4},{71,4},
    {64,4},{69,12},
};
static const struct Phrase valse[]={
    SECTION(valse_balancement,THEME_A),
    SECTION(valse_retour,THEME_A),
    SECTION(valse_reprise,THEME_A),
    SECTION(valse_fin,ENDING),
};

/* Le French cancan */
static const struct Beat cancan_aller[]={
    {67,4},{69,1},{72,1},{71,1},{69,1},{74,2},{74,2},{74,1},
    {76,1},{71,1},{72,1},{69,2},{69,2},{69,1},{72,1},{71,1},
    {69,1},{67,1},{79,1},{78,1},{76,1},{74,1},{72,1},{71,1},
    {69,1},
};
static const struct Beat cancan_retour[]={
    {67,4},{69,1},{72,1},{71,1},{69,1},{74,2},{74,2},{74,1},
    {76,1},{71,1},{72,1},{69,2},{69,2},{69,1},{72,1},{71,1},
    {69,1},{67,1},{74,1},{69,1},{71,1},{67,4},
};
static const struct Phrase cancan[]={
    SECTION(cancan_aller,CHORUS),
    SECTION(cancan_retour,CHORUS),
};

/* Guillaume Tell */
static const struct Beat cavalerie_galop[]={
    {67,1},{67,1},{67,2},{67,1},{67,1},{67,2},{67,2},{72,2},
    {74,2},{76,2},{67,1},{67,1},{67,2},{67,1},{67,1},{72,2},
    {76,2},{74,2},{71,2},{67,2},{67,1},{67,1},
};
static const struct Beat cavalerie_arrivee[]={
    {67,2},{67,1},{67,1},{67,2},{67,2},{72,2},{74,2},{76,2},
    {72,1},{76,1},{79,5},{77,1},{76,1},{74,1},{72,2},{76,2},
    {72,4},
};
static const struct Phrase cavalerie[]={
    SECTION(cavalerie_galop,THEME_A),
    SECTION(cavalerie_arrivee,THEME_A),
};
