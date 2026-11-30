/* Ludwig van Beethoven, Bagatelle WoO 59. Single-line practice arrangement.
 * Source: OpenScore (CC0), https://musescore.com/score/4053926
 * The melody includes the exchanges between hands. Chords use their top note.
 * Wide figures change register to fit the 27 keys. A quarter is 24 ticks. */
static const struct Beat elise_opening[]={
    {76,6},{75,6}, /* m. 0 */
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 1 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 2 */
    {71,12},{REST,6},{64,6},{68,6},{71,6}, /* m. 3 */
};
static const struct Beat elise_first_ending[]={
    {72,12},{REST,6},{64,6},{76,6},{75,6}, /* m. 4 */
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 5 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 6 */
    {71,12},{REST,6},{64,6},{72,6},{71,6}, /* m. 7 */
    {69,24}, /* m. 8 */
};
static const struct Beat elise_second_ending[]={
    {72,12},{REST,6},{64,6},{76,6},{75,6}, /* m. 4 */
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 5 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 6 */
    {71,12},{REST,6},{64,6},{72,6},{71,6}, /* m. 7 */
    {69,12},{REST,6},{71,6},{72,6},{74,6}, /* m. 9 */
};
static const struct Beat elise_answer[]={
    {76,18},{67,6},{77,6},{76,6}, /* m. 10 */
    {74,18},{65,6},{76,6},{74,6}, /* m. 11 */
    {72,18},{64,6},{74,6},{72,6}, /* m. 12 */
};
static const struct Beat elise_echo[]={
    {71,12},{64,6},{64,6},{76,6},{64,6}, /* m. 13 */
    {64,6},{64,6},{76,6},{75,6},{76,6},{75,6}, /* m. 14 */
    {76,6},{75,6},{76,6},{75,6},{76,6},{75,6}, /* m. 15 */
};
static const struct Beat elise_refrain[]={
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 16 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 17 */
    {71,12},{REST,6},{64,6},{68,6},{71,6}, /* m. 18 */
    {72,12},{REST,6},{64,6},{76,6},{75,6}, /* m. 19 */
};
static const struct Beat elise_repeat_ending[]={
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 20 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 21 */
    {71,12},{REST,6},{62,6},{72,6},{71,6}, /* m. 22 */
    {69,12},{REST,6},{71,6},{72,6},{74,6}, /* m. 23 */
};
static const struct Beat elise_to_episode[]={
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 20 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 21 */
    {71,12},{REST,6},{62,6},{72,6},{71,6}, /* m. 22 */
    {69,12},{REST,6},{60,6},{60,6},{60,6}, /* m. 24 */
};
static const struct Beat elise_ornaments[]={
    {53,3},{57,3},{60,18},{65,9},{64,3}, /* m. 25 */
    {64,12},{62,12},{70,9},{69,3}, /* m. 26 */
    {69,6},{67,6},{65,6},{64,6},{62,6},{60,6}, /* m. 27 */
    {58,12},{57,9},{58,3},{57,3},{55,3},{57,3},{58,3}, /* m. 28 */
};
static const struct Beat elise_cadence[]={
    {60,24},{62,6},{63,6}, /* m. 29 */
    {64,18},{64,6},{65,6},{57,6}, /* m. 30 */
    {60,24},{62,9},{59,3}, /* m. 31 */
};
static const struct Beat elise_figuration[]={
    {60,3},{67,3},{55,3},{67,3},{57,3},{67,3},{59,3},{67,3},{60,3},{67,3},{62,3},{67,3}, /* m. 32 */
    {64,3},{67,3},{72,3},{71,3},{69,3},{67,3},{65,3},{64,3},{62,3},{67,3},{65,3},{62,3}, /* m. 33 */
};
static const struct Beat elise_figuration_end[]={
    {60,3},{67,3},{55,3},{67,3},{57,3},{67,3},{59,3},{67,3},{60,3},{67,3},{64,3},{67,3}, /* m. 34 */
    {64,3},{67,3},{72,3},{71,3},{69,3},{67,3},{65,3},{64,3},{62,3},{67,3},{65,3},{62,3}, /* m. 35 */
    {62,3},{65,3},{64,3},{63,3},{64,3},{59,3},{64,3},{63,3},{64,3},{59,3},{64,3},{63,3}, /* m. 36 */
};
static const struct Beat elise_transition[]={
    {64,18},{59,6},{76,6},{75,6}, /* m. 37 */
    {76,18},{71,6},{76,6},{75,6}, /* m. 38 */
    {76,6},{75,6},{76,6},{75,6},{76,6},{75,6}, /* m. 39 */
};
static const struct Beat elise_to_pedal[]={
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 58 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 59 */
    {71,12},{REST,6},{62,6},{72,6},{71,6}, /* m. 60 */
    {69,12},{REST,24}, /* m. 61 */
};
static const struct Beat elise_pedal[]={
    {73,36}, /* m. 62 */
    {74,24},{76,6},{77,6}, /* m. 63 */
    {77,24},{77,12}, /* m. 64 */
    {76,36}, /* m. 65 */
};
static const struct Beat elise_pedal_answer[]={
    {74,24},{72,6},{71,6}, /* m. 66 */
    {69,24},{69,12}, /* m. 67 */
    {69,12},{72,12},{71,12}, /* m. 68 */
    {69,36}, /* m. 69 */
};
static const struct Beat elise_pedal_return[]={
    {73,36}, /* m. 70 */
    {74,24},{76,6},{77,6}, /* m. 71 */
    {77,24},{77,12}, /* m. 72 */
    {77,36}, /* m. 73 */
};
static const struct Beat elise_pedal_end[]={
    {75,24},{74,6},{72,6}, /* m. 74 */
    {70,24},{69,12}, /* m. 75 */
    {68,24},{68,12}, /* m. 76 */
    {69,24},{REST,12}, /* m. 77 */
    {71,12},{REST,24}, /* m. 78 */
};
static const struct Beat elise_arpeggios[]={
    {57,4},{60,4},{64,4},{69,4},{72,4},{76,4},{74,4},{72,4},{71,4}, /* m. 79 */
    {57,4},{60,4},{64,4},{69,4},{72,4},{76,4},{74,4},{72,4},{71,4}, /* m. 80 */
    {57,4},{60,4},{64,4},{69,4},{72,4},{76,4},{74,4},{72,4},{71,4}, /* m. 81 */
};
static const struct Beat elise_chromatic[]={
    {70,4},{69,4},{68,4},{67,4},{66,4},{65,4},{64,4},{63,4},{62,4}, /* m. 82 */
    {73,4},{72,4},{71,4},{70,4},{69,4},{68,4},{67,4},{66,4},{65,4}, /* m. 83 */
};
static const struct Beat elise_last_return[]={
    {64,6},{63,6},{64,6},{59,6},{62,6},{60,6}, /* m. 84 */
    {57,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 85 */
    {71,12},{REST,6},{64,6},{68,6},{71,6}, /* m. 86 */
    {72,12},{REST,6},{64,6},{76,6},{75,6}, /* m. 87 */
};
static const struct Beat elise_final_cadence[]={
    {76,6},{75,6},{76,6},{71,6},{74,6},{72,6}, /* m. 102 */
    {69,12},{REST,6},{60,6},{64,6},{69,6}, /* m. 103 */
    {71,12},{REST,6},{62,6},{72,6},{71,6}, /* m. 104 */
    {69,12},{REST,12}, /* m. 105 */
};
static const struct Phrase elise[]={
    SECTION(elise_opening,THEME_A),
    SECTION(elise_first_ending,THEME_A),
    SECTION(elise_opening,THEME_A),
    SECTION(elise_second_ending,THEME_A),
    SECTION(elise_answer,THEME_A),
    SECTION(elise_echo,THEME_A),
    SECTION(elise_refrain,THEME_A),
    SECTION(elise_repeat_ending,THEME_A),
    SECTION(elise_answer,THEME_A),
    SECTION(elise_echo,THEME_A),
    SECTION(elise_refrain,THEME_A),
    SECTION(elise_to_episode,THEME_A),
    SECTION(elise_ornaments,THEME_B),
    SECTION(elise_cadence,THEME_B),
    SECTION(elise_figuration,THEME_B),
    SECTION(elise_figuration_end,THEME_B),
    SECTION(elise_transition,THEME_B),
    SECTION(elise_refrain,THEME_A),
    SECTION(elise_repeat_ending,THEME_A),
    SECTION(elise_answer,THEME_A),
    SECTION(elise_echo,THEME_A),
    SECTION(elise_refrain,THEME_A),
    SECTION(elise_to_pedal,THEME_A),
    SECTION(elise_pedal,THEME_C),
    SECTION(elise_pedal_answer,THEME_C),
    SECTION(elise_pedal_return,THEME_C),
    SECTION(elise_pedal_end,THEME_C),
    SECTION(elise_arpeggios,THEME_C),
    SECTION(elise_chromatic,THEME_C),
    SECTION(elise_last_return,THEME_A),
    SECTION(elise_repeat_ending,THEME_A),
    SECTION(elise_answer,THEME_A),
    SECTION(elise_echo,THEME_A),
    SECTION(elise_refrain,THEME_A),
    SECTION(elise_final_cadence,THEME_A)
};
