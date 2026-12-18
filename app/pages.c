/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8's pages: the state the input layer (ui.c) and the screen share, and the drawing. Part of the unity
 * build, after project.c and before ui.c; the host simulator includes it too. Polly's framework: a header
 * (the page, the tempo, REC, unsaved; messages and questions in an alert box), the main band (the page's
 * picture), the tag (where you are: track > pattern > scene, the page dots), the four knobs' strip (with
 * the track's ink under the values), the encoders' line and the footer (what the keys do here).
 * Each band is drawn only when what it shows changed (a hash of it). Over the main band: a list (SEL). The look:
 * below. */

/* The look: a theme (THEMES[]), and in every theme each instrument track its own ink, so the steps, the arrange
 * rows and the mix say whose they are at a glance. On a track's pages its ink is K_NOW (solid: sounding now, the
 * playhead, the picture's line, the background's colour as text on it) and K_TINT (its ink thinned over the
 * background: the steps with notes). Red (K_REC) only for recording, locks and questions. */
typedef struct {
    const char *name;
    uint16_t bg, panel, panel2, line, faint, dim, text, now_m, rec, aux;
    uint16_t ink[NTRK];
    uint8_t tint, mid;                                /* the ink's share over the background, of 16 */
} theme_t;
/* the themes (Setup: THEME; the project keeps it in rsv[1]: theme_ix); b/w is the default */
static const theme_t THEMES[] = {
    {"tape deck", RGB(24, 18, 14), RGB(44, 34, 26), RGB(70, 56, 42), RGB(74, 60, 46), RGB(120, 100, 80),
     RGB(190, 170, 140), RGB(244, 230, 200), RGB(150, 130, 104), RGB(230, 70, 40), RGB(240, 220, 180),
     {RGB(230, 180, 50), RGB(214, 96, 48), RGB(160, 170, 70), RGB(70, 170, 160), RGB(110, 150, 200), RGB(180, 110, 150),
      RGB(210, 170, 120), RGB(150, 190, 150)}, 6, 9},
    {"blueprint", RGB(16, 48, 104), RGB(24, 62, 128), RGB(40, 84, 156), RGB(60, 100, 170), RGB(110, 140, 200),
     RGB(170, 195, 235), RGB(240, 246, 255), RGB(130, 160, 215), RGB(255, 110, 90), RGB(255, 255, 255),
     {RGB(255, 150, 190), RGB(120, 240, 230), RGB(255, 200, 80), RGB(180, 240, 120), RGB(255, 170, 110),
      RGB(210, 180, 255), RGB(240, 120, 120), RGB(200, 230, 200)}, 7, 11},
    {"b/w", RGB(0, 0, 0), RGB(30, 30, 34), RGB(58, 58, 64), RGB(60, 60, 66), RGB(96, 96, 102),
     RGB(150, 150, 156), RGB(235, 235, 238), RGB(130, 130, 138), RGB(232, 44, 38), RGB(215, 215, 220),
     {RGB(255, 92, 170), RGB(40, 204, 192), RGB(244, 200, 60), RGB(104, 152, 255), RGB(255, 136, 64),
      RGB(110, 216, 110), RGB(178, 136, 255), RGB(214, 176, 136)}, 6, 9},
};
#define NTHEMES (sizeof THEMES / sizeof THEMES[0])
#define THEME_BW 2
#define THEME_SET 0x80u                               /* rsv[1]: a theme picked since 0.11 (before: 0 the default, then the
                                                       * tape deck, now b/w; 1 and 2 as they were) */
#define LARGE_TYPE 0x40u                              /* rsv[1] with THEME_SET: large type (Setup > SEL > LARGE TYPE) */
static int theme_ix(void)
{
    uint32_t v = proj.rsv[1];
    return (int)(v & THEME_SET ? (v & 0x3Fu) % NTHEMES : v % NTHEMES ? v % NTHEMES : THEME_BW);
}
static void theme_step(int d)
{
    proj.rsv[1] = (uint8_t)(THEME_SET | (proj.rsv[1] & THEME_SET ? proj.rsv[1] & LARGE_TYPE : 0u) |
                            (uint32_t)(theme_ix() + (int)NTHEMES + d) % NTHEMES);
}
static int large_type(void) { return LOOM_LARGE_TYPE && (proj.rsv[1] & (THEME_SET | LARGE_TYPE)) == (THEME_SET | LARGE_TYPE); }
static void large_type_set(int on)
{
    proj.rsv[1] = (uint8_t)(THEME_SET | (on ? LARGE_TYPE : 0u) | (uint32_t)theme_ix());
}
static const theme_t *theme = &THEMES[THEME_BW];
#define THEME_OF_PROJ() (&THEMES[theme_ix()])
#define AUTOSAVE_OFF 4u                              /* proj.rsv[2]: LOOM-8 saves only when SAVE is pressed */
#define CC_OUT_OFF 16u                                /* proj.rsv[2]: no MIDI CCs out (midicc.c; on by default) */
#define CC_IN_ENDLESS 1u                               /* proj.rsv[3]: CCs in from endless encoders, each a turn
                                                        * (midicc.c cc_delta; absolute by default) */
#define REC_EXTEND 32u                                 /* proj.rsv[3]: REC's MODE extend (rsv[2] bit 0 replace; seq.rec_extend) */
#define REC_OVERDUB 64u                                /* proj.rsv[3]: REC's MODE overdub (none of the three: auto) */
#define REC_STEP 128u                                 /* proj.rsv[3]: REC's +STEP: the playhead on after a note (0) */
#define MOD_VIEW_OFF 2u                                /* proj.rsv[3]: no MOD VIEW (on by default, old FM-1s too) */
static int ctrl_xy(void) { return (proj.rsv[3] & CTRL_XY) != 0; }   /* Setup's CONTROL: X-Y, SELECT and ALGORITHM swapped */
#define K_BG theme->bg
#define K_PANEL theme->panel
#define K_PANEL2 theme->panel2
#define K_LINE theme->line
#define K_DIM theme->dim
#define K_FAINT theme->faint
#define K_TEXT theme->text
#define K_NOW_M theme->now_m
#define K_REC theme->rec
#define K_SEL K_TEXT                                  /* the cursor, a held step, the knob last turned */
#define K_NOW k_now
#define K_TINT k_tint
#define K_NOW_T k_mid                                 /* the playhead on an empty step: the ink half thinned */
static uint16_t k_now, k_tint, k_mid;
static const theme_t *k_th;                           /* the theme k_now .. were made in */
static uint16_t trk_ink(int t) { return t >= 0 && t < NTRK ? theme->ink[t] : theme->aux; }
static uint16_t ink_mix(uint16_t ink, uint32_t a)    /* the ink at a/16 over the background */
{
    uint32_t pr = K_BG >> 11, pg = K_BG >> 5 & 63u, pb = K_BG & 31u;
    uint32_t r = ink >> 11, g = ink >> 5 & 63u, b = ink & 31u;
    return (uint16_t)(((r * a + pr * (16u - a)) / 16u) << 11 | ((g * a + pg * (16u - a)) / 16u) << 5 |
                      (b * a + pb * (16u - a)) / 16u);
}
static uint16_t trk_tint(int t) { return ink_mix(trk_ink(t), theme->tint); }
/* a muted track's row on the song: the ink's grey, pct % of the way from the background to it (made from the 5-bit
 * value: green has a bit more than red and blue, and mixing the channels apart left a green cast) */
static uint32_t ink_lum(uint16_t c)
{
    return (54u * ((c >> 11) * 255u / 31u) + 183u * ((c >> 5 & 63u) * 255u / 63u) + 19u * ((c & 31u) * 255u / 31u)) >> 8;
}
static uint16_t grey_at(uint16_t ink, int pct)
{
    const int a = (int)ink_lum(K_BG), z = (int)ink_lum(ink);
    const uint32_t v = (uint32_t)(a + (z - a) * pct / 100) >> 3;
    return (uint16_t)(v << 11 | v << 6 | v);
}
static uint16_t col_mix(uint16_t a, uint16_t b, uint32_t s)   /* a moved s/16 of the way to b */
{
    uint32_t ar = a >> 11, ag = a >> 5 & 63u, ab = a & 31u, br = b >> 11, bg = b >> 5 & 63u, bb = b & 31u;
    return (uint16_t)(((ar * (16u - s) + br * s) / 16u) << 11 | ((ag * (16u - s) + bg * s) / 16u) << 5 |
                      (ab * (16u - s) + bb * s) / 16u);
}

/* the pages (the spec's Buttons table): a button opens its first page, and goes on to the next each time it is pressed on one of them. EDIT: the engine
 * (a drum track: the shown key's knobs) and Play (a drum track: the key's model, random, pan, volume); ENV: the
 * envelope, the filter, the filter envelope (a drum track: the shown key's envelope and filter, then the kit's
 * envelope and the kit's bus filter: four pages); FX: the track's own: its two inserts (a kit's on the whole
 * kit, after its bus filter) and its sends (FX I and FX II are GLO's since 2026-11-26, after Mix:
 * page_group, grp_page); ARP three with the arp (its page 2, then hold). EDIT on a synth
 * track: the sound first, then how it plays: Engine, Sub where the engine has a second page of knobs (TP_X1..X4:
 * rayon's fall, acid's drive), Play (mode, glide, bend, octave), Play 2 (volume); rayon: Engine, Sub, Ops (P_KMOD),
 * Play, Play 2; knit: Engine, Osc 2 (osc 2's interval, fine, wave, shape), Mod (P_KMOD: sync, sweep, cross, the sub's
 * type), Levels (the Sub page: osc 2's level, sub, noise, analog), Play, Play 2; a kit or an FX track
 * Engine and Play */
enum { P_ARRANGE, P_SONG, P_STEPS, P_BAR, P_ENGINE, P_PLAY, P_PLAY2, P_SUB, P_OSC2, P_KMOD, P_ENV, P_FILTER, P_ENV2, P_KITF, P_MENV1, P_MENV2, P_CHARACTER, P_INSERT, P_SENDS,
       P_FX1, P_FX2, P_LFO, P_LFO2, P_PLAYERS, P_PLAYERS2, P_PLAYERS3, P_MIX, P_MASTER, P_MASTER2, P_MFILT, P_MASTER3, P_GLFO, P_SETUP,
       P_STATUS, P_MOD, P_SEND1, P_SEND2, NPAGES };   /* (P_MOD: the MOD track's one page, SEQ's when it is picked) */
static const char *const PAGE_NAME[NPAGES] = {"Home", "Song", "Steps", "More", "Engine", "Play", "Play 2", "Sub", "Osc 2", "Mod",
                                              "Envelope",
                                              "Filter", "Filter env", "Kit filter", "Mod env 1", "Mod env 2", "Insert 1", "Insert 2", "Sends", "FX I",
                                              "FX II", "LFO", "LFO 2", "Players", "Players 2", "Hold", "Mix",
                                              "Master EQ", "Master FX", "Master filter", "Master out", "LFO", "Setup",
                                              "Debug", "Lanes", "Send 1", "Send 2"};
static char *s_cat(char *b, const char *s);
static char *num_s(uint32_t v, char *b);
static const char *const GLFO_SHAPE[NGS + 1] = {"off", "sine", "triangle", "saw up", "saw down", "square", "random"};
static const char *const GLFO_DEST[NGD] = {"cutoff", "reso", "pitch", "pan", "volume", "FX1", "FX2", "insert 1"};
static void glfo_rate_text(int v, char *t)       /* synth.c glfo_hz: 16 bars .. 1/16 synced, then 0.02 .. 10 Hz */
{
    static const char *const SYNC[GL_SYNC_N] = {"16 bars", "8 bars", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8",
                                               "1/16"};
    if (v < GL_SYNC_N) {
        s_cat(t, SYNC[v]);
        return;
    }
    {
        uint32_t c = (uint32_t)(0.02f * fm_exp2f((float)(v - GL_SYNC_N) * (8.96578428f / 118.0f)) * 100.0f + 0.5f);
        char *e = num_s(c / 100u, t);
        *e++ = '.';
        *e++ = (char)('0' + c / 10u % 10u);
        *e++ = (char)('0' + c % 10u);
        s_cat(e, " Hz");
    }
}
static uint32_t glfo_route(void)                 /* the tracks it moves: bit t */
{
    const uint8_t *g = proj.trk[AUX_GLFO].par;
    return (uint32_t)(g[TP_LX] & 15u) | (uint32_t)(g[TP_LX2] & 15u) << 4;
}
/* a master page's knob k: its value (fx.h MS_*); Master FX's are its slot's (slot_knobs) */
static int mst_m(int p, int k) { return p == P_MASTER ? MS_EQ_LO + k : p == P_MFILT ? MS_DFILT + k : MS_PERC + k; }
/* Master FX's slot as a track's slot 1 (synth.h TP_SLOT[0]): its knobs' names, ranges and texts as a track's are */
static const uint8_t MS_SLOT[SL_N] = {MS_CTYPE, MS_CAMT, MS_CTONE, MS_CK3, MS_CMIX, MS_CX1, MS_CX2, MS_CX3, MS_CX4};
static void mst_par(uint8_t *par)
{
    for (int i = 0; i < NTP; i++)
        par[i] = 0;
    for (int j = 0; j < SL_N; j++)
        par[TP_SLOT[0][j]] = proj.master[MS_SLOT[j]];
}
static const struct { uint8_t btn, first, n; } PAGE_BTN[] = {
    {B_HOME, P_ARRANGE, 1}, {B_SEQ, P_SONG, 2}, {B_EDIT, P_ENGINE, 6}, {B_ENV, P_ENV, 6}, {B_FX, P_CHARACTER, 5},
    {B_LFO, P_LFO, 2}, {B_ARP, P_PLAYERS, 3}, {B_GLO, P_MIX, 8}, {B_SEQ, P_MOD, 1}};   /* (ranges; FX I and FX II
                                                     * are GLO's: page_group) */   /* (the last: the MOD track's,
                                                     * page_button) */
#define NPAGE_BTN (sizeof PAGE_BTN / sizeof PAGE_BTN[0])
#define G_GLO 7                                      /* (PAGE_BTN's GLO) */
/* GLO's sections (2026-12-14): Mix, FX (the two effects), Master (EQ, FX, filter, out), LFO, Setup, and Debug in a
 * debug build. GLO steps through the sections; FX and Master have their pages as tabs, SELECT picks one */
enum { GLS_MIX, GLS_FX, GLS_MASTER, GLS_LFO, GLS_SETUP, GLS_DEBUG, GLS_N };
static const char *const GLO_SEC_NAME[GLS_N] = {"MIX", "FX", "MASTER", "LFO", "SETUP", "DEBUG"};
static const uint8_t GLO_FIRST[GLS_N] = {P_MIX, P_FX1, P_MASTER, P_GLFO, P_SETUP, P_STATUS};
static const uint8_t GLO_TAB_PAGE[8] = {P_FX1, P_FX2, P_SEND1, P_SEND2, P_MASTER, P_MASTER2, P_MFILT, P_MASTER3};
static const char *const GLO_TAB_NAME[8] = {"FX1", "FX2", "SEND1", "SEND2", "EQ", "FX", "FILTER", "OUT"};
/* FX's SEND1 and SEND2 (2026-12-15): an effect's own screen, its knobs what goes into it */
static int send_page(int p) { return p == P_SEND1 || p == P_SEND2; }
static int fx_of_send(int p) { return p == P_SEND2 ? P_FX2 : P_FX1; }   /* the effect page it shows */
static int glo_sec(int p)                            /* GLO's section of page p, -1: not GLO's */
{
    switch (p) {
    case P_MIX: return GLS_MIX;
    case P_FX1: case P_FX2: case P_SEND1: case P_SEND2: return GLS_FX;
    case P_MASTER: case P_MASTER2: case P_MFILT: case P_MASTER3: return GLS_MASTER;
    case P_GLFO: return GLS_LFO;
    case P_SETUP: return GLS_SETUP;
    case P_STATUS: return GLS_DEBUG;
    }
    return -1;
}
static int glo_tab_n(int p)                          /* the tabs of page p's section (0: none) */
{
    const int s = glo_sec(p);
    return s == GLS_FX || s == GLS_MASTER ? 4 : 0;
}
static int glo_tab_at(int p) { return glo_sec(p) == GLS_FX ? 0 : 4; }   /* (and the first in GLO_TAB_*) */
static int glo_tab(int p)                            /* page p's place among them */
{
    const int a = glo_tab_at(p), n = glo_tab_n(p);
    for (int i = 0; i < n; i++)
        if (GLO_TAB_PAGE[a + i] == p)
            return i;
    return 0;
}
static int page_group(int p)
{
    if (p == P_FX1 || p == P_FX2 || send_page(p))    /* (FX I and FX II: GLO's, after Mix) */
        return G_GLO;
    for (uint32_t i = 0; i < NPAGE_BTN; i++)
        if (p >= PAGE_BTN[i].first && p < PAGE_BTN[i].first + PAGE_BTN[i].n)
            return (int)i;
    return 0;
}
static int group_n(int g);                           /* the pages a button has now (the track decides) */
static const char *const BTN_LABEL[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                          "PLAY", "REC", "OCT-", "OCT+"};

/* the tracks: 1-8, then the aux tracks (the tag's short names, the pages' long ones) */
static const char *const TRACK_NAME[NALLTRK] = {"T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8", "LFO", "FX1", "FX2"};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static const char *const TS_NAME[NTS] = {"1/2", "1", "2", "3", "4", "5", "6", "8", "16"};
static const char *const LIGHTS_NAME[3] = {"off", "on", "keys"};
/* Setup's CLOCK: the knob's order (internal, receive, send) and the stored SEQ_CLK_* (0, 1 were off, on) */
static const char *const CLOCK_NAME[SEQ_NCLK] = {"internal", "receive", "send"};
static const uint8_t CLOCK_POS[SEQ_NCLK] = {0, 2, 1};                  /* SEQ_CLK_* -> the knob's position */
static const uint8_t CLOCK_AT[SEQ_NCLK] = {SEQ_CLK_INTERNAL, SEQ_CLK_RECEIVE, SEQ_CLK_SEND};
static const char *const CLOCK_ROW[SEQ_NCLK] = {"internal", "sends", "receive"};
static const char *const METRO_NAME[3] = {"off", "rec only", "on"};
static const char *const CIN_NAME[4] = {"off", "1 bar", "2 bars", "first note"};   /* the count-in's (NCIN) */
static const char *const REC_MODE_NAME[4] = {"auto", "overdub", "replace", "extend"};
static const char *const ONOFF[2] = {"off", "on"};
static const char *const LINK_NAME[9] = {"off", "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8"};
static const char *const CORE2_NAME[4] = {"one core", "two cores", "lost", "barred"};
static const char *const USBA_NAME[3] = {"follows volume", "full level", "stereo"};

/* the keys: 0 = F3; the white and the black ones in order */
static const uint8_t WHITE_K[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_K[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
#define KEY_BASE 53                                  /* F3 at octave 0 */
enum { KM_NONE, KM_PLAY, KM_STEP, KM_MUTE, KM_SOUND,
       KM_TRACK, KM_SAVE, KM_SOLO, KM_SCALE, KM_ROUTE, KM_STEPSOUND, KM_IDLE, KM_BARK,
       KM_STEPCHORD, KM_KSOLO };   /* KM_IDLE: does nothing */   /* what a held key does */

/* the input's and the screen's state */
static struct {
    uint32_t btn, keys, btn_used, btn_t[NB];
    uint32_t enc_t[NE];
    uint32_t act_t;
    char msg[2][32];                             /* (the second part up to 31: "set Weave on the ARP page") */
    uint32_t msg_until;
    uint32_t undo_tip;                               /* the footer says HOME+REC undo till then (an edit undo can take
                                                      * back: ui.c say_as; a tester never found the undo, 2026-12-04) */
    uint8_t msg_kind, msg_no;
    int8_t touched;
    uint32_t touch_until;
    uint32_t frame;
    uint8_t page;
    uint8_t any_btn;
    uint8_t ask;                                     /* a question on screen (SEL yes, HOME no) */
    char ask_q[48];
    void (*ask_yes)(void);
    void (*ask_no)(void);
    uint8_t ask_arg;
    uint8_t dirty;                                   /* the project changed since it was saved */
    uint8_t bar;                                     /* Steps: the bar shown 0..3 */
    uint8_t bar_want, bar_cut;                       /* the bar chosen, which a shorter track shows its last bar for
                                                      * (bar_cut: that bar as shown, 0xFF none): ui.c track_select */
    uint8_t dsound;                                  /* a drum track: the key shown 0..10 */
    uint8_t roll_note;                               /* the piano roll (T1-T8): the note whose row is picked (a kit's
                                                      * row is dsound) */
    uint8_t roll_pos;                                /* and the playhead, the step 0..255, while stopped */
    uint8_t roll_free;                               /* the cursor moved while it plays: the grid stays with it */
    uint8_t roll_first, roll_kept;                   /* the first step its grid shows (roll_follow), and as it was when
                                                      * PLAY started, for the stop */
    uint32_t roll_keys, roll_rm;                     /* the keys held that wrote or found a note there (its step in
                                                      * key_t): ALGORITHM sets its length; roll_rm: it goes at the
                                                      * release */
    int8_t oct;                                      /* the keys' octave -4..4 */
    uint8_t rem[SN], nrem;                           /* the remembered notes (the last keys held together) */
    uint8_t chord[8], nchord;                        /* the keys held together now (notes) */
    uint16_t held;                                   /* Steps: the white keys down as steps (bit = cell) */
    uint8_t held_first;                              /* the first held step (the one edited) */
    uint8_t held_used;                               /* a held step was edited: its release toggles nothing */
    uint8_t held_multi;                              /* more than one step has been held since the first: no release
                                                      * toggles a step */
    uint8_t len_key;                                 /* a later step held with the first alone, + 1: let go with
                                                      * nothing edited, the first's length to it (0 none) */
    uint8_t chordmode;                               /* a step held, SEQ tapped: the keys write its chord, and stay
                                                      * doing so even if the step is let go (chord_held is who they
                                                      * write to). SEQ tapped again turns it off */
    uint16_t chord_held;                             /* chord mode: the steps it writes to (ui.held's snapshot when
                                                      * it turned on), in chord_bar of pattern chord_pat: a scene
                                                      * change while it is on moves neither */
    uint8_t chord_bar, chord_pat;
    uint8_t chord_pool;                              /* chord mode on a random track: the keys pick the pattern's
                                                      * pool (pattern.h LANE_POOL), not a step's chord */
    uint8_t chord_down;                              /* chord mode: the chord's keys still down (0: the next key
                                                      * starts a fresh chord, replacing the held steps' notes) */
    uint8_t lockpg;                                  /* a step held + EDIT / ENV / FX / LFO: the lock editor's page + 1 */
    uint8_t cursor;                                  /* step record: the step the keys write */
    uint8_t rec_armed;                               /* REC on while stopped: the keys write (the piano roll: at the
                                                      * playhead; COND, THROW: step record) */
    uint8_t roll_added;                              /* a note written since the keys were last all up (+STEP) */
    uint8_t srec_down;                               /* step record: the keys of the chord being written still down */
    uint8_t rec_held, rec_latched;                   /* REC down on a sound page while playing; recording on */
    uint8_t kmode[NKEYS], knote[NKEYS];              /* each held key: KM_*, its note / scene / fx */
    uint8_t ktrk[NKEYS];                             /* and the track its note plays on (KM_PLAY) */
    uint32_t key_t[NKEYS];
    uint32_t play_t;
    uint8_t last_inst;                               /* the instrument track selected last (the FX pages audition it) */
    uint16_t solo;                                   /* the tracks soloed at the mixer (bit t): their key held on Mix or
                                                      * with SEQ on the song */
    uint16_t solo_lat;                               /* the tracks a double tap soloed: they stay soloed, let go */
    uint8_t solo_tap_trk, solo_tap_mut;              /* Mix: the last tap's track, the state it changed + 1 (0: none),
                                                      * and when it was let go (a double tap) */
    uint32_t solo_tap_t;
    uint16_t ksolo[NTRK], ksolo_lat[NTRK];           /* Mix: a kit's sounds soloed within it (bit k: sound k), and
                                                      * those a double tap soloed (solo and solo_lat, a kit's) */
    uint16_t preset_i, pick_preset;               /* (more than 255 presets and user slots) */
    uint8_t pick_engine, pick_slot;
    uint8_t slot_row, slot_act, slot_q;          /* SETUP's projects: the row picked + 1 (0: the open one's), the
                                                  * action (SA_*), the question its row asks (SQ_*, 0 none) */
    uint8_t pick_kit, pick_kslot;                    /* a kit track's KIT (0..3 factory, 4.. user) and SAVE KIT */
    uint8_t pick_bt;                                 /* Bluetooth audio's FORGET: the remembered device */
    uint8_t pick_paste;
    uint8_t song_bar, song_first, song_kept;         /* the song screen: the cursor's bar, the first shown, and as it
                                                      * was when PLAY was pressed */
    uint8_t last_roll;                               /* SEQ's page last shown: 1 the pattern editor, 0 the song */
    uint8_t playing;
    uint32_t sig[7];
    uint8_t song_top;                                /* the song screen: the first track row shown (T1..T3) */
    uint8_t song_mod;                                /* its cursor is on the MOD row (SEQ + SELECT): kept while
                                                      * on other pages */
    uint8_t take, ntake;                             /* a MOD take on: its pattern + 1; the knobs turned in it */
    struct {
        uint16_t p;
        uint8_t tg, orig, v, l, on, at;              /* (its own value before; the latest; its lane, 0xFF none;
                                                      * writing till the pass ends; the next step from) */
    } tk[NMODL];
    uint16_t rep_at;                                 /* a MOD take in MODE replace: the playhead's step + 1 at the last
                                                      * look (0: none), the lanes it cleared (a bit a pool slot) */
    uint32_t rep_l[(NLANE + 31) / 32];
    uint8_t mod_lane;                                /* the lane picked (SELECT), of the pattern's */
    uint8_t lane_col;                                /* Lanes' cursor: its step in the bar shown (ui.bar): lane_at */
    uint8_t lane_zoom, lane_first, lane_free;        /* its view: 1 bar, 2, all (KNOB 3); the first step shown; the
                                                      * cursor moved while playing (the view then stays with it) */
    uint16_t mm_par;                                 /* Steps' mod mode: the pattern's knob edited, its TP_* + 1 (0:
                                                      * off), on track mm_trk, pattern mm_pat (KNOB 4) */
    uint8_t mm_trk, mm_pat;
    uint8_t learn_said;                              /* SEQ held: LEARN_MSG shown for this hold */
    uint16_t val_gone;                               /* a value turned off past its lowest: lane and step (val_key):
                                                      * a click up there puts the lowest back (0: none) */
    uint8_t glo_tab[2];                              /* GLO's FX and Master: the tab's page last on screen (0: the
                                                      * first) */
    uint8_t last_pg[8];                              /* each page button's page last on screen (PAGE_BTN's first 8; SEQ's
                                                      * may be Lanes): pressed from elsewhere it opens that one (0: none) */
    uint8_t roll_trk;                                /* the piano roll's track when last on screen */
    uint8_t knob_mute;                               /* the knob (+ 1) that taught LEARN: ignored till it rests */
    uint32_t knob_mute_t;
    uint32_t sl_keys;                                /* Slices: the keys held that select (bit k) */
    uint8_t sl_k, sl_zoom, sl_start;                 /* its slice selected (from 0: one for every track, as dsound; past
                                                      * the last it is the last, sl_now), its picture x1 << sl_zoom,
                                                      * START FROM's choice (4 << sl_start) */
    uint8_t sl_new, sl_last;                         /* a key pressed, its slice to be selected once it has played (its
                                                      * number + 1), and the key whose slice is selected (+ 1; 0: not a
                                                      * key's) */
    uint8_t sl_on, sl_fixed;                         /* the page was there the last time; slice 1's "fixed" said */
    uint8_t cat_k, cat_n;                            /* the centre catch: the knob holding at the centre + 1, the
                                                      * detents it still holds for (centre_catch) */
    /* the piano roll's selection (HOME held and the cursor's knobs): steps c0..c1, rows lo..hi (notes; a kit: sounds
     * 1..), of that track and pattern, box_end the last step it covers (past c1: a long note's tail, which selects
     * nothing more); the corner it was drawn from; what this hold of HOME does (0 nothing yet, 1
     * draws, 2 drags) */
    uint8_t box_on, box_trk, box_pat, box_c0, box_c1, box_end, box_lo, box_hi, box_ac, box_av, box_mode;
    uint8_t box_fit;             /* the selection is a tapped note's: it fits it (a drawn one keeps its size) */
    /* the dots' selection, on the MOD strip and on Lanes (HOME, as the roll's): steps ms_c0..ms_c1 of the knob or lane
     * shown, the corner it was drawn from; what this hold of HOME does (0 nothing yet, 1 draws, 2 drags); whose it is
     * (dots_on) */
    uint8_t ms_on, ms_c0, ms_c1, ms_ac, ms_mode, ms_own;
    uint8_t fn_c0;               /* a drawn selection's left edge when a LENGTH run began (it stretches, and back) */
    /* the roll's NOTES (KNOB 3) and FUNC (KNOB 4): fn what FUNC does; fn_live a run of LENGTH or ROTATE turns (FL_*),
     * on fn_trk's pattern fn_pat, fn_d clicks from how the notes were, fn_box: the selection's, fn_w: the columns a
     * rotation wraps in; fn_mute: FUNC ignored till it rests (after ADD, DELETE); paste_t: just pasted */
    uint8_t fn, fn_live, fn_trk, fn_pat, fn_box, fn_mute, pasted;
    uint8_t sfn;                 /* the song's BLOCKS (KNOB 3): what its FUNC does (SF_*) */
    uint16_t fn_w;                                   /* (256 in a whole pattern of 16 bars) */
    int16_t fn_d;
    uint8_t tap_n;               /* HOME taps in a row (1..3; 0: none): each widens the selection */
    uint32_t tap_t;              /* the last one's time */
    uint32_t fn_t, paste_t;
} ui;

/* SEL: the screen as a list: the page's knobs, then its actions */
enum { LK_KNOB, LK_MORE, LK_ACTION, LK_PICK, LK_NOTE, LK_HEAD };   /* LK_NOTE: a line that says what to do; LK_HEAD:
                                                                    * a section's name (neither ever picked) */
enum { A_COPY_PAT, A_PASTE_PAT,
       A_ENGINE, A_PRESET, A_SCRAMBLE, A_SAVE_PRESET, A_INIT, A_AT_END,
       A_USB_AUDIO, A_PANIC, A_EFFECT, A_REMOVE_NOTE,
       A_PLAYMODE, A_FTYPE, A_FX_HP, A_FX_LP, A_FX_SEND, A_THEME, A_PUMP_BY, A_PUMP_REL,
       A_PUMP_ACC, A_LEVEL, A_AUTOSAVE, A_RANDOM_SOUNDS, A_MIDI_OUT,
       A_COPY_STEP, A_PASTE_STEP, A_PASTE_LOCKS, A_DOUBLE, A_CLEAR_STEP_LOCKS, A_CC_OUT, A_GROOVE_TYPE,
       A_KIT, A_SAVE_KIT, A_MIDI_CC, A_USB_HOST, A_BT_MIDI, A_BT_AUDIO, A_BT_ADEV, A_BT_DEVICE, A_BT_DEV, A_BT_LOOK,
       A_BT_FORGET, A_BT_DISCONNECT, A_PASTE, A_COPY_EMPTY,
       A_COPY_SOUND, A_PASTE_SOUND, A_COPY_KEY, A_PASTE_KEY, A_KIT_FILTER,
       A_LARGE_TYPE, A_CC_IN, A_MOD_VIEW, A_CPU, A_LIGHTS, A_CLOCK, A_NOTES,
       A_MOD_REMOVE, A_MOD_CLEAR, A_MOD_KIND, A_GO_FX1, A_GO_FX2, A_K1LEVEL, A_KSWTO, A_SLOT_X1, A_SLOT_X2, A_SLOT_X3, A_SLOT_X4,
       A_ME_TGT1, A_ME_SUS1, A_ME_LOOP1, A_ME_TGT2, A_ME_SUS2, A_ME_LOOP2,
       A_SL_ADD, A_SL_REMOVE, A_SL_START, A_SL_SAMPLE, A_MIDI_CH, A_TEMPO, A_DEL_BAR, A_SCALE, A_GROOVE_AMT, A_CONTROL, NACTIONS };   /* (A_ME_*: the mod envelopes' rows,
                                                     * set as A_SLOT_X* are) */   /* (A_SLOT_X*: a slot page's
                                                     * extras; A_GO_FX*: Sends' way to GLO's FX I, FX II) */
static const char *const ACTION_NAME[NACTIONS] = {
    "COPY PATTERN", "PASTE PATTERN", "ENGINE", "PRESET", "SCRAMBLE", "SAVE AS PRESET", "RESET SOUND",
    "AT END", "USB AUDIO",
    "ALL NOTES OFF", "EFFECT", "REMOVE", "PLAY MODE", "FILTER TYPE", "HIGH-PASS", "LOW-PASS",
    "SEND TO FX2", "THEME", "PUMP SOURCE", "RELEASE", "ACCENT", "MASTER LEVEL", "AUTOSAVE",
    "RANDOMIZE SOUNDS", "MIDI OUT", "COPY STEP", "PASTE STEP",
    "PASTE LOCKS ONLY", "DOUBLE PATTERN", "CLEAR LOCKS", "CC OUT", "GROOVE TYPE", "KIT", "SAVE KIT", "KNOB CC",
    "USB PORT", "BT MIDI", "BT AUDIO", "AUDIO DEVICE", "MIDI DEVICE", "DEVICE", "LOOK AGAIN", "FORGET", "DISCONNECT",
    "PASTE", "COPY TO EMPTY", "COPY SOUND", "PASTE SOUND", "COPY DRUM", "PASTE DRUM",
    "KIT FILTER", "LARGE TYPE", "CC IN",
    "MOD VIEW", "CPU", "LIGHTS", "CLOCK", "NOTES", "REMOVE LANE", "CLEAR LANE", "SHAPE", "FX1", "FX2", "OSC 1 LEVEL", "SWEEP TO", "EXTRA 1", "EXTRA 2", "EXTRA 3", "EXTRA 4",
    "TARGET", "RELEASE", "LOOP", "TARGET", "RELEASE", "LOOP", "SPLIT SLICE", "MERGE SLICE", "EVEN SLICES",
    "USE SAMPLE'S SLICES", "MIDI CHANNEL", "TEMPO", "DELETE BAR", "SCALE", "GROOVE AMOUNT", "CONTROL"};
_Static_assert(NPROJ == 3, "SETUP's screen: a row a project");
/* a pick ALGORITHM sets at once (a setting: SEL only leaves the list), as against a choice SEL then carries out */
static int pick_sets(int a)
{
    if (a >= A_SLOT_X1 && a < A_SL_ADD)              /* (a slot's extras, the mod envelopes': out of the switch's
                                                      * table) */
        return 1;
    switch (a) {
    case A_USB_AUDIO: case A_THEME: case A_LARGE_TYPE: case A_PLAYMODE: case A_FTYPE:
    case A_FX_HP: case A_FX_LP: case A_FX_SEND: case A_PUMP_BY: case A_PUMP_REL: case A_PUMP_ACC: case A_LEVEL:
    case A_AT_END: case A_GROOVE_TYPE: case A_AUTOSAVE: case A_MIDI_OUT: case A_MIDI_CH: case A_CC_OUT: case A_MIDI_CC:
    case A_USB_HOST: case A_KIT_FILTER: case A_CC_IN: case A_MOD_VIEW: case A_CPU:
    case A_MOD_KIND:
    case A_K1LEVEL: case A_KSWTO: case A_TEMPO: case A_SCALE: case A_GROOVE_AMT: case A_CONTROL:
    case A_LIGHTS: case A_CLOCK: case A_NOTES:
        return 1;
    default:
        return 0;
    }
}
/* a MIDI track's eight rows of A_MIDI_CC: each knob's CC (ui.c list_midi_knob reads the digit back) */
static const char *const MIDI_CC_ROW[8] = {"KNOB 1 CC", "KNOB 2 CC", "KNOB 3 CC", "KNOB 4 CC", "KNOB 5 CC",
                                           "KNOB 6 CC", "KNOB 7 CC", "KNOB 8 CC"};
#define LIST_ROWS 42                  /* (HOME's, EDIT's: their pages' knobs, their actions, the sections' names; knit's the longest: 42 since Play 2's GROUP) */
#define LIST_SHOWN 10                 /* rows of LIST_RH on the screen (a section's name is LIST_HH) */
#define LIST_RH (LARGE ? 26 : 20)     /* (large type: taller rows, about seven on the screen) */
#define LIST_HH (LARGE ? 28 : 24)
#define LIST_HG (LARGE ? 12 : 10)      /* (the space above a section's name, but the first) */
static struct {
    uint8_t open, n, sel, top;
    uint8_t bt;                                      /* a Bluetooth list instead of the page's: 1 audio, 2 MIDI devices */
    struct { const char *name; char val[24]; uint8_t kind, id; } row[LIST_ROWS];
} lst LOOM_CR;

/* the undo: one stage, whatever was changed last (HOME + REC swaps it back, HOME + PLAY swaps again: redo): a
 * pattern with its locks, a track's sound (or T2-T8 at once), the master, the arrangement (song, weave), or a
 * track's slice points */
enum { U_PAT, U_SOUND, U_MASTER, U_ARR, U_CUTS, U_MOD };
#define UNDO_LANES 13                     /* (a pattern's 12 locks and its random pool) */
static struct {
    uint8_t valid, redo, kind, trk, n, pt, nl, rsv;
    uint32_t t;
    union {
        struct { tpat_t pat; step_t st[PAGE_STEPS]; lane_t lane[UNDO_LANES]; } p;   /* (pat's settings; its steps
                                                      * in st: pat.pg[0] 1 if it had them, pg[1..] unused) */
        trk_t s[NTRK - 1];
        struct { trk_t s; cuts_t cut; } sc;          /* U_CUTS: cut, a track's points (v[0] 0: none). PASTE SOUND's
                                                      * U_SOUND (nl 1): its sound and them */
        uint8_t master[NMS];
        uint8_t mod[MOD_STEPS];                      /* U_MOD: a Lanes lane's values (trk, pt: its lane's trk and
                                                      * pattern; n: its parameter) */
        struct { song_t song; } a;
    } u;
} undo LOOM_CR;
enum { CK_PAT, CK_STEP };
static uint8_t clip_ok, clip_trk, clip_pat, clip_kind, clip_from;   /* COPY PATTERN / STEP: which (CK_*: the
                                                 * step copied), read at PASTE (no copy kept: the
                                                 * pool is short) */
static uint8_t snd_clip, key_clip, key_clip_k;   /* COPY SOUND (the track + 1), COPY DRUM (the kit track + 1, its key):
                                                 * read at PASTE, as above */

/* ---------------------------------------------------------- helpers --- */
static int smp_index(const uint8_t *p)               /* its sample (TP_E1), past the last: the last, as the engine plays */
{
    return p[TP_E1] < smp_slots() ? p[TP_E1] : smp_slots() - 1;
}
static char *num_s(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}
static char *num_i(int32_t v, char *b)
{
    if (v < 0) {
        *b++ = '-';
        v = -v;
    }
    return num_s((uint32_t)v, b);
}
static char *s_cat(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}
static uint32_t hash_u(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t hash_s(uint32_t h, const char *s)
{
    while (s && *s)
        h = hash_u(h, (uint8_t)*s++);
    return h;
}
static uint32_t s_len(const char *s)
{
    uint32_t n = 0;
    while (s[n])
        n++;
    return n;
}
static int s_eq(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
static char *upcase(char *s)
{
    for (char *c = s; *c; c++)
        if (*c >= 'a' && *c <= 'z')
            *c = (char)(*c - 32);
    return s;
}
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "bt.c"                                      /* Bluetooth audio and MIDI devices: their state, their words */
static char *note_name(int n, char *b)               /* "C4" (60), "Eb3" */
{
    char *e = s_cat(b, NOTE_NAME[(n % 12 + 12) % 12]);
    return num_i(n / 12 - 1, e);
}
static const int8_t SIN32[32] = {0, 20, 38, 56, 71, 83, 92, 98, 100, 98, 92, 83, 71, 56, 38, 20,
                                 0, -20, -38, -56, -71, -83, -92, -98, -100, -98, -92, -83, -71, -56, -38, -20};
static int32_t sin100(uint32_t k) { return SIN32[k & 31u]; }
static int32_t cos100(uint32_t k) { return SIN32[(k + 8u) & 31u]; }

/* a rounded box; the corners anti-aliased (each corner pixel by its distance from the corner's centre) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
#ifdef GFX_AUDIT
    gfx_audit_box(x, y, w, h);
#endif
    if (r > h / 2)
        r = h / 2;
    if (r > w / 2)
        r = w / 2;
    if (r < 1) {
        cv_rect(x, y, w, h, c);
        return;
    }
    cv_rect(x, y + r, w, h - 2 * r, c);
    cv_rect(x + r, y, w - 2 * r, r, c);
    cv_rect(x + r, y + h - r, w - 2 * r, r, c);
    for (int32_t j = 0; j < r; j++)
        for (int32_t i = 0; i < r; i++) {
            float dx = (float)r - ((float)i + 0.5f), dy = (float)r - ((float)j + 0.5f), d2 = dx * dx + dy * dy;
            float cov = (float)r + 0.5f - (d2 > 1.0f ? f_sqrt1(d2) : 1.0f);
            uint32_t a = cov >= 1.0f ? 256u : cov <= 0.0f ? 0u : (uint32_t)(cov * 256.0f);
            cv_blend(x + i, y + j, c, a);                     /* the four corners, mirrored */
            cv_blend(x + w - 1 - i, y + j, c, a);
            cv_blend(x + i, y + h - 1 - j, c, a);
            cv_blend(x + w - 1 - i, y + h - 1 - j, c, a);
        }
}
static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c, uint16_t in)
{
    cv_round(x, y, w, h, r, c);
    cv_round(x + 1, y + 1, w - 2, h - 2, r > 0 ? r - 1 : 0, in);
}
static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}
static void text_r(int32_t xr, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(xr - text_w(f, s), y, f, s, c);
}
static int32_t cap_y(int32_t top, int32_t h, const felucca_font_t *f)
{
    int32_t c2 = f == &FONT_M ? 21 : 14;
    return (2 * top + h - 1 - c2) >> 1;
}
static int32_t text_fit(int32_t x, int32_t y, const felucca_font_t *f, const char *s, int32_t w, uint16_t c)
{
    char b[48];
    uint32_t n;
    for (n = 0; n < sizeof b - 1u && s[n]; n++)
        b[n] = s[n];
    b[n] = 0;
    loom_track |= lt_on && text_w(f, b) > w;         /* (large type: too wide, the letters 1 px closer first) */
    while (n && text_w(f, b) > w)
        b[--n] = 0;
#ifdef GFX_AUDIT
    if (s[n])                                        /* (the layout audit: a text cut to fit is cut off on the screen) */
        ga_report("CUT TO FIT", s, b, x, y + cv_oy);
#endif
    x = cv_text(x, y, f, b, c);
    loom_track = 0;
    return x;
}
static uint32_t s_find_sp(const char *s)            /* the first space's place (the end: none) */
{
    uint32_t i = 0;
    while (s[i] && s[i] != ' ')
        i++;
    return i;
}
static int upper_only(const char *s)
{
    while (*s)
        if ((uint8_t)*s++ > 95u)
            return 0;
    return 1;
}
static int32_t pill_o(int32_t x, int32_t y, int32_t w, const char *s, uint16_t c, uint16_t fg)
{
    if (!w)
        w = text_w(&FONT_S, s) + 16;
    cv_round(x, y, w, 20, 6, c);
    cv_round(x + 1, y + 1, w - 2, 18, 5, K_BG);
    text_c(x + w / 2, cap_y(y, 20, &FONT_S), &FONT_S, s, fg);
    return x + w;
}
#define SEP_W 13
static int32_t segs_w(const felucca_font_t *f, const char *s)
{
    char b[48];
    int32_t w = 0;
    uint32_t n = 0;
    for (;; s++) {
        if (*s == '|' || *s == '>' || !*s) {
            b[n] = 0;
            w += text_w(f, b);
            n = 0;
            if (!*s)
                return w;
            w += SEP_W;
        } else if (n < sizeof b - 1u)
            b[n++] = *s;
    }
}
static int32_t segs(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    char b[48];
    uint32_t n = 0;
    for (;; s++) {
        if (*s == '|' || *s == '>' || !*s) {
            b[n] = 0;
            x = cv_text(x, y, f, b, c);
            n = 0;
            if (!*s)
                return x;
            if (*s == '>')
                for (int j = 0; j < 7; j++)
                    cv_rect(x + 4 + (j < 4 ? j : 6 - j), y + 6 + j, 2, 1, K_FAINT);
            else
                cv_round(x + 5, y + 8, 3, 3, 1, c);
            x += SEP_W;
        } else if (n < sizeof b - 1u)
            b[n++] = *s;
    }
}

/* --------------------------------------------------------- the model --- */
/* the bands, top to bottom: the header, the main band (a page's picture), the tag, the knobs, the hints (the
 * encoders' line, the footer). Large type (Setup > SEL > LARGE TYPE, gfx_loom.c loom_type) gives the header, the
 * tag and the knobs more room and the picture less; the hints stay where and as they are */
typedef struct { int16_t hdr_h, main_y, main_h, tag_y, tag_h, knb_y, knb_h, enc_y, foot_y; } bands_t;
static const bands_t BANDS[5] = {{24, 24, 120, 172, 14, 186, 54, 208, 224},   /* (normal: the knobs at the foot, no hints: 2026-12-07) */
                                 {30, 30, 82, 112, 24, 136, 72, 208, 224},
                                 {30, 30, 98, 128, 24, 152, 72, 224, 224},   /* (large, Steps: one hint row) */
                                 {24, 24, 148, 172, 14, 186, 54, 208, 224},    /* (normal, the piano roll: the picture down
                                                      * to the tag, 2026-12-07) */
                                 {24, 46, 120, 172, 14, 186, 54, 208, 224}};   /* (normal, GLO's FX and Master: the tabs
                                                      * under the header, the picture below them, 2026-12-14) */
static const bands_t *band = &BANDS[0];
static uint8_t large_on;                             /* the band is not BANDS[0] (a byte: 400 B smaller than comparing) */
#define HDR_H (band->hdr_h)
#define MAIN_Y (band->main_y)
#define MAIN_H (band->main_h)
#define TAG_Y (band->tag_y)
#define TAG_H (band->tag_h)                          /* the small font's descenders fit */
#define KNB_Y (band->knb_y)
#define KNB_H (band->knb_h)
#define ENC_Y (band->enc_y)
#define FOOT_Y (band->foot_y)
#define LARGE (LOOM_LARGE_TYPE && large_on)          /* large type on (gfx_loom.c lt_on) */
#define PIC_H (MAIN_H - 32)                          /* an engine's picture under its name (88 today) */
#define LY(a, b) (LARGE ? (b) : (a))                 /* a coordinate today, in large type */
#define MY(y) (LARGE ? (y) * 82 / 120 : (y))       /* a y in the main band, scaled to large type's shorter band */
/* The EDIT, ENV and LFO pages (2026-12-15), as the effect pages: a large title (FONT_M, capitals), the picture across
 * the band under it (PG_Y, 216 px wide, PG_H tall: these pages use band 3), and at the foot two rows of 15 px text, what
 * it is and more of it. A picture's own lines (a sample's name and mode) come back in pg_a, pg_b for the page to put there */
#define PG_Y 31
#define PG_H (MAIN_H - 73)
static char pg_a[40], pg_b[40];
static void pg_head(const char *title, const char *l1, const char *l2)
{
    char b[40];
    uint32_t n;
    for (n = 0; n < 39 && title[n]; n++)
        b[n] = title[n];
    b[n] = 0;
    if (n)
        cv_text(12, 4, &FONT_M, upcase(b), K_TEXT);
    if (l1 && *l1)
        text_fit(12, MAIN_H - 36, &FONT_S, l1, 216, K_DIM);
    if (l2 && *l2)
        text_fit(12, MAIN_H - 19, &FONT_S, l2, 216, K_DIM);
}
enum { AL_INFO, AL_DONE, AL_UNDO, AL_REDO, AL_ASK, AL_NO };

static int mod_sel(void) { return proj.trk_sel == AUX_MOD; }   /* the MOD row picked (sel_trk: the track played last) */
static int sel_trk(void) { return proj.trk_sel < NALLTRK ? proj.trk_sel : mod_sel() ? ui.last_inst % NTRK : 0; }
static int is_aux(int t) { return t >= NTRK; }
static int is_seqt(int t) { return t < NSEQT; }
static int steps_page(int p) { return p == P_STEPS || p == P_BAR; }   /* SEQ's pages: both write steps */
static int is_drum(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_DRUMLINE; }
#define BLACK_KEY(n) ((0x54Au >> ((n) % 12)) & 1)          /* C# D# F# G# A#: a black key's semitones */
/* SEQ's pages on a sound track T1-T8: the piano roll (the aux tracks: the grid of steps) */
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static uint8_t host_grid;                            /* the simulator's "grid 1" (tests from before the piano roll): T1-T8
                                                      * show the grid of steps, as the aux tracks do */
#else
#define host_grid 0
#endif
/* Setup's SEL list, its Bluetooth and its USB / MIDI rows: left off (the user, 2026-12-15: not used;
 * docs/MENUS-REMOVED.md). 1 puts them back. The simulator's "setupfull 1" shows them, for their tests */
#define SETUP_BT_USB 0
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static uint8_t host_setup_full;
#else
#define host_setup_full 0
#endif
static int roll_page(void) { return !host_grid && steps_page(ui.page) && sel_trk() < NTRK; }
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static uint8_t host_firstpage;                       /* the simulator's "pagemem 0": a page button opens its first page (GLO
                                                      * its last), as the tests from before the page memory expect */
#else
#define host_firstpage 0
#endif
static int is_midi(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_MIDI; }   /* (no sound: notes and CCs
                                                                                         * out, synth.h EG_MIDI) */
static int is_knit(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_KNIT; }
static int is_rayon(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_RAYON; }
static int is_tulle(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_TULLE; }
static int is_lace(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_LACE; }
static int is_tartan(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_TARTAN; }
static int is_acid(int t) { return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_ACID; }   /* (its 303's own envelope:
                                                                                         * no Filter env page) */
/* the Slices page (P_SUB on a slice track), there while its SLICES knob is custom (never a lock's or an LFO's: not a
 * lock editor's page either). Its sample (0: none, or too short for two slices: no edits), the points in effect at
 * custom, how many slices and the one selected (from 0) */
static int slices_on(int t)
{
    return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_SLICE && proj.trk[t].par[TP_E2] == SL_CUSTOM && !ui.lockpg;
}
static int sl_page(void) { return ui.page == P_SUB && slices_on(sel_trk()); }
static const smp_t *cuts_smp(int trk)
{
    const smp_t *sm = trk >= 0 && trk < NTRK && proj.trk[trk].par[TP_ENGINE] == EG_SLICE ? smp_get(smp_index(proj.trk[trk].par)) : 0;
    return sm && sm->n >= 2u * SMP_CUT_MIN ? sm : 0;
}
#define SL_ZOOM 4                                    /* x1 << 4 at most */
typedef struct { const smp_t *s; smp_pts_t pt; int n, k, from; } sl_t;
static int sl_now(sl_t *v)                           /* 0: no such sample */
{
    v->s = cuts_smp(sel_trk());
    if (!v->s)
        return 0;
    v->pt = engine_cuts_pts(sel_trk(), v->s, &v->from);
    v->n = sl_slices(v->pt, SL_CUSTOM);
    v->k = ui.sl_k < v->n ? ui.sl_k : v->n - 1;
    return 1;
}
/* a page's name: a drum track's Play page is its Key page, its Filter env page the kit's envelope */
static const char *page_name_of(int p, int trk)
{
    if (is_drum(trk) && p == P_PLAY)
        return "Sound";
    if (is_drum(trk) && p == P_ENV2)
        return "Kit env";
    if (is_drum(trk) && p == P_PLAY2)
        return "Sends";
    if (trk < NTRK && !is_drum(trk) && !is_aux(trk) && p == P_PLAYERS3 && proj.trk[trk].par[TP_PLAYER] % NPL == PL_RAND)
        return "Players 3";                          /* (the arp's page 3 is Hold) */
    if (trk < NTRK && !is_drum(trk) && !is_aux(trk) && (p == P_PLAYERS || p == P_PLAYERS2 || p == P_PLAYERS3) &&
        proj.trk[trk].par[TP_PLAYER] % NPL == PL_ARPX)
        return p == P_PLAYERS ? "Arp+" : p == P_PLAYERS2 ? "Random" : "Repeat";
    if (trk < NTRK && p == P_SUB && proj.trk[trk].par[TP_ENGINE] == EG_SAMPLE)
        return "Loop";
    if (slices_on(trk) && p == P_SUB)
        return "Slices";
    if (is_knit(trk) && p == P_SUB)                  /* (not "Mix": GLO's Mix is the track's sends, pan, level) */
        return "Levels";
    if (is_rayon(trk) && p == P_KMOD)                /* (knit's Mod page's place: rayon's ops 3 and 4) */
        return "Ops";
    if (is_tulle(trk) && p == P_KMOD)                /* (and tulle's grains' shape and direction) */
        return "Grain";
    if (is_lace(trk) && p == P_SUB)                  /* (lace's: what sets its modes ringing) */
        return "Exciter";
    if (is_tartan(trk) && p == P_SUB)                /* (tartan's: its voices; then their levels and places) */
        return "Voices";
    if (is_tartan(trk) && p == P_KMOD)
        return "Morph";
    if ((is_drum(trk) || is_midi(trk)) && p == P_SUB)
        return "Engine 2";
    return PAGE_NAME[p % NPAGES];
}
/* the filter type the Filter pages' PRESET and their list turn: a drum track's key's own (its Envelope and
 * Filter pages), the kit bus's (Kit env, Kit filter), else the voice filter's */
static int ftype_param(int trk, int page)
{
    if (is_drum(trk) && (page == P_ENV || page == P_FILTER))
        return TP_DRUM(ui.dsound % DL_NSOUND, DP_FTYPE);
    return TP_FTYPE;
}
static int is_fx(int t) { return t == AUX_FX1 || t == AUX_FX2; }
static int cur_pat(int t) { return is_seqt(t) ? seq.ppat[t] % NPATT : 0; }
static tpat_t *tpat(int t) { return &pats.pat[is_seqt(t) ? t : 0][cur_pat(t)]; }
static int playing(void) { return seq.playing; }
/* the piano roll's cursor: where notes are written and moved, playing or not */
static int roll_at(int trk)
{
    const int len = tp_len(tpat(trk));
    return ui.roll_pos < len ? ui.roll_pos : len - 1;
}
static int roll_head(int trk)                        /* the music's playhead there, -1 stopped */
{
    const int len = tp_len(tpat(trk));
    int s = eng_step[trk];
    if (seq.count_in || seq.rec_wait)                /* nothing has played yet (eng_step: the last play's): the step */
        s = seq.t[trk].start_at ? seq.t[trk].start_at - 1 : 0;   /* it starts on */
    return !playing() ? -1 : s < len ? s : len - 1;
}
/* the step the grid and the header follow: the playhead's, until the cursor is moved while it plays */
static int roll_view_at(int trk) { return playing() && !ui.roll_free ? roll_head(trk) : roll_at(trk); }
/* a grid's first column, the piano roll's (16 steps) and the song's (8 bars): the cursor moves freely in the middle
 * half (a quarter of the columns each side of it); past that the grid scrolls, but never past the ends */
static int view_follow(int first, int at, int cols, int total)
{
    return clampi(clampi(first, at - (cols - 1 - cols / 4), at - cols / 4), 0, total > cols ? total - cols : 0);
}
static void roll_follow(void)
{
    ui.roll_first = (uint8_t)view_follow(ui.roll_first, roll_view_at(sel_trk()), 16, tp_len(tpat(sel_trk())));
}
/* the note (a kit: the sound) of the row the piano roll has picked */
static int roll_v(void) { return is_drum(sel_trk()) ? ui.dsound % NDRUM + 1 : ui.roll_note; }
/* the step whose note v (a kit: its sound v) sounds at step at: at itself, else an earlier one long enough (round from
 * the end), -1 none */
static int roll_find(int trk, int v, int at)
{
    const tpat_t *tp = tpat(trk);
    const int len = tp_len(tp), drum = is_drum(trk);
    if (v < 1 || v > 127)
        return -1;
    for (int back = 0; back < len; back++) {
        const int s = (at - back + len) % len;
        const step_t *st = pat_st(&pats, tp, s);
        int has = 0;
        if (drum)
            has = kit_has(st, v);
        else
            for (int k = 0; k < SN; k++)
                has |= st->note[k] == v;
        if (has && (!back || (st->len && step_len_q(st->len) > back * 4)))
            return s;
    }
    return -1;
}
static int note_cells(const step_t *st) { return st->len ? (step_len_q(st->len) + 3) / 4 : 1; }   /* its steps */
static int box_has(const step_t *st, int drum, int v)   /* step st holds note v (a kit: sound v) */
{
    if (drum)
        return kit_has(st, v);
    for (int k = 0; k < SN; k++)
        if (st->note[k] == v)
            return 1;
    return 0;
}
enum { FN_LEN, FN_CLIP, FN_ROT, FN_DEL, NFN };       /* NOTES' choices (ui.fn) */
enum { FL_NONE, FL_LEN, FL_ROT };                    /* (ui.fn_live) */
#define PASTED_MS 600u                               /* CLIP shows "O<>O" this long after a paste */
/* a selected or copied note */
#define NBOX 512                                     /* the most notes a selection or the clipboard holds */
typedef struct {
    uint8_t x, y;                                    /* steps from the left, rows from the lowest (the clipboard: the top) */
    uint8_t vel, len, nudge, cond;                   /* its step's */
    union { uint8_t hv, at; };                       /* a kit hit's own lane: velocity. A synth note: its place among
                                                      * its step's notes (the order they were added: the arp's "played") */
    uint8_t hh, ht;                                  /* a kit hit's own lanes: settings, pitch */
    uint8_t own;                                     /* dragged: it put the note there (0: one was there already) */
} bnote_t;
static bnote_t box_clip[NBOX];                       /* the clipboard: its notes, */
static uint16_t box_nclip;                           /* how many (0: nothing copied), */
static uint8_t box_clip_drum, box_clip_h;            /* a kit's?, its rows as copied, */
static uint16_t box_clip_w;                          /* its steps, */
static uint8_t box_clip_ax, box_clip_ay;             /* the cursor in it then (steps from the left, rows from the top): */
                                                     /* a paste puts that spot on the cursor */
static uint8_t box_clip_gen;                         /* (changed: the paste preview drawn anew) */
#define NCIN 4                                       /* the count-in's choices (proj.rsv[0]): off, 1 bar, 2 bars, on note */
#define CIN_NOTE 3
static int recording(void) { return seq.rec || seq.rec_wait || seq.rec_pend || ui.rec_armed; }
/* step record (REC on, stopped) as the step grid has it: COND and THROW. T1-T8's piano roll writes its own way
 * (roll_key), and its other pages write nothing */
static int srec_on(void) { return ui.rec_armed && !playing() && (host_grid || sel_trk() >= NTRK); }
static int page_btn_held(int b);
/* a kit's EDIT pages: the white keys put the key shown (black keys pick it) on the bar's steps, as Steps does; while
 * recording, or with EDIT held, they play the kit as before */
static int kit_edit_steps(void)
{
    int t = sel_trk();
    return is_drum(t) && PAGE_BTN[page_group(ui.page)].btn == B_EDIT && !recording() && !page_btn_held(B_EDIT);
}
static int step_shown(int i) { return ui.bar * 16 + i; }
static step_t *chord_step(int t, int i)              /* chord mode's held cell i: in the bar and pattern it began in */
{
    return pat_stw(&pats, &pats.pat[is_seqt(t) ? t : 0][ui.chord_pat % NPATT], (ui.chord_bar * 16 + i) % NSTEP);
}
static int home_held(void) { return ui.btn >> B_HOME & 1u; }
/* REC's MODE: 0 auto (no bit: a project saved before it was there opens in it), 1 overdub (proj.rsv[3] REC_OVERDUB),
 * 2 replace (rsv[2] bit 0), 3 extend (rsv[3] REC_EXTEND): seq.rec_auto, rec_replace, rec_extend */
static int rec_mode(void)
{
    return proj.rsv[2] & 1u ? 2 : proj.rsv[3] & REC_EXTEND ? 3 : proj.rsv[3] & REC_OVERDUB ? 1 : 0;
}
static void rec_mode_set(int m)
{
    proj.rsv[2] = (uint8_t)((proj.rsv[2] & ~1u) | (m == 2));   /* (bit 1: SCENES_AT_END) */
    proj.rsv[3] = (uint8_t)((proj.rsv[3] & ~(REC_EXTEND | REC_OVERDUB)) | (m == 3 ? REC_EXTEND : m == 1 ? REC_OVERDUB : 0));
    seq.rec_auto = (uint8_t)(m == 0);
    seq.rec_replace = (uint8_t)(m == 2);
    seq.rec_extend = (uint8_t)(m == 3);
}
/* REC held: its knobs are the record settings while stopped and on the song, Steps, Bar and Lanes; on a sound page while
 * playing, the page's own, recorded as they turn (a punch-in of motion, as the keys punch in notes) */
static int rec_settings(void)
{
    return (ui.btn >> B_REC & 1u) && !(ui.btn >> B_SEL & 1u) &&
           (!playing() || steps_page(ui.page) || ui.page == P_SONG || (ui.page == P_MOD && mod_sel()));
}
/* START (SEQ held, knob 1 on the song and on the piano roll): where PLAY and REC begin, one setting for each page.
 * The song's: 0 song (bar 1), 1 pattern (the block at the cursor, from its beginning), 2 bar (the cursor's, the
 * default), 3 loop (the looped stretch: the song's SG_LOOP, which the LOOP knob sets); Steps': 0 pattern, 1 bar (the
 * cursor's, the default), 2 step (the cursor's), 3 loop (bars of the pattern, kept for each pattern). proj.rsv[RSV_REC] bits */
static int start_song(void)
{
    const unsigned s = proj.rsv[RSV_REC];
    return pats.song.flags & SG_LOOP ? 3 : s & REC_TOP ? 0 : s & REC_PAT ? 1 : 2;
}
static int start_steps(void)
{
    const unsigned s = proj.rsv[RSV_REC] & (REC_SP_PAT | REC_SP_STEP);
    return s == (REC_SP_PAT | REC_SP_STEP) ? 3 : s & REC_SP_PAT ? 0 : s & REC_SP_STEP ? 2 : 1;
}
/* the loop's bars, from .. to - 1 (0-based): the song's, or the pattern on screen's (2 bytes each in the song's spare
 * ones: from, to; 0: none, and bar 1 then). Steps': kept inside the pattern's bars */
static uint8_t *steps_loop_at(int t, int p) { return &pats.song.rsv[((t % NTRK) * NPATT + p % NPATT) * 2]; }
static void loop_get(int song, int *a, int *b)
{
    if (song) {
        *a = pats.song.loop_from;
        *b = pats.song.loop_to;
        if (*b <= *a || *b > NBARS)
            *a = 0, *b = 1;
    } else {
        const int t = sel_trk(), nb = (tp_len(tpat(t)) + 15) / 16;
        const uint8_t *q = steps_loop_at(t, cur_pat(t));
        *a = q[0];
        *b = q[1] < nb ? q[1] : nb;
        if (*b <= *a || *a >= nb)
            *a = 0, *b = 1;
    }
}
static void start_turn(int song, int d)             /* d: +1 towards the last option, -1 back */
{
    const int cur = song ? start_song() : start_steps(), v = clampi(cur + (d > 0 ? 1 : -1), 0, 3);
    unsigned b = proj.rsv[RSV_REC] & ~(song ? REC_TOP | REC_PAT : REC_SP_PAT | REC_SP_STEP);
    if (v == cur)
        return;
    if (song) {
        song_t *sg = &pats.song;
        b |= v == 0 ? REC_TOP : v == 1 ? REC_PAT : 0u;
        if (v == 3) {                                /* loop: the last one kept (none: bar 1) */
            sg->flags |= SG_LOOP;
            if (sg->loop_to <= sg->loop_from)
                sg->loop_from = 0, sg->loop_to = 1;
        } else
            sg->flags &= (uint8_t)~SG_LOOP;
    } else
        b |= v == 0 ? REC_SP_PAT : v == 2 ? REC_SP_STEP : v == 3 ? REC_SP_PAT | REC_SP_STEP : 0u;
    proj.rsv[RSV_REC] = (uint8_t)b;
}
static int pl_type(int t) { return is_aux(t) || is_drum(t) ? PL_OFF : proj.trk[t].par[TP_PLAYER] % NPL; }   /* (a kit has no player) */
static int inst_trk(void) { return is_aux(sel_trk()) ? ui.last_inst % NTRK : sel_trk(); }   /* the keys' instrument */
/* the song screen's cursor row: T1-T8, SONG_MOD, -1 none; a row's pattern's whole bars */
static int song_cur_row(void) { return mod_sel() ? SONG_MOD : sel_trk() < NTRK ? sel_trk() : -1; }
static int row_bars(int row, int p)
{
    return row == SONG_MOD ? mod_bars(&pats.mod[p % NPATT]) : pat_bars(&pats.pat[row % NTRK][p % NPATT]);
}
/* ---- the song's selection (2026-12-13): the roll's own state (ui.box_*) with box_trk SONGBOX: bars box_c0..box_c1,
 * rows box_lo..box_hi (0 T1 .. SONG_MOD). It takes whole passes of a pattern only (pattern.c song_part) */
#define SONGBOX 0xFE
enum { SF_LEN, SF_CLIP, SF_DEL, NSF };               /* BLOCKS' choices (ui.sfn) */
static sgrid_t sg_clip;                              /* the song's clipboard (apart from the notes'), bar 0 its left, */
static uint16_t sg_nclip;                            /* its blocks (0: nothing copied), */
static uint8_t sg_clip_w, sg_clip_ax, sg_clip_lo, sg_clip_hi;   /* its bars, the cursor's bar in them then, its rows */
static sgrid_t sg_src, sg_pick, sg_work;             /* a drag's or a LENGTH run's: as it was, what moves, the result */
static int sbox_live(void) { return ui.box_on && ui.page == P_SONG && ui.box_trk == SONGBOX; }
static int sbox_in(void)                             /* and the cursor in it */
{
    const int r = song_cur_row();
    return sbox_live() && r >= ui.box_lo && r <= ui.box_hi && ui.song_bar >= ui.box_c0 && ui.song_bar <= ui.box_c1;
}
/* the part of the block from..to-1 (row, pattern p) the selection takes, *s .. *e - 1; 0 none */
static int sbox_part(int row, int p, int from, int to, int *s, int *e)
{
    return row >= ui.box_lo && row <= ui.box_hi &&
           song_part(from, to, song_unit(&pats, row, p), ui.box_c0, ui.box_c1, s, e);
}
/* the blocks the selection takes a part of: their length in bars (0: they differ, -1: none) */
static int sbox_len(void)
{
    int n = -1;
    for (int row = ui.box_lo; row <= ui.box_hi; row++)
        for (int b = 0, from, to; b < NBARS; b++) {
            const int p = song_at(&pats.song, row, b, &from, &to);
            int s, e;
            if (p < 0)
                continue;
            if (sbox_part(row, p, from, to, &s, &e)) {
                if (n >= 0 && n != to - from)
                    return 0;
                n = to - from;
            }
            b = to - 1;
        }
    return n;
}
static int sbox_sel(void) { return sbox_in() && sbox_len() >= 0; }   /* what the knobs work on (else the block) */
static int fx_page(int p) { return p == P_FX1 || p == P_FX2; }
/* the track a page's knobs edit: the FX pages their effect track, Character and Sends the instrument */
static int page_trk(int p)
{
    return p == P_FX1 || p == P_SEND1 ? AUX_FX1 : p == P_FX2 || p == P_SEND2 ? AUX_FX2 : p == P_SENDS || p == P_CHARACTER || p == P_INSERT ? inst_trk()
                                                                                                  : sel_trk();
}
/* the slot pages (one layout, one code: Insert 1 and 2, FX I and II, Master FX): a page's slot (0, 1) and track, Insert
 * 1 slot 1 and Insert 2 slot 2 of the instrument, FX I / II their effect track's slot 1, Master FX the master's (trk
 * -1); slot_vals its values (Master FX's into mp, mst_par) */
static int slot_page(int p, int *trk)
{
    *trk = p == P_FX1 ? AUX_FX1 : p == P_FX2 ? AUX_FX2 : p == P_MASTER2 ? -1 : inst_trk();
    return p == P_INSERT;
}
static int slot_pg(int p) { return p == P_CHARACTER || p == P_INSERT || fx_page(p) || p == P_MASTER2 ? p : -1; }
static int fx_pg(int t) { return t == AUX_FX1 ? P_FX1 : P_FX2; }   /* an effect track's own page */
static int list_slot_pg(void) { return slot_pg(ui.page) >= 0 ? ui.page : fx_pg(sel_trk()); }   /* (an FX track's EDIT) */
static void mst_par(uint8_t *par);
static const uint8_t *slot_vals(int pg, uint8_t *mp, int *trk, int *q)
{
    *q = slot_page(pg, trk);
    if (*trk >= 0)
        return proj.trk[*trk].par;
    mst_par(mp);
    return mp;
}
static const uint8_t *mod_shown(int trk, const uint8_t *par, uint8_t *buf, int n);
static int kit_x_page(int t)                         /* a kit whose key shown has eight knobs: its
                                                      * knobs 5..8 on Engine 2 (TP_DRUMX) */
{
    return t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_DRUMLINE &&
           dm_knobs(proj.trk[t].par[TP_DRUM(ui.dsound % DL_NSOUND, DP_MODEL)] % NDM) > 4;
}
static int x_page(int t)                             /* the engine has a second page of knobs (TP_X1..X4) */
{
    int e = t < NTRK ? proj.trk[t].par[TP_ENGINE] : -1, m = t < NTRK ? proj.trk[t].par[TP_E4] % NSM : 0;
    return e == EG_RAYON || e == EG_KNIT || e == EG_MIDI || e == EG_ACID || e == EG_TULLE || e == EG_LACE ||
           e == EG_TARTAN || (e == EG_SAMPLE && (m == SM_LOOP || m == SM_PINGPONG)) ||   /* (the
                                                                                     * sample's loop page: looping) */
           slices_on(t) || kit_x_page(t);
}
static int group_n(int g)
{
    int trk = sel_trk(), b = PAGE_BTN[g].btn;
    if (b == B_EDIT)                                 /* (grp_page: a kit, an FX track: two) */
        return is_aux(trk) ? 2
             : is_knit(trk) ? 6 : is_rayon(trk) || is_tulle(trk) || is_tartan(trk) ? 5 : x_page(trk) ? 4 : 3;   /* (a kit: Engine, Key, Sends: the
                                          * key's own; Engine 2 after Engine when the key's model has eight knobs;
                                          * knit: Osc 2, Mod, Levels, Play, Play 2; rayon: Sub, Ops, Play, Play 2;
                                          * tulle and tartan as rayon: tartan had 4, its Play 2 out of reach) */
    if (b == B_ARP)                                  /* (grp_page: Players, Players 2, Hold the arp's) */
        return is_aux(trk) || is_drum(trk) || pl_type(trk) == PL_OFF ? 1
             : pl_type(trk) == PL_ARP || pl_type(trk) == PL_RAND || pl_type(trk) == PL_ARPX ? 3 : 2;
    if (b == B_ENV)
        return is_drum(trk) ? 4 : is_midi(trk) ? 1 : is_acid(trk) ? 4 : 5;   /* a kit: the key's envelope, filter; the
                                                           * kit's envelope, filter (a MIDI track: none, page_button
                                                           * stays; acid: its 303's envelope and filter) */
    if (b == B_LFO && is_midi(trk))
        return 1;
    if (b == B_FX)
        return is_midi(trk) ? 1 : 3;                 /* (grp_page: Insert 1, Insert 2, Sends; a MIDI track none) */
    if (b == B_GLO)
        return DEBUG_BUILD ? GLS_N : GLS_N - 1;      /* its sections (Debug last, in a debug build only) */
    return PAGE_BTN[g].n;
}
/* a button's i-th page now (ARP's depend on the player: the arp has Hold before Weave; the conductor and the
 * and a page's place among them (-1: not one of them now) */
/* a track's group, drums or melodic: the throws it takes, its fills, the master filter it goes through. A kit's always
 * drums; a synth track's Play 2 GROUP (proj.trk[t].rsv[3] bits 1-2: 0 its engine's, a slice track drums and the rest
 * melodic; 1 drums; 2 melodic: a project saved before has 0, the throws as they were) */
#define GRP_SHIFT 1
static int trk_drums(int t)
{
    unsigned g = proj.trk[t].rsv[3] >> GRP_SHIFT & 3u;
    return t < NTRK && (proj.trk[t].par[TP_ENGINE] == EG_DRUMLINE || g == 1u ||
                        (g != 2u && proj.trk[t].par[TP_ENGINE] == EG_SLICE));
}
static int grp_knob(int t) { return t < NTRK && !is_drum(t) && !is_midi(t); }   /* (Play 2's KNOB 1) */
/* the arp's KEYS (its Hold page's KNOB 2; proj.trk[t].rsv[3] bit 3): notes, or chords: each key gives the arp the
 * strum's chord on that key (seq.h player_t arp_chords; #50) */
#define ARP_CHORDS 8u
static int arp_chords(int t) { return (proj.trk[t].rsv[3] & ARP_CHORDS) != 0; }
/* "T2 P5": track t's pattern p (0-based); its end */
static __attribute__((noinline)) char *trk_pat(char *o, int t, int p)
{
    return num_s((uint32_t)p + 1u, s_cat(s_cat(o, TRACK_NAME[t]), " P"));
}
static int grp_page(int g, int i)
{
    if ((PAGE_BTN[g].btn == B_ENV || PAGE_BTN[g].btn == B_LFO || PAGE_BTN[g].btn == B_FX) && is_midi(sel_trk()))
        return P_ENGINE;                             /* (a MIDI track has no sound to shape: its knobs instead) */
    if (PAGE_BTN[g].btn == B_ENV && !is_drum(sel_trk())) {   /* a synth: its envelopes, its filter, the mod envelopes
                                                      * (acid: its 303's two, then the mod envelopes) */
        static const uint8_t ENP[5] = {P_ENV, P_FILTER, P_ENV2, P_MENV1, P_MENV2};
        return is_acid(sel_trk()) && i >= 2 ? P_MENV1 + (i & 1) : ENP[i >= 0 && i < 5 ? i : 0];
    }
    if (PAGE_BTN[g].btn == B_EDIT && is_knit(sel_trk())) {   /* knit: osc 2, its Mod page, the levels, then how it
                                                      * plays */
        static const uint8_t KNP[6] = {P_ENGINE, P_OSC2, P_KMOD, P_SUB, P_PLAY, P_PLAY2};
        return KNP[i >= 0 && i < 6 ? i : 0];
    }
    if (PAGE_BTN[g].btn == B_EDIT && (is_rayon(sel_trk()) || is_tulle(sel_trk()) || is_tartan(sel_trk()))) {   /* rayon: its fall (Sub), its
                                                      * ops 3 and 4; tulle: its grains (Sub), their shape (Grain); then
                                                      * how it plays */
        static const uint8_t RYP[5] = {P_ENGINE, P_SUB, P_KMOD, P_PLAY, P_PLAY2};
        return RYP[i >= 0 && i < 5 ? i : 0];
    }
    if (PAGE_BTN[g].btn == B_EDIT && x_page(sel_trk())) {   /* a second page of knobs second, after Engine (rayon's
                                                      * fall, acid's drive, a looping sample's Loop, MIDI's or a
                                                      * kit's key of eight knobs: Engine 2) */
        static const uint8_t SMPP[4] = {P_ENGINE, P_SUB, P_PLAY, P_PLAY2};
        return SMPP[i & 3];
    }
    if (PAGE_BTN[g].btn == B_FX) {                   /* the track's own (a MIDI track: no sound for the inserts or
                                                      * the sends: its knobs instead) */
        static const uint8_t FXP[3] = {P_CHARACTER, P_INSERT, P_SENDS};
        return FXP[(i < 0 ? 0 : i) % 3];
    }
    if (PAGE_BTN[g].btn == B_GLO) {                  /* i: a section (GLS_*); FX and Master at the tab last shown */
        i = i >= 0 && i < GLS_N ? i : 0;
        if ((i == GLS_FX || i == GLS_MASTER) && ui.glo_tab[i - GLS_FX])
            return ui.glo_tab[i - GLS_FX];
        return GLO_FIRST[i];
    }
    if (PAGE_BTN[g].btn == B_ARP) {
        static const uint8_t ARPP[3] = {P_PLAYERS, P_PLAYERS2, P_PLAYERS3};
        int trk = sel_trk();
        if (is_aux(trk) || is_drum(trk) || pl_type(trk) == PL_OFF)
            return P_PLAYERS;                        /* (a kit, or no player: its page shows it off) */
        return pl_type(trk) == PL_ARP || pl_type(trk) == PL_RAND || pl_type(trk) == PL_ARPX ? ARPP[(i % 3 + 3) % 3]
                                                                                           : ARPP[(i % 2 + 2) % 2];
    }
    return PAGE_BTN[g].first + i;
}
static int grp_index(int p)
{
    int g = page_group(p), n = group_n(g);
    if (glo_sec(p) >= 0)                             /* (GLO's: the section, whichever its tab) */
        return glo_sec(p);
    for (int i = 0; i < n; i++)
        if (grp_page(g, i) == p)
            return i;
    return -1;
}
#define HOLD_MS 400u                                 /* a button held this long is a hold, not a click (see seq_alt) */
/* ARP held (HOLD_MS, or a knob turned under it) on arp+'s pages: the second knobs, as GLO held has: Random's seeds; page 1's
 * KEYS become HOLD (2026-12-17) */
static int arp_alt(void)
{
    if (!(ui.btn >> B_ARP & 1u) || (ui.btn & (1u << B_SEQ | 1u << B_SEL | 1u << B_HOME)) || lst.open || ui.ask)
        return 0;
    if (ui.page < P_PLAYERS || ui.page > P_PLAYERS3 || sel_trk() >= NTRK || pl_type(sel_trk()) != PL_ARPX)
        return 0;
    return (ui.btn_used >> B_ARP & 1u) || plat_ms() - ui.btn_t[B_ARP] >= HOLD_MS;
}
/* the TP_* a page's knob k edits, -1 none */
static int tp_page_param(int p, int k, int trk)
{
    static const int8_t M[][4] = {                    /* (a row a page, from P_ENGINE to P_MIX) */
        {TP_E1, TP_E2, TP_E3, TP_E4}, {TP_VMODE, TP_PORTA, TP_BEND, TP_OCT}, {-1, -1, -1, TP_VOLUME},
        {TP_X1, TP_X2, TP_X3, TP_X4}, {-1, -1, -1, -1}, {-1, -1, -1, -1},   /* (Osc 2, Mod: knit's, below) */
        {TP_A, TP_D, TP_S, TP_R},
        {TP_CUT, TP_RES, TP_FENV, TP_KTRK}, {TP_FA, TP_FD, TP_FS, TP_FR}, {TP_CUT, TP_RES, TP_FENV, TP_KTRK},
        {-1, -1, -1, -1}, {-1, -1, -1, -1},        /* (Mod env 1, 2: past the int8 table, below) */
        {-1, -1, -1, -1}, {-1, -1, -1, -1},        /* (Insert 1, 2: their slots', below) */
        {TP_SEND1, TP_SEND2, TP_PAN, TP_LEVEL},
        {TP_E1, TP_E2, TP_E3, TP_E4}, {TP_E1, TP_E2, TP_E3, TP_E4},
        {TP_LTYPE, TP_LSPEED, TP_LAMT, TP_LDEST},
        {TP_LX, TP_LX2, -1, -1}, {TP_PLAYER, TP_P1, TP_P2, TP_P3}, {TP_AP1, TP_AP2, TP_AP3, TP_AP4},
        {TP_P4, -1, -1, -1}, {TP_SEND1, TP_SEND2, TP_PAN, TP_LEVEL}};
    if (p < P_ENGINE || p > P_MIX || k < 0 || k > 3)
        return -1;
    if (fx_page(p) || ((p == P_CHARACTER || p == P_INSERT) && !is_aux(trk)))   /* a slot's three knobs and its mix (the
                                                      * effect tracks' own whatever trk is) */
        return TP_SLOT[p == P_INSERT][k == 3 ? SL_MIX : SL_K1 + k];
    if (p == P_MENV1 || p == P_MENV2) {              /* attack, decay, release, amount (TARGET, SUSTAIN, LOOP: the
                                                      * SEL list's, list_menv): sustain 0 by default, so an ADR */
        static const uint8_t MK[4] = {ME_A, ME_D, ME_R, ME_AMT};
        return is_aux(trk) || is_drum(trk) || is_midi(trk) ? -1 : TP_ME(p - P_MENV1, MK[k]);
    }
    if (p == P_SENDS)                                /* (a kit's: the key's own, below) */
        return is_aux(trk) ? -1 : is_drum(trk) && k < 2 ? TP_DRUM(ui.dsound % DL_NSOUND, DP_SEND1 + k)
                                                        : M[p - P_ENGINE][k];
    if (p == P_CHARACTER || p == P_INSERT)
        return -1;
    if (is_aux(trk)) {
        if (p == P_MIX)                              /* (the shared LFO's slot: no sound, no fader) */
            return k == 3 && is_fx(trk) ? TP_CMIX : -1;
        if (p == P_ENGINE)
            return is_fx(trk) ? tp_page_param(P_FX1, k, trk) : -1;
        if (p == P_PLAY && is_fx(trk)) {             /* an FX track's page 2: high-pass, low-pass, the feed into FX II */
            static const int8_t F2[4] = {TP_FENV, TP_CUT, TP_SEND2, -1};
            return k == 2 && trk != AUX_FX1 ? -1 : F2[k];
        }
        return -1;
    }
    if (is_drum(trk)) {
        int key = ui.dsound % DL_NSOUND;
        if (p == P_ENGINE)
            return TP_DRUM(key, DP_K1 + k);
        if (p == P_SUB)                              /* the key's knobs 5..8 (a model's with eight) */
            return kit_x_page(trk) ? TP_DRUMX(key, k) : -1;
        if (p == P_PLAY) {
            static const uint8_t K2[4] = {DP_MODEL, DP_RANDOM, DP_PAN, DP_VOLUME};
            return TP_DRUM(key, K2[k]);
        }
        if (p == P_ENV) {                            /* the key's own envelope */
            static const uint8_t KE[4] = {DP_ATTACK, DP_HOLD, DP_DECAY, DP_LAG};
            return TP_DRUM(key, KE[k]);
        }
        if (p == P_FILTER) {                         /* and its filter (the type: PRESET) */
            static const uint8_t KF[4] = {DP_CUT, DP_RES, DP_FENV, DP_DRIVE};
            return TP_DRUM(key, KF[k]);
        }
        if (p == P_MIX)                              /* (a kit has no track sends: FX, Sends has its keys') */
            return k < 2 ? -1 : M[p - P_ENGINE][k];
        if (p == P_ENV2)                             /* the kit's envelope: lag, attack, random, length */
            return M[P_ENV - P_ENGINE][k];
        if (p == P_PLAY2)                            /* (a kit has no octave page: the key's sends, as FX's Sends) */
            return k < 2 ? TP_DRUM(key, DP_SEND1 + k) : -1;
    }
    if (p == P_SUB && (!x_page(trk) || slices_on(trk)))   /* (the Slices page's are the track's points: sl_knobs) */
        return -1;
    if (is_midi(trk) && (p == P_PLAY || p == P_PLAY2)) {   /* MIDI's as they were: volume on Play, the octave alone */
        static const int8_t MP[2][4] = {{TP_VMODE, TP_PORTA, TP_BEND, TP_VOLUME}, {TP_OCT, -1, -1, -1}};
        return MP[p == P_PLAY2][k];
    }
    if (p == P_PLAY2 && k == 2)                      /* a synth's low cut, beside its volume (a kit: none) */
        return is_drum(trk) || is_midi(trk) ? -1 : TP_HPF;
    if (is_knit(trk) && p == P_SUB)                  /* knit's Levels: osc 2, sub, noise, analog (its volume: Play 2) */
        return k < 3 ? TP_X2 + k : TP_KANALOG;
    if (p == P_KMOD)                                 /* knit's Mod page: sync, sweep, cross, the sub's type; rayon's
                                                      * Ops page: how ops 3 and 4 join, op 3's ratio, depth, feedback */
        return is_knit(trk) || is_tartan(trk) ? TP_KSYNC + k : is_rayon(trk) ? TP_ROPS + k
             : is_tulle(trk) && k < 2 ? TP_KSYNC + k : -1;
    if (p == P_OSC2) {                               /* knit's osc 2: its interval, fine tune, wave, shape (past the
                                                      * int8 table) */
        static const uint16_t O2[4] = {TP_X1, TP_O2FINE, TP_O2WAVE, TP_O2SHAPE};
        return is_knit(trk) ? O2[k] : -1;
    }
    if (is_drum(trk) && (p == P_PLAYERS || p == P_PLAYERS2 || p == P_PLAYERS3))
        return -1;                                   /* a kit: no player (its page shows it off) */
    if (pl_type(trk) == PL_ARPX) {                  /* arp+: Arp+ (the player, notes, gate, keys), Random (the amounts), Repeat
                                                      * (the bars); ARP held: the seeds on Random, HOLD on Arp+ */
        const int alt = arp_alt();
        if (p == P_PLAYERS)
            return alt ? (k == 0 ? TP_PLAYER : k == 3 ? TP_P4 : -1) : TP_PLAYER + k;
        if (p == P_PLAYERS2)
            return alt ? TP_AXSEED(k) : TP_AP1 + k;
        if (p == P_PLAYERS3)
            return TP_AXBARS(k);
    }
    if (pl_type(trk) == PL_RAND) {                  /* random: P1..P3, AP1..AP4, octave */
        if (p == P_PLAYERS)
            return TP_PLAYER + k;
        if (p == P_PLAYERS2)
            return TP_AP1 + k;
        if (p == P_PLAYERS3)
            return k == 0 ? TP_P4 : k == 1 ? TP_RUP : -1;   /* the octaves down and up */
    }
    if (p == P_PLAYERS2 && pl_type(trk) != PL_ARP)
        return k == 0 ? TP_P4 : -1;
    if (p == P_PLAYERS3 && pl_type(trk) != PL_ARP)
        return -1;
    return M[p - P_ENGINE][k];
}

/* a pen for smooth curves: pen_to draws an anti-aliased line from the last point (pen_up lifts it) */
/* bands taller than the canvas (app.h APP_CANVAS_PX: 60 rows) draw in strips: the band's rows r0 .. r0 + CV_ROWS - 1, the
 * drawing as it would be on the whole band (cv_oy: the offset; cv_y0, cv_y1: the strip's rows), sent to its own rows */
#define CV_ROWS ((int32_t)(APP_CANVAS_PX / 240u))
static void strip_begin(int32_t band_h, int32_t r0, uint16_t bg)
{
    int32_t n = band_h - r0 < CV_ROWS ? band_h - r0 : CV_ROWS;
    cv_begin(240, (uint32_t)n, bg);
    cv_oy = -r0, cv_y0 = 0, cv_y1 = n;
#ifdef GFX_AUDIT
    ga_lo = -r0, ga_hi = band_h - r0, ga_quiet = r0 > 0;   /* (the first strip audits the whole band) */
#endif
}
typedef struct { float x, y, px, py; int down, steep; } pen_t;   /* (px, py: the last segment's start; steep: its axis,
                                                                 * -1 none yet) */
static void pen_up(pen_t *p) { p->down = 0; }
static void pen_to(pen_t *p, float x, float y, uint16_t c)
{
    if (p->down) {
        int st = f_abs(y - p->y) > f_abs(x - p->x);
        if (p->steep >= 0 && st != p->steep)     /* the curve turns to the other axis: the last segment's end column too */
            cv_line_ex(p->px, p->py, p->x, p->y, c, 1.7f, 1);
        p->steep = cv_line_ex(p->x, p->y, x, y, c, 1.7f, 0);
        p->px = p->x, p->py = p->y;
    } else
        p->steep = -1;
    p->x = x, p->y = y, p->down = 1;
}
static float ease_exp(float t)                       /* 1 -> 0 along an exponential, reaching 0 at t = 1 */
{
    static const float E4 = 0.0183156f;              /* exp(-4) */
    return (fm_expf(-4.0f * t) - E4) / (1.0f - E4);
}

/* ---------------------------------------------------------- alerts --- */
static void bpm_text(uint32_t x10, char *t)          /* "122", "98.5" (SETUP's rows and KNOB 4) */
{
    char *e = num_s(x10 / 10u, t);
    if (x10 % 10u) {
        *e++ = '.';
        num_s(x10 % 10u, e);
    }
}
static void tempo_text(char *t)                      /* "120.0" */
{
    char *e = num_s(proj.tempo_x10 / 10u, t);
    *e++ = '.';
    num_s(proj.tempo_x10 % 10u, e);
}
/* the engine's meters (eng_peak, the loudest since the last look), taken once a frame for everything that reads them:
 * the Mix page, the engine pictures */
static uint16_t ui_peak[NALLTRK];
static void meters_take(void)
{
    for (int t = 0; t < NALLTRK; t++) {
        ui_peak[t] = eng_peak[t];
        eng_peak[t] = 0;
    }
}
static float lin_db(float g);
/* the battery, at the header's right: five blocks of 3 px, filled from the foot (2026-12-08; the platform's raw
 * reading and charger flag, app.h APP_BATTERY_RAW: whether 5 V is there and the chip's charger runs is the SDK's
 * registers, not yet measured on an FM-1). White; charging green; one block left, red. Charging stops short of the top
 * block (the voltage reads high on the charger): full, all white, is when the charger stops */
#define BATT_W 12
#define BATT_H 19
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static int host_batt_raw = -1, host_batt_chg = -1;   /* the simulator's "batt RAW CHG" (-1: the platform's) */
#else
#define host_batt_raw (-1)
#define host_batt_chg (-1)
#endif
static int batt_state(void)                          /* the blocks lit, 1..5, | 8 charging; -1 not read yet */
{
    static const int16_t AT[4] = {531, 551, 571, 591};   /* (plat.h: the platform's own bars at 531, 561, 591) */
    static int8_t n;
    const int r = host_batt_raw >= 0 ? host_batt_raw : (int)plat_battery_raw();
    const int chg = (host_batt_chg >= 0 ? host_batt_chg : plat_battery_charging()) == 2;
    if (r <= 0)
        return -1;
    if (!n)
        for (n = 1; n < 5 && r >= AT[n - 1]; n++)
            ;
    while (n < 5 && r >= AT[n - 1] + 4)              /* (a block moves once the reading is 4 past its threshold) */
        n++;
    while (n > 1 && r < AT[n - 2] - 4)
        n--;
    return chg ? (n > 4 ? 4 : n) | 8 : n;
}
static void draw_batt(int32_t x, int32_t y, int st)
{
    const int n = st & 7;
    const uint16_t on = st & 8 ? RGB(131, 255, 151) : n == 1 ? K_REC : RGB(255, 255, 255);
    for (int i = 0; i < 5; i++)
        cv_rect(x, y + i * 4, BATT_W, 3, 4 - i < n ? on : RGB(81, 81, 81));
}
static void s_upper(char *d, const char *s, uint32_t size)
{
    uint32_t n = 0;
    for (; s[n] && n < size - 1u; n++)
        d[n] = (char)(s[n] >= 'a' && s[n] <= 'z' ? s[n] - 32 : s[n]);
    d[n] = 0;
}
/* the header's title, room px from x: the PAGE in bold, / P n, / BAR n-m (the bar shown, of how many). info = the bar shown
 * | the bars | the pattern, each + 1 (0: none): bit 0-7 bar, 8-15 bars, 16-23 pattern. A part too long for the room: "BAR"
 * goes, then the bar, then the pattern */
static void hdr_title(int32_t x, int32_t room, int info)
{
    const int32_t y = cap_y(0, HDR_H, &LFONT_B), end = x + room, gap = 3, sl = text_w(&LFONT_S, "/") + 2 * gap;
    char name[24], pb[8], bb[24];
    const char *pt = 0, *br = 0;
    const int sec = lst.open && lst.bt ? -1 : glo_sec(ui.page);   /* (GLO's: its section, then its tab) */
    s_upper(name, lst.open && lst.bt ? (lst.bt == 1 ? "Audio devices" : "MIDI devices")
                                     : sec >= 0 ? GLO_SEC_NAME[sec] : page_name_of(ui.page, sel_trk()), sizeof name);
    if (sec >= 0 && glo_tab_n(ui.page))
        pt = GLO_TAB_NAME[glo_tab_at(ui.page) + glo_tab(ui.page)];
    x = text_fit(x, y, &LFONT_B, name, room, K_TEXT);
    if ((info >> 16) & 255)
        { num_s((uint32_t)(info >> 16) & 255u, s_cat(pb, "P ")); pt = pb; }
    if (info & 255) {
        char *e = num_s((uint32_t)info & 255u, s_cat(bb, "BAR "));
        if ((info >> 8) & 255)
            num_s((uint32_t)(info >> 8) & 255u, s_cat(e, "-"));
        br = bb;
        if (pt && x + 2 * sl + text_w(&LFONT_S, pt) + text_w(&LFONT_S, br) > end)
            br += 4;                                 /* (without "BAR ") */
        if (pt && x + 2 * sl + text_w(&LFONT_S, pt) + text_w(&LFONT_S, br) > end)
            br = 0;
    }
    if (pt && x + sl + text_w(&LFONT_S, pt) <= end) {
        cv_text(x + gap, y, &LFONT_S, "/", K_DIM);
        x = cv_text(x + sl, y, &LFONT_S, pt, K_DIM);
    }
    if (br && x + sl + text_w(&LFONT_S, br) <= end) {
        cv_text(x + gap, y, &LFONT_S, "/", K_DIM);
        cv_text(x + sl, y, &LFONT_S, br, K_DIM);
    }
}
#ifdef PLAT_HOST
static int msg_too_wide;                         /* hints and messages that did not fit (the host fails on them) */
#endif
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static void hdr_cut_(const felucca_font_t *f, const char *s, int32_t room)   /* a message's part cut in the header */
{
    static char last[64];
    if (text_w(f, s) <= room || !strncmp(last, s, sizeof last - 1u))
        return;
    strncpy(last, s, sizeof last - 1u);
    printf("  FAIL message cut in the header: %s\n", s);
    msg_too_wide++;
}
#endif
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
#define hdr_cut(f, s, room) hdr_cut_(f, s, room)
#else
#define hdr_cut(f, s, room) ((void)0)
#endif
/* A message, a question, an error or the pairing PIN takes the whole header: a dark grey row, the text in capitals,
 * the first part bold and white (15 px), the second lighter (15 px, then 12 px, then cut), and a line under it in the
 * context's colour (info blue, done green, undo / redo blue, question amber, error red) */
#define AL_X 8
#define AL_LINE 3
static void toast_caps(char *d, const char *s)
{
    uint32_t i;
    for (i = 0; s && s[i] && i < 39u; i++)
        d[i] = s[i] >= 'a' && s[i] <= 'z' ? (char)(s[i] - 32) : s[i];
    d[i] = 0;
}
static void toast_row(int kind, const char *a, const char *b)
{
    static const uint16_t CTX[6] = {RGB(60, 90, 160), RGB(20, 150, 70), RGB(40, 100, 220), RGB(40, 100, 220),
                                    RGB(226, 128, 0), RGB(214, 40, 40)};   /* (info, done, undo, redo, ask, error) */
    const int32_t top = HDR_H - AL_LINE;
    const felucca_font_t *f2 = &LFONT_S;
    char ua[40], ub[40];
    int32_t x;
    toast_caps(ua, a);
    toast_caps(ub, b);
    cv_rect(0, 0, 240, HDR_H, RGB(40, 40, 46));
    cv_rect(0, top, 240, AL_LINE, CTX[kind]);
    x = cv_text(AL_X, cap_y(0, top, &LFONT_B), &LFONT_B, ua, RGB(255, 255, 255));
    if (ub[0]) {
        int32_t r = 236 - (x + 8);
        if (text_w(f2, ub) > r)
            f2 = &FONT_XS;                                   /* (a 12 px part) */
        hdr_cut(f2, ub, r);
        text_fit(x + 8, cap_y(0, top, f2), f2, ub, r, RGB(176, 176, 186));
    }
}
static int mod_pat_now(void);                    /* (the MOD track, below) */
static int mod_len_now(void);
static int lane_at(void);
/* the track the header names: the page's; GLO's sections the one selected (Mix: FX I and II too; elsewhere in GLO an
 * effect's strip selected: the instrument picked last) */
static int hdr_trk(void)
{
    const int sec = glo_sec(ui.page);
    if (sec < 0)
        return page_trk(ui.page);
    return sec == GLS_MIX || sel_trk() < NTRK ? sel_trk() : ui.last_inst;
}
/* SETUP's projects (the user, 2026-12-15): a row each, ALGORITHM's role along (OPEN, SAVE, NEW), SELECT's the rows,
 * HOME does it. What loses work is asked in the row itself (SEL yes, HOME no) */
enum { SA_OPEN, SA_SAVE, SA_NEW, NSA };
enum { SQ_NONE, SQ_LOSE, SQ_REPLACE, SQ_WIPE };
static int slot_row(void)                            /* the row picked: until one is, the open project's */
{
    return ui.slot_row ? (ui.slot_row - 1) % NPROJ : proj_slot < NPROJ ? proj_slot : 0;
}
static int setup_asking(void) { return ui.ask && ui.slot_q && ui.page == P_SETUP && !lst.open; }
static void draw_header(void)
{
    char t[40];
    const int batt = batt_state();
    int msg = plat_ms() < ui.msg_until, rec = recording(), ext = seq.ext, ask = ui.ask && !setup_asking(), cnt = seq.count_in;
    int pk = BT_PASSKEY();                     /* a pairing's code, waiting to be typed on the phone */
    uint32_t h = hash_u(2166136261u + (uint32_t)(pk + 1) + ((uint32_t)lst.bt << 24), ui.page | (uint32_t)msg << 8 | (uint32_t)ui.dirty << 9 | (uint32_t)rec << 11 |
                                         (uint32_t)ext << 12 | (uint32_t)ask << 14 | (uint32_t)proj.tempo_x10 << 16);
    h = hash_u(h, (uint32_t)(batt + 1));
    h = hash_u(h, (uint32_t)cnt | (uint32_t)playing() << 8 | (uint32_t)is_drum(sel_trk()) << 9 |
                      (uint32_t)hdr_trk() << 10 | (uint32_t)trk_ink(hdr_trk()) << 16);
    h = hash_u(h, (uint32_t)seq.rec_wait << 8);
    if (msg)
        h = hash_u(h, ui.msg_until ^ (uint32_t)ui.msg_no << 31);
    if (ask)
        h = hash_s(h, ui.ask_q);
    meters_take();
    int bar = 0;                                     /* the piano roll: the bar shown and how many, + 1 each (0: not it) */
    if (roll_page() && !LARGE && !lst.open)
        bar = (roll_view_at(sel_trk()) / 16 + 1) | (tp_len(tpat(sel_trk())) + 15) / 16 << 8 | (cur_pat(sel_trk()) + 1) << 16;
    else if (ui.page == P_SONG && !lst.open) {      /* (the song screen: the bar playing, stopped the cursor's; the pattern of the
                                                     * block there; of the song's bars) */
        const int at = playing() && (song_len(&pats.song) || seq.block_sub) ? seq.bar : ui.song_bar;
        const int pt = song_cur_row() >= 0 ? song_at(&pats.song, song_cur_row(), at, 0, 0) : -1;
        bar = (at + 1) | (song_len(&pats.song) & 255) << 8 | (pt >= 0 ? pt + 1 : 0) << 16;
    }
    else if (ui.page == P_MOD && !lst.open)          /* (the cursor's; playing, the playhead's until it is moved) */
        bar = ((playing() && !ui.lane_free && seq.mod_pat == mod_pat_now() ? seq.mod_pos : lane_at()) / 16 + 1) |
              (mod_len_now() + 15) / 16 << 8 | (mod_pat_now() + 1) << 16;
    h = hash_u(h, (uint32_t)bar);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_begin(240, HDR_H, K_BG);
    if (pk >= 0) {                                   /* (first: a pairing waits only so long) */
        for (int i = 5, v = pk; i >= 0; i--, v /= 10)
            t[i] = (char)('0' + v % 10);
        t[6] = 0;
        toast_row(AL_INFO, "PIN", t);
    } else if (ask) {
        toast_row(AL_ASK, ui.ask_q, 0);
    } else if (cnt && playing()) {
        int32_t x = cv_text(8, 4, &FONT_B, "Count-in", K_TEXT);
        num_s((uint32_t)cnt, t);
        cv_text(x + 8, 4, &FONT_B, t, K_REC);
        cv_round(222, 8, 9, 9, 4, K_REC);
    } else if (msg) {
        toast_row(ui.msg_no ? AL_NO : ui.msg_kind, ui.msg[0], ui.msg[1]);
    } else if (seq.rec_wait && playing()) {      /* recording on the first note: waiting for it */
        cv_text(8, 4, &FONT_B, "Play a note", K_TEXT);
        cv_round(222, 8, 9, 9, 4, K_REC);
    } else {   /* (2026-12-08) the track's number in its ink; SECTION / PAGE / BAR; the tempo (recording: red); the
                * battery, an unsaved change a small square beside it */
        const int32_t y = cap_y(0, HDR_H, &LFONT_B);
        int32_t r = 236 - BATT_W, x = 4;
        if ((ui.page >= P_SONG && ui.page <= P_PLAYERS3) || ui.page == P_MOD || glo_sec(ui.page) >= 0) {   /* a track's
                                                      * page, and GLO's (the other tracks: two letters) */
            static const char *const AUX[NALLTRK - NTRK] = {"LF", "F1", "F2"};
            const int md = ui.page == P_MOD || mod_sel(), pt = md ? AUX_GLFO : hdr_trk();
            if (pt < NTRK)
                num_s((uint32_t)pt + 1u, t);
            x = cv_text(x, y, &LFONT_B, md ? "MD" : pt < NTRK ? t : AUX[pt - NTRK], trk_ink(pt)) + 8;
        }
        if (batt >= 0)
            draw_batt(r, (HDR_H - BATT_H) / 2, batt);
        if (ui.dirty)
            cv_rect(r - 5, 2, 3, 3, K_DIM);
        if (ext) {
            t[0] = 0;
            s_cat(t, "EXT");
        } else
            tempo_text(t);
        r -= 8 + text_w(&LFONT_B, t);
        cv_text(r, y, &LFONT_B, t, rec ? K_REC : K_TEXT);
        hdr_title(x, r - 8 - x, bar);
    }
    cv_blit(0, 0);
}

/* ------------------------------------------------------- MOD VIEW --- */
/* MOD VIEW (Setup; proj.rsv[3] MOD_VIEW_OFF): what the LFOs and the envelopes do inside the selected track's newest
 * voice, drawn while it sounds (silent: what its free-running LFO and the shared LFO do): a tick on a knob an LFO
 * moves, the Filter page's curve at the cutoff as it sounds, a dot on the Envelope pages' curves. The engine writes it once a block (synth.h synth_mod); mv is the screen's
 * copy, taken every other frame (so the pictures redraw at 30 fps at most, and only for a change they show). Off
 * while the audio's load is high: over MV_GUARD_ON % until under MV_GUARD_OFF % (the guard's average) */
#define MV_GUARD_ON 80u
#define MV_GUARD_OFF 70u
static synth_mod_t mv = {.of = NTRK, .mp = {-1, -1}};
static uint8_t mv_guard;
static uint32_t mv_sus;                             /* (when the Envelope page's note reached its sustain, ms | 1; 0 not in it) */
static int32_t mv_fc, mv_dot = -1;                  /* (the host's checks: the Filter curve's cutoff, x; the
                                                     * Envelope page's dot, x, -1 none) */
static int mod_view(void) { return !(proj.rsv[3] & MOD_VIEW_OFF) && !mv_guard; }
static float mv_menv(int p)                         /* what the mod envelopes add to parameter p now (knob units) */
{
    return (p == mv.mp[0] ? mv.moff[0] : 0.0f) + (p == mv.mp[1] ? mv.moff[1] : 0.0f);
}
/* the MOD lanes' values as MOD VIEW shows them (the knobs' words and bars, the pictures): taken each frame, or four
 * times a second while the audio's load is over MV_SLOW % (a glide moves them every block: each frame the knob band
 * and a page's curves drawn again, the main loop's time the audio's busy blocks leave it) */
#define MV_SLOW 60u
static uint8_t mv_snap[NMODL];
static uint32_t mv_snap_ms;
static void mv_take(uint32_t ld)
{
    const uint32_t now = plat_ms();
    if (ld > MV_SLOW && now - mv_snap_ms < 250u)
        return;
    mv_snap_ms = now;
    for (int i = 0; i < NMODL; i++)
        mv_snap[i] = i < seq.mod_n ? seq.lrt[seq.mod_lane[i] % NLANE].applied : LOCK_NONE;
}
static int mv_value(int tgt, int p)                 /* the value MOD VIEW shows on (tgt, p), -1 none (seq_mod_value's) */
{
    const uint16_t key = (uint16_t)(tgt << 9 | p);
    for (int i = 0; i < seq.mod_n && i < NMODL; i++)
        if ((seq.mod_own >> i & 1u) && seq.mod_tgt[i] == key)
            return mv_snap[i] == LOCK_NONE ? -1 : mv_snap[i];
    return -1;
}
static void mod_take(void)
{
    int trk = sel_trk(), want;
    uint32_t ld = guard_avg_q8 >> 8;                 /* (engine.c: the load the overload guard averages) */
    if (ld > MV_GUARD_ON)
        mv_guard = 1;
    else if (ld < MV_GUARD_OFF)
        mv_guard = 0;
    mv_take(ld);
    want = mod_view() && trk < NTRK;                 /* (a kit or a MIDI track: no voice of its own sounds) */
    synth_mod.trk = (uint8_t)(want ? trk : 0xFF);
    if (ui.frame & 1u)
        return;
    mv = *(const synth_mod_t *)&synth_mod;           /* (torn by a block at worst: one odd frame) */
    if (!want || mv.of != trk)
        mv.of = NTRK;
}

/* ----------------------------------------------------------- knobs --- */
typedef struct {
    const char *name;
    char val[24];
    int32_t num, max;
    int32_t live;                                    /* (max > 0) a lock or a motion's value now, as num; -1 none: a dot */
    int32_t mod;                                     /* (max > 0) MOD VIEW: 1 + an LFO's value now, as num; 0 none: a tick */
    uint8_t ctr;                                     /* the bar from its centre (a master filter's: LP to the left, HP
                                                      * to the right, off a mark at the centre) */
} knob_t;
static void kv(knob_t *k, const char *name, const char *val, int32_t num, int32_t max)
{
    uint32_t i;
    k->name = name;
    for (i = 0; i < sizeof k->val - 1u && val[i]; i++)
        k->val[i] = val[i];
    k->val[i] = 0;
    k->num = num;
    k->max = max;
}
static void kn(knob_t *k, const char *name, int32_t v, int32_t max)
{
    k->name = name;
    num_i(v, k->val);
    k->num = v;
    k->max = max;
}
/* the master filter's three knobs (fx.h MS_DFILT, MS_MELF, MS_MFILT): which (0 drums, 1 melodic, 2 mix; -1 another) */
static int mfilt_k(int m) { return m == MS_DFILT ? 0 : m == MS_MELF ? 1 : m == MS_MFILT ? 2 : -1; }
/* a master filter's knob: "LP 5.8 kHz", "off", "HP 120 Hz" */
static void mfilt_text(int v, char *t)
{
    float hz = master_filter_hz(v);
    char *e;
    if (hz == 0.0f) {
        s_cat(t, "off");
        return;
    }
    e = s_cat(t, hz < 0.0f ? "HP " : "LP ");
    hz = fm_fabsf(hz);
    if (hz < 1000.0f) {
        s_cat(num_i((int32_t)(hz + 0.5f), e), " Hz");
    } else {
        int32_t d = (int32_t)(hz * 0.01f + 0.5f);   /* (tenths of a kHz) */
        e = num_i(d / 10, e);
        *e++ = '.';
        s_cat(num_i(d % 10, e), " kHz");
    }
}
/* its knob: "drums LP" "5.8 kHz", "melodic" "off", "mix HP" "120 Hz" */
static void mfilt_knob(knob_t *k, int m, int v)
{
    static const char *const NM[3][3] = {{"drums", "drums LP", "drums HP"}, {"melodic", "mel LP", "mel HP"},
                                         {"mix", "mix LP", "mix HP"}};
    const float hz = master_filter_hz(v);
    const int f = mfilt_k(m);
    char t[16];
    mfilt_text(v, t);
    kv(k, NM[f][hz > 0.0f ? 1 : hz < 0.0f ? 2 : 0], hz != 0.0f ? t + 3 : t, v, 127);
    k->ctr = 1;
}
/* the master's pump: its depth (0 .. 24 dB), its source, its release */
static void pump_text(int v, char *t)
{
    int d = (v * 240 + 63) / 127;
    char *e = num_i(d / 10, t);
    *e++ = '.';
    e = num_i(d % 10, e);
    s_cat(e, " dB");
}
static const char *pump_by_text(int v, char *t)
{
    if (v == PB_KICK)
        return "kick";
    if (v == PB_METRO)
        return "metronome";
    num_i(v - PB_T1 + 1, s_cat(t, "T"));
    return t;
}
static void kname(knob_t *k, const char *name, const char *const *names, int v, int n)
{
    kv(k, name, names[clampi(v, 0, n - 1)], v, 0);
}
static const char *short_name(const char *n)        /* a knob name short enough for the strip */
{
    return s_eq(n, "frequency") ? "freq" : s_eq(n, "modulation") ? "mod" : s_eq(n, "feedback") ? "feedback"
           : s_eq(n, "envelope") ? "env" : s_eq(n, "keytrack") ? "keytrack" : n;
}
/* a track parameter's knob: its name and value as synth.c prints them (the value v, or the track's); kpar_val: of a
 * track's values par */
static void kpar_val(knob_t *k, const uint8_t *par, int p, int v);
static void ktp_val(knob_t *k, int trk, int p, int v)
{
    if (is_fx(trk) && p == TP_CMIX)                  /* (an FX track's mix: its return, a level as a track's fader) */
        p = TP_LEVEL;
    kpar_val(k, proj.trk[trk].par, p, v);
}
static void kpar_val(knob_t *k, const uint8_t *par, int p, int v)
{
    const tp_info_t *in;
    char num[16], unit[6], val[24], *e;
    in = tp_info_par(p, par);
    if (!in->name || !in->name[0] || s_eq(in->name, "-"))
        return;
    tp_text_par(p, v, par, num, unit);
    e = s_cat(val, num);
    if (unit[0]) {
        if (unit[0] != '%')
            e = s_cat(e, " ");
        s_cat(e, unit);
    }
    kv(k, short_name(in->name), val, v - in->lo,
       in->kind == PK_NAMES || in->kind == PK_SWITCH || in->kind == PK_SAMPLE ? 0 : in->hi - in->lo);
}
static void ktp(knob_t *k, int trk, int p)
{
    if (p >= 0 && p < NTP) {
        int lv = engine_live(trk, p);
        ktp_val(k, trk, p, proj.trk[trk].par[p]);
        if (lv >= 0 && k->max > 0) {             /* the base shown, the locked value now a dot on its bar */
            const tp_info_t *in = tp_info_par(p, proj.trk[trk].par);
            lv -= in->lo;
            k->live = lv < 0 ? 0 : lv > k->max ? k->max : lv;
        }
        if (mv.of == trk && k->max > 0) {            /* MOD VIEW: an LFO or a mod envelope moves it, a tick */
            int m = f_floor((p == mv.lp ? mv.loff : 0.0f) + (p == mv.gp ? mv.goff : 0.0f) + mv_menv(p) + 0.5f);
            if (p == mv.lp || p == mv.gp || p == mv.mp[0] || p == mv.mp[1])
                k->mod = 1 + clampi(m + (k->live >= 0 ? k->live : k->num), 0, k->max);
        }
    }
}
/* ---------------------------------------------------------- the MOD track --- */
/* its page (P_MOD) edits one of its patterns (pats.song.mod: the block's, opened from the song, or KNOB 1's); ALGORITHM
 * picks one of its lanes (ui.mod_lane). A lane's target: a parameter of T1-T8, FX I or FX II, or the master's
 * (MODT_MST: fx.h MS_*) */
static int mod_pat_now(void) { return pats.song.mod ? (pats.song.mod - 1) % NPATT : 0; }
static const char *const LANE_SHAPE_NAME[NLS] = {"step", "ramp", "slow start", "slow end", "smooth"};   /* (LS_*) */
static int mod_lanes_now(uint8_t *ix) { return mod_lanes(pats.lane, mod_pat_now(), ix); }
static int mod_lane_now(void)                        /* the lane picked: its pool index, -1 none */
{
    uint8_t ix[NMODL];
    int n = mod_lanes_now(ix);
    return n ? ix[ui.mod_lane < n ? ui.mod_lane : n - 1] : -1;
}
/* Lanes (2026-12-11): ALGORITHM's cursor, a step of the MOD pattern; its view */
static int mod_len_now(void) { return md_len(&pats.mod[mod_pat_now()]); }
static int lane_at(void)
{
    const int len = mod_len_now(), at = ui.bar * 16 + ui.lane_col;
    return at < len ? at : len - 1;
}
static int lane_vis(void)                            /* the steps shown */
{
    const int len = mod_len_now(), v = ui.lane_zoom == 0 ? 16 : ui.lane_zoom == 1 ? 32 : len;
    return v < len ? v : len;
}
static int mod_val(int tgt, int p) { return tgt == MODT_MST ? proj.master[p % NMS] : proj.trk[tgt % NALLTRK].par[p % NTP]; }
static int mod_lo(int tgt, int p) { return tgt == MODT_MST ? 0 : tp_info_par(p, proj.trk[tgt % NALLTRK].par)->lo; }
static int mod_hi(int tgt, int p) { return tgt == MODT_MST ? master_max(p) : tp_info_par(p, proj.trk[tgt % NALLTRK].par)->hi; }
/* a target a lane can take: a knob of a sound, an effect or the master (not what picks an engine, an effect, a
 * player, a type, a model, a channel, a route) */
static int mod_target_ok(int tgt, int p)
{
    const tp_info_t *in;
    if (tgt == MODT_MST)
        return p >= 0 && p < NMS && p != MS_CTYPE && p != MS_PUMP_BY && p != MS_PUMP_ACC;
    if ((tgt < 0 || tgt >= NTRK) && tgt != AUX_FX1 && tgt != AUX_FX2)
        return 0;
    if (p < 0 || p >= NTP || p == TP_ENGINE || p == TP_PLAYER || p == TP_CHAN || p == TP_SPARE || p == TP_LTYPE ||
        p == TP_FTYPE || p == TP_SLOT[0][SL_EF] || p == TP_SLOT[1][SL_EF] ||
        (tp_is_dkey(p) && ((p - TP_DRUM0) % DP_N == DP_MODEL || (p - TP_DRUM0) % DP_N == DP_FTYPE)))
        return 0;
    in = tp_info_par(p, proj.trk[tgt].par);
    return in && in->name && in->name[0] && in->name[0] != '-' && in->kind != PK_NAMES && in->kind != PK_SAMPLE;
}
/* a target's knob: its name and the value v as its page shows them */
static void mod_knob_v(knob_t *k, int tgt, int p, int v)
{
    if (tgt != MODT_MST) {
        ktp_val(k, tgt, p, v);
        return;
    }
    for (int j = 0; j < SL_N; j++)
        if (MS_SLOT[j] == p) {                       /* Master FX's knobs: as its page says them */
            uint8_t mp[NTP];
            mst_par(mp);
            kpar_val(k, mp, TP_SLOT[0][j], v);
            if (k->name)
                return;
        }
    if (mfilt_k(p) >= 0)
        mfilt_knob(k, p, v);
    else if (p == MS_PUMP) {
        char t[12];
        pump_text(v, t);
        kv(k, MS_NAME[p], t, v, 127);
    } else
        kn(k, MS_NAME[p % NMS], v, master_max(p));
}
#define MM_VEL 0xFFFF                                /* ui.mm_par: velocity, the notes' own (no lane of a knob) */
static int knob_of_sound(int trk, int p)             /* (a kit: another sound's knob is not listed) */
{
    if (!is_drum(trk) || !(tp_is_dkey(p) || tp_is_dknob2(p)))
        return 1;
    return (tp_is_dkey(p) ? (p - TP_DRUM0) / DP_N : (p - TP_DRUMX0) / DPX_N) == ui.dsound % NDRUM;
}
/* a pattern's knobs that have a lane (its locks and recorded moves): their TP_*, in order. Steps' MOD knob */
#define NPKN 24
static int pat_knobs(int trk, int pt, uint16_t *out)
{
    int n = 0;
    for (int k = 0; k < NLANE; k++) {
        const lane_t *l = &pats.lane[k];
        int i = 0, j;
        if (!l->used || l->trk != trk || l->pat != pt || l->param >= NTP || !knob_of_sound(trk, l->param))
            continue;
        while (i < n && out[i] < l->param)
            i++;
        if ((i < n && out[i] == l->param) || n >= NPKN)
            continue;
        for (j = n; j > i; j--)
            out[j] = out[j - 1];
        out[i] = l->param;
        n++;
    }
    return n;
}
static int mm_on(void);
static int box_live(void)                            /* a selection, on the roll as it is shown */
{
    return ui.box_on && roll_page() && !mm_on() && ui.box_trk == sel_trk() && ui.box_pat == cur_pat(sel_trk()) &&
           ui.box_end < tp_len(tpat(sel_trk()));
}
static int box_in(void)                              /* and the cursor in it */
{
    const int at = box_live() ? roll_at(sel_trk()) : 0, v = box_live() ? roll_v() : 0;
    return box_live() && at >= ui.box_c0 && at <= ui.box_end && v >= ui.box_lo && v <= ui.box_hi;
}
/* the cursor in a selection that has notes: what the knobs work on (else the note under the cursor) */
static int box_sel(void)
{
    if (!box_in())
        return 0;
    const int trk = sel_trk(), drum = is_drum(trk);
    for (int s = ui.box_c0; s <= ui.box_c1; s++) {
        const step_t *st = pat_st(&pats, tpat(trk), s);
        for (int v = ui.box_lo; !step_empty(st) && v <= ui.box_hi; v++)
            if (box_has(st, drum, v))
                return 1;
    }
    return 0;
}
/* the length, in steps, of what LENGTH would change: the selection's notes (the cursor in it), else the note under the
 * cursor. 0: they differ; -1: no note there (FUNC adds one) */
static int func_len(void)
{
    const int trk = sel_trk(), drum = is_drum(trk);
    int n = -1;
    if (!box_sel()) {
        const int s = roll_find(trk, roll_v(), roll_at(trk));
        return s < 0 ? -1 : note_cells(pat_st(&pats, tpat(trk), s));
    }
    for (int s = ui.box_c0; s <= ui.box_c1; s++) {
        const step_t *st = pat_st(&pats, tpat(trk), s);
        for (int v = ui.box_lo; !step_empty(st) && v <= ui.box_hi; v++)
            if (box_has(st, drum, v)) {
                if (n >= 0 && n != note_cells(st))
                    return 0;
                n = note_cells(st);
            }
    }
    return n;
}
static void clip_knob(knob_t *k, int has)           /* CLIP: has: something is copied */
{
    const int just = ui.pasted && plat_ms() - ui.paste_t < PASTED_MS;
    kv(k, "CLIP", just ? "O<>O" : has ? "O<>   " : " <> ", 0, 0);
}
/* the song's KNOB 4, as the roll's: LENGTH (bars; ADD on an empty one), CLIP, DELETE */
static void sfunc_knob(knob_t *k)
{
    static char t[8];
    if (ui.sfn == SF_CLIP)
        clip_knob(k, sg_nclip != 0);
    else if (ui.sfn == SF_DEL)
        kv(k, "DELETE", sbox_sel() ? "<>" : "-", 0, 0);
    else {
        int from, to, n = -1;
        const int row = song_cur_row(), at = row >= 0 && song_at(&pats.song, row, ui.song_bar, &from, &to) >= 0;
        if (sbox_sel())
            n = sbox_len();
        else if (at)
            n = sbox_in() ? -2 : to - from;          /* (-2: in the box, no whole pattern there) */
        if (n > 0)
            num_s((uint32_t)n, t);
        kv(k, n == -1 ? "ADD" : "LENGTH", n > 0 ? t : n == -2 ? "-" : "<>", 0, 0);
    }
}
/* the roll's KNOB 4: named for what a turn of it does */
static void func_knob(knob_t *k)
{
    static char t[8];
    if (ui.fn == FN_CLIP) {
        clip_knob(k, box_nclip != 0);
    } else if (ui.fn == FN_ROT || ui.fn == FN_DEL)
        kv(k, ui.fn == FN_ROT ? "ROTATE" : "DELETE", box_sel() ? "<>" : "-", 0, 0);
    else {
        const int n = func_len();
        if (n > 0)
            num_s((uint32_t)n, t);
        kv(k, n < 0 ? "ADD" : "LENGTH", n > 0 ? t : "<>", 0, 0);
    }
}
static int mm_on(void)                               /* mod mode: on Steps, that track and pattern, the lane there */
{
    uint16_t pl[NPKN];
    int n;
    if (!ui.mm_par || ui.page != P_STEPS || !roll_page() ||   /* (not P_BAR: the SEL list's rows are its knobs) */
        ui.mm_trk != sel_trk() || ui.mm_pat != cur_pat(sel_trk()))
        return 0;
    if (ui.mm_par == MM_VEL)
        return 1;
    n = pat_knobs(ui.mm_trk, ui.mm_pat, pl);
    for (int i = 0; i < n; i++)
        if (pl[i] + 1 == ui.mm_par)
            return 1;
    return 0;
}
static void mm_pages(int trk, int pt, int p, const lane_t **pg)   /* its lane for each 64 steps (0: none) */
{
    for (int q = 0; q < NQUART; q++) {
        const int k = lane_find(pats.lane, trk, pt, p, q * PAGE_STEPS);
        pg[q] = k < 0 ? 0 : &pats.lane[k];
    }
}
static int mm_lock(const lane_t *const *pg, int st)
{
    return pg[st / PAGE_STEPS] ? pg[st / PAGE_STEPS]->val[LV(st)] : LOCK_NONE;
}
/* velocity, as the MOD strip shows it: on an instrument the step's (a chord's notes share it), on a kit the shown
 * sound's own, else the step's. LOCK_NONE: no note (of the sound) there */
static void vel_pages(int trk, int pt, const lane_t **pg)   /* a kit sound's own-velocity lane for each 64 steps */
{
    for (int q = 0; q < NQUART; q++) {
        const int k = !is_drum(trk) ? -1 : lane_find(pats.lane, trk, pt, (int)(LANE_VEL0 + ui.dsound % NDRUM),
                                                     q * PAGE_STEPS);
        pg[q] = k < 0 ? 0 : &pats.lane[k];
    }
}
static int vel_in(const lane_t *const *pg, int trk, int s)
{
    const step_t *st = pat_st(&pats, tpat(trk), s);
    if (step_empty(st) || (is_drum(trk) && !kit_has(st, ui.dsound % NDRUM + 1)))
        return LOCK_NONE;
    const int own = mm_lock(pg, s);
    return own != LOCK_NONE ? own : st->vel ? st->vel : 100;
}
static int vel_at(int trk, int s)                    /* (the track's pattern shown) */
{
    const lane_t *pg[NQUART];
    vel_pages(trk, cur_pat(trk), pg);
    return vel_in(pg, trk, s);
}
/* a lock's value at p steps (a step's centre at its index) when SHAPE slopes the locks (seq.c apply_locks): held for
 * 100 - shape % of the way to the next, then to it, round the pattern. -1: no lock */
static float mm_slope(const lane_t *const *pg, int len, int shape, float p)
{
    int a = -1, b = -1, i, base = f_floor(p);
    float t, hold, d, va, vb;
    for (i = 0; i < len && a < 0; i++) {
        const int st = ((base - i) % len + len) % len;
        if (mm_lock(pg, st) != LOCK_NONE)
            a = st;
    }
    if (a < 0)
        return -1;
    for (i = 1; i <= len && b < 0; i++)
        if (mm_lock(pg, (a + i) % len) != LOCK_NONE)
            b = (a + i) % len;
    va = (float)mm_lock(pg, a);
    if (b < 0 || b == a)
        return va;
    vb = (float)mm_lock(pg, b);
    d = (float)((b - a + len) % len);
    t = p - (float)a;
    if (t < 0.0f)
        t += (float)len;
    hold = d * (float)(100 - (shape > 100 ? 100 : shape)) / 100.0f;
    if (t <= hold || d <= hold)
        return va;
    t = (t - hold) / (d - hold);
    return va + (vb - va) * (t > 1.0f ? 1.0f : t);
}
/* what plays at the 16 steps from first (-1: the knob's own): a lock holds until the next step with a note, which
 * without a lock of its own plays the knob's (twice round: the pattern loops) */
static void mm_held(const lane_t *const *pg, const tpat_t *tp, int len, int first, int16_t *out)
{
    int held = -1;
    for (int pass = 0; pass < 2; pass++)
        for (int st = 0; st < len; st++) {
            const int v = mm_lock(pg, st);
            if (v != LOCK_NONE)
                held = v;
            else if (!step_empty(pat_st(&pats, tp, st)))
                held = -1;
            if (pass && st >= first && st < first + 16)
                out[st - first] = (int16_t)held;
        }
}
/* what has dots to select: 0 none, 1 the MOD strip, 2 + its MOD pattern Lanes (with a lane; not during a take, when
 * VALUE is the knob itself) */
static int dots_on(void)
{
    if (mm_on())
        return 1;
    return ui.page == P_MOD && !ui.take && mod_lane_now() >= 0 ? 2 + mod_pat_now() : 0;
}
static int dots_len(void) { return ui.page == P_MOD ? mod_len_now() : tp_len(tpat(sel_trk())); }
static int dots_at(void) { return ui.page == P_MOD ? lane_at() : roll_at(sel_trk()); }   /* the cursor's step */
static int ms_live(void)                             /* a selection, as it is shown */
{
    return ui.ms_on && ui.ms_own == dots_on() && ui.ms_c1 < dots_len();
}
static int ms_in(void)                               /* and the cursor in it */
{
    const int at = ms_live() ? dots_at() : 0;
    return ms_live() && at >= ui.ms_c0 && at <= ui.ms_c1;
}
/* the steps with a knob's value (a kit: the shown sound's and the kit's) or a velocity not 100: any */
static int pat_marks(int trk, int pt, int len, uint32_t *bm)
{
    int any = 0;
    for (int i = 0; i < 8; i++)
        bm[i] = 0;
    for (int k = 0; k < NLANE; k++) {
        const lane_t *l = &pats.lane[k];
        if (!l->used || l->trk != trk || l->pat != pt || lane_is_note(l->param) || !knob_of_sound(trk, l->param))
            continue;
        for (int i = 0; i < PAGE_STEPS; i++) {
            const int st = lane_page(l) * PAGE_STEPS + i;
            if (st < len && l->val[i] != LOCK_NONE) {
                bm[st >> 5] |= 1u << (st & 31);
                any = 1;
            }
        }
    }
    const lane_t *pg[NQUART];
    vel_pages(trk, pt, pg);
    for (int s = 0; s < len; s++) {
        const int v = vel_in(pg, trk, s);
        if (v != LOCK_NONE && v != 100) {
            bm[s >> 5] |= 1u << (s & 31);
            any = 1;
        }
    }
    return any;
}
/* its name: "T2 cutoff", "T1 hat decay", "FX I time", "master mix" (the knob's name: drums LP / HP, mix LP / HP
 * name the filter's side now; the lane's is the knob's: "master melodic") */
static void mod_tgt_name(int tgt, int p, char *t)
{
    knob_t k;
    char *e;
    memset(&k, 0, sizeof k);
    mod_knob_v(&k, tgt, p, tgt == MODT_MST && mfilt_k(p) >= 0 ? MS_FILT_OFF : mod_val(tgt, p));
    e = s_cat(s_cat(t, tgt == MODT_MST ? "master" : TRACK_NAME[tgt % NALLTRK]), " ");
    if (tgt < NTRK && (tp_is_dkey(p) || tp_is_dknob2(p)))   /* a kit key's: which */
        e = s_cat(s_cat(e, DL_SOUND_NAME[(tp_is_dkey(p) ? (p - TP_DRUM0) / DP_N : (p - TP_DRUMX0) / DPX_N) % DL_NSOUND]), " ");
    s_cat(e, k.name ? k.name : "?");
}
/* knob k of page pg of target tgt (a track, or MODT_MST: the master's four pages): its parameter */
static int mod_page_param(int tgt, int pg, int k)
{
    uint8_t keep = proj.trk_sel;
    int p;
    if (tgt == MODT_MST)
        return pg == P_MASTER2 ? MS_SLOT[k == 3 ? SL_MIX : SL_K1 + k] : mst_m(pg, k);
    proj.trk_sel = (uint8_t)tgt;                     /* (the pages' knobs are the track picked's) */
    p = tp_page_param(pg, k, tgt);
    proj.trk_sel = keep;
    return p;
}
/* knob k of the page shown: its target (*tgt a track, MODT_MST the master) and parameter, -1 none (a list, a lock or
 * step editor, a page of no sound) */
static int glo_held(void);
static int knob_target(int k, int *tgt)
{
    int pg = ui.page, trk = sel_trk();
    if (lst.open || ui.lockpg || ui.held || rec_settings() || glo_held() || k < 0 || k > 3)
        return -1;
    if (pg == P_MASTER || pg == P_MASTER2 || pg == P_MFILT || pg == P_MASTER3) {
        *tgt = MODT_MST;
        return mod_page_param(MODT_MST, pg, k);
    }
    if (pg == P_FX1 || pg == P_FX2)
        trk = pg == P_FX1 ? AUX_FX1 : AUX_FX2;
    *tgt = trk;
    return tp_page_param(pg, k, trk);
}
/* the MOD VIEW of a knob a MOD lane holds (mv_value): the value playing (its words, its bar), the knob's own a
 * tick on the bar */
static void kmod(knob_t *k, int tgt, int p)
{
    knob_t m;
    const int v = mv_value(tgt, p), own = k->num;
    if (v < 0 || k->max <= 0 || !k->name)
        return;
    memset(&m, 0, sizeof m);
    if (tgt == MODT_MST)
        mod_knob_v(&m, tgt, p, v);
    else
        ktp_val(&m, tgt, p, v);
    if (!m.name)
        return;
    memcpy(k->val, m.val, sizeof k->val);
    k->num = m.num;
    k->live = -1;
    k->mod = 1 + clampi(own, 0, k->max);
}
/* a track's values (or the master's: trk MODT_MST, NMS of them) with MOD VIEW's: the values the MOD lanes play on it
 * (the pictures': a filter's curve, a slot's picture at the value it sounds at) */
static const uint8_t *mod_shown(int trk, const uint8_t *par, uint8_t *buf, int n)
{
    int any = 0;
    if (!seq.mod_own || !mod_view())
        return par;
    for (int i = 0; i < seq.mod_n; i++) {
        const int tg = seq.mod_tgt[i] >> 9, p = seq.mod_tgt[i] & 511, v = i < NMODL ? mv_snap[i] : LOCK_NONE;
        if (!(seq.mod_own >> i & 1u) || tg != trk || p >= n || v == LOCK_NONE)
            continue;
        if (!any)
            memcpy(buf, par, (size_t)n);
        any = 1;
        buf[p] = (uint8_t)v;
    }
    return any ? buf : par;
}

/* a length in steps, from quarter steps: "1/2", "1", "1 1/2", "8"; 0: the pattern's note length, "1/2 auto" */
static void quarters_text(int q, char *t)
{
    static const char *const Q[4] = {"", "1/4", "1/2", "3/4"};
    char *e = t;
    *t = 0;
    if (q >= 4) {
        e = num_s((uint32_t)q / 4u, t);
        if (q & 3)
            e = s_cat(e, " ");
    }
    if (q & 3 || !q)
        s_cat(e, q ? Q[q & 3] : "0");
}
static void step_len_text(int len, char *t, int nlen)
{
    if (len) {
        quarters_text(step_len_q(len), t);
        return;
    }
    if (nlen == 25 || nlen == 50 || nlen == 75 || nlen == 100)
        quarters_text(nlen / 25, t);
    else
        s_cat(num_s((uint32_t)nlen, t), "%");
    s_cat(t + s_len(t), " auto");
}
static void cond_text(int c, char *t)
{
    if (!c)
        s_cat(t, "always");
    else if (c < COND_AB)
        s_cat(num_s((uint32_t)c, t), "%");
    else if (c == COND_NFILL)
        s_cat(t, "NOT FILL");
    else if (c >= COND_FILL) {
        t = s_cat(t, c < COND_LAST ? "FILL" : "LAST");
        if ((c - COND_FILL) & 3)
            s_cat(num_s(100u - 25u * (uint32_t)((c - COND_FILL) & 3), s_cat(t, " ")), "%");
    } else {
        int a, b;
        cond_ab(c - COND_AB, &a, &b);
        num_s((uint32_t)b, s_cat(num_s((uint32_t)a, t), ":"));
    }
}
/* ---- a kit's hits: each sound on a step its own chance (pattern.h LANE_HIT0 lanes into pats.hit) ---- */
static void hit_of_step(const step_t *st, hit_t *h)
{
    h->cond = st->cond;
}
/* sound snd (0..)'s settings on step s of pattern pt, as it plays: its own, or the step's */
static void hit_get(int trk, int pt, int s, int snd, hit_t *h)
{
    const hit_t *o = step_hit(&pats, trk, pt, s, snd);
    if (o)
        *h = *o;
    else
        hit_of_step(pat_st(&pats, &pats.pat[trk][pt], s), h);
}
/* a held step's chance is the sound shown's, on a kit step it is on; else the step's own (a synth's) */
static int hit_edits(int trk, int s) { return is_drum(trk) && kit_has(pat_st(&pats, tpat(trk), s), ui.dsound % NDRUM + 1); }
static void hit_view(int trk, int s, hit_t *h)   /* what the knobs show for step s */
{
    if (hit_edits(trk, s))
        hit_get(trk, cur_pat(trk), s, ui.dsound % NDRUM, h);
    else
        hit_of_step(pat_st(&pats, tpat(trk), s), h);
}
/* ---- CHANCE, the roll's KNOB 2: a ratio A/B (plays on the A-th of every B passes of the pattern; "off": every pass).
 * It works on what FUNC does: the selection's notes (the cursor in it), else the note under the cursor. A synth step has
 * one for all its notes (a chord shares it), a kit's sounds each their own (hit_put) */
enum { CH_NONE = -1, CH_MIXED = -2 };            /* chance_get: no note there; the notes differ */
static int ch_ratio(int c, int *a, int *b)       /* c is a ratio (not off, a percent or a FILL / LAST): its A and B */
{
    if (c < COND_AB || c >= COND_AB + COND_NAB)
        return 0;
    cond_ab(c - COND_AB, a, b);
    return 1;
}
/* the notes CHANCE works on: s0..s1, rows v0..v1 (a kit: sound v - 1). 0: none */
static int chance_span(int *s0, int *s1, int *v0, int *v1)
{
    const int trk = sel_trk();
    if (box_sel()) {
        *s0 = ui.box_c0;
        *s1 = ui.box_c1;
        *v0 = ui.box_lo;
        *v1 = ui.box_hi;
        return 1;
    }
    *s0 = *s1 = roll_find(trk, roll_v(), roll_at(trk));
    *v0 = *v1 = roll_v();
    return *s0 >= 0;
}
static int chance_get(void)                      /* their condition when it is the same, else CH_MIXED, CH_NONE */
{
    const int trk = sel_trk(), drum = is_drum(trk);
    int s0, s1, v0, v1, c = CH_NONE;
    if (!chance_span(&s0, &s1, &v0, &v1))
        return CH_NONE;
    for (int s = s0; s <= s1; s++) {
        const step_t *st = pat_st(&pats, tpat(trk), s);
        for (int v = v0; !step_empty(st) && v <= v1; v++) {
            hit_t h;
            if (!box_has(st, drum, v))
                continue;
            if (drum)
                hit_get(trk, cur_pat(trk), s, v - 1, &h);
            else
                hit_of_step(st, &h);
            if (c == CH_NONE)
                c = h.cond;
            else if (c != h.cond)
                return CH_MIXED;
        }
    }
    return c;
}
static void chance_text(int c, char *t)
{
    int a, b;
    t[0] = 0;
    if (c == CH_NONE)
        s_cat(t, "-");
    else if (c == CH_MIXED)
        s_cat(t, "<>");
    else if (!c)
        s_cat(t, "off");
    else if (ch_ratio(c, &a, &b))
        num_s((uint32_t)b, s_cat(num_s((uint32_t)a, t), "/"));
    else
        cond_text(c, t);
}
/* what step s's cell marks: a chance on any of its sounds (the first with one) */
static void hit_marks(int trk, int pt, int s, const step_t *st, hit_t *h)
{
    uint32_t m = is_drum(trk) ? kit_mask(st) : 0u;
    int cond = 0;
    hit_t o;
    hit_of_step(st, h);
    if (!m)
        return;
    for (; m; m &= m - 1u) {
        hit_get(trk, pt, s, __builtin_ctz(m), &o);
        if (!cond)
            cond = o.cond;
    }
    h->cond = (uint8_t)cond;
}
static int hit_same(const hit_t *a, const hit_t *b)
{
    return a->cond == b->cond;
}
/* the entries no lane points at (the undo's pattern's lanes count: undoing brings them back) are free again */
static void hits_gc(void)
{
    uint64_t used = 0;
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && lane_is_hit(pats.lane[k].param))
            for (int i = 0; i < PAGE_STEPS; i++)
                if (pats.lane[k].val[i] < NHIT)
                    used |= 1ull << pats.lane[k].val[i];
    if (undo.valid && undo.kind == U_PAT && undo.nl != 0xFFu)
        for (int k = 0; k < undo.nl && k < UNDO_LANES; k++)
            if (lane_is_hit(undo.u.p.lane[k].param))
                for (int i = 0; i < PAGE_STEPS; i++)
                    if (undo.u.p.lane[k].val[i] < NHIT)
                        used |= 1ull << undo.u.p.lane[k].val[i];
    for (int k = 0; k < NHIT; k++)
        if (!(used >> k & 1u))
            memset(&pats.hit[k], 0, sizeof pats.hit[k]);
}
/* the entry of these settings (an entry once pointed at never changes: the interrupt may be reading it), -1 none left */
static int hit_intern(const hit_t *h)
{
    int k, f = -1;
    for (k = 0; k < NHIT; k++) {
        if (hit_same(&pats.hit[k], h))
            return k;
        if (f < 0 && hit_plain(&pats.hit[k]))
            f = k;
    }
    if (f < 0) {
        hits_gc();
        for (k = 0; k < NHIT && f < 0; k++)
            if (hit_plain(&pats.hit[k]))
                f = k;
    }
    if (f >= 0)
        pats.hit[f] = *h;
    return f;
}
static void lane_drop_empty(int ln)              /* a lane with no step left on it goes (the lanes are few) */
{
    for (int i = 0; i < PAGE_STEPS; i++)
        if (pats.lane[ln].val[i] != LOCK_NONE)
            return;
    lane_clear(pats.lane, ln);
}
enum { HIT_OK, HIT_NO_LANE, HIT_NO_ROOM };
/* sound snd (0..) on step s of pattern pt gets these settings (plain: none of its own). The step's own settings,
 * while it still has any, go to each of its sounds first (as their own), so the others keep playing as they did */
static int hit_put(int trk, int pt, int s, int snd, const hit_t *h)
{
    step_t *st = pat_stw(&pats, &pats.pat[trk][pt], s);
    hit_t sh;
    int ln, k;
    hit_of_step(st, &sh);
    if (!hit_plain(&sh)) {
        uint32_t m = kit_mask(st);
        if ((k = hit_intern(&sh)) < 0)
            return HIT_NO_ROOM;
        for (; m; m &= m - 1u)
            if (!step_hit(&pats, trk, pt, s, __builtin_ctz(m))) {
                if ((ln = lane_alloc(pats.lane, trk, pt, (int)(LANE_HIT0 + (unsigned)__builtin_ctz(m)), s)) < 0)
                    return HIT_NO_LANE;
                pats.lane[ln].val[LV(s)] = (uint8_t)k;
            }
        st->cond = 0;                             /* (every sound has it now: the step's own goes) */
    }
    ln = lane_find(pats.lane, trk, pt, (int)(LANE_HIT0 + (unsigned)snd), s);
    if (hit_plain(h)) {
        if (ln >= 0) {
            pats.lane[ln].val[LV(s)] = LOCK_NONE;
            lane_drop_empty(ln);
        }
        return HIT_OK;
    }
    if ((k = hit_intern(h)) < 0)
        return HIT_NO_ROOM;
    if (ln < 0 && (ln = lane_alloc(pats.lane, trk, pt, (int)(LANE_HIT0 + (unsigned)snd), s)) < 0)
        return HIT_NO_LANE;
    pats.lane[ln].val[LV(s)] = (uint8_t)k;
    return HIT_OK;
}
static void hit_sound_off(int trk, int pt, int s, int snd)   /* a sound taken off a step: its settings, pitch and
                                                              * velocity there go */
{
    for (int i = 0; i < 3; i++) {
        int ln = lane_find(pats.lane, trk, pt, (int)((i == 2 ? LANE_VEL0 : i ? LANE_TUNE0 : LANE_HIT0) + (unsigned)snd), s);
        if (ln >= 0) {
            pats.lane[ln].val[LV(s)] = LOCK_NONE;
            lane_drop_empty(ln);
        }
    }
}

static void step_knobs(knob_t *k)
{
    const tpat_t *tp = tpat(sel_trk());
    const step_t *st = pat_st(&pats, tp, step_shown(ui.held_first));
    char t[16];
    if (is_drum(sel_trk())) {                         /* a kit: the velocity of the sound shown (its own, or the step's) */
        int own = kit_has(st, ui.dsound % NDRUM + 1) ? step_vel(pats.lane, sel_trk(), cur_pat(sel_trk()),
                                                              step_shown(ui.held_first), ui.dsound % NDRUM) : 0;
        kn(&k[0], "VELOCITY", own ? own : st->vel, 127);
    } else
        kn(&k[0], "VELOCITY", st->vel, 127);
    t[0] = 0;
    step_len_text(st->len, t, tp->nlen);
    kv(&k[1], "LENGTH", t, st->len, step_len_code(tp_len(tp) * 4));
    t[0] = 0;
    {
        hit_t h;
        hit_view(sel_trk(), step_shown(ui.held_first), &h);   /* (a kit: the sound shown's) */
        cond_text(h.cond, t);
    }
    kv(&k[2], "CHANCE", t, 0, 0);
    if (is_drum(sel_trk())) {                         /* the sound shown's pitch (its own, or the step's): semitones */
        int sh = step_shown(ui.held_first), own = kit_has(st, ui.dsound % NDRUM + 1) ?
            step_tune_own(pats.lane, sel_trk(), cur_pat(sel_trk()), sh, ui.dsound % NDRUM) : LOCK_NONE;
        int semi = own != LOCK_NONE ? own - TUNE_0 : step_tune(pats.lane, sel_trk(), cur_pat(sel_trk()), sh);
        char *e = t;
        if (semi > 0)
            e = s_cat(e, "+");
        s_cat(num_i(semi, e), " st");
        kv(&k[3], "PITCH", t, semi + TUNE_MAX, 2 * TUNE_MAX);
    } else {                                          /* the step's (first) note */
        int n = 0;
        for (int i = 0; i < SN && !n; i++)
            n = st->note[i];
        if (n && pl_type(sel_trk()) == PL_RAND)
            s_cat(t, "on");                           /* (a random slot: its pitch is drawn) */
        else if (n)
            note_name(n, t);
        else
            s_cat(t, "-");
        kv(&k[3], "PITCH", t, n, 127);
    }
}
/* the lock editor: a step held + EDIT / ENV / FX / LFO: that page's four, with the lock's value ("-": none) */
static void lock_knobs(knob_t *k)
{
    int trk = sel_trk(), pg = ui.lockpg - 1, step = step_shown(ui.held_first);   /* (lock pages are the track's own) */
    for (int i = 0; i < 4; i++) {
        int p = tp_page_param(pg, i, trk), ln;
        if (p < 0)
            continue;
        ktp(&k[i], trk, p);
        if (!k[i].name)
            continue;
        ln = lane_find(pats.lane, trk, cur_pat(trk), p, step);
        if (ln < 0 || pats.lane[ln].val[LV(step)] == LOCK_NONE)
            kv(&k[i], k[i].name, "-", 0, 0);
        else
            ktp_val(&k[i], trk, p, pats.lane[ln].val[LV(step)]);
    }
}
/* an FX track's effect (its slot 1's), and how the screen names it: "chorus", or "reverb hall" */
static int fx_ef(int trk) { return proj.trk[trk].par[TP_CTYPE] % NEF; }
static int fx_mode(int trk) { return proj.trk[trk].par[TP_S1X1] % NRV; }
static const char *fx_label(int trk)
{
    static char t[2][24];
    static uint8_t at;
    char *o = t[at++ & 1u];
    if (fx_ef(trk) != EF_REVERB)
        return EFX[fx_ef(trk)].name;
    o[0] = 0;
    s_cat(s_cat(s_cat(o, EFX[EF_REVERB].name), " "), RV_NAME[fx_mode(trk)]);
    return o;
}
/* an effect's four knobs, 00..99; the delay's time as a note ("1/8D", or what the line plays: "1/4 as 1/8") and its
 * fine in % */
static char *dl_name(char *o, int d, int h)
{
    o = num_s((uint32_t)FX_DL_NOTE[d] << h, s_cat(o, "1/"));
    if (FX_DL_MARK[d])
        *o++ = FX_DL_MARK[d], *o = 0;
    return o;
}
/* a slot page's knobs: its effect's three as the catalog names them and the mix (a send's: its return, a level as a
 * track's fader); the delay's time as what the line plays ("1/4 as 1/8": too long for it), its repeats at the top
 * "hold" */
static void slot_knobs(knob_t *k, int pg)
{
    uint8_t mp[NTP];
    int trk, q;
    const uint8_t *par = slot_vals(pg, mp, &trk, &q);
    const uint16_t *sl = TP_SLOT[q];
    for (int i = 0; i < 4; i++) {
        int p = sl[i == 3 ? SL_MIX : SL_K1 + i];
        if (trk < 0)
            kpar_val(&k[i], par, p, par[p]);
        else
            ktp(&k[i], trk, p);
    }
    if (trk >= 0 && is_fx(trk))
        k[3].name = "return";
    if (par[sl[SL_EF]] == EF_DELAY) {
        char t[24];
        int v = par[sl[SL_K1]], d = fx_delay_div(v);
        int h = fx_delay_halves(v, par[sl[SL_X1]], seq_tempo(&seq), engine_delay_len(trk, q));
        char *e = dl_name(t, d, h);                  /* (what it plays: the line too short, its time halved, "max") */
        if (h)
            s_cat(e, " capped");
        kv(&k[0], k[0].name, t, d, 0);              /* (a list's knob, as the arp's speed) */
        if (par[sl[SL_K2]] >= 127)                   /* repeats at the top: held (fx_delay_fb 1) */
            kv(&k[1], k[1].name, "hold", 127, 127);
    }
}
static void aux_engine_knobs(knob_t *k, int trk)
{
    const uint8_t *par = proj.trk[trk].par;
    (void)par;
    slot_knobs(k, fx_pg(trk));
}
/* the MOD page's knobs: KNOB 1 MOD (the lane), 2 none, 3 the zoom, 4 its value at the cursor ("-" none; a take: the
 * knob itself, its value playing). SEQ held: 1 the MOD pattern edited, 2 its length */
static int seq_alt(void);
static void mod_knobs(knob_t *k)
{
    const int pt = mod_pat_now(), l = mod_lane_now();
    const modpat_t *mp = &pats.mod[pt];
    static const char *const ZOOM[3] = {"1 bar", "2 bars", "all"};
    uint8_t ix[NMODL];
    const int n = mod_lanes_now(ix);
    if (seq_alt()) {
        static char pn[6];
        pn[0] = 0;
        num_s((uint32_t)pt + 1u, s_cat(pn, "P"));
        kv(&k[0], "PATTERN", pn, pt + 1, NPATT);
        kn(&k[1], "LENGTH", md_len(mp), MOD_STEPS);
        return;
    }
    kname(&k[2], "ZOOM", ZOOM, ui.lane_zoom % 3, 3);
    kv(&k[0], "MOD", "-", 0, 0);
    if (l >= 0) {
        static char ln[40];
        const lane_t *L = &pats.lane[l];
        const int tg = lane_mod_tgt(L), v = ui.take ? mod_val(tg, L->param) : mod_val_at(pats.lane, l, lane_at());
        const int at = ui.mod_lane < n ? ui.mod_lane : n - 1;
        int w = v, multi = 0;
        if (ms_in()) {                               /* (the selection's dots: one value, or "multi") */
            w = LOCK_NONE;
            for (int s = ui.ms_c0; s <= ui.ms_c1; s++) {
                const int x = mod_val_at(pats.lane, l, s);
                if (x == LOCK_NONE)
                    continue;
                if (w == LOCK_NONE)
                    w = x;
                else
                    multi |= x != w;
            }
        }
        mod_knob_v(&k[3], tg, L->param, w == LOCK_NONE ? mod_val(tg, L->param) : w);
        if (w == LOCK_NONE)
            kv(&k[3], "VALUE", "-", 0, 0);
        else if (multi)
            kv(&k[3], "VALUE", "multi", 0, 0);
        else
            k[3].name = "VALUE";
        mod_tgt_name(tg, L->param, ln);
        kv(&k[0], "MOD", ln, at + 1, n);             /* (too wide: two lines, the track over the knob) */
    }
}
/* the Slices page's: the slice selected, its start as a time in the sample and as a fraction of it (of 65,536: what FINE
 * turns), the zoom */
static const char SL_NAME[] = "slice";           /* (the screen reader says the count after it: sp_knob) */
static void sl_knobs(knob_t *k)
{
    static const char *const NM[4] = {SL_NAME, "start", "fine", "zoom"};
    char t[16], *e;
    sl_t v;
    if (!sl_now(&v)) {
        for (int i = 0; i < 4; i++)
            kv(&k[i], NM[i], "-", 0, 0);
        return;
    }
    kn(&k[0], NM[0], v.k + 1, 0);
    k[0].num = v.k;
    k[0].max = v.n - 1;
    if (v.k || v.n < (int)SMP_NCUT) {
        uint32_t f = smp_cut_at(v.pt, 65536u, v.n, v.k);
        uint32_t ms = smp_cut_at(v.pt, v.s->n, v.n, v.k) * 1000u / v.s->rate;   /* (SMP_NMAX * 1000 fits) */
        e = num_s(ms / 1000u, t);
        *e++ = '.';                                  /* (four digits; large type three: one line with its unit) */
        for (uint32_t q = 100u, i = ms < 10000u ? LY(3, 2) : ms < 100000u ? LY(2, 1) : 1; i--; q /= 10u)
            *e++ = (char)('0' + ms / q % 10u);
        s_cat(e, " s");
        kv(&k[1], NM[1], t, (int32_t)(f >> 8), 255);
        kn(&k[2], NM[2], (int32_t)f, 0);
    } else {
        kv(&k[1], NM[1], "fixed", 0, 0);
        kv(&k[2], NM[2], "fixed", 0, 0);
    }
    num_s(1u << ui.sl_zoom, s_cat(t, "x"));
    kv(&k[3], NM[3], t, ui.sl_zoom, SL_ZOOM);
}
/* SEQ held on its pages: no knobs, on the song and the pattern editor alike (kept free for editing features;
 * QUANT, GATE and SHAPE are rows of the editor's SEL list, QUANT on REC held too). They go after a moment, so a tap
 * does not flash it, or at once when the hold is used */
/* a button held this long is a hold, not a click: one time for every button (2026-12-12; before: 900, REC 400, SEQ's
 * knobs 300). Its release then does nothing, REC is not a tap, SEQ's held knobs show (defined above, arp_alt) */
static int seq_alt(void)
{
    return (ui.btn >> B_SEQ & 1u) && !lst.open && !ui.ask && !ui.held && !ui.lockpg &&
           (ui.page == P_SONG || steps_page(ui.page) || (ui.page == P_MOD && mod_sel())) &&
           ((ui.btn_used >> B_SEQ & 1u) || plat_ms() - ui.btn_t[B_SEQ] >= HOLD_MS);
}
static void par_name(int trk, int p, char *o)         /* a parameter's knob name */
{
    knob_t kk;
    memset(&kk, 0, sizeof kk);
    ktp_val(&kk, trk, p, proj.trk[trk].par[p]);
    o[0] = 0;
    s_cat(o, kk.name ? kk.name : "knob");
}
static void mm_knobs(knob_t *k)
{
    static char nm[24];
    const int trk = sel_trk(), pt = cur_pat(trk), p = ui.mm_par - 1, st = roll_at(trk);
    uint16_t pl[NPKN];
    const int n = pat_knobs(trk, pt, pl), ln = lane_find(pats.lane, trk, pt, p, st);
    int v = ln < 0 ? LOCK_NONE : pats.lane[ln].val[LV(st)];
    int i = 0, multi = 0;
    if (ui.mm_par == MM_VEL) {
        static char num[8];
        const lane_t *pg[NQUART];
        vel_pages(trk, pt, pg);
        v = vel_in(pg, trk, st);
        if (ms_in()) {                               /* (the selection's: one value, or "multi") */
            v = LOCK_NONE;
            for (int s = ui.ms_c0; s <= ui.ms_c1; s++) {
                const int w = vel_in(pg, trk, s);
                if (w == LOCK_NONE)
                    continue;
                if (v == LOCK_NONE)
                    v = w;
                else
                    multi |= w != v;
            }
        }
        if (v != LOCK_NONE)
            num_s((uint32_t)v, num);
        kv(&k[0], "MOD", "velocity", 1, n + 1);
        kv(&k[3], "VALUE", v == LOCK_NONE ? "-" : multi ? "multi" : num, v == LOCK_NONE || multi ? 0 : v,
           v == LOCK_NONE || multi ? 0 : 127);
        return;
    }
    while (i < n && pl[i] != p)
        i++;
    if (ms_in()) {                                   /* (the selection's dots: one value, or "multi") */
        const lane_t *pg[NQUART];
        mm_pages(trk, pt, p, pg);
        v = LOCK_NONE;
        for (int s = ui.ms_c0; s <= ui.ms_c1; s++) {
            const int w = mm_lock(pg, s);
            if (w == LOCK_NONE)
                continue;
            if (v == LOCK_NONE)
                v = w;
            else
                multi |= w != v;
        }
    }
    ktp_val(&k[3], trk, p, v == LOCK_NONE ? proj.trk[trk].par[p] : v);
    k[3].name = "VALUE";
    if (v == LOCK_NONE)
        kv(&k[3], "VALUE", "-", 0, 0);
    else if (multi)
        kv(&k[3], "VALUE", "multi", 0, 0);
    kn(&k[1], "SHAPE", tpat(trk)->shape, 100);
    par_name(trk, p, nm);
    kv(&k[0], "MOD", nm, i + 2, n + 1);              /* (velocity is the first of the list) */
}
/* the song's and the piano roll's knobs (2026-12-11): 1 MOD, 2 MOVE. SEQ held: 1 PATTERN, 2 its length (the song:
 * BARS), 3 START, 4 LOOP. In: k[0] PATTERN, k[1] the length, k[2] MOVE */
/* GLO held (HOLD_MS, or a knob turned): a page's second knobs (2026-12-15), what its SEL list had: an effect's extras
 * (FX1, FX2, Master FX: knob r its extra r), Master out's four. A page with none: nothing changes */
static int glo_extra(int r)                          /* extra r's parameter on the page, -1 none */
{
    uint8_t mp[NTP];
    int st, q;
    if (ui.page != P_FX1 && ui.page != P_FX2 && ui.page != P_MASTER2)
        return -1;
    const uint8_t *par = slot_vals(ui.page, mp, &st, &q);
    const int p = TP_SLOT[q][SL_X1 + r];
    return tp_info_par(p, par)->name[0] == '-' ? -1 : p;
}
static int glo_down(void)                            /* GLO held alone, long enough (or a knob turned under it) */
{
    if (!(ui.btn >> B_GLO & 1u) || (ui.btn & (1u << B_SEQ | 1u << B_SEL | 1u << B_HOME)) || lst.open || ui.ask)
        return 0;
    return (ui.btn_used >> B_GLO & 1u) || plat_ms() - ui.btn_t[B_GLO] >= HOLD_MS;
}
static int glo_held(void)
{
    if (!glo_down())
        return 0;
    return ui.page == P_MASTER3 || glo_extra(0) >= 0 || glo_extra(1) >= 0 || glo_extra(2) >= 0 || glo_extra(3) >= 0;
}
static void glo_knobs(knob_t *k)
{
    if (ui.page == P_MASTER3) {                      /* what drives the pump, its release and accent, the level */
        static char by[8], rel[12];
        const uint8_t *m = proj.master;
        s_cat(num_i((int32_t)(master_pump_ms(m[MS_PUMP_REL]) + 0.5f), rel), " ms");
        kv(&k[0], "SOURCE", m[MS_PUMP_BY] == PB_METRO ? "metro" : pump_by_text(m[MS_PUMP_BY], by), 0, 0);
        kv(&k[1], "RELEASE", rel, m[MS_PUMP_REL], 127);
        kv(&k[2], "ACCENT", m[MS_PUMP_ACC] ? "on" : "off", m[MS_PUMP_ACC] != 0, 1);
        kn(&k[3], "LEVEL", m[MS_LEVEL], 127);
        return;
    }
    uint8_t mp[NTP];
    int st, q;
    const uint8_t *par = slot_vals(ui.page, mp, &st, &q);
    for (int r = 0; r < 4; r++) {
        const int p = glo_extra(r);
        if (p >= 0)
            kpar_val(&k[r], par, p, par[p]);
    }
}
static void seq_knobs(knob_t *k, int song)
{
    static const char *const SONG[4] = {"song", "pattern", "bar", "loop"}, *const STEPS[4] = {"pattern", "bar", "step", "loop"};
    static char lt[12];
    if (!seq_alt() && !lst.open) {                   /* (a SEL list's rows: PATTERN, LENGTH) */
        memset(k, 0, 4 * sizeof k[0]);
        for (int i = 0; i < 4; i++)
            k[i].live = -1;
        kv(&k[0], "MOD", song && mod_sel() ? "on" : "off", song && mod_sel(), 1);
        if (song) {                                  /* the song: what FUNC does, FUNC */
            static const char *const SF_NAME[NSF] = {"LEN", "C<>P", "DEL"};
            kv(&k[2], "BLOCKS", SF_NAME[ui.sfn % NSF], 0, 0);
            sfunc_knob(&k[3]);
        } else {                                     /* the roll: CHANCE, what FUNC does, FUNC */
            static const char *const FN_NAME[NFN] = {"LEN", "C<>P", "ROT", "DEL"};
            static char ct[8];
            chance_text(chance_get(), ct);
            kv(&k[1], "CHANCE", ct, 0, 0);
            kv(&k[2], "NOTES", FN_NAME[ui.fn % NFN], 0, 0);
            func_knob(&k[3]);
        }
        return;
    }
    const int v = song ? start_song() : start_steps();
    memset(&k[2], 0, 2 * sizeof k[0]);
    k[2].live = k[3].live = -1;
    kname(&k[2], "START", song ? SONG : STEPS, v, 4);
    if (v == 3) {                                    /* the bars looped: 1-3 (from - to, from 1) */
        int a, b;
        loop_get(song, &a, &b);
        num_s((uint32_t)b, s_cat(num_s((uint32_t)a + 1u, lt), "-"));
        kv(&k[3], "LOOP", lt, 0, 0);
    } else
        kv(&k[3], "LOOP", "off", 0, 0);
}
static void page_knobs(knob_t *k)
{
    int trk = sel_trk(), p = ui.page;
    tpat_t *tp = tpat(trk);
    char t[16], *e;
    memset(k, 0, 4 * sizeof k[0]);
    for (int i = 0; i < 4; i++)
        k[i].live = -1;
    if (glo_held()) {
        glo_knobs(k);
        return;
    }
    if (rec_settings()) {                            /* REC held: CLICK, COUNT-IN, REC MODE, +STEP (START: SEQ held's) */
        kname(&k[0], "CLICK", METRO_NAME, (int)(proj.metronome % 3u), 3);
        kname(&k[1], "COUNT-IN", CIN_NAME, proj.rsv[0] < 4u ? proj.rsv[0] : 0, 4);
        kname(&k[2], "REC MODE", REC_MODE_NAME, rec_mode(), 4);
        if (ui.page != P_SONG && sel_trk() < NTRK && !mod_sel()) {   /* (+STEP the piano roll's: T1-T8) */
            static const char *const STEP[2] = {"0", "1"};
            kname(&k[3], "+STEP", STEP, (proj.rsv[3] & REC_STEP) != 0, 2);
        }
        return;
    }
    if (mm_on() && !seq_alt() && !lst.open) {        /* Steps' mod mode: MOD, SHAPE, -, VALUE */
        mm_knobs(k);
        return;
    }
    if (ui.lockpg) {
        lock_knobs(k);
        return;
    }
    if (p == P_MOD) {
        mod_knobs(k);
        return;
    }
    if (seq_alt() && p != P_SONG && !(p == P_STEPS && roll_page()))
        p = P_ARRANGE;                               /* (none: the grid of steps) */
    if (steps_page(p) && ui.held && is_seqt(trk)) {
        step_knobs(k);
        return;
    }
    if (sl_page()) {
        sl_knobs(k);
        return;
    }
    switch (p) {
    case P_ARRANGE:                                  /* HOME: nothing yet */
        break;
    case P_SONG: {                                   /* the block at the cursor */
        static char pn[4];
        int from, to, pt;
        if (song_cur_row() >= 0) {
            pt = song_at(&pats.song, song_cur_row(), ui.song_bar, &from, &to);
            if (pt >= 0) {
                num_s((uint32_t)pt + 1u, s_cat(pn, "P"));
                kv(&k[0], "PATTERN", pn, pt + 1, NPATT);
                kn(&k[1], "BARS", to - from, NBARS);
            } else {
                kv(&k[0], "PATTERN", "-", 0, 0);
                kv(&k[1], "BARS", "-", 0, 0);
            }
        }
        seq_knobs(k, 1);
        break;
    }
    case P_STEPS:
        if (!is_seqt(trk))
            break;
        if (playing() && seq.pcue[trk] < NPATT && seq.pcue[trk] != cur_pat(trk)) {   /* cued: "1>2" until the bar */
            char c[8], *ce = num_s((uint32_t)cur_pat(trk) + 1u, c);
            *ce++ = '>';
            num_s((uint32_t)seq.pcue[trk] + 1u, ce);
            kv(&k[0], "NEXT", c, seq.pcue[trk] + 1, NPATT);
        } else
            kn(&k[0], "PATTERN", cur_pat(trk) + 1, NPATT);
        kn(&k[1], "LENGTH", tp_len(tp), NSTEP);
        if (roll_page()) {                           /* (the piano roll: SCALE in SEL's) */
            seq_knobs(k, 0);
        } else {
            kname(&k[2], "SCALE", TS_NAME, tp->scale, NTS);
        }
        break;
    case P_BAR:
        if (!is_seqt(trk))
            break;
        kn(&k[0], "QUANT", tp->quant, 100);
        e = num_s(tp->nlen, t);
        s_cat(e, "%");
        kv(&k[1], "GATE", t, tp->nlen, 100);   /* (the note length of steps with none of their own) */
        kn(&k[3], "SHAPE", tp->shape, 100);
        break;
    case P_ENGINE:
        if (is_aux(trk))
            aux_engine_knobs(k, trk);
        else
            for (int i = 0; i < 4; i++)
                ktp(&k[i], trk, tp_page_param(p, i, trk));
        break;
    case P_FX1: case P_FX2: case P_CHARACTER: case P_INSERT: case P_MASTER2:   /* a slot (its effect: PRESETS, SEL) */
        slot_knobs(k, p);
        break;
    case P_SEND1: case P_SEND2: {                    /* what goes into the effect: high-pass, low-pass, FX1 into FX2 */
        const uint8_t *par = proj.trk[page_trk(p)].par;
        kn(&k[0], "HP", par[TP_FENV], 127);
        kn(&k[1], "LP", par[TP_CUT], 127);
        if (p == P_SEND1)
            kn(&k[2], ">FX2", par[TP_SEND2], 127);
        break;
    }
    case P_SENDS: {                                  /* the instrument's sends (a kit's: the key's), pan and level */
        int it = inst_trk();
        ktp(&k[0], it, is_drum(it) ? TP_DRUM(ui.dsound % DL_NSOUND, DP_SEND1) : TP_SEND1);
        ktp(&k[1], it, is_drum(it) ? TP_DRUM(ui.dsound % DL_NSOUND, DP_SEND2) : TP_SEND2);
        ktp(&k[2], it, TP_PAN);
        ktp(&k[3], it, TP_LEVEL);
        k[0].name = "fx1";
        k[1].name = "fx2";
        break;
    }
    case P_PLAY:
        if (is_fx(trk)) {
            const uint8_t *par = proj.trk[trk].par;
            kn(&k[0], "LOW CUT", par[TP_FENV], 127);
            kn(&k[1], "HIGH CUT", par[TP_CUT], 127);
            if (trk == AUX_FX1)
                kn(&k[2], "SEND TO FX2", par[TP_SEND2], 127);
        } else if (!is_aux(trk))
            for (int i = 0; i < 4; i++)
                ktp(&k[i], trk, tp_page_param(p, i, trk));
        break;
    case P_MIX:                                      /* (KNOB 4 empty: the level is ALGORITHM's, shown after each row;
                                                      * an FX track: nothing else) */
        if (!is_aux(trk)) {                          /* (the LFO slot: no sound, no knobs; a kit's
                                                      * sends are its keys': FX, Sends) */
            if (!is_drum(trk)) {
                ktp(&k[0], trk, TP_SEND1);
                ktp(&k[1], trk, TP_SEND2);
            }
            ktp(&k[2], trk, TP_PAN);
            k[0].name = "FX1";
            k[1].name = "FX2";
        }
        break;
    case P_MASTER: case P_MFILT: case P_MASTER3:
        for (int i = 0; i < 4; i++) {
            int m = mst_m(p, i);
            if (mfilt_k(m) >= 0)                     /* drums LP 5.8 kHz, melodic off, mix HP 120 Hz */
                mfilt_knob(&k[i], m, proj.master[m]);
            else if (m == MS_PUMP) {
                char t[12];
                pump_text(proj.master[m], t);
                kv(&k[i], MS_NAME[m], t, proj.master[m], 127);
            } else
                kn(&k[i], MS_NAME[m], proj.master[m], 127);
        }
        break;
    case P_GLFO: {                                   /* the shared LFO (synth.h GS_*, GD_*): AUX_GLFO's slots */
        const uint8_t *g = proj.trk[AUX_GLFO].par;
        static char rt[12];
        glfo_rate_text(g[TP_LSPEED], rt);
        kname(&k[0], "SHAPE", GLFO_SHAPE, g[TP_LTYPE] % (NGS + 1), NGS + 1);
        kv(&k[1], "RATE", rt, g[TP_LSPEED], 127);
        kn(&k[2], "AMOUNT", (int)g[TP_LAMT] - 64, 0);
        kname(&k[3], "TARGET", GLFO_DEST, g[TP_LDEST] % NGD, NGD);
        break;
    }
    case P_SETUP: {                                  /* (the settings are SEL's) */
        static char bt[8];
        bpm_text(proj.tempo_x10, bt);
        kv(&k[2], "STOP", "NOTES", 0, 0);
        kv(&k[3], "BPM", bt, 0, 0);
        break;
    }
    case P_STATUS:
        kv(&k[0], "CORES", proj.one_core ? "one" : "two", 0, 0);
        break;
    default:                                         /* the sound pages: every knob through tp_info_par */
        if (!is_aux(trk))
            for (int i = 0; i < 4; i++)
                ktp(&k[i], trk, tp_page_param(p, i, trk));
        if (p == P_PLAY2 && grp_knob(trk))           /* KNOB 1: the track's group (trk_drums) */
            kv(&k[0], "GROUP", trk_drums(trk) ? "drums" : "melodic", trk_drums(trk), 1);
        if (p == P_PLAYERS3 && pl_type(trk) == PL_ARP)   /* KNOB 2: the arp's keys (arp_chords) */
            kv(&k[1], "KEYS", arp_chords(trk) ? "chords" : "notes", arp_chords(trk), 1);
        break;
    }
    if (seq.mod_own && mod_view())                   /* MOD VIEW: a knob a MOD lane holds shows the value playing */
        for (int i = 0, tg; i < 4; i++) {
            int q = knob_target(i, &tg);
            if (q >= 0)
                kmod(&k[i], tg, q);
        }
}
static int knobs_shown(void)
{
    knob_t k[4];
    page_knobs(k);
    return k[0].name || k[1].name || k[2].name || k[3].name;
}
/* a knob in large type (72 px): its name in lower case at 18 px (two words too wide: a line each at 15; one word too
 * wide: 15), its value at 31 (a number with a unit: the unit at 15 after it; a word too wide: 23, then two lines, then
 * 18), the bar at the foot */
#define KL_LW 55                                     /* large type: a knob's label (with 2 px to spare), its value */
#define KL_VW 50                                     /* (no separators: the knobs 58 px apart, the gaps between them) */
static void knob_tick(const knob_t *k, int32_t x, int32_t w, int32_t y, uint16_t bgc)   /* MOD VIEW's tick across a knob's bar (x, w
                                                                         * wide): 2 px wide, 9 tall, where an LFO has it */
{
    if (!k->mod)
        return;
    x += w * (k->mod - 1) / k->max;
    cv_rect(x - 1, y, 4, 11, bgc);
    cv_rect(x, y + 1, 2, 9, K_TEXT);
}
/* a knob's bar (x, w wide, at y): its value's share from the left, or (ctr) from the centre to it */
static void knob_bar(const knob_t *k, int32_t x, int32_t w, int32_t y, int hot, int32_t bh)   /* (bh: its height, 3 or 6) */
{
    const uint16_t c = hot ? K_SEL : K_NOW;
    const int32_t r = bh / 2;
    int32_t bw = w * k->num / k->max;
    cv_round(x, y, w, bh, r, K_LINE);
    if (k->ctr) {                                    /* (the centre: half the knob's travel) */
        const int32_t m = x + w / 2, at = x + bw;
        if (at < m - r)
            cv_round(at, y, m - at, bh, r, c);
        else if (at > m + r)
            cv_round(m, y, at - m, bh, r, c);
        else
            cv_round(m - r, y, bh, bh, r, c);
    } else if (bw > 0)
        cv_round(x, y, bw < bh ? bh : bw, bh, r, c);
}
static void knob_large(int32_t cx, const knob_t *k, int hot, uint16_t vc)
{
    char nm[24], a[24];
    const char *v = k->val;
    uint32_t i, sp;
    int32_t w;
    for (i = 0; k->name[i] && i < sizeof nm - 1u; i++)
        nm[i] = (char)(k->name[i] >= 'A' && k->name[i] <= 'Z' ? k->name[i] + 32 : k->name[i]);
    nm[i] = 0;
    if (i > 2 && nm[i - 1] == '%' && nm[i - 2] == ' ' && text_w(&FONT_XS, nm) > KL_LW - 2)
        nm[i - 2] = 0;                               /* ("new beat": the value says the %) */
    if (text_w(&FONT_XS, nm) > KL_LW - 2 && s_len(nm) > 4) {   /* a few pixels too wide: the letters 1 px closer */
        loom_track = 1;
        if (text_w(&FONT_XS, nm) > KL_LW - 2)
            loom_track = 0;
    }
    if (text_w(&FONT_XS, nm) <= KL_LW - 2) {
        text_c(cx, cap_y(1, 22, &FONT_XS), &FONT_XS, nm, hot ? K_TEXT : K_DIM);
        loom_track = 0;
    }
    else if (nm[sp = (uint32_t)s_find_sp(nm)]) {
        nm[sp] = 0;
        text_c(cx, 0, &LFONT_S, nm, hot ? K_TEXT : K_DIM);
        text_c(cx, 12, &LFONT_S, nm + sp + 1, hot ? K_TEXT : K_DIM);
    } else
        text_fit(cx - (text_w(&LFONT_S, nm) < KL_LW ? text_w(&LFONT_S, nm) : KL_LW) / 2, cap_y(1, 22, &LFONT_S), &LFONT_S,
                 nm, KL_LW, hot ? K_TEXT : K_DIM);
    sp = (uint32_t)s_find_sp(v);
    for (i = 0; i < sp && i < sizeof a - 1u; i++)
        a[i] = v[i];
    a[i] = 0;
    if (text_w(&FONT_M, v) <= KL_VW)
        text_c(cx, cap_y(26, 34, &FONT_M), &FONT_M, v, vc);
    else if (v[sp] && v[sp + 1] >= 'A' && s_len(v + sp + 1) <= 3 && (a[0] <= '9' || a[0] == '-' || a[0] == '+') &&
             text_w(&LFONT_M, a) + 2 + text_w(&LFONT_XS, v + sp + 1) - (int32_t)s_len(a) + 1 <= KL_VW) {
        /* a number and its unit (331 ms, 2.9 kHz: three letters at most): the number at 31 with the unit at 15, or
         * at 23 with the unit at 12 */
        int big = text_w(&FONT_M, a) + 3 + text_w(&LFONT_S, v + sp + 1) <= KL_VW;
        const felucca_font_t *f = big ? &FONT_M : &LFONT_M, *u = big ? &LFONT_S : &LFONT_XS;
        int32_t x, y = cap_y(26, 34, f), gap = big ? 3 : 2;
        if (!big && text_w(f, a) + gap + text_w(u, v + sp + 1) > KL_VW)
            loom_track = 1;                          /* (a pixel or two over: the digits 1 px closer) */
        w = text_w(f, a) + gap + text_w(u, v + sp + 1);
        x = cv_text(cx - w / 2, y, f, a, vc) + gap;
        loom_track = 0;
        cv_text(x, y + f->h - u->h - (big ? 3 : 2), u, v + sp + 1, K_DIM);
    } else if (text_w(&LFONT_M, v) <= KL_VW)
        text_c(cx, cap_y(26, 34, &LFONT_M), &LFONT_M, v, vc);
    else if (v[sp]) {                                /* two words: two lines */
        text_fit(cx - (text_w(&FONT_XS, a) < KL_VW ? text_w(&FONT_XS, a) : KL_VW) / 2, 25, &FONT_XS, a, KL_VW, vc);
        text_fit(cx - (text_w(&FONT_XS, v + sp + 1) < KL_VW ? text_w(&FONT_XS, v + sp + 1) : KL_VW) / 2, 42, &FONT_XS,
                 v + sp + 1, KL_VW, vc);
    } else if (text_w(&FONT_XS, v) <= KL_VW)
        text_c(cx, cap_y(26, 34, &FONT_XS), &FONT_XS, v, vc);
    else {                                           /* (15 px; a pixel or two over: the letters 1 px closer) */
        loom_track = text_w(&LFONT_S, v) > KL_VW;
        text_fit(cx - (text_w(&LFONT_S, v) < KL_VW ? text_w(&LFONT_S, v) : KL_VW) / 2, cap_y(26, 34, &LFONT_S), &LFONT_S,
                 v, KL_VW, vc);
        loom_track = 0;
    }
    if (k->max > 0) {
        knob_bar(k, cx - 24, 48, 62, hot, 6);
        if (k->live >= 0) {
            int32_t lx = cx - 24 + 42 * k->live / k->max;
            cv_round(lx - 1, 60, 8, 10, 4, K_BG);
            cv_round(lx, 61, 6, 8, 3, K_REC);
        }
        knob_tick(k, cx - 24, 46, 59, K_PANEL);
    }
}
/* normal type's knob (no panel behind it: the cells are 60 px, the content KN_W wide; the band KNB_H tall): the label's
 * top, the value's band (its 28 px centred from here) and the bar (3 px) from the band's top: gaps of about 9 px between
* label, value and bar. 2026-12-07: the grey panel is gone, its sides' and edges' room given to the cells and the page.
* 2026-12-08: the labels in the bold face (15 px; was the small one), in nearly the cell's width */
#define KN_LBL 2
#define KN_VAL 17
#define KN_BAR 47
#define KN_LW 58                                     /* a label's room */
#define KN_W 54                                      /* a two-line value's room (was 46, 48 inside a panel) */
#define KN_V 50                                      /* a value's room (less than the label's: 120.0 stays at its size) */
#define KN_BW 52                                     /* the bar's width (was 44) */
#ifndef KN_SEP
#define KN_SEP 1                                     /* the thin lines between the cells */
#endif
/* a label too wide for the bold face, or two words that would run together: its shorter form, on the screen only (the
 * screen reader and the lists keep the parameter's own name) */
static const char *knob_short(const char *s)
{
    static const char *const SHORT[][2] = {
        {"KEYTRACK", "KEY TRK"}, {"NEW NOTE", "NEW PIT"}, {"NEW BEAT", "NEW RHY"}, {"OCT DOWN", "OCT DN"},
        {"LOOP START", "LOOP IN"}, {"MOD DECAY", "MOD DEC"}, {"BITS/RATE", "BIT RATE"}, {"HARDNESS", "HARD"},
        {"COUNT-IN", "COUNT"}, {"REC MODE", "MODE"}};              /* (REC held: three side by side, too tight) */
    for (uint32_t i = 0; i < sizeof SHORT / sizeof SHORT[0]; i++)
        if (s_eq(s, SHORT[i][0]))
            return SHORT[i][1];
    return s;
}
/* a knob's value too wide for the 15 px face (0.66, the user's call): its shorter form, on the screen only (the page's
 * text rows, the lists and the manual keep the full names). The first form that fits wins: a number's unit shortened
 * (12.5 kHz > 12.5k, 1011 ms > 1.01 s, 10.00 Hz > 10.0 Hz, 1:1+10c > +10c, 909 kick > 9 kick, 1/8D capped > 1/8D cap,
 * then 1/8D), each also with its letters 1 px closer; the value itself with its letters closer; then the table's words.
 * None fits: the value as it was (12 px) */
static const char *const VSHORT[][2] = {
    {"PSX room", "room"}, {"PSX studio S", "studio S"}, {"PSX studio M", "studio M"}, {"PSX studio L", "studio L"},
    {"PSX half echo", "half"}, {"PSX one echo", "one"}, {"PSX space echo", "space"}, {"PSX chaos echo", "chaos"},
    {"tambourine", "tamb"}, {"harmonic", "harm"}, {"saw sine", "saw sin"}, {"one-shot", "1-shot"}, {"ping-pong", "ping"},
    {"saw down", "saw dn"}, {"half-dim", "hdim"}, {"first note", "1st note"}, {"low pulse", "lo pulse"},
    {"low square", "lo square"}, {"shimmer", "shimmr"}};
static int vfits(const char *v, int trk)
{
    int w;
    loom_track = trk;
    w = text_w(&FONT_B, v);
    loom_track = 0;
    return w <= KN_V;
}
static const char *knob_vshort(const char *v, char *o, int *trk)
{
    char c[4][24];
    uint32_t n = 0, n1, len = s_len(v), i;
    *trk = 0;
    if (len >= sizeof c[0] - 2u)
        return v;
    for (i = 0; i < 4; i++)
        c[i][0] = 0;
    if (len > 4 && s_eq(v + len - 4, " kHz")) {      /* 12.5 kHz > 12.5k */
        for (i = 0; i < len - 4; i++)
            c[n][i] = v[i];
        c[n][i++] = 'k';
        c[n++][i] = 0;
    } else if (len > 3 && s_eq(v + len - 3, " ms") && len >= 7 && v[0] >= '1' && v[0] <= '9') {   /* 1011 ms > 1.01 s */
        uint32_t ms = 0, h;
        char *e = c[n];
        for (i = 0; v[i] >= '0' && v[i] <= '9'; i++)
            ms = ms * 10u + (uint32_t)(v[i] - '0');
        h = (ms + 5u) / 10u;                         /* (hundredths of a second) */
        e = num_i((int32_t)(h / 100u), e);
        *e++ = '.';
        *e++ = (char)('0' + h / 10u % 10u);
        if (h % 10u)
            *e++ = (char)('0' + h % 10u);
        s_cat(e, " s");
        n++;
    } else if (len > 3 && s_eq(v + len - 3, " Hz") && len >= 8 && v[2] == '.') {   /* 10.00 Hz > 10.0 Hz */
        for (i = 0; i < len - 4; i++)
            c[n][i] = v[i];
        s_cat(c[n++] + i, " Hz");
    } else if (v[0] == '1' && v[1] == ':' && v[2] == '1' && (v[3] == '+' || v[3] == '-')) {   /* 1:1+10c > +10c */
        s_cat(c[n++], v + 3);
    } else if (v[0] == '9' && v[1] == '0' && v[2] == '9' && v[3] == ' ') {   /* 909 kick > 9 kick */
        s_cat(s_cat(c[n++], "9 "), v + 4);
    } else if (len > 7 && s_eq(v + len - 7, " capped")) {   /* 1/16D capped > 1/16D cap, then 1/16D */
        for (i = 0; i < len - 7; i++)
            c[n][i] = v[i];
        s_cat(c[n] + i, " cap");
        n++;
        for (i = 0; i < len - 7; i++)
            c[n][i] = v[i];
        c[n++][i] = 0;
    }
    n1 = n;
    for (i = 0; i < n1; i++)                         /* (a number's unit shortened: before the letters closer) */
        for (int t = 0; t < 2; t++)
            if (vfits(c[i], t)) {
                for (uint32_t j = 0; j < sizeof c[0]; j++)
                    o[j] = c[i][j];
                *trk = t;
                return o;
            }
    if (vfits(v, 1)) {                               /* (a pixel or two over: the letters 1 px closer) */
        *trk = 1;
        return v;
    }
    for (i = 0; i < sizeof VSHORT / sizeof VSHORT[0]; i++)
        if (s_eq(v, VSHORT[i][0]))
            s_cat(c[n++], VSHORT[i][1]);
    for (i = 0; i < n; i++)
        for (int t = 0; t < 2; t++)
            if (vfits(c[i], t)) {
                for (uint32_t j = 0; j < sizeof c[0]; j++)
                    o[j] = c[i][j];
                *trk = t;
                return o;
            }
    return v;
}
static void knobs_paint(const knob_t *k, int now_touch)   /* the knob band (draw_knobs), one strip of it */
{
    uint32_t i;
    if (!(k[0].name || k[1].name || k[2].name || k[3].name))
        return;
    if (LARGE)
        cv_round(4, 0, 232, KNB_H - 2, 6, K_PANEL);
    for (i = 0; i < 4; i++) {
        int32_t x = (int32_t)i * 60, cx = LARGE ? 33 + (int32_t)i * 58 : x + 30;   /* (large: 58 apart in the panel) */
        int hot = now_touch && ui.touched == (int)i, lock = ui.lockpg && !s_eq(k[i].val, "-");
        uint16_t vc = hot ? K_SEL : lock ? K_REC : K_TEXT;
        char lb[24], sv[24];
        int vt = 0;
        if (i && !LARGE && KN_SEP)                   /* (large type: the gaps alone) */
            cv_rect(x, 6, 1, KNB_H - 12, K_LINE);
        if (!k[i].name)
            continue;
        if (LARGE) {
            knob_large(cx, &k[i], hot, vc);
            continue;
        }
        s_upper(lb, k[i].name, sizeof lb);           /* (the label in capitals) */
        {
            const char *s = knob_short(lb);
            int32_t nw = text_w(&FONT_B, s);
            if (nw > KN_LW && s_len(s) > 4) {        /* (capitals are wide: a few pixels over, the letters 1 px closer) */
                loom_track = 1;
                nw = text_w(&FONT_B, s);
                if (nw > KN_LW)
                    loom_track = 0;
            }
            if (nw > KN_LW)
                nw = KN_LW;
            text_fit(clampi(cx - nw / 2, 2, 238 - nw), KN_LBL, &FONT_B, s, KN_LW, hot ? K_TEXT : K_DIM);   /* (the
                                                      * outer cells: 2 px clear of the glass's edges) */
            loom_track = 0;
        }
        if (upper_only(k[i].val) && text_w(&FONT_M, k[i].val) <= KN_V)   /* (clear of the cell's sides) */
            text_c(cx, cap_y(KN_VAL, 28, &FONT_M), &FONT_M, k[i].val, vc);
        else if (text_w(&FONT_B, k[i].val) <= KN_V)
            text_c(cx, cap_y(KN_VAL, 28, &FONT_B), &FONT_B, k[i].val, vc);
        else if (knob_vshort(k[i].val, sv, &vt) != k[i].val || vt) {   /* (shorter, or the letters closer: 15 px) */
            const char *w = knob_vshort(k[i].val, sv, &vt);
            loom_track = vt;
            text_c(cx, cap_y(KN_VAL, 28, &FONT_B), &FONT_B, w, vc);
            loom_track = 0;
        }
        else if (text_w(&FONT_XS, k[i].val) <= KN_V)
            text_c(cx, cap_y(KN_VAL, 28, &FONT_XS), &FONT_XS, k[i].val, vc);
        else if (k[i].val[s_find_sp(k[i].val)]) {   /* two words: two lines ("ramp" / "down") */
            char a[24];
            const char *sp = k[i].val + s_find_sp(k[i].val);
            uint32_t n = (uint32_t)(sp - k[i].val) < sizeof a - 1u ? (uint32_t)(sp - k[i].val) : sizeof a - 1u;
            for (uint32_t j = 0; j < n; j++)
                a[j] = k[i].val[j];
            a[n] = 0;
            text_fit(cx - (text_w(&FONT_XS, a) < KN_W ? text_w(&FONT_XS, a) : KN_W) / 2, KN_VAL - 1, &FONT_XS, a, KN_W, vc);
            text_fit(cx - (text_w(&FONT_XS, sp + 1) < KN_W ? text_w(&FONT_XS, sp + 1) : KN_W) / 2, KN_VAL + 12, &FONT_XS, sp + 1,
                     KN_W, vc);
        } else
            text_fit(cx - KN_W / 2, cap_y(KN_VAL, 28, &FONT_XS), &FONT_XS, k[i].val, KN_W, vc);
        if (k[i].max > 0) {
            knob_bar(&k[i], cx - KN_BW / 2, KN_BW, KN_BAR, hot, 3);
            if (k[i].live >= 0) {                    /* a lock or a motion holds it now: where, a dot on the bar */
                int32_t lx = cx - KN_BW / 2 + (KN_BW - 6) * k[i].live / k[i].max;
                cv_round(lx - 1, KN_BAR - 3, 8, 10, 4, K_BG);
                cv_round(lx, KN_BAR - 2, 6, 8, 3, K_REC);
            }
            knob_tick(&k[i], cx - KN_BW / 2, KN_BW - 2, KN_BAR - 4, K_BG);   /* an LFO moves it: where it is now, a tick across the bar */
        }
    }
}
/* what is below the knobs' band, or below an open list (the hints were here: nothing now, drawn black so that nothing
 * a list left behind shows) */
static void draw_foot_blank(void)
{
    int32_t y0 = lst.open ? FOOT_Y : KNB_Y + KNB_H;
    if (y0 >= 240) {
        ui.sig[4] = 0;
        return;
    }
    if ((uint32_t)y0 == ui.sig[4])
        return;
    ui.sig[4] = (uint32_t)y0;
    cv_begin(240, 240 - y0, K_BG);
    cv_blit(0, (uint32_t)y0);
}
static void draw_knobs(void)
{
    knob_t k[4];
    uint32_t h = hash_u(2166136261u, ui.page | (uint32_t)ui.touched << 8), i;
    int now_touch = plat_ms() < ui.touch_until;
    page_knobs(k);
    for (i = 0; i < 4; i++) {
        h = hash_s(h, k[i].val);
        h = hash_s(h, k[i].name);
        h = hash_u(h, (uint32_t)k[i].num << 8 | (uint32_t)(k[i].name != 0) | (uint32_t)(k[i].live + 1) << 20);
        if (k[i].mod)
            h = hash_u(h, (uint32_t)k[i].mod);
    }
    h = hash_u(h, (uint32_t)now_touch | (uint32_t)ui.lockpg << 1);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    for (int32_t r0 = 0; r0 < KNB_H; r0 += CV_ROWS) {   /* (large type's band is taller than the canvas: in strips) */
        strip_begin(KNB_H, r0, K_BG);
        knobs_paint(k, now_touch);
        cv_blit(0, (uint32_t)(KNB_Y + r0));
    }
}

/* ------------------------------------------------- tag, footer --- */
static void track_crumb(char *t)
{
    int trk = sel_trk();
    char *e = s_cat(t, TRACK_NAME[trk]);
    if (!is_aux(trk)) {
        e = s_cat(e, " ");
        e = s_cat(e, EG_NAME[proj.trk[trk].par[TP_ENGINE] % NENGINE]);
    }
    if (is_seqt(trk)) {
        e = num_s((uint32_t)cur_pat(trk) + 1u, s_cat(e, ">P"));
        if (playing() && seq.pcue[trk] < NPATT && seq.pcue[trk] != cur_pat(trk))   /* cued: it comes at the bar */
            e = num_s((uint32_t)seq.pcue[trk] + 1u, s_cat(e, ">next P"));
    }
    (void)e;
}
static void page_tag(char *t)
{
    char *e;
    *t = 0;
    if (ui.page == P_MOD) {                          /* MOD>P2>S3>T2 cutoff (a step held: >step 5) */
        int l = mod_lane_now();
        e = num_s((uint32_t)mod_pat_now() + 1u, s_cat(t, "MOD>P"));
        if (ui.held)
            e = num_s((uint32_t)step_shown(ui.held_first) + 1u, s_cat(e, ">step "));
        if (l >= 0)
            mod_tgt_name(lane_mod_tgt(&pats.lane[l]), pats.lane[l].param, s_cat(e, ">"));
        return;
    }
    switch (ui.page) {
    case P_ARRANGE:
        s_cat(t, "home");
        break;
    case P_SONG:
        num_s((uint32_t)ui.song_bar + 1u, s_cat(t, "song>bar "));
        break;
    case P_STEPS: case P_BAR:
        track_crumb(t);
        if (ui.lockpg) {
            int lp = ui.lockpg - 1;
            e = num_s((uint32_t)step_shown(ui.held_first) + 1u, s_cat(t + s_len(t), ">step "));
            if (is_drum(sel_trk()) && (lp == P_ENGINE || lp == P_SUB || lp == P_PLAY || lp == P_PLAY2 || lp == P_ENV ||
                                       lp == P_FILTER || lp == P_SENDS))
                e = s_cat(s_cat(e, ">"), DL_SOUND_NAME[ui.dsound % DL_NSOUND]);   /* the key the locks reach (its
                                                      * sends too: on a step with two sounds, PRESETS picks) */
            s_cat(s_cat(e, ">"), page_name_of(lp, sel_trk()));
        } else if (ui.held & (ui.held - 1u))     /* several held: how many (the knobs show the first's values) */
            s_cat(num_s((uint32_t)__builtin_popcount(ui.held), s_cat(t + s_len(t), ">")), " steps");
        else if (ui.held) {
            e = num_s((uint32_t)step_shown(ui.held_first) + 1u, s_cat(t + s_len(t), ">step "));
            if (hit_edits(sel_trk(), step_shown(ui.held_first)))   /* a kit: the sound its knobs reach */
                s_cat(s_cat(e, ">"), DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
        }
        break;
    case P_ENGINE: case P_PLAY: case P_PLAY2: case P_SUB: case P_OSC2: case P_KMOD: case P_ENV: case P_FILTER: case P_ENV2:
    case P_KITF: case P_MENV1: case P_MENV2: case P_LFO: case P_LFO2:
        track_crumb(t);
        if (is_drum(sel_trk()))                      /* the key the knobs edit (the kit's own pages: the whole kit) */
            s_cat(s_cat(t + s_len(t), ">"), ui.page == P_ENV2 || ui.page == P_KITF ? "all sounds"
                                             : DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
        break;
    case P_SENDS:
        e = s_cat(s_cat(t, TRACK_NAME[inst_trk()]), ">sends");
        if (is_drum(inst_trk()))                     /* a kit's sends are its keys': the one shown */
            s_cat(s_cat(e, ">"), DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
        break;
    case P_CHARACTER: case P_INSERT: case P_FX1: case P_FX2: case P_MASTER2: {   /* T2>drive, FX II>reverb>hall */
        uint8_t mp[NTP];
        int st, q;
        const uint8_t *par = slot_vals(ui.page, mp, &st, &q);
        const int ef = par[TP_SLOT[q][SL_EF]] % NEF;
        e = s_cat(s_cat(s_cat(t, st < 0 ? "master" : TRACK_NAME[st]), ">"), EFX[ef].name);
        if (ef == EF_REVERB)
            s_cat(s_cat(e, ">"), RV_NAME[par[TP_SLOT[q][SL_X1]] % NRV]);
        break;
    }
    case P_MASTER: case P_MFILT: case P_MASTER3: case P_GLFO: case P_SETUP: case P_STATUS:
        s_cat(t, "all tracks");
        break;
    default:
        track_crumb(t);
        break;
    }
}
static void steps_head(int trk, char *nm, char *t);
/* normal type's divider line over the knobs: where (x, width; y in the tag band), how thick, the gap between segments */
#define KT_X 8
#define KT_W 224
#define KT_Y 4
#define KT_H 4
#define KT_GAP 3
#define KT_R 1
static void draw_tag(void)
{
    char t[80], *v = t;
    int g = page_group(ui.page), n = group_n(g), d = grp_index(ui.page);
    int32_t r = 232, x, w;
    uint32_t h;
    int big = LARGE, st = big && steps_page(ui.page) && is_seqt(sel_trk());
    char nm[NAME_LEN + 2], hd[48];
    int nb = 0, pb = -1;
    page_tag(t);
    h = hash_s(hash_u(2166136261u, ui.page | (uint32_t)n << 8 | (uint32_t)big << 7), t);
    if (st) {                                        /* large type, Steps: the sound and the bars here */
        const tpat_t *tp = tpat(sel_trk());
        steps_head(sel_trk(), nm, hd);
        nb = (tp_len(tp) + 15) / 16;
        pb = playing() ? eng_step[sel_trk()] / 16 : -1;
        h = hash_s(hash_s(hash_u(h, (uint32_t)nb | (uint32_t)(pb + 1) << 8 | (uint32_t)ui.bar << 16), nm), hd);
    }
    if (h == ui.sig[3])
        return;
    ui.sig[3] = h;
    if (TAG_Y > MAIN_Y + MAIN_H) {                   /* (normal type: the free band between the page and the tag, 22 px; a
                                                      * list that came over it leaves nothing behind) */
        cv_begin(240, TAG_Y - (MAIN_Y + MAIN_H), K_BG);
        cv_blit(0, (uint32_t)(MAIN_Y + MAIN_H));
    }
    cv_begin(240, TAG_H, K_BG);
    if (!big) {                                      /* normal type (2026-12-07): no text, one line across the screen, KT_H
                                                      * thick, in a segment for each page of the group (the dots' place and
                                                      * colours: this page bright, the others grey); a lone page: grey */
        const int32_t sw = (KT_W - KT_GAP * (n - 1)) / n;
        const int32_t x0 = KT_X + (KT_W - (sw * n + KT_GAP * (n - 1))) / 2;
        for (int i = 0; i < n; i++)
            cv_round(x0 + i * (sw + KT_GAP), KT_Y, sw, KT_H, KT_R, n > 1 && i == d ? K_TEXT : K_LINE);
        cv_blit(0, TAG_Y);
        return;
    }
    if (n > 1) {
        r -= n * 9 - 3;
        for (int i = 0; i < n; i++)
            cv_round(r + i * 9, big ? 9 : 3, 6, 6, 3, i == d ? K_TEXT : K_LINE);
        r -= 8;
    }
    if (st) {
        const int g = ui.bar / NBAR * NBAR;          /* (the four bars of the group shown: 1-4, 5-8 ..) */
        for (int b = g + NBAR - 1; b >= g; b--) {    /* the bars, right to left before the dots */
            uint16_t c = b < nb ? K_DIM : K_LINE, f = b == pb ? K_NOW : c;
            char q[4];
            r -= 20;
            cv_round(r, 2, 18, 20, 4, f);
            if (b == ui.bar)
                cv_frame(r, 2, 18, 20, 4, K_SEL, f);
            num_s((uint32_t)b + 1u, q);
            text_c(r + 9, cap_y(2, 20, &FONT_XS), &FONT_XS, q, b == ui.bar || b == pb ? K_BG : K_TEXT);
        }
        x = 8;
        if (nm[0])
            x = text_fit(x, cap_y(0, TAG_H, &FONT_S), &FONT_S, nm, 80, K_TEXT) + 8;
        if (hd[0])
            text_fit(x, cap_y(0, TAG_H, &FONT_S), &FONT_S, hd, r - 6 - x, K_DIM);
        cv_blit(0, TAG_Y);
        return;
    }
    while ((w = segs_w(&FONT_XS, v)) > r - 16 && *v) {
        char *c = v;
        while (*c && *c != '>')
            c++;
        if (*c)
            v = c + 1;
        else
            v[s_len(v) - 1] = 0;
    }
    x = r - w;
    segs(x, big ? 1 : -2, &FONT_XS, v, K_TEXT);
    if (x - 16 >= 24)
        cv_rect(8, big ? 12 : 6, x - 16, 1, K_LINE);
    cv_blit(0, TAG_Y);
}

/* ------------------------------------------------------------- lists --- */
static void list_add(const char *name, const char *val, int kind, int id)
{
    if (lst.n >= LIST_ROWS)
        return;
    lst.row[lst.n].name = name;
    lst.row[lst.n].val[0] = 0;
    if (val)
        for (int i = 0; i < 23 && val[i]; i++)
            lst.row[lst.n].val[i] = val[i], lst.row[lst.n].val[i + 1] = 0;
    lst.row[lst.n].kind = (uint8_t)kind;
    lst.row[lst.n].id = (uint8_t)id;
    lst.n++;
}
/* the kits (a kit track's SELECT list): the factory kits (Loom, then tools/gen_kits.py's), then the
 * user's (project.c user_kit_name) */
#include "kits.h"
#define NFKITS (1 + NGKITS)
#define NKITS (NFKITS + NUSER_KITS)
static const char *kit_name(int k) { return k == 0 ? "Loom" : GKIT_NAME[k - 1]; }
static void kit_label(int k, char *t)              /* "Loom", "K2 deep", "K3 (empty)" */
{
    if (k < NFKITS) {
        s_cat(t, kit_name(k));
        return;
    }
    k -= NFKITS;
    t = num_s((uint32_t)k + 1u, s_cat(t, "K"));
    if (user_kit_name[k][0])
        s_cat(s_cat(t, " "), user_kit_name[k]);
    else
        s_cat(t, " (empty)");
}
static void list_midi_ch(int trk)                  /* the track's MIDI channel: its notes and CCs out, and in */
{
    static char v[4];
    num_s((uint32_t)tp_midi_ch(proj.trk[trk].par, trk) + 1u, v);
    list_add(ACTION_NAME[A_MIDI_CH], v, LK_PICK, A_MIDI_CH);
}
static void list_midi_out(int trk)                 /* the track's notes out, on its channel (with Setup's NOTES) */
{
    list_add(ACTION_NAME[A_MIDI_OUT], proj.trk[trk].par[TP_CHAN] & 1u ? "on" : "off", LK_PICK, A_MIDI_OUT);
    list_midi_ch(trk);
}
static void list_clip_step(void)                   /* a held step's list, after its notes: copy it, paste a step, its
                                                    * locks cleared */
{
    list_add(ACTION_NAME[A_COPY_STEP], 0, LK_ACTION, A_COPY_STEP);
    if (clip_ok && clip_kind == CK_STEP) {
        list_add(ACTION_NAME[A_PASTE_STEP], 0, LK_ACTION, A_PASTE_STEP);
        list_add(ACTION_NAME[A_PASTE_LOCKS], 0, LK_ACTION, A_PASTE_LOCKS);
    }
    list_add(ACTION_NAME[A_CLEAR_STEP_LOCKS], 0, LK_ACTION, A_CLEAR_STEP_LOCKS);
}
/* the Bluetooth lists (GLO's AUDIO DEVICE and MIDI DEVICE, SEL): a first line that says what to do, then the
 * devices (audio: the remembered ones first), each labelled */
static char bt_note[32];
static void list_note(const char *t)
{
    bt_note[0] = 0;
    s_cat(bt_note, t);
    list_add(bt_note, 0, LK_NOTE, 0);
}
static void list_bt_audio(void)
{
    int st = BTA(state)(), n = 0, i, k, look = st == PLAT_BTA_SCANNING;
    list_note("");
    for (i = 0; n < BT_ROWS && BTA(known)(i, bt_nm[n]); i++, n++) {
        bt_ix[n] = (uint8_t)(0x80 | i);
        list_add(bt_nm[n], i == bt.cur && st != PLAT_BTA_OFF && st != PLAT_BTA_SCANNING && st != PLAT_BTA_NONE &&
                           st != PLAT_BTA_FOUND ? bt_state_word(st) : "paired", LK_ACTION, A_BT_DEV);
    }
    k = n;
    for (i = 0; n < BT_ROWS && BTA(found)(i, bt_nm[n]); i++) {
        int seen = 0;
        for (int j = 0; j < k; j++)                  /* (a remembered one found again: its row already) */
            seen |= s_eq(bt_nm[j], bt_nm[n]);
        if (seen)
            continue;
        bt_ix[n] = (uint8_t)i;
        list_add(bt_nm[n++], "new", LK_ACTION, A_BT_DEV);
    }
    s_cat(bt_note, look ? (n ? "choose one and press SEL" : "looking for devices...")
                        : n ? "choose one and press SEL" : "none found. Turn on pairing");
    list_add(ACTION_NAME[A_BT_LOOK], look ? "looking" : "", LK_ACTION, A_BT_LOOK);
    if (k) {
        char nm[17];
        if (ui.pick_bt >= k)
            ui.pick_bt = 0;
        BTA(known)(ui.pick_bt, nm);
        list_add(ACTION_NAME[A_BT_FORGET], nm, LK_PICK, A_BT_FORGET);
    }
}
static void list_bt_dev(void)
{
    int n;
    if (btdev_busy()) {
        list_note(btdev_ready() ? "Press SEL to disconnect" : "connecting...");
        list_add(ACTION_NAME[A_BT_DISCONNECT], btdev_name(), LK_ACTION, A_BT_DISCONNECT);
        return;
    }
    list_note("");
    for (n = 0; n < BT_ROWS && btdev_found(n, bt_nm[n], 0); n++)
        list_add(bt_nm[n], "found", LK_ACTION, A_BT_DEV);
    s_cat(bt_note, n ? "choose one and press SEL" : plat_ms() - bt.t0 < 8000u ? "looking for MIDI devices..."
                                                     : "none found yet. Is it on?");
}
/* the first empty pattern of a track (its steps all empty), not the one shown; -1 none */
static int pat_first_empty(int trk)
{
    for (int p = 0; p < NPATT; p++) {
        int empty = p != cur_pat(trk);
        for (int i = 0; i < NSTEP && empty; i++)
            empty = step_empty(pat_st(&pats, &pats.pat[trk][p], i));
        if (empty)
            return p;
    }
    return -1;
}
static void list_head(const char *t) { list_add(t, 0, LK_HEAD, 0); }
static void list_page_knobs(int p, uint32_t mask)  /* page P's knobs (bit i: knob i) not listed yet */
{
    knob_t k[4];
    uint8_t keep = ui.page;
    ui.page = (uint8_t)p;
    page_knobs(k);
    ui.page = keep;
    for (int i = 0; i < 4; i++) {
        int seen = 0;
        if (!(mask >> i & 1u) || !k[i].name)
            continue;
        for (int j = 0; j < lst.n; j++)          /* (a knob twice on a page, or on Steps and Bar; on two
                                                  * pages of one name, two things: the filter envelope's attack) */
            seen |= lst.row[j].kind == LK_KNOB && ((lst.row[j].id >> 2) == p || (steps_page(lst.row[j].id >> 2) &&
                    steps_page(p))) && s_eq(lst.row[j].name, k[i].name) && s_eq(lst.row[j].val, k[i].val);
        if (!seen)
            list_add(k[i].name, k[i].val, LK_KNOB, p << 2 | i);
    }
}
static void list_page_section(int p)              /* a page's knobs under its name (none new: no name) */
{
    int n = lst.n;
    list_head(page_name_of(p, sel_trk()));
    list_page_knobs(p, 15u);
    if (lst.n == n + 1)
        lst.n = (uint8_t)n;
}
static void list_slot_row(const uint8_t *par, int pr, char *nm, char *vt, int act);
static const uint8_t ME_ROW[3] = {ME_TGT, ME_S, ME_LOOP};   /* a mod envelope's SEL rows (A_ME_TGT1 ..: three each) */
static void list_menv(int e)                     /* mod envelope e's rows: TARGET, SUSTAIN, LOOP */
{
    static char nm[2][3][12], vt[2][3][16];
    for (int r = 0; r < 3; r++)
        list_slot_row(proj.trk[sel_trk()].par, TP_ME(e, ME_ROW[r]), nm[e][r], vt[e][r], A_ME_TGT1 + e * 3 + r);
}
/* the MOD page's list (Lanes): the lane picked's SHAPE, CLEAR LANE and REMOVE LANE (under its name), then the pattern's
 * SCALE. Picking a lane, its target and adding one are the page's own (KNOB 1; SEQ held on a sound page) */
static void list_mod(void)
{
    static char th[40];
    const int l = mod_lane_now();
    if (l >= 0) {                                    /* "this lane: 2, T2 cutoff" (the heads' face has no middle dot) */
        const lane_t *L = &pats.lane[l];
        th[0] = 0;
        mod_tgt_name(lane_mod_tgt(L), L->param,
                     s_cat(num_s((uint32_t)ui.mod_lane % NMODL + 1u, s_cat(th, "lane ")), ", "));
        list_head(th);
        list_add(ACTION_NAME[A_MOD_KIND], LANE_SHAPE_NAME[lane_shape(L)], LK_PICK, A_MOD_KIND);
        list_add(ACTION_NAME[A_MOD_CLEAR], 0, LK_ACTION, A_MOD_CLEAR);
        list_add(ACTION_NAME[A_MOD_REMOVE], 0, LK_ACTION, A_MOD_REMOVE);
    }
    list_head("pattern");
    list_add(ACTION_NAME[A_SCALE], TS_NAME[pats.mod[mod_pat_now()].scale % NTS], LK_PICK, A_SCALE);
}
/* Steps: the pattern's actions, then DELETE BAR. A bar's or the pattern's notes are cleared, copied, turned and
 * moved on the grid (HOME tapped twice or three times selects them; NOTES and FUNC) */
static void list_steps(int trk)
{
    static char empty_t[16], bar_t[8];
    int to = pat_first_empty(trk), paste = clip_ok && clip_kind != CK_STEP;   /* (a step pastes onto steps held) */
    list_head("pattern");
    if (to >= 0)
        num_s((uint32_t)to + 1u, s_cat(empty_t, "P"));
    else
        s_cat(empty_t, "all full");
    list_add(ACTION_NAME[A_COPY_EMPTY], empty_t, LK_ACTION, A_COPY_EMPTY);
    list_add(ACTION_NAME[A_COPY_PAT], 0, LK_ACTION, A_COPY_PAT);
    if (paste && clip_kind == CK_PAT)
        list_add(ACTION_NAME[A_PASTE], ui.pick_paste & 1u ? "locks only" : "pattern", LK_PICK, A_PASTE);
    list_add(ACTION_NAME[A_DOUBLE], 0, LK_ACTION, A_DOUBLE);
    num_s((uint32_t)ui.bar + 1u, s_cat(bar_t, "bar "));
    list_add(ACTION_NAME[A_DEL_BAR], bar_t, LK_ACTION, A_DEL_BAR);   /* (the bar shown, named on the row) */
}
/* the project's tempo (the song's list and Setup's) */
static void list_tempo(void)
{
    static char tt[16];
    const char tenth[2] = {(char)('0' + proj.tempo_x10 % 10u), 0};
    s_cat(s_cat(s_cat(num_i((int32_t)(proj.tempo_x10 / 10u), tt), "."), tenth), " BPM");
    list_add(ACTION_NAME[A_TEMPO], tt, LK_PICK, A_TEMPO);
}
/* HOME and the song screen: the song's own (there), then ALL NOTES OFF, and on HOME RANDOMIZE SOUNDS first
 * (the projects moved to GLO's list) */
static void list_home(int keep)
{
    if (keep == P_SONG) {
        const song_t *sg = &pats.song;
        list_head("song");
        list_add(ACTION_NAME[A_AT_END], sg->flags & SG_STOP ? "stop" : "loop", LK_PICK, A_AT_END);
        list_tempo();
        list_add(ACTION_NAME[A_GROOVE_TYPE], GR_NAME[proj.groove % NGROOVE], LK_PICK, A_GROOVE_TYPE);
        static char amt_t[8];
        num_i(proj.groove_amt, amt_t);
        list_add(ACTION_NAME[A_GROOVE_AMT], amt_t, LK_PICK, A_GROOVE_AMT);
    }
    list_head("other");
    if (keep != P_SONG)
        list_add(ACTION_NAME[A_RANDOM_SOUNDS], 0, LK_ACTION, A_RANDOM_SOUNDS);
    list_add(ACTION_NAME[A_PANIC], 0, LK_ACTION, A_PANIC);
}
/* EDIT: the sound's actions (EDIT only: the other buttons' lists are their knobs) */
static void list_sound(int trk)
{
    static char slot_t[24], kit_t[24], nm[NTRK][16], from_t[24], key_t[24];
    int sc = snd_clip ? snd_clip - 1 : -1, paste = sc >= 0 && sc != trk && sc < NTRK && is_drum(sc) == is_drum(trk);
    (void)nm;
    if (is_drum(trk)) {                     /* the key's play mode, then the kit's */
        list_head("key");
        list_add(ACTION_NAME[A_PLAYMODE], PM_NAME[proj.trk[trk].par[TP_DRUM(ui.dsound % DL_NSOUND, DP_MODE)] % NPM],
                 LK_PICK, A_PLAYMODE);
        list_add(ACTION_NAME[A_COPY_KEY], DL_SOUND_NAME[ui.dsound % DL_NSOUND], LK_ACTION, A_COPY_KEY);
        if (key_clip && key_clip - 1 < NTRK && is_drum(key_clip - 1) &&
            (key_clip - 1 != trk || key_clip_k != ui.dsound % DL_NSOUND)) {
            char *e = s_cat(key_t, "from ");
            if (key_clip - 1 != trk)
                e = s_cat(num_s((uint32_t)key_clip, s_cat(e, "T")), " ");
            s_cat(e, DL_SOUND_NAME[key_clip_k % DL_NSOUND]);
            list_add(ACTION_NAME[A_PASTE_KEY], key_t, LK_ACTION, A_PASTE_KEY);
        }
        list_head("kit");
        kit_label(ui.pick_kit % NKITS, kit_t);
        list_add(ACTION_NAME[A_KIT], kit_t, LK_PICK, A_KIT);
        kit_label(NFKITS + ui.pick_kslot % NUSER_KITS, slot_t);
        list_add(ACTION_NAME[A_SAVE_KIT], slot_t, LK_PICK, A_SAVE_KIT);
        list_add(ACTION_NAME[A_SCRAMBLE], 0, LK_ACTION, A_SCRAMBLE);
        list_add(ACTION_NAME[A_COPY_SOUND], 0, LK_ACTION, A_COPY_SOUND);
        if (paste) {
            num_s((uint32_t)sc + 1u, s_cat(from_t, "from T"));
            list_add(ACTION_NAME[A_PASTE_SOUND], from_t, LK_ACTION, A_PASTE_SOUND);
        }
        list_add(ACTION_NAME[A_ENGINE], EG_NAME[ui.pick_engine % NENGINE], LK_PICK, A_ENGINE);
        list_midi_out(trk);
    } else if (!is_aux(trk)) {
        list_head("sound");
        if (NPRESETS > 0)
            list_add(ACTION_NAME[A_PRESET], PRESETS[ui.pick_preset % NPRESETS].name, LK_PICK, A_PRESET);
        list_add(ACTION_NAME[A_ENGINE], EG_NAME[ui.pick_engine % NENGINE], LK_PICK, A_ENGINE);
        list_add(ACTION_NAME[A_SCRAMBLE], 0, LK_ACTION, A_SCRAMBLE);
        num_s((uint32_t)ui.pick_slot % NUSER_PRESETS + 1u, s_cat(slot_t, "U"));
        list_add(ACTION_NAME[A_SAVE_PRESET], slot_t, LK_PICK, A_SAVE_PRESET);
        list_add(ACTION_NAME[A_INIT], 0, LK_ACTION, A_INIT);
        list_add(ACTION_NAME[A_COPY_SOUND], 0, LK_ACTION, A_COPY_SOUND);
        if (paste) {
            num_s((uint32_t)sc + 1u, s_cat(from_t, "from T"));
            list_add(ACTION_NAME[A_PASTE_SOUND], from_t, LK_ACTION, A_PASTE_SOUND);
        }
        if (is_midi(trk)) {                          /* its knobs' CCs (its notes always go out: no MIDI OUT) */
            list_head("MIDI");
            list_midi_ch(trk);
            for (int k = 0; k < 8; k++) {
                static char v[8][4];
                num_s(proj.trk[trk].par[midi_cc_par(k)] % NMIDI_CC, v[k]);
                list_add(MIDI_CC_ROW[k], v[k], LK_PICK, A_MIDI_CC);
            }
        } else
            list_midi_out(trk);
    }
}
/* a slot's value pr past its page's knobs (a track's values par; none: "-"), its name in capitals: its list row */
static void list_slot_row(const uint8_t *par, int pr, char *nm, char *vt, int act)
{
    const tp_info_t *in = tp_info_par(pr, par);
    char num[16], unit[6];
    if (in->name[0] == '-')
        return;
    for (int c = 0; c < 11 && in->name[c]; c++)
        nm[c] = (char)(in->name[c] >= 'a' && in->name[c] <= 'z' ? in->name[c] - 32 : in->name[c]), nm[c + 1] = 0;
    tp_text_par(pr, par[pr], par, num, unit);
    vt[0] = 0;
    s_cat(unit[0] ? s_cat(s_cat(vt, num), unit[0] == '%' ? "" : " ") : s_cat(vt, num), unit);
    list_add(nm, vt, LK_PICK, act);
}
/* effect ef (the reverb in mode md) would find its memory in a slot page's slot, its own counted free (engine_fits:
 * PRESETS and the list offer only these) */
static int slot_fits(int pg, int ef, int md)
{
    int st, q = slot_page(pg, &st);
    const int send = st < 0 ? 2 : is_fx(st);
    if (ef == EF_DELAY)                          /* (a delay: what its default time needs at the tempo now) */
        return engine_fits(st, q, efx_delay_blocks(EFX[EF_DELAY].def[0], EFX[EF_DELAY].xdef[0], seq_tempo(&seq), 0, send));
    return engine_fits(st, q, efx_need(ef, md, send));
}
/* a slot page's list: the catalog in its groups (the one in use marked; "no memory", dimmed and refused, beside what
 * would find none where the slot is: slot_fits), the effect's extras, a send's filter and FX I's feed into FX II */
static void list_slot(int pg)
{
    static char nm[4][12], vt[4][16];
    uint8_t mp[NTP];
    int st, q, g = EFG_NONE;
    const uint8_t *par = slot_vals(pg, mp, &st, &q);
    const int cur = par[TP_SLOT[q][SL_EF]] % NEF;
    for (int ef = 0; ef < NEF; ef++) {
        if (EFX[ef].group != g)
            list_head(EFG_NAME[g = EFX[ef].group]);
        list_add(EFX[ef].name, ef == cur ? "in use" : slot_fits(pg, ef, EFX[ef].xdef[0]) ? 0 : "no memory", LK_ACTION,
                 A_EFFECT);
    }
    if (PAGE_BTN[page_group(ui.page)].btn == B_GLO)   /* (GLO's: the extras on its second knobs, a send's own on
                                                      * SEND1 and SEND2) */
        return;
    if (efx_knob_name(cur, 3))
        list_head("more knobs");
    for (int r = 0; r < 4; r++)
        list_slot_row(par, TP_SLOT[q][SL_X1 + r], nm[r], vt[r], A_SLOT_X1 + r);
}
/* GLO's Setup and Debug: the FM-1's own settings, Bluetooth first */
static void list_setup(void)
{
    static char bmid_t[24], baud_t[24];
    list_add("VERSION " APP_VERSION, 0, LK_NOTE, 0);   /* (first, seen on opening: large type has no room for it on
                                                      * the page) */
    if (SETUP_BT_USB || host_setup_full) {      /* (left off: not used, above) */
        list_head("Bluetooth");
        list_add(ACTION_NAME[A_BT_MIDI], bt.midi ? "on" : "off", LK_PICK, A_BT_MIDI);   /* (two pairs: on / off, then
                                                                                      * where devices are chosen) */
        bt_dev_text(bmid_t, "choose", "BT MIDI off");
        list_add(ACTION_NAME[A_BT_DEVICE], bmid_t, LK_ACTION, A_BT_DEVICE);
        list_add(ACTION_NAME[A_BT_AUDIO], bt.want ? "on" : "off", LK_PICK, A_BT_AUDIO);
        bt_adev_text(baud_t);
        list_add(ACTION_NAME[A_BT_ADEV], baud_t, LK_ACTION, A_BT_ADEV);
        list_head("USB and MIDI");
        list_add(ACTION_NAME[A_USB_AUDIO], USBA_NAME[proj.usb_full < 3u ? proj.usb_full : 0u], LK_PICK, A_USB_AUDIO);
#if FM1B_USB_HOST
        list_add(ACTION_NAME[A_USB_HOST], plat_usb_host_state() ? "MIDI host" : "computer", LK_PICK, A_USB_HOST);
#endif
        list_add(ACTION_NAME[A_CLOCK], CLOCK_NAME[CLOCK_POS[proj.clock % SEQ_NCLK]], LK_PICK, A_CLOCK);
        list_add(ACTION_NAME[A_NOTES], ONOFF[proj.send_notes != 0], LK_PICK, A_NOTES);
        list_add(ACTION_NAME[A_CC_IN], proj.rsv[3] & CC_IN_ENDLESS ? "relative" : "absolute", LK_PICK, A_CC_IN);
        list_add(ACTION_NAME[A_CC_OUT], proj.rsv[2] & CC_OUT_OFF ? "off" : "on", LK_PICK, A_CC_OUT);
    }
    list_head("LOOM-8");
    list_add(ACTION_NAME[A_LIGHTS], LIGHTS_NAME[proj.lights % 3], LK_PICK, A_LIGHTS);
    list_add(ACTION_NAME[A_THEME], THEME_OF_PROJ()->name, LK_PICK, A_THEME);
    list_add(ACTION_NAME[A_AUTOSAVE], proj.rsv[2] & AUTOSAVE_OFF ? "off" : "on", LK_PICK, A_AUTOSAVE);
    list_add(ACTION_NAME[A_MOD_VIEW], proj.rsv[3] & MOD_VIEW_OFF ? "off" : "on", LK_PICK, A_MOD_VIEW);
    {                                                /* the CPU's clock from the next start (project.c app_cpu_396): as
                                                      * chosen, "(restart)" while this start runs at the other */
        static const char *const CPU_TEXT[4] = {"360 MHz", "396 MHz", "360 MHz (restart)", "396 MHz (restart)"};
        const int want = (proj.rsv[3] & CPU_396) != 0;
        list_add(ACTION_NAME[A_CPU], CPU_TEXT[want | (want != plat_cpu_396()) << 1], LK_PICK, A_CPU);
    }
    list_page_knobs(P_STATUS, 15u);
    list_add(ACTION_NAME[A_PANIC], 0, LK_ACTION, A_PANIC);
    list_add(ACTION_NAME[A_CONTROL], ctrl_xy() ? "X-Y" : "Y-X", LK_PICK, A_CONTROL);   /* (last: SELECT and ALGORITHM swapped) */
}
static int list_is_setup(int p) { return p == P_SETUP || p == P_STATUS; }
static void list_build(void)
{
    int keep = ui.page, g = page_group(keep), trk = sel_trk(), b = PAGE_BTN[g].btn, knobs = 1, heads, i, j;
    static char rm[NDRUM][16], keep_t[12];
    lst.n = 0;
    if (lst.bt) {
        if (lst.bt == 1)
            list_bt_audio();
        else
            list_bt_dev();
        if (lst.sel >= lst.n)
            lst.sel = (uint8_t)(lst.n ? lst.n - 1 : 0);
        if (lst.row[lst.sel].kind == LK_NOTE && lst.n > 1)
            lst.sel = 1;                             /* (the note is never picked) */
        return;
    }
    if (steps_page(keep) && ui.held && is_seqt(trk)) {   /* a step held + SEL: its notes, to remove */
        const step_t *st = pat_st(&pats, tpat(trk), step_shown(ui.held_first));
        if (is_drum(trk)) {                           /* each sound on the step, by key */
            for (int i = 1, r = 0; i <= NDRUM; i++)
                if (kit_has(st, i)) {
                    s_cat(s_cat(rm[r], "REMOVE "), DL_SOUND_NAME[i - 1]);
                    list_add(rm[r++], 0, LK_ACTION, A_REMOVE_NOTE);
                }
            list_clip_step();
            return;
        }
        for (int i = 0; i < SN && st->note[i]; i++) {
            char *e = s_cat(rm[i], "REMOVE ");
            if (is_drum(trk))
                s_cat(e, DL_SOUND_NAME[(st->note[i] - 1) % DL_NSOUND]);
            else if (pl_type(trk) == PL_RAND)
                s_cat(e, "slot");
            else
                note_name(st->note[i], e);
            list_add(rm[i], 0, LK_ACTION, A_REMOVE_NOTE);
        }
        list_clip_step();
        return;
    }
    if (keep == P_MOD) {
        list_mod();
        knobs = 0;
    } else if (steps_page(keep)) {
        if (is_seqt(trk))
            list_steps(trk);
    } else if (keep == P_ARRANGE || keep == P_SONG) {
        list_home(keep);
        knobs = 0;
    } else if (slot_pg(keep) >= 0 || (b == B_EDIT && is_fx(trk))) {
        list_slot(slot_pg(keep) >= 0 ? keep : fx_pg(trk));
        knobs = 0;
    } else if (b == B_ENV && !is_aux(trk)) {
        int fq = ftype_param(trk, keep);
        const tp_info_t *fi = tp_info_par(fq, proj.trk[trk].par);
        if (is_drum(trk)) {                          /* the key's filter and the kit's bus (on: dynamic, or off), on
                                                      * all four pages */
            fq = TP_DRUM(ui.dsound % DL_NSOUND, DP_FTYPE);
            fi = tp_info_par(fq, proj.trk[trk].par);
            list_add("SOUND FILTER", fi->names[proj.trk[trk].par[fq] % (fi->hi + 1u)], LK_PICK, A_FTYPE);
            list_add(ACTION_NAME[A_KIT_FILTER], proj.trk[trk].par[TP_FTYPE] == FT_DYNAMIC ? "on" : "off", LK_PICK,
                     A_KIT_FILTER);
        } else
            list_add(ACTION_NAME[A_FTYPE], fi->names[proj.trk[trk].par[fq] % (fi->hi + 1u)], LK_PICK, A_FTYPE);
    } else if (sl_page()) {
        sl_t v;
        char at[12], from[4];
        s_cat(at, "-");
        if (sl_now(&v))
            num_s((uint32_t)v.k + 1u, s_cat(at, "slice "));
        num_s(4u << ui.sl_start, from);
        list_add(ACTION_NAME[A_SL_ADD], at, LK_ACTION, A_SL_ADD);
        list_add(ACTION_NAME[A_SL_REMOVE], at, LK_ACTION, A_SL_REMOVE);
        list_add(ACTION_NAME[A_SL_START], from, LK_PICK, A_SL_START);
        list_add(ACTION_NAME[A_SL_SAMPLE], 0, LK_ACTION, A_SL_SAMPLE);
        knobs = 0;
    } else if (b == B_EDIT) {
        list_sound(trk);
    } else if (b == B_GLO) {                         /* (FX1, FX2 and Master FX above: their effects) Setup's (and
                                                      * Debug's) the projects and settings; the others have none: their
                                                      * all is on knobs (2026-12-14, 12-15) */
        if (list_is_setup(keep)) {
            list_setup();
        }
        knobs = 0;
    }
    if (knobs) {                                     /* the button's knobs, page by page (FX: the page's own) */
        if (b == B_FX) {
            if (keep == P_SENDS) {                   /* (the two effects the sends feed: their pages, GLO's) */
                list_add(ACTION_NAME[A_GO_FX1], fx_label(AUX_FX1), LK_ACTION, A_GO_FX1);
                list_add(ACTION_NAME[A_GO_FX2], fx_label(AUX_FX2), LK_ACTION, A_GO_FX2);
            }
            list_page_section(keep);
        }
        else if (steps_page(keep)) {                 /* the editor's knobs, then QUANT, GATE, SHAPE (P_BAR's) */
            list_page_knobs(P_STEPS, roll_page() ? 3u : 15u);   /* (not MOVE) */
            list_page_knobs(P_BAR, 15u);
            if (roll_page())                         /* (the piano roll: its steps' length, no knob; never the first row,
                                                      * where a turn after SEL doubled a pattern's speed, 2026-12-09) */
                list_add(ACTION_NAME[A_SCALE], TS_NAME[tpat(trk)->scale % NTS], LK_PICK, A_SCALE);
        }
        else {
            int kmod = 0;
            for (int gi = 0; gi < group_n(g); gi++) {
                const int pg = grp_page(g, gi);
                if (pg == P_SUB && slices_on(trk))   /* (its knobs are its own page's) */
                    continue;
                list_page_section(pg);
                kmod |= pg == P_KMOD;
                if (b == B_ENV && (pg == P_MENV1 || pg == P_MENV2))   /* (its target, sustain, loop) */
                    list_menv(pg - P_MENV1);
            }
            if (kmod && is_knit(trk)) {          /* knit's extras (the Prophet's: a synced patch's master quiet, the
                                                  * sweep on the pulse's width): no knob of their own */
                static char lv[8];
                const uint8_t *par = proj.trk[trk].par;
                s_cat(num_s((uint32_t)((127 - par[TP_K1CUT] % 128) * 100 + 63) / 127u, lv), "%");
                list_head("more knobs");
                list_add(ACTION_NAME[A_K1LEVEL], lv, LK_PICK, A_K1LEVEL);
                list_add(ACTION_NAME[A_KSWTO], par[TP_KSWTO] ? "osc 1 width" : "osc 2 pitch", LK_PICK, A_KSWTO);
            }
        }
    }
    for (i = j = 0; i < lst.n; i++)
        j += lst.row[i].kind != LK_HEAD;
    heads = j > LIST_SHOWN || keep == P_MOD;         /* the sections' names only where the list is longer than the
                                                      * screen (and none with nothing under it); the MOD page's always
                                                      * (its "this lane" names the lane picked) */
    for (i = j = 0; i < lst.n; i++)
        if (lst.row[i].kind != LK_HEAD || (heads && i + 1 < lst.n && lst.row[i + 1].kind != LK_HEAD))
            lst.row[j++] = lst.row[i];
    lst.n = (uint8_t)j;
    if (lst.sel >= lst.n)
        lst.sel = (uint8_t)(lst.n ? lst.n - 1 : 0);
}
static void glyph_enter(int32_t x, int32_t y, uint16_t c)
{
    cv_rect(x + 8, y, 2, 7, c);
    cv_rect(x + 2, y + 5, 8, 2, c);
    cv_rect(x + 2, y + 3, 1, 6, c);
    cv_rect(x + 1, y + 4, 1, 4, c);
    cv_rect(x, y + 5, 1, 2, c);
}
static void glyph_pick(int32_t x, int32_t y, uint16_t c)
{
    for (int j = 0; j < 4; j++)
        cv_rect(x + j, y + j, 1, 9 - 2 * j, c);
}
#define LIST_Y HDR_H
#define LIST_H (FOOT_Y - LIST_Y)
#define LIST_VIS (LARGE ? LIST_H : LIST_SHOWN * LIST_RH)
static int list_rh(int i) { return lst.row[i].kind == LK_HEAD ? LIST_HH + (i ? LIST_HG : 0) : LIST_RH; }
static int list_span(int a, int b)                /* rows a..b's height */
{
    int h = 0;
    for (int i = a; i <= b && i < lst.n; i++)
        h += list_rh(i);
    return h;
}
/* the row picked in view, with its section's name when it is the first of a section; open: from its section's
 * name, the list filling the screen (as far up as there is room) */
static void list_scroll(int open)
{
    int s = lst.sel, t = lst.top;
    if (open || t > s)
        t = s;
    if (t == s && s && lst.row[s - 1].kind == LK_HEAD)
        t--;
    if (open)
        while (t > 0 && list_span(t - 1, lst.n - 1) <= LIST_VIS)
            t--;
    while (t < s && list_span(t, s) > LIST_VIS)
        t++;
    lst.top = (uint8_t)t;
}
static void list_paint(int32_t oy)
{
    int32_t y = 1 - oy;
    for (int i = lst.top; i < lst.n && y + oy - 1 + list_rh(i) <= LIST_VIS; y += list_rh(i), i++) {
        int32_t ty = cap_y(y, LIST_RH - 1, &FONT_S) - 1;   /* (descenders clear the foot) */
        int on = i == lst.sel, k = lst.row[i].kind;
        const char *v = lst.row[i].val;
        const int no = k == LK_ACTION && lst.row[i].id == A_EFFECT && v[0] == 'n';   /* (an effect with no memory there:
                                                  * dimmed, SEL refuses it) */
        uint16_t fg = on ? K_BG : no ? K_DIM : K_TEXT;
        if (k == LK_HEAD) {                          /* a section's name: bold capitals on a lighter grey band, a space above it
                                                      * (the first one: none); the rows are on black */
            char hn[48];
            uint32_t q;
            const int32_t hy = y + (i ? LIST_HG : 0);
            for (q = 0; lst.row[i].name[q] && q < sizeof hn - 1u; q++)
                hn[q] = (char)(lst.row[i].name[q] >= 'a' && lst.row[i].name[q] <= 'z' ? lst.row[i].name[q] - 32
                                                                                    : lst.row[i].name[q]);
            hn[q] = 0;
            cv_round(6, hy, 222, LIST_HH - 1, 5, K_LINE);
            text_fit(14, cap_y(hy, LIST_HH - 1, &FONT_B) - 1, &FONT_B, hn, 206, K_TEXT);
            continue;
        }
        if (k == LK_NOTE) {
            cv_text(14, ty, &FONT_S, lst.row[i].name, K_DIM);
            continue;
        }
        if (on)                                      /* (the row picked: a light bar; the others on the black) */
            cv_round(6, y, 222, LIST_RH - 1, 5, K_TEXT);
        {   /* every row alike: its name regular, in capitals; its value bold; at the right ↵ where SEL carries it out
             * (an action, a choice), ▸ where ALGORITHM changes it at once and SEL only leaves (a setting, a knob) */
            char nm[24];
            uint32_t j;
            int now = k == LK_KNOB || (k == LK_PICK && pick_sets(lst.row[i].id));
            int32_t ne, room, w;
            for (j = 0; lst.row[i].name[j] && j < sizeof nm - 1u; j++)
                nm[j] = (char)(lst.row[i].name[j] >= 'a' && lst.row[i].name[j] <= 'z' ? lst.row[i].name[j] - 32
                                                                                      : lst.row[i].name[j]);
            nm[j] = 0;
            ne = cv_text(14, ty, &FONT_S, nm, fg);
            room = 202 - (ne + 6);
            if (*v && room > 8) {                    /* (too long bold: regular, then 15 px, then cut) */
                const felucca_font_t *vf = text_w(&FONT_B, v) <= room ? &FONT_B : text_w(&FONT_S, v) <= room ? &FONT_S
                                         : text_w(&LFONT_S, v) <= room ? &LFONT_S : &LFONT_XS;
                w = text_w(vf, v);
                text_fit(202 - (w < room ? w : room), vf != &FONT_B && vf != &FONT_S ? cap_y(y, LIST_RH - 1, vf) - 1
                                                      : ty,
                         vf, v, room, fg);
            }
            if (now)
                glyph_pick(213, ty + 3, fg);
            else if (!no)
                glyph_enter(208, ty + 3, fg);
        }
    }
    {
        int32_t all = list_span(0, lst.n - 1);
        if (all > LIST_VIS) {
            int32_t th = LIST_VIS - 2, bh = th * LIST_VIS / all, by = lst.top ? th * list_span(0, lst.top - 1) / all : 0;
            cv_round(232, 1 - oy, 4, th, 2, K_PANEL);
            cv_round(232, 1 + by - oy, 4, bh, 2, K_FAINT);
        }
    }
}
static void draw_list(void)
{
    uint32_t h = hash_u(hash_u(2166136261u, 0x4Cu), lst.sel | (uint32_t)lst.top << 8), i;
    list_build();
    h = hash_u(h, lst.n);
    for (i = 0; i < lst.n; i++) {
        h = hash_u(h, lst.row[i].kind | (uint32_t)lst.row[i].id << 4);
        h = hash_s(h, lst.row[i].name);
        h = hash_s(h, lst.row[i].val);
    }
    ui.sig[2] = ui.sig[3] = ui.sig[5] = 0;
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    {                                            /* in bands of the canvas's rows at most, split between rows */
        int32_t y0 = 0, i = lst.top;
        while (y0 < LIST_H) {
            int32_t hb = y0 ? 0 : 1, hb0 = hb;
            while (i < lst.n && hb + list_rh(i) <= CV_ROWS && y0 + hb + list_rh(i) <= LIST_VIS + 1)
                hb += list_rh(i++);
            if (hb == hb0)                       /* (no more rows here: the rest, plain) */
                hb = LIST_H - y0 < CV_ROWS ? LIST_H - y0 : CV_ROWS;
            cv_begin(240, (uint32_t)hb, K_BG);
            list_paint(y0);
            cv_blit(0, (uint32_t)(LIST_Y + y0));
            y0 += hb;
        }
    }
}

/* ------------------------------------------------------- the pages --- */
/* the main band in strips (strip_begin): draw_page calls the page once a strip, main_r0 the strip's first row. The
 * first call decides (its hash), the later ones draw on: a page's own state moves on its first call only (main_r0 0) */
static int32_t main_r0;
static uint8_t main_drawn;
static int begin_main(uint32_t h)
{
    if (!main_r0) {
        if (h == ui.sig[1])
            return 0;
        ui.sig[1] = h;
        ui.sig[5] = 0;                               /* (the step record strip over it: drawn again) */
        main_drawn = 1;
    }
    strip_begin(MAIN_H, main_r0, K_BG);
    return 1;
}
static void main_blit(void) { cv_blit(0, (uint32_t)(MAIN_Y + main_r0)); }
static uint32_t hash_pat(uint32_t h, const tpat_t *p)
{
    const uint32_t *w = (const uint32_t *)(const void *)p;
    for (uint32_t i = 0; i < sizeof *p / 4u; i++)
        h = hash_u(h, w[i]);
    return h;
}

/* HOME: nothing yet (the scenes' pages went; the user keeps it for later) */
static void draw_home(void)
{
    if (begin_main(0x40u))
        main_blit();
}
/* the song (SEQ's first page): rows T1-T8 (SG_ROWS of them, from ui.song_top) and MOD's under a line, SG_BARS bars
 * across, the blocks in their rows' inks; the cursor a bar of the row selected, the looped stretch over the ruler,
 * the playhead a line */
#define SG_BARS 8
#define SG_RAIL 22
#define SG_BW 27
#define SG_RUL 14
#define SG_ROWS 6                    /* the track rows shown, MOD's pinned under them */
#define SG_LH 18
#define SG_MODY (SG_RUL + SG_ROWS * SG_LH + 2)
/* ---- a selection and a paste preview, as the roll, the MOD strip and the song draw them */
static void sel_tint(int32_t x, int32_t y, int32_t w, int32_t h)
{
    for (int32_t j = y; j < y + h; j++)
        for (int32_t i = x; i < x + w && i < 240; i++)
            cv_blend(i, j, K_TEXT, 55u);
}
/* its frame; a side that runs on past the screen: left out */
static void sel_frame(int32_t x, int32_t y, int32_t w, int32_t h, int left, int right, int top, int bottom)
{
    if (top)
        cv_rect(x, y, w, 2, K_TEXT);
    if (bottom)
        cv_rect(x, y + h - 2, w, 2, K_TEXT);
    if (left)
        cv_rect(x, y, 2, h, K_TEXT);
    if (right)
        cv_rect(x + w - 2, y, 2, h, K_TEXT);
}
static void ghost_fill(int32_t x0, int32_t x1, int32_t y0, int32_t y1, uint16_t ink)   /* what a paste puts: faint */
{
    for (int32_t y = y0; y < y1; y++)
        for (int32_t x = x0; x < x1 && x < 240; x++)
            cv_blend(x, y, ink, 130u);
}
/* a dashed line round x0..x1, y0..y1, what of it is inside xa..xb, ya..yb */
static void ghost_frame(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t xa, int32_t ya, int32_t xb, int32_t yb)
{
    for (int32_t x = x0 < xa ? xa : x0; x <= x1 && x <= xb; x++)
        if ((x - x0) % 6 < 3) {
            if (y0 >= ya && y0 <= yb)
                cv_blend(x, y0, K_TEXT, 170u);
            if (y1 >= ya && y1 <= yb)
                cv_blend(x, y1, K_TEXT, 170u);
        }
    for (int32_t y = y0 < ya ? ya : y0; y <= y1 && y <= yb; y++)
        if ((y - y0) % 6 < 3) {
            if (x0 >= xa && x0 <= xb)
                cv_blend(x0, y, K_TEXT, 170u);
            if (x1 >= xa && x1 <= xb)
                cv_blend(x1, y, K_TEXT, 170u);
        }
}
/* rows lo..hi on the song's screen (MOD's pinned): *y0 .. *y1, whether their top and bottom edges show; 0: none */
static int sg_span(int lo, int hi, int top, int32_t *y0, int32_t *y1, int *t, int *b)
{
    const int32_t end = SG_RUL + SG_ROWS * SG_LH;    /* the track rows' end */
    int32_t a = lo == SONG_MOD ? SG_MODY : SG_RUL + (lo - top) * SG_LH;
    int32_t z = hi == SONG_MOD ? SG_MODY + SG_LH - 1 : SG_RUL + (hi - top + 1) * SG_LH;
    *t = lo == SONG_MOD || (a >= SG_RUL && a < end);
    *b = hi == SONG_MOD || (z > SG_RUL && z <= end);
    if (lo != SONG_MOD)
        a = a < SG_RUL ? SG_RUL : a > end ? end : a;
    if (hi != SONG_MOD)
        z = z < SG_RUL ? SG_RUL : z > end ? end : z;
    *y0 = a;
    *y1 = z;
    return z > a;
}
static void song_block(int32_t x, int32_t y, int32_t w, uint16_t fill, int pt)   /* a block (or its picked part) */
{
    char t[8];
    cv_round(x, y + 1, w, SG_LH - 3, 2, fill);
    if (pt < 0)                                      /* (its name drawn by what lies on it) */
        return;
    num_s((uint32_t)pt + 1u, s_cat(t, "P"));
    cv_text(x + 4, cap_y(y + 1, SG_LH - 3, &FONT_B), &FONT_B, t, K_BG);
}
static void draw_song(void)
{
    const song_t *sg = &pats.song;
    const int first = ui.song_first, top = ui.song_top, sel = song_cur_row(), len = song_len(sg);
    const int run = playing() && (len || seq.block_sub)
                        ? seq.bar * 16 + (seq.count_in || seq.rec_wait ? 0 : seq.six_in_bar) - first * 16
                        : -1;                                /* sixteenths into the view */
    const int32_t foot = SG_MODY + SG_LH - 1;
    const int boxed = sbox_live(), ghost = !lst.open && ui.sfn == SF_CLIP && sg_nclip;   /* (the paste's) */
    char t[8];
    uint32_t h = hash_u(hash_u(2166136261u, 0x50u), (uint32_t)first | (uint32_t)(sel + 1) << 8 |
                                          (uint32_t)ui.song_bar << 16 | (uint32_t)(len == 0) << 24 | (uint32_t)recording() << 25);
    h = hash_u(h, (uint32_t)(run + 1) | (uint32_t)(sg->flags & SG_LOOP) << 12 | (uint32_t)sg->loop_from << 16 |
                      (uint32_t)sg->loop_to << 24);
    h = hash_u(h, (uint32_t)top);
    uint32_t muted = 0;                              /* (at the mixer, or out of a solo: the row in grey) */
    for (int r = 0; r < NTRK; r++)
        muted |= (uint32_t)(eng_amix[r] == AMIX_MUTE) << r;
    h = hash_u(h, muted);
    h = hash_u(h, ghost ? 1u + box_clip_gen : 0u);
    if (boxed) {
        h = hash_u(h, (uint32_t)ui.box_c0 | (uint32_t)ui.box_c1 << 8 | (uint32_t)ui.box_lo << 16 |
                          (uint32_t)ui.box_hi << 24);
        for (int r = ui.box_lo; r <= ui.box_hi; r++)     /* (a pattern's length: what of a block it takes) */
            for (int b = 0, from, to; b < SG_BARS; b++) {
                const int pt = song_at(sg, r, first + b, &from, &to);
                if (pt >= 0)
                    h = hash_u(h, (uint32_t)song_unit(&pats, r, pt));
            }
    }
    for (int r = 0; r < NROWS; r++)
        for (int b = 0; b < SG_BARS; b++) {          /* (a block's ends may be off the screen: where it starts too) */
            int from = 0, to = 0, pt = song_at(sg, r, first + b, &from, &to);
            h = hash_u(h, (uint32_t)(pt + 1) | (uint32_t)from << 8 | (uint32_t)to << 16);
        }
    if (!begin_main(h))
        return;
    for (int b = 0; b < SG_BARS; b++) {              /* the ruler: a number every four bars */
        const int32_t x = SG_RAIL + b * SG_BW;
        if (!((first + b) & 3)) {
            cv_rect(x, 1, 1, SG_RUL - 3, K_DIM);
            num_s((uint32_t)(first + b) + 1u, t);
            cv_text(x + 3, -1, &FONT_S, t, K_TEXT);
        } else
            cv_rect(x, SG_RUL - 5, 1, 3, K_LINE);
    }
    cv_rect(0, SG_MODY - 2, 240, 1, K_DIM);          /* the line MOD sits under */
    for (int i = 0; i <= SG_ROWS; i++) {
        const int md = i == SG_ROWS, r = md ? SONG_MOD : top + i;
        const int32_t y = md ? SG_MODY : SG_RUL + i * SG_LH;
        const int off = !md && (muted >> r & 1u);
        const uint16_t ink = off ? grey_at(trk_ink(r), 30) : md ? theme->aux : trk_ink(r);
        const uint16_t num = off ? grey_at(trk_ink(r), 50) : ink;          /* (brighter than the blocks) */
        const uint16_t fill = off ? grey_at(trk_ink(r), 20) : ink_mix(ink, 11);
        if (r == sel)
            cv_rect(0, y, 240, SG_LH - 1, K_PANEL);
        if (md)
            text_c(11, cap_y(y, SG_LH - 1, &FONT_B), &FONT_B, "MD", ink);
        else {
            num_s((uint32_t)r + 1u, t);
            text_c(11, cap_y(y, SG_LH - 1, &FONT_B), &FONT_B, t, num);
        }
        for (int b = 0; b < SG_BARS; b++)
            cv_rect(SG_RAIL + b * SG_BW, y, 1, SG_LH - 1, (first + b) & 3 ? K_LINE : K_DIM);
        for (int b = 0; b < SG_BARS;) {
            int from, to, pt = song_at(sg, r, first + b, &from, &to);
            if (pt < 0) {
                b++;
                continue;
            }
            const int a = from > first ? from - first : 0, e = to - first < SG_BARS ? to - first : SG_BARS;
            const int32_t x = SG_RAIL + a * SG_BW + 1, w = (e - a) * SG_BW - 1;
            int s, z;                                /* (picked from here on: the white part names it) */
            const int under = boxed && sbox_part(r, pt, from, to, &s, &z) && clampi(s - first, 0, SG_BARS) == a;
            song_block(x, y, w, fill, under ? -1 : pt);
            if (from >= first)                       /* (its start: a bright edge) */
                cv_rect(x, y + 1, 2, SG_LH - 3, ink);
            b = e;
        }
        int picked = 0;                              /* the cursor on a selected part (white: a dark cursor) */
        if (boxed && r >= ui.box_lo && r <= ui.box_hi) {   /* the selection: tinted, the parts it takes white */
            const int a = clampi(ui.box_c0 - first, 0, SG_BARS), z = clampi(ui.box_c1 + 1 - first, 0, SG_BARS);
            sel_tint(SG_RAIL + a * SG_BW, y, (z - a) * SG_BW, SG_LH - 1);
            for (int b = 0; b < SG_BARS;) {
                int from, to, s, e, pt = song_at(sg, r, first + b, &from, &to);
                if (pt < 0) {
                    b++;
                    continue;
                }
                if (sbox_part(r, pt, from, to, &s, &e)) {
                    const int pa = clampi(s - first, 0, SG_BARS), pz = clampi(e - first, 0, SG_BARS);
                    if (pa < pz)
                        song_block(SG_RAIL + pa * SG_BW + 1, y, (pz - pa) * SG_BW - 1, K_TEXT, pt);
                    picked |= r == sel && ui.song_bar >= first + pa && ui.song_bar < first + pz;
                }
                b = to - first;
            }
        }
        if (r == sel && ui.song_bar >= first && ui.song_bar < first + SG_BARS) {   /* the cursor */
            const int32_t x = SG_RAIL + (ui.song_bar - first) * SG_BW;
            const uint16_t fr = recording() ? K_REC : K_SEL;
            /* (on a white part: dark, a pixel in from the cell's edges, clear of the block's name) */
            const int in = picked ? 2 : 0;
            const uint16_t c = picked ? K_BG : fr;
            const int32_t cx = x + in / 2, cy = y + in, cw = SG_BW + 1 - in, ch = SG_LH - 1 - 2 * in;
            cv_rect(cx, cy, cw, 1, c);
            cv_rect(cx, cy + ch - 1, cw, 1, c);
            cv_rect(cx, cy, 1, ch, c);
            cv_rect(cx + cw - 1, cy, 1, ch, c);
        }
    }
    int32_t y0, y1;
    int et, eb;
    if (boxed && sg_span(ui.box_lo, ui.box_hi, top, &y0, &y1, &et, &eb)) {   /* the selection's frame */
        const int a = clampi(ui.box_c0 - first, 0, SG_BARS), z = clampi(ui.box_c1 + 1 - first, 0, SG_BARS);
        if (a < z)
            sel_frame(SG_RAIL + a * SG_BW, y0, (z - a) * SG_BW + 1, y1 - y0, ui.box_c0 >= first,
                      ui.box_c1 + 1 <= first + SG_BARS, et, eb);
    }
    if (ghost) {                                     /* where CLIP's paste would go: the copied blocks faint, */
        const int at = ui.song_bar - sg_clip_ax - first;   /* its left bar's column (either may be off the screen) */
        for (int i = 0; i <= SG_ROWS; i++) {
            const int md = i == SG_ROWS, r = md ? SONG_MOD : top + i;
            const int32_t y = md ? SG_MODY : SG_RUL + i * SG_LH;
            for (int b = 0, from, to; b < sg_clip_w; b++) {
                if (grid_at(&sg_clip, r, b, &from, &to) < 0)
                    continue;
                const int a = clampi(at + from, 0, SG_BARS), z = clampi(at + to, 0, SG_BARS);
                if (a < z)
                    ghost_fill(SG_RAIL + a * SG_BW + 2, SG_RAIL + z * SG_BW - 1, y + 3, y + SG_LH - 4,
                               md ? theme->aux : trk_ink(r));
                b = to - 1;
            }
        }
        if (sg_span(sg_clip_lo, sg_clip_hi, top, &y0, &y1, &et, &eb))    /* a dashed line round what was copied */
            ghost_frame(SG_RAIL + at * SG_BW, y0, SG_RAIL + (at + sg_clip_w) * SG_BW, y1 - 1, SG_RAIL, et ? y0 : y0 + 1,
                        239, eb ? y1 - 1 : y1 - 2);
    }
    if ((sg->flags & SG_LOOP) && sg->loop_to > first && sg->loop_from < first + SG_BARS) {   /* the looped stretch */
        const int a = sg->loop_from > first ? sg->loop_from - first : 0;
        const int e = sg->loop_to - first < SG_BARS ? sg->loop_to - first : SG_BARS;
        cv_rect(SG_RAIL + a * SG_BW, SG_RUL - 2, (e - a) * SG_BW, 2, theme->ink[2]);
    }
    if (run >= 0 && run < SG_BARS * 16)              /* the playhead */
        cv_rect(SG_RAIL + run * SG_BW / 16, 1, 1, foot - 1, K_TEXT);
    if (!len)
        text_c(130, SG_RUL + 2 * SG_LH + 4, &FONT_S, "No blocks yet", K_DIM);
    main_blit();
}

/* Steps: what a press writes and the bars' squares, then the bar's 16 cells */
#define ST_X 4
#define ST_CW 29
/* large type: the sound and the bars on the tag (tag_steps), the cells shorter and their rows closer (today's faces) */
#define ST_Y (LARGE ? 2 : 22)       /* (large type: 2 px under the header) */
#define ST_CH 46
#define ST_TW (ST_CW - 8)   /* a cell's line: at most this wide, clear of a held cell's two-pixel frame */
#define ST_MID ((ST_CW - 2) / 2)   /* a line's centre */
#define ST_NUM 0            /* the rows' text y in a cell (ink 3-11, 13-21, 23-31, 33-41; large type: no number, the
                             * lines at 15 px from 4 and 17, the marks from 31) */
#define ST_L1 (LARGE ? 11 : 10)
#define ST_L2 (LARGE ? 23 : 20)
#define ST_MK 30
#define ST_TICK (LARGE ? 29 : 26)  /* a kit's ticks' row */
/* a cell's line: 15 px in large type when it fits the cell (25 px: no number now), else today's */
static const felucca_font_t *st_font(const char *s) { return LARGE && text_w(&LFONT_S, s) <= 25 ? &LFONT_S : &FONT_XS; }
/* a cell's text: its notes or chord, the shown drum sound, a throw track's effect (draw_steps) */
static int step_on(const step_t *st, int trk)       /* the cell is "on" for the sound shown (drums) or any note */
{
    if (is_drum(trk))
        return kit_has(st, ui.dsound + 1);
    return !step_empty(st);
}
/* a chord from its notes (3 or more): its shape (CHORD_SHAPE's, +1; 0 = none) and its root's pitch class. The root is
 * a note whose intervals to the others match a shape (the lowest tried first: C E G A is C6, A C E G Am7). A cell
 * names it in full when that fits ("C", "Am", "G7", "Dm7", "Bdim7"), else by the short form ("CM7", "C+", "Co",
 * "Ds2"): draw_steps; the chord editor and the strum player name it in full (chord_name) */
static const struct { uint16_t mask; const char *suf, *sh; } CHORD_SHAPE[] = {
    {0x091, "", ""}, {0x089, "m", "m"}, {0x491, "7", "7"}, {0x891, "maj7", "M7"}, {0x489, "m7", "m7"},
    {0x049, "dim", "o"}, {0x111, "aug", "+"}, {0x085, "sus2", "s2"}, {0x0A1, "sus4", "s4"},
    {0x249, "dim7", "o7"}, {0x449, "m7b5", "m7b5"}, {0x291, "6", "6"}, {0x289, "m6", "m6"}, {0x095, "add9", "add9"},
    {0x08D, "madd9", "madd9"}, {0x4A1, "7sus4", "7s4"}, {0x889, "mMaj7", "mM7"}};
static int chord_shape(const uint8_t *notes, int n, int *root)
{
    uint16_t pcs = 0;
    int lo = 0;
    if (n < 3)
        return 0;
    for (int i = 0; i < n; i++) {
        pcs |= (uint16_t)(1u << (notes[i] % 12));
        if (notes[i] < notes[lo])
            lo = i;
    }
    for (int pass = 0; pass < 2; pass++)              /* the bass note as the root first, then the others */
        for (int i = 0; i < n; i++) {
            int r = notes[pass ? i : lo] % 12;
            uint16_t rot = (uint16_t)(((pcs >> r) | (pcs << (12 - r))) & 0xFFFu);
            for (uint32_t k = 0; k < sizeof CHORD_SHAPE / sizeof CHORD_SHAPE[0]; k++)
                if (rot == CHORD_SHAPE[k].mask) {
                    *root = r;
                    return (int)k + 1;
                }
            if (!pass)
                break;
        }
    return 0;
}
/* a chord's name ("Cm7", "Bdim7") after "chord: " and before its notes, or nothing when its notes make no shape */
static char *chord_name(const uint8_t *notes, int n, char *e)
{
    int root = 0, sh = chord_shape(notes, n, &root);
    return sh ? s_cat(s_cat(s_cat(e, NOTE_NAME[root]), CHORD_SHAPE[sh - 1].suf), "  ") : e;
}
static void cell_note(int n, char *b)               /* a note's name in a cell; the octave -1's "C#-1" too wide: "C#" */
{
    note_name(n, b);
    if (text_w(&FONT_XS, b) > ST_TW)
        b[b[1] == '#' || b[1] == 'b' ? 2 : 1] = 0;
}
/* how many steps a step's note covers (its length, rounded up; the pattern's note length is under a step) */
static int step_cover(const step_t *st) { return st->len ? (step_len_q(st->len) + 3) / 4 : 1; }
/* the Steps page's head: an instrument's name (nm) and what a step takes (t: its sound, or the notes held); an aux
 * track's in t alone ("fx: ...", "chord: ...") */
static void steps_head(int trk, char *nm, char *t)
{
    char *e = t;
    nm[0] = t[0] = 0;
    if (!is_aux(trk)) {
        for (int i = 0; i < NAME_LEN; i++)
            nm[i] = proj.trk[trk].name[i];
        nm[NAME_LEN] = 0;
        if (!nm[0])
            s_cat(nm, EG_NAME[proj.trk[trk].par[TP_ENGINE] % NENGINE]);
        if (is_drum(trk)) {
            s_cat(t, DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
            return;
        }
    } else
        e = s_cat(t, "chord: ");
    for (int i = 0; i < ui.nrem && i < SN && (is_aux(trk) || pl_type(trk) != PL_RAND); i++) {   /* (the random
                                                     * player: no notes held for its steps) */
        if (i)
            e = s_cat(e, " ");
        e = note_name(ui.rem[i], e);
    }
}
static void draw_steps_as(void);
static void draw_steps(void)                         /* large type: the cells in today's faces (eight across) */
{
    int was = lt_on;
    loom_type(0);
    draw_steps_as();
    loom_type(was);
}
static void draw_steps_as(void)
{
    {
    int trk = sel_trk(), drum = is_drum(trk), pt = cur_pat(trk), ph = eng_step[trk];
    const tpat_t *tp = tpat(trk);
    uint32_t h = hash_u(hash_u(2166136261u, 0x57u), (uint32_t)trk | (uint32_t)pt << 4 | (uint32_t)ui.bar << 8 |
                                          (uint32_t)ui.held << 10 | (uint32_t)ui.dsound << 26);
    char t[40];
    h = hash_u(h, (uint32_t)ph | (uint32_t)playing() << 8 | (uint32_t)ui.rec_armed << 9 | (uint32_t)ui.cursor << 16 |
                      (uint32_t)ui.lockpg << 24 | (uint32_t)(seq.rec_wait != 0) << 30);
    h = hash_u(h, (uint32_t)(ui.frame / 8 & 1u) << 31);
    h = hash_pat(h, tp);
    h = hash_s(hash_u(h, proj.trk[trk].par[TP_ENGINE]), proj.trk[trk].name);   /* the sound's name, shown */
    for (int i = 0; i < 4; i++)
        h = hash_u(h, ui.rem[i]);
    h = hash_u(h, lane_count(pats.lane));
    if (!is_seqt(trk)) {
        h = hash_u(h, 0xFEu + (uint32_t)ctrl_xy());
        if (!begin_main(h))
            return;
        text_c(120, 40, &FONT_B, TRACK_NAME[trk], K_TEXT);
        text_c(120, 62, &FONT_S, ctrl_xy() ? "has no steps. Turn ALGO" : "has no steps. Turn SELECT", K_DIM);
        main_blit();
        return;
    }
    for (int i = 0; i < 16; i++)
        h = hash_u(h, step_has_lock(pats.lane, trk, pt, ui.bar * 16 + i));
    if (!begin_main(h))
        return;
    if (!LARGE) {                         /* the sound and what a step takes (large type: on the tag) */
        char nm[NAME_LEN + 2];
        int32_t x = ST_X + 2;
        steps_head(trk, nm, t);
        if (nm[0])
            x = text_fit(x, 0, &FONT_XS, nm, 96, K_TEXT) + 8;
        if (t[0])
            text_fit(x, 0, &FONT_XS, t, (nm[0] ? 168 : 232) - x, K_DIM);
    }
    if (!LARGE) {
        int nb = (tp_len(tp) + 15) / 16, pb = ph / 16;
        const int g = ui.bar / NBAR * NBAR;
        for (int b = g; b < g + NBAR; b++) {
            int32_t x = 175 + (b - g) * 15;          /* (14 wide: two digits from bar 10) */
            uint16_t c = b < nb ? K_DIM : K_LINE;
            cv_round(x - 1, 0, 14, 15, 4, b == pb && playing() ? K_NOW : c);
            if (b == ui.bar)
                cv_frame(x - 1, 0, 14, 15, 4, K_SEL, b == pb && playing() ? K_NOW : c);
            num_s((uint32_t)b + 1u, t);
            text_c(x + 6, cap_y(0, 15, &FONT_XS), &FONT_XS, t, b == ui.bar || (b == pb && playing()) ? K_BG : K_TEXT);
        }
    }
    for (int i = 0; i < 16; i++) {
        int s = ui.bar * 16 + i, in = s < tp_len(tp), held = ui.held >> i & 1u, on, implicit;
        const step_t *st = pat_st(&pats, tp, s);
        int32_t x = ST_X + (i % 8) * ST_CW, y = ST_Y + (i / 8) * (ST_CH + 4);
        uint16_t bg, fg;
        hit_t hm;
        on = in && (pl_type(trk) == PL_RAND ? step_slot_on(&pats, tp, s) : step_on(st, trk));
        implicit = on && pl_type(trk) == PL_RAND && !step_slot_set(&pats, tp, s);   /* none set: all on, shown plain */
        bg = !in ? K_BG : on && !implicit ? K_TINT : K_PANEL;
        if (playing() && s == ph && in)
            bg = on ? K_NOW : K_NOW_T;
        fg = bg == K_NOW ? K_BG : K_TEXT;
        cv_round(x, y, ST_CW - 2, ST_CH, 4, bg);
        if (!in)
            cv_frame(x, y, ST_CW - 2, ST_CH, 4, K_LINE, K_BG);
        if (held)
            cv_frame(x, y, ST_CW - 2, ST_CH, 4, K_SEL, bg), cv_frame(x + 1, y + 1, ST_CW - 4, ST_CH - 2, 3, K_SEL, bg);
        if ((ui.rec_armed && s == ui.cursor) || (seq.rec_wait && s == 0 && (ui.frame / 8 & 1u)))
            cv_frame(x, y, ST_CW - 2, ST_CH, 4, K_REC, bg);
        num_s((uint32_t)s + 1u, t);
        cv_text(x + 4, y + ST_NUM, &FONT_XS, t, bg == K_NOW ? K_BG : K_DIM);
        /* the cell, top down, every row in the small font (ink rows from the cell's top): the number and the lock's
         * dot (3-11), line 1 (13-21), line 2 (23-31) or a kit's ticks (26-29), the marks (33-41: the chance's sign
         * at the left, the tricks' letters at the right), the length's bar (42-43). A line is at most ST_TW wide. */
        if (drum && !step_empty(st)) {               /* every sound on the step: a tick each, by key, the shown one bright */
            uint32_t have = kit_mask(st);
            int nt = __builtin_popcount(have), row1 = nt > 5 ? (nt + 1) / 2 : nt;
            for (int b = 0, j = 0; b < DL_NSOUND; b++)
                if (have >> b & 1u) {                /* up to five a row of 4 px ticks; more: two rows of 3 px */
                    uint16_t tc = b == ui.dsound ? (bg == K_NOW ? K_BG : K_TEXT) : (bg == K_NOW ? K_PANEL2 : K_NOW_M);
                    if (nt <= 5) {
                        int32_t tx = x + (ST_CW - 2) / 2 - (nt * 5 - 1) / 2 + j * 5;
                        cv_round(tx, y + ST_TICK, 4, 4, 1, tc);   /* their own row, between the name and the marks */
                    } else {
                        int r = j >= row1, n = r ? nt - row1 : row1, c = r ? j - row1 : j;
                        int32_t tx = x + (ST_CW - 2) / 2 - (n * 4 - 1) / 2 + c * 4;
                        cv_rect(tx, y + ST_TICK - 1 + r * 4, 3, 3, tc);
                    }
                    j++;
                }
            if (on) {
                s_cat(t, DL_SOUND_NAME[ui.dsound % DL_NSOUND]);
                t[3] = 0;
                text_c(x + ST_MID, y + ST_L1, st_font(t), t, fg);
            }
        } else if (on) {
            uint16_t dim = bg == K_NOW ? K_BG : K_DIM;
            if (pl_type(trk) == PL_RAND) {
                text_c(x + ST_MID, y + ST_L1, &FONT_XS, "on", implicit ? dim : fg);
                if (!implicit) {                     /* its register: the octave its note sets (4: C4, a plain tap) */
                    char o[4];
                    num_i((st->note[0] ? st->note[0] : 60) / 12 - 1, o);
                    text_c(x + ST_MID, y + ST_L2, st_font(o), o, dim);
                }
            } else {                                 /* notes: two lines, each one name (they never fit two a line) */
                char l1[12], l2[12];
                int nn = 0, lo = 0, root = 0, sh;
                uint16_t c2 = fg;
                for (int k = 0; k < SN && st->note[k]; k++) {
                    if (st->note[k] < st->note[lo])
                        lo = k;
                    nn++;
                }
                l2[0] = 0;
                if ((sh = chord_shape(st->note, nn, &root)) != 0) {
                    /* a chord: its name, the bass note under it (dim). The quality in full when the name fits and
                     * the quality has no descender (it would touch the line under it), else short ("CM7", "C+", "Co",
                     * "Ds2"); when even that is too wide ("C#M7", "Ebm7", "F#s4"), the root over its quality (in full
                     * when it fits: "sus4"), the bass left out */
                    const char *suf = CHORD_SHAPE[sh - 1].suf, *q;
                    for (q = suf; *q; q++)
                        if (*q == 'g' || *q == 'j' || *q == 'p' || *q == 'q' || *q == 'y')
                            suf = CHORD_SHAPE[sh - 1].sh;
                    s_cat(s_cat(l1, NOTE_NAME[root]), suf);
                    if (text_w(&FONT_XS, l1) > ST_TW)
                        s_cat(s_cat(l1, NOTE_NAME[root]), CHORD_SHAPE[sh - 1].sh);
                    if (text_w(&FONT_XS, l1) > ST_TW) {
                        s_cat(l1, NOTE_NAME[root]);
                        s_cat(l2, suf);
                        if (text_w(&FONT_XS, l2) > ST_TW)
                            s_cat(l2, CHORD_SHAPE[sh - 1].sh);
                    } else
                        cell_note(st->note[lo], l2), c2 = dim;
                } else {                             /* the first note; under it the second, or "+3": three more */
                    cell_note(st->note[0], l1);
                    if (nn == 2)
                        cell_note(st->note[1], l2);
                    else if (nn > 2)
                        num_s((uint32_t)nn - 1u, s_cat(l2, "+"));
                }
                text_c(x + ST_MID, y + ST_L1, st_font(l1), l1, fg);
                if (l2[0])
                    text_c(x + ST_MID, y + ST_L2, st_font(l2), l2, c2);
            }
        }
        hit_marks(trk, pt, s, st, &hm);                  /* (a kit: its sounds' own too) */
        if (hm.cond) {                              /* a small percent sign (5 x 7): the font's is too wide beside two
                                                     * letters; F a fill, L a last pass, a crossed F not the fill */
            static const uint8_t MK[4][7] = {{0x19, 0x1A, 0x02, 0x04, 0x08, 0x0B, 0x13},
                                             {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},
                                             {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},
                                             {0x1F, 0x11, 0x12, 0x1E, 0x18, 0x10, 0x10}};
            int mk = hm.cond == COND_NFILL ? 3 : hm.cond >= COND_LAST ? 2 : hm.cond >= COND_FILL ? 1 : 0;
            for (int r = 0; r < 7; r++)
                for (int b = 0; b < 5; b++)
                    if (MK[mk][r] >> (4 - b) & 1u)
                        cv_rect(x + 3 + b, y + ST_MK + 4 + r, 1, 1, bg == K_NOW ? K_BG : K_DIM);
#ifdef GFX_AUDIT
            ga_text(mk == 0 ? "%" : mk == 2 ? "L" : "F", x + 3, y + ST_MK + 4 + cv_oy, x + 7, y + ST_MK + 10 + cv_oy, 0);   /* audited as a label */
#endif
        }
        if (step_has_lock(pats.lane, trk, pt, s))
            cv_round(x + ST_CW - 9, y + 3, 4, 4, 2, K_REC);
    }
    {   /* lengths: a bar from a step across the steps its note covers, past the bar and round from the pattern's end
         * to its start; an arrow where it goes on onto another bar (or round), one in where it came from one */
        int plen = tp_len(tp) < 1 ? 1 : tp_len(tp) > NSTEP ? NSTEP : tp_len(tp), b0 = ui.bar * 16;
        for (int s0 = 0; s0 < plen; s0++) {
            const step_t *st = pat_st(&pats, tp, s0);
            int c = step_cover(st);
            if (step_empty(st) || c < 2)
                continue;
            if (c > plen)
                c = plen;
            for (int k = 0; k < c; k++) {
                int sj = (s0 + k) % plen, j = sj - b0, last = k == c - 1;
                int32_t x, y, x0, x1;
                if (j < 0 || j > 15)
                    continue;
                x = ST_X + (j % 8) * ST_CW;
                y = ST_Y + (j / 8) * (ST_CH + 4) + ST_CH - 4;
                x0 = k == 0 ? x + 3 : x - 2;
                x1 = last || j == 15 || j % 8 == 7 || sj == plen - 1 ? x + ST_CW - 5 : x + ST_CW;
                cv_rect(x0, y, x1 - x0, 2, K_DIM);   /* rows 42-43, under the marks */
                if (!last && (j == 15 || sj == plen - 1))   /* it goes on: past the bar, or round to the start */
                    for (int q = 0; q < 3; q++)
                        cv_rect(x + ST_CW - 5 + q, y - 2 + q, 1, 6 - 2 * q, K_TEXT);
                if (k && (j == 0 || sj == 0))     /* it came from another bar (or round from the end) */
                    for (int q = 0; q < 3; q++)
                        cv_rect(x + q, y - 2 + q, 1, 6 - 2 * q, K_TEXT);
            }
        }
    }
    main_blit();
    }
}


/* ------------------------------------------------------- piano roll --- */
/* SEQ's pages on T1-T8 (2026-12-07): the pattern as a DAW's piano roll. At the left a rail: a piano's keys, a row a
 * semitone, 13 rows; a kit's: its 11 sounds by name. Then 16 steps of 13 px, scrolling with the playhead: each note a block as long as it
 * plays. The picked row is highlighted; the playhead is a step-wide see-through white column. Over it the bars */
#define RL_X 32                                      /* the rail's width: the grid from here */
#define RL_CW 13                                     /* a step's column */
#define RL_Y 4                                       /* the rows' top in the band */
#define RL_H 143                                     /* 13 rows of 11 px, 11 of 13 */
#define RL_ROWS 13                                   /* an instrument's rows */
#define RL_KEY 0xCE7Bu                               /* the piano's white keys and black keys: in every theme */
#define RL_INK 0x10A3u
/* the top row's note: the picked one in the middle, the grid still at the ends of the range */
static void roll_block(int32_t x0, int32_t x1, int32_t y, int32_t h, uint16_t ink)
{
    if (x0 < RL_X)
        x0 = RL_X;
    if (x1 > 240)
        x1 = 240;
    if (x1 - x0 > 2)
        cv_round(x0 + 1, y + 1, x1 - x0 - 1, h - 2, 3, ink);
}
/* a note with a ratio: hollow (the block's inside goes back to the row's colour, tinted again inside a selection), and
 * while the song plays, faded on the passes it does not sound on */
static void roll_look(int trk, int32_t x0, int32_t x1, int32_t y, int32_t h, uint16_t bg, int cond, int tint)
{
    int a, b;
    if (!ch_ratio(cond, &a, &b))
        return;
    if (x0 < RL_X)
        x0 = RL_X;
    if (x1 > 240)
        x1 = 240;
    if (x1 - x0 < 7)                                 /* (a sliver at the screen's edge stays solid) */
        return;
    cv_round(x0 + 3, y + 3, x1 - x0 - 5, h - 6, 1, bg);
    if (tint)
        for (int32_t j = y + 3; j < y + h - 3; j++)
            for (int32_t i = x0 + 3; i < x1 - 2; i++)
                cv_blend(i, j, K_TEXT, 55u);
    if (playing() && (int)(seq.t[trk].pass % (uint32_t)b) != a - 1)
        for (int32_t j = y + 1; j < y + h - 1; j++)
            for (int32_t i = x0 + 1; i < x1; i++)
                cv_blend(i, j, bg, 175u);
}
/* where CLIP's paste would go, its top left at column col, row row of the grid (either may be off it): the copied
 * notes faint, a dashed line round what was copied. end: the pattern's end, in columns (a paste drops what is past it) */
static void roll_ghost(int col, int row, int rows, int rh, int end, uint16_t ink)
{
    const int cols = end < 16 ? end : 16;
    const int32_t gx = RL_X + cols * RL_CW, gy = RL_Y + rows * rh;
    for (int i = 0; i < box_nclip; i++) {
        const bnote_t *b = &box_clip[i];
        const int c = col + b->x, r = row + b->y;
        const int q = b->len && step_len_q(b->len) > 4 ? step_len_q(b->len) : 4;
        if (c < 0 || c >= cols || r < 0 || r >= rows)
            continue;
        const int32_t x0 = RL_X + c * RL_CW + 2;
        const int32_t x1 = RL_X + c * RL_CW + q * RL_CW / 4;
        ghost_fill(x0, x1 < gx ? x1 : gx, RL_Y + r * rh + 2, RL_Y + (r + 1) * rh - 2, ink);
    }
    const int32_t x0 = RL_X + col * RL_CW, x1 = x0 + box_clip_w * RL_CW;
    const int32_t y0 = RL_Y + row * rh, y1 = y0 + box_clip_h * rh - 1;
    ghost_frame(x0, y0, x1, y1, RL_X, RL_Y, gx < 239 ? gx : 239, gy - 1);
}
/* mod mode's strip under the keys (y0 .. y0 + h): the knob's values on the 16 steps, a dot where one is set, the line
 * what plays, dotted the knob's own; the cursor's step framed */
#define MM_H 33                                      /* what the strip takes of the rows' room, at least */
static const char *dk_short(int i);
static void mm_strip(int trk, int32_t y0, int32_t h, int len, int first, int at)
{
    const tpat_t *tp = tpat(trk);
    const int vel = ui.mm_par == MM_VEL;             /* velocity: a stem a note, no line, no SHAPE; dashes at 100 */
    const int p = vel ? TP_LEVEL : ui.mm_par - 1, shape = vel ? 0 : tp->shape, own = vel ? 100 : proj.trk[trk].par[p];
    const tp_info_t *in = tp_info_par(p, proj.trk[trk].par);
    const int lo = vel ? 0 : in->lo, sp = vel ? 127 : in->hi > in->lo ? in->hi - in->lo : 1;
    const int32_t foot = y0 + h - 4, rise = h - 8;
    const uint16_t ink = trk_ink(trk);
    const lane_t *pg[NQUART];
    int16_t held[16];
    int32_t py = -1;
    char t[24];
    if (vel)
        vel_pages(trk, cur_pat(trk), pg);
    else
        mm_pages(trk, cur_pat(trk), p, pg);
    if (!shape && !vel)
        mm_held(pg, tp, len, first, held);
#define MM_Y(v) (foot - (int32_t)(clampi((v), lo, lo + sp) - lo) * rise / sp)
    for (int c = 0; c < 16 && first + c < len; c++)
        cv_rect(RL_X + c * RL_CW + 1, y0, RL_CW - 1, h, ink_mix(K_PANEL, 9));
    for (int c = 0; c <= 16 && first + c <= len; c++)
        if ((first + c) % 4 == 0 || first + c == len)
            cv_rect(RL_X + c * RL_CW - (c == 16), y0, 1, h, (first + c) % 16 ? K_LINE : K_DIM);
    const int sa = ms_live() ? clampi(ui.ms_c0 - first, 0, 16) : 0;   /* the selection: tinted, framed below */
    const int sb = ms_live() ? clampi(ui.ms_c1 - first + 1, 0, 16) : 0;
    const int32_t sx = RL_X + sa * RL_CW, sw = (sb - sa) * RL_CW + 1;
    if (sa < sb)
        sel_tint(sx, y0, sw, h);
    for (int32_t x = RL_X + 2; x < RL_X + 206; x += 4)   /* the knob's own value */
        cv_rect(x, MM_Y(own), 2, 1, K_DIM);
    if (shape) {                                     /* SHAPE: it slopes, a smooth line */
        float lx = -1.0f, ly = 0.0f;
        for (int32_t x = 1; x < 208; x += 2) {
            float v, y;
            if (first + x / RL_CW >= len)
                break;
            v = mm_slope(pg, len, shape, (float)first + (float)x / (float)RL_CW - 0.5f);
            if (v < 0.0f) {
                lx = -1.0f;
                continue;
            }
            y = (float)foot - (fm_clampf(v, (float)lo, (float)(lo + sp)) - (float)lo) * (float)rise / (float)sp;
            if (lx >= 0.0f)
                cv_linef(lx, ly, (float)(RL_X + x), y, ink, 1.4f);
            lx = (float)(RL_X + x);
            ly = y;
        }
    }
    for (int32_t x = 1; !vel && !shape && x < 208; x++) {    /* what plays: stairs */
        const int c = x / RL_CW;
        int v;
        if (first + c >= len)
            break;
        v = held[c];
        if (v < 0) {
            py = -1;
            continue;
        }
        const int32_t y = MM_Y(v), a = py < 0 || py > y ? y : py, b = py < 0 || py < y ? y : py;
        cv_rect(RL_X + x, a, 1, b - a + 1 + (a == b), ink);
        py = y;
    }
    for (int c = 0; c < 16 && first + c < len; c++) {
        const int v = vel ? vel_in(pg, trk, first + c) : mm_lock(pg, first + c);
        if (vel && v != LOCK_NONE)                   /* (the stem) */
            cv_rect(RL_X + c * RL_CW + RL_CW / 2 - 1, MM_Y(v), 3, foot + 2 - MM_Y(v), ink);
        if (v != LOCK_NONE)
            cv_dotf((float)(RL_X + c * RL_CW) + (float)RL_CW / 2.0f + 0.5f, (float)MM_Y(v) + 0.5f, 2.8f, K_TEXT);
    }
#undef MM_Y
    if (sa < sb) {
        cv_rect(sx, y0, sw, 2, K_TEXT);
        cv_rect(sx, y0 + h - 2, sw, 2, K_TEXT);
        if (ui.ms_c0 >= first)                       /* (no side where it runs on past the screen) */
            cv_rect(sx, y0, 2, h, K_TEXT);
        if (ui.ms_c1 < first + 16)
            cv_rect(sx + sw - 2, y0, 2, h, K_TEXT);
    }
    if (at >= first && at < first + 16) {
        const int32_t x = RL_X + (at - first) * RL_CW + 1;
        const uint16_t fr = recording() ? K_REC : K_TEXT;
        cv_rect(x, y0, RL_CW - 1, 1, fr);
        cv_rect(x, y0 + h - 1, RL_CW - 1, 1, fr);
        cv_rect(x, y0, 1, h, fr);
        cv_rect(x + RL_CW - 2, y0, 1, h, fr);
    }
    {                                                /* the rail: the knob, and which of how many (a kit key's: which) */
        uint16_t pl[NPKN];
        const int n = pat_knobs(trk, cur_pat(trk), pl);
        int i = 0;
        while (i < n && pl[i] != p)
            i++;
        if (vel) {
            text_fit(2, cap_y(y0, 16, &FONT_S), &FONT_S, "VEL", RL_X - 3, ink);
            if (is_drum(trk))
                text_fit(2, cap_y(y0 + 16, 16, &FONT_S), &FONT_S, dk_short(ui.dsound), RL_X - 3, K_DIM);
            else {
                num_s((uint32_t)n + 1u, s_cat(t, "1/"));
                text_fit(2, cap_y(y0 + 16, 16, &FONT_S), &FONT_S, t, RL_X - 3, K_DIM);
            }
            return;
        }
        par_name(trk, p, t);
        for (char *e = t; *e; e++)
            if (*e >= 'a' && *e <= 'z')
                *e = (char)(*e - 32);
        loom_track = text_w(&FONT_S, t) > RL_X - 4;   /* (too wide: closer, then its first three letters) */
        if (text_w(&FONT_S, t) > RL_X - 3)
            t[3] = 0;
        text_fit(2, cap_y(y0, 16, &FONT_S), &FONT_S, t, RL_X - 3, ink);
        loom_track = 0;
        if (tp_is_dkey(p))
            text_fit(2, cap_y(y0 + 16, 16, &FONT_S), &FONT_S, dk_short((p - TP_DRUM0) / DP_N), RL_X - 3, K_DIM);
        else {
            num_s((uint32_t)n + 1u, s_cat(num_s((uint32_t)i + 2u, t), "/"));
            text_fit(2, cap_y(y0 + 16, 16, &FONT_S), &FONT_S, t, RL_X - 3, K_DIM);
        }
    }
}
static const char *dk_short(int i)                   /* a kit key's name for the roll's rail: capitals, four letters at most (no tails: the rows are 13 px) */
{
    static const char *const SH[DL_NSOUND] = {"KICK", "SNR", "HAT", "OPN", "CLP", "LTM", "HTM", "CGA", "SHK", "STR", "FM"};
    return SH[i % DL_NSOUND];
}
static void draw_roll(void)
{
    const int trk = sel_trk(), drum = is_drum(trk), mm = mm_on();
    const tpat_t *tp = tpat(trk);
    const int len = tp_len(tp), at = roll_at(trk), first = ui.roll_first;
    uint32_t bm[8];
    const int marks = !mm && pat_marks(trk, cur_pat(trk), len, bm);   /* (a thin row of them under the grid) */
    const int rh = !drum ? RL_H / RL_ROWS : marks ? (RL_H - 11) / DL_NSOUND : RL_H / DL_NSOUND;
    const int rows = mm ? (RL_H - MM_H) / rh : drum ? DL_NSOUND : marks ? (RL_H - 11) / rh : RL_ROWS;
    const int top = clampi(ui.roll_note + rows / 2, rows - 1, 127);   /* the top row's note: the picked one in the middle */
    const int d0 = drum ? clampi(ui.dsound % DL_NSOUND - rows / 2, 0, DL_NSOUND - rows) : 0;   /* a kit's top sound */
    const int head = roll_head(trk), shown = roll_view_at(trk), col = head >= 0 ? head : at;
    const int sel = drum ? ui.dsound % DL_NSOUND - d0 : clampi(top - ui.roll_note, 0, rows - 1);
    const uint16_t ink = trk_ink(trk), dark = ink_mix(K_PANEL, 9);
    uint32_t h = hash_u(hash_u(2166136261u, 0x50u), (uint32_t)trk | (uint32_t)drum << 4 | (uint32_t)sel << 8 |
                                                        (uint32_t)top << 16 | (uint32_t)cur_pat(trk) << 24);
    h = hash_u(hash_u(h, (uint32_t)at | (uint32_t)len << 16 | (uint32_t)recording() << 30 | (uint32_t)playing() << 31),
               ink | (uint32_t)first << 16);
    h = hash_u(h, (uint32_t)(head + 1) | (uint32_t)shown << 16);
    int la = -1, lb = 0;                             /* the pattern's loop (START "loop"): bars la .. lb - 1 */
    if (start_steps() == 3)
        loop_get(0, &la, &lb);
    h = hash_u(h, (uint32_t)(la + 1) | (uint32_t)lb << 12);
    const int boxed = box_live();
    const int ghost = !mm && !lst.open && ui.fn == FN_CLIP && box_nclip && box_clip_drum == drum;   /* (the paste's) */
    h = hash_u(h, ghost ? 1u + box_clip_gen : 0u);
    if (boxed)
        h = hash_u(h, (uint32_t)ui.box_c0 | (uint32_t)ui.box_c1 << 8 | (uint32_t)ui.box_lo << 16 |
                          (uint32_t)ui.box_hi << 24);
    if (boxed)
        h = hash_u(h, ui.box_end);
    for (int s = 0; s < len; s++) {
        const step_t *st = pat_st(&pats, tp, s);
        h = hash_u(h, (uint32_t)st->note[0] | (uint32_t)st->note[1] << 8 | (uint32_t)st->note[2] << 16 |
                          (uint32_t)st->note[3] << 24);
        h = hash_u(h, st->len);
        h = hash_u(h, st->cond);
    }
    if (drum)                                        /* (a kit's sounds each have their own ratio: those on screen) */
        for (int s = first; s < first + 16 && s < len; s++)
            for (int k = 0; k < NDRUM; k++) {
                hit_t hh;
                hit_get(trk, cur_pat(trk), s, k, &hh);
                h = hash_u(h, hh.cond);
            }
    if (playing())                                   /* (the notes that sit this pass out are faded) */
        h = hash_u(h, 1u + seq.t[trk].pass);
    if (marks)
        for (int i = 0; i < 8; i++)
            h = hash_u(h, bm[i]);
    if (mm && ui.mm_par == MM_VEL) {                 /* (velocity: each note's) */
        const lane_t *pg[NQUART];
        vel_pages(trk, cur_pat(trk), pg);
        h = hash_u(h, MM_VEL);
        for (int i = 0; i < len; i++)
            h = hash_u(h, (uint32_t)vel_in(pg, trk, i));
        h = hash_u(h, ms_live() ? 1u << 16 | (uint32_t)ui.ms_c1 << 8 | ui.ms_c0 : 0u);
    } else if (mm) {                                 /* (mod mode: the knob, its values, its own, SHAPE) */
        const lane_t *pg[NQUART];
        mm_pages(trk, cur_pat(trk), ui.mm_par - 1, pg);
        h = hash_u(h, (uint32_t)ui.mm_par | (uint32_t)tp->shape << 16 |
                          (uint32_t)proj.trk[trk].par[ui.mm_par - 1] << 24);
        for (int i = 0; i < len; i++)
            h = hash_u(h, (uint32_t)mm_lock(pg, i));
        h = hash_u(h, ms_live() ? 1u << 16 | (uint32_t)ui.ms_c1 << 8 | ui.ms_c0 : 0u);
    }
    if (!begin_main(h))
        return;
    {   /* the bars: a segment each, the one shown bright (a group of 16 at most: 256 steps) */
        const int nb = (len + 15) / 16;
        for (int b = 0; b < nb; b++) {
            const int32_t x = RL_X + 1 + b * (208 / nb), w = 208 / nb - 2;
            if (la >= 0 && b >= la && b < lb) {      /* looped: the song's yellow (the bar shown: white between) */
                cv_rect(x, 0, w, 3, theme->ink[2]);
                if (b == shown / 16)
                    cv_rect(x, 1, w, 1, K_TEXT);
            } else
                cv_rect(x, 0, w, 3, b == shown / 16 ? K_TEXT : K_LINE);
        }
    }
    for (int r = 0; r < rows; r++) {
        const int32_t y = RL_Y + r * rh;
        const int note = top - r, blk = !drum && BLACK_KEY(note);
        const uint16_t bg = r == sel ? K_PANEL2 : blk ? dark : K_PANEL;
        char t[8];
        for (int c = 0; c < 16 && first + c < len; c++)
            cv_rect(RL_X + c * RL_CW + 1, y, RL_CW - 1, rh - 1, bg);
        if (drum) {                                  /* the sound's name */
            cv_rect(0, y, RL_X - 2, rh - 1, r == sel ? K_PANEL2 : dark);
            loom_track = text_w(&FONT_S, dk_short(d0 + r)) > RL_X - 4;
            text_fit(2, cap_y(y, rh - 1, &FONT_S), &FONT_S, dk_short(d0 + r), RL_X - 3, r == sel ? K_TEXT : K_DIM);
            loom_track = 0;
        } else {                                     /* the piano's key; the Cs named */
            cv_rect(0, y, RL_X - 2, rh - 1, RL_KEY);
            if (blk)
                cv_rect(0, y, RL_X - 11, rh - 1, RL_INK);
            else if (note % 12 == 0) {
                note_name(note, t);
                text_r(RL_X - 3, cap_y(y, rh - 1, &FONT_S), &FONT_S, t, RL_INK);
            }
        }
        if (r == sel)
            cv_rect(RL_X - 2, y, 2, rh - 1, ink);
    }
    for (int c = 0; c <= 16 && first + c <= len; c++) {   /* the beats; brighter, the bars (and the pattern's end) */
        const int s = first + c, bar = s % 16 == 0 || s == len;
        if (bar || s % 4 == 0)
            cv_rect(RL_X + c * RL_CW - (c == 16), RL_Y, 1, rows * rh - 1, bar ? K_DIM : K_LINE);
    }
    for (int s = 0; s < len; s++) {                  /* the notes: those in the bar, and those still sounding into it */
        const step_t *st = pat_st(&pats, tp, s);
        int q;
        if (step_empty(st))
            continue;
        q = st->len && step_len_q(st->len) > 4 ? step_len_q(st->len) : 4;   /* (a step wide at least) */
        if (q > len * 4)
            q = len * 4;
        for (int wrap = 0; wrap <= (s * 4 + q > len * 4); wrap++) {   /* (past the end: round to the start) */
            const int from = s - wrap * len;
            const int32_t x0 = RL_X + (from - first) * RL_CW, x1 = x0 + q * RL_CW / 4;
            if (x1 <= RL_X || x0 >= 240)
                continue;
            if (drum) {
                for (int k = d0; k < d0 + rows; k++)
                    if (kit_has(st, k + 1)) {
                        hit_t hh;
                        roll_block(x0, x1, RL_Y + (k - d0) * rh, rh, ink);
                        hit_get(trk, cur_pat(trk), s, k, &hh);
                        roll_look(trk, x0, x1, RL_Y + (k - d0) * rh, rh, k - d0 == sel ? K_PANEL2 : K_PANEL, hh.cond, 0);
                    }
            } else
                for (int k = 0; k < SN && st->note[k]; k++)
                    if (st->note[k] <= top && st->note[k] > top - rows) {
                        const int n = st->note[k], r = top - n;
                        roll_block(x0, x1, RL_Y + r * rh, rh, ink);
                        roll_look(trk, x0, x1, RL_Y + r * rh, rh, r == sel ? K_PANEL2 : BLACK_KEY(n) ? dark : K_PANEL,
                                  st->cond, 0);
                    }
        }
    }
    if (boxed) {                                     /* the selection: tinted, its notes (those that start in it)
                                                      * white, a frame */
        const int a = clampi(ui.box_c0 - first, 0, 16), b = clampi(ui.box_end - first + 1, 0, 16);
        const int r0 = clampi(drum ? ui.box_lo - 1 - d0 : top - ui.box_hi, 0, rows);
        const int r1 = clampi(drum ? ui.box_hi - d0 : top - ui.box_lo + 1, 0, rows);
        if (a < b && r0 < r1) {
            const int32_t x = RL_X + a * RL_CW, w = (b - a) * RL_CW + 1, y = RL_Y + r0 * rh, hh = (r1 - r0) * rh;
            sel_tint(x, y, w, hh);
            for (int s = ui.box_c0; s <= ui.box_c1; s++) {
                const step_t *st = pat_st(&pats, tp, s);
                const int32_t x0 = RL_X + (s - first) * RL_CW;
                const int q = st->len && step_len_q(st->len) > 4 ? step_len_q(st->len) : 4;
                if (step_empty(st) || x0 + q * RL_CW / 4 <= RL_X || x0 >= 240)
                    continue;
                for (int r = r0; r < r1; r++) {
                    int has = 0;
                    if (drum)
                        has = kit_has(st, d0 + r + 1);
                    else
                        for (int k = 0; k < SN; k++)
                            has |= st->note[k] && st->note[k] == top - r;
                    if (has) {
                        const int n = top - r;
                        hit_t hh;
                        if (drum)
                            hit_get(trk, cur_pat(trk), s, d0 + r, &hh);   /* (this row's sound: d0 + r from 0) */
                        else
                            hit_of_step(st, &hh);
                        roll_block(x0, x0 + q * RL_CW / 4, RL_Y + r * rh, rh, K_TEXT);
                        roll_look(trk, x0, x0 + q * RL_CW / 4, RL_Y + r * rh, rh,
                                  r == sel ? K_PANEL2 : !drum && BLACK_KEY(n) ? dark : K_PANEL, hh.cond, 1);
                    }
                }
            }
            sel_frame(x, y, w, hh, ui.box_c0 >= first, ui.box_end < first + 16, 1, 1);
        }
    }
    for (int c = 0; c < 2; c++) {                    /* the playhead's column (stopped: the cursor's); playing, the
                                                      * cursor's faint beside it */
        const int s = c ? at : col;
        if ((c && at == col) || s < first || s >= first + 16)
            continue;
        const int32_t x = RL_X + (s - first) * RL_CW + 1;
        for (int32_t j = RL_Y; j < (mm ? RL_Y + RL_H : RL_Y + rows * rh - 1); j++)
            for (int32_t i = x; i < x + RL_CW - 1; i++)
                cv_blend(i, j, K_TEXT, c ? 40u : 90u);
    }
    if (ghost)
        roll_ghost(at - first - box_clip_ax, sel - box_clip_ay, rows, rh, len - first, ink);
    if (!mm && at >= first && at < first + 16) {     /* the cursor: the cell on the picked row framed */
        const int32_t x = RL_X + (at - first) * RL_CW + 1, y = RL_Y + sel * rh;
        const uint16_t fr = recording() ? K_REC : K_TEXT;    /* (REC on: red) */
        cv_rect(x, y, RL_CW - 1, 1, fr);
        cv_rect(x, y + rh - 2, RL_CW - 1, 1, fr);
        cv_rect(x, y, 1, rh - 1, fr);
        cv_rect(x + RL_CW - 2, y, 1, rh - 1, fr);
    }
    if (marks) {                                     /* the pattern has knob moves: a mark under each such step */
        const int32_t base = RL_Y + rows * rh;
        for (int c = 0; c < 16 && first + c < len; c++)
            if (bm[(first + c) >> 5] >> ((first + c) & 31) & 1u)
                cv_round(RL_X + c * RL_CW + 2, base + 3, RL_CW - 3, 5, 2, ink);
    }
    if (mm)
        mm_strip(trk, RL_Y + rows * rh + 1, RL_H - rows * rh - 1, len, first, at);
    main_blit();
}

/* the engines' pictures */
/* the engines' pictures: each follows its four knobs (p[TP_E1..E4], 0..127), redrawn as they turn */
static float weft_pic_v(float ph, float d, float kd, float kd2, float mo, float r, int reso)   /* synth.c weft_wave */
{
    float qs = ph < d ? ph * kd : 0.5f + (ph - d) * kd2;
    float qp = ph < 0.5f ? fm_minf(ph * kd, 0.5f) : 0.5f + fm_minf((ph - 0.5f) * kd, 0.5f);
    if (!reso)
        return fm_sin_turns(qs + (qp - qs) * mo + 0.25f);
    {
        float pl = fm_sin_turns(qp + 0.25f), rs = (1.0f - ph) * fm_sin_turns(r * qs);
        return pl + (rs - pl) * mo;
    }
}
/* the engine pictures move while the track sounds and rest when it is quiet: their clock (pic_f) runs only then, and
 * pic_lvl is the track's level (eng_peak, held and falling: a plucked string rings and settles with its note) */
static uint32_t pic_f;
static float pic_lvl;
static void pic_wave(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    /* the table's sixteen frames stacked front (scan 0) to back, faint; the frame scan reads drawn bright at its place
     * in the stack, bent as bend bends the phase (synth.c wt_run) and pushed by ripple's second cycle, which slides
     * while the track sounds */
    int t = p[TP_E1];
    enum { WT_PIC = 16 };
    float scan = (float)p[TP_E2] / 127.0f, wp = 0.5f + (float)p[TP_E3] / 127.0f * 0.45f, dr = (float)p[TP_E4] / 127.0f;
    float ka = 0.5f / wp, kb = 0.5f / (1.0f - wp), depth = dr * dr * 0.6f;
    float rate = dr > 0.001f ? fm_exp2f(-7.0f + 8.0f * dr) : 0.0f, mp0 = (float)f / 90.0f;
    int32_t dx = 40, dy = 22, ww = w - dx;
    float amp = (float)(h - dy - 6) / 2.0f, cy0 = (float)(y0 + h) - amp - 3.0f;
    if (wt_missing(t)) {                             /* (the installer writes them after an update) */
        text_c(x0 + w / 2, y0 + h / 2 - 8, &FONT_S, "reinstall LOOM-8", K_DIM);
        return;
    }
    for (int fr = WT_PIC - 1; fr >= 0; fr--) {    /* (16 waves in the stack: the table's 8 frames and the crossfades
                                                  * between them, as wt_value scans it) */
        pen_t pn = {0};
        float d = (float)fr / (float)(WT_PIC - 1), ox = (float)x0 + d * (float)dx, cy = cy0 - d * (float)dy;
        for (int32_t x = 0; x <= ww; x += 3)
            pen_to(&pn, ox + (float)x, cy - wt_value(t, d, (float)x / (float)ww) * amp, K_FAINT);
    }
    {
        pen_t pn = {0};
        float ox = (float)x0 + scan * (float)dx, cy = cy0 - scan * (float)dy;
        for (int32_t x = 0; x <= ww; x++) {
            float ph = (float)x / (float)ww, q = ph < wp ? ph * ka : 0.5f + (ph - wp) * kb;
            if (rate > 0.0f)
                q += depth * fm_sin_turns(mp0 + ph * rate);
            pen_to(&pn, ox + (float)x, cy - wt_value(t, scan, q) * amp, K_NOW);
        }
    }
}
static void pic_rayon(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    /* bright: the ring's size; ratio: the modulator's orbit; edge: its dots; wobble: its speed */
    /* (the ring and the dots round it together fill the picture's height at the most: r1 + r2 <= half of it, less 3) */
    float cx = (float)(x0 + w / 2), cy = (float)(y0 + h / 2), rm = (float)(h / 2 - 3);
    float r2 = rm * (0.12f + 0.2f * (float)p[TP_E2] / 127.0f), r1 = (rm - r2) * (0.6f + 0.4f * (float)p[TP_E1] / 127.0f);
    float k = (float)f * (1.0f + (float)(p[TP_E4] / 32)) / 64.0f;
    uint32_t dots = 4u + p[TP_E3] / 10u;
    pen_t ring = {0};
    for (int i = 0; i <= 64; i++) {
        float t = (float)i / 64.0f;
        pen_to(&ring, cx + fm_sin_turns(t + 0.25f) * r1, cy + fm_sin_turns(t) * r1, K_DIM);
    }
    {
        float mx = cx + fm_sin_turns(k + 0.25f) * r1, my = cy + fm_sin_turns(k) * r1;
        cv_linef(cx, cy, mx, my, K_DIM, 1.2f);
        for (uint32_t j = 0; j < dots; j++) {
            float t = (float)j / (float)dots;
            cv_dotf(mx + fm_sin_turns(t + 0.25f) * r2, my + fm_sin_turns(t) * r2, 1.3f, K_NOW);
        }
    }
}
static void pic_organ(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    /* the six drawbars (stops and pedal) pulled out to the right (synth.c organ_bars), each as far as its level, its
     * footage at its left; the rotor at the right: a horn turning at rate, as wide as its amount (still at 1) */
    static const char *const FT[6] = {"16", "8", "4", "2 2/3", "2", "1 1/3"};
    float bars[6];
    const int32_t rh = h / 6, bh = rh - 4, lw = 46, rw = 66, bl = w - lw - rw - 4;
    const int32_t rr = 22, rx = x0 + w - rw / 2, ry = y0 + (h - 20) / 2;
    int amt = p[TP_E3] < 1 ? 1 : p[TP_E3] > 8 ? 8 : p[TP_E3], rate = p[TP_E4] < 1 ? 1 : p[TP_E4] > 8 ? 8 : p[TP_E4];
    organ_bars(p, bars);
    for (int k = 0; k < 6; k++) {
        int32_t y = y0 + k * rh, v = 6 + (int32_t)(bars[k] * (float)(bl - 6) + 0.5f);
        text_r(x0 + lw - 8, cap_y(y, bh, &FONT_S), &FONT_S, FT[k], K_DIM);
        cv_round(x0 + lw, y, bl, bh, 3, K_PANEL2);
        cv_round(x0 + lw, y, v, bh, 3, k == 1 ? K_NOW : K_DIM);
        cv_rect(x0 + lw + v - 5, y + 3, 2, bh - 6, K_BG);   /* the bar's handle */
    }
    {
        float a = amt > 1 ? (float)f * 0.012f * (float)rate : 0.0f;   /* (rate 1..8: 0.5 .. 8 Hz, drawn slower) */
        float r = 6.0f + (float)(amt - 1) * 2.0f;
        pen_t ring = {0};
        for (int i = 0; i <= 32; i++) {
            float t = (float)i / 32.0f;
            pen_to(&ring, (float)rx + fm_sin_turns(t + 0.25f) * (float)rr, (float)ry + fm_sin_turns(t) * (float)rr, K_LINE);
        }
        cv_linef((float)rx - fm_sin_turns(a + 0.25f) * r, (float)ry - fm_sin_turns(a) * r * 0.4f,
                 (float)rx + fm_sin_turns(a + 0.25f) * r, (float)ry + fm_sin_turns(a) * r * 0.4f, K_NOW, 2.0f);
        text_c(rx, ry + rr + 4, &FONT_S, "rotor", K_DIM);
    }
}
static float knit_y(float fr, const uint8_t *p, int osc2);
/* knit (Engine and Osc 2, one picture): osc 1's wave (saw .. square .. pulse) a line a voice, the voices drifting apart
 * as detune opens (one voice: its slow drift) and fanned up and down as width opens; osc 2 at its interval and fine
 * tune, its own wave (when heard: its level on Levels). The page's oscillator bright and on top (o2: Osc 2's), the
 * other faint */
static void pic_knit(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f, int o2)
{
    static const float OFF[7] = {0.0f, 0.3f, -0.3f, 0.6f, -0.6f, 1.0f, -1.0f};
    int n = p[TP_E3] < 1 ? 1 : p[TP_E3] > 7 ? 7 : p[TP_E3], on = p[TP_X2] > 0;
    float det = (float)p[TP_E2] / 127.0f, amp = (float)h * 0.3f, fan = (float)p[TP_E4] / 127.0f * ((float)h / 2.0f - amp - 2.0f);
    float ratio = fm_exp2f(((float)clampi((int)p[TP_X1] - 64, -24, 24) + (float)((int)p[TP_O2FINE] - 64) * 0.01f) * (1.0f / 12.0f));
    cv_rect(x0, y0 + h / 2, w, 1, K_LINE);
    for (int k = 0; k < 2; k++) {                    /* the other oscillator first, the page's on top */
        if ((k == 0) == (o2 != 0)) {                 /* osc 1: its voices, the centre one last */
            for (int j = n - 1; j >= 0; j--) {
                pen_t pn = {0};
                float o = n > 1 ? OFF[j] : 0.0f, drift = n > 1 ? o * det * (float)f / 24.0f : det * 0.1f * fm_sin_turns((float)f / 97.0f);
                float cy = (float)(y0 + h / 2) - o * fan;
                uint16_t col = o2 ? K_FAINT : j == 0 ? K_NOW : K_DIM;
                for (int32_t x = 0; x <= w; x++) {
                    float ph = (float)x / (float)w * 3.0f + drift;
                    pen_to(&pn, (float)(x0 + x), cy - knit_y(ph - fm_floorf(ph), p, 0) * amp, col);
                }
            }
        } else if (on || o2) {                       /* osc 2 (off: on its own page only, dim) */
            pen_t pn = {0};
            for (int32_t x = 0; x <= w; x++) {
                float ph = (float)x / (float)w * 3.0f * ratio;
                pen_to(&pn, (float)(x0 + x), (float)(y0 + h / 2) - knit_y(ph - fm_floorf(ph), p, 1) * amp,
                       !o2 ? K_FAINT : on ? K_NOW : K_DIM);
            }
        }
    }
}
/* acid: three cycles of its wave (saw, or the 303's square) through a resonant low-pass at its cutoff, opened by its env
 * mod as a note's start does: the resonance rings at each edge; the decay's curve dim behind */
static void pic_acid(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p)
{
    const int sq = p[TP_E1] & 1;
    const float cut = (float)p[TP_CUT] / 127.0f, res = (float)p[TP_RES] / 127.0f, env = (float)p[TP_FENV] / 127.0f;
    const float dec = (float)p[TP_D] / 127.0f, amp = (float)h * 0.28f, cy = (float)(y0 + h / 2);
    const float g = 0.03f + 0.25f * cut * cut + 0.2f * env, q = 2.0f - 1.85f * res;
    float lo = 0.0f, bp = 0.0f;
    pen_t pe = {0}, pn = {0};
    cv_rect(x0, y0 + h / 2, w, 1, K_LINE);
    for (int32_t x = 0; x <= w; x++) {               /* the decay: from the top, falling over 0.2 .. 2 s */
        float t = (float)x / (float)w;
        pen_to(&pe, (float)(x0 + x), (float)(y0 + 4) + (float)(h - 8) * (1.0f - fm_expf(-t * (5.0f - 4.0f * dec))), K_LINE);
    }
    for (int pass = 0; pass < 2; pass++)             /* (the first pass settles the filter: the second is drawn) */
        for (int32_t x = 0; x <= w; x++) {
            float ph = (float)x / (float)w * 3.0f, fr = ph - fm_floorf(ph);
            float in = sq ? (fr < 0.5f ? 1.0f : -1.0f) : 1.0f - 2.0f * fr, hi;
            for (int k = 0; k < 2; k++) {            /* a state-variable low-pass, twice a pixel */
                hi = in - lo - q * bp;
                bp += g * hi;
                lo += g * bp;
            }
            if (pass)
                pen_to(&pn, (float)(x0 + x), cy - fm_clampf(lo, -1.6f, 1.6f) * amp, K_NOW);
        }
}
/* cane: the model's instrument. pluck: a string bent at color's place, swinging (longer at a higher timbre); bow:
 * the string and the bow across it at color's place, heavier with timbre; reed and flute: the tube and its
 * holes, the breath's specks at the mouth (fewer as timbre steadies it), the flute's embouchure at color; bell:
 * the bell and its rings (more as timbre lengthens them); drum: the head, its ripples; damp dims the ink */
static inline float pic_wrap(float x) { return x - fm_floorf(x); }
static void pic_cane(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    int md = p[TP_E1] < NCANE ? p[TP_E1] : 0;
    float tb = (float)p[TP_E2] / 127.0f, co = (float)p[TP_E3] / 127.0f, cy = (float)(y0 + h / 2);
    float xl = (float)(x0 + 8), xr = (float)(x0 + w - 8), xp = xl + (0.1f + 0.8f * co) * (xr - xl);
    uint16_t ink = p[TP_E4] > 64 ? K_DIM : K_NOW;
    uint32_t r = 77u ^ (f / 2);
    pen_t pn = {0};
    if (md <= 1) {                                   /* a string between its nut and its bridge */
        float a = (float)h * 0.42f * fm_sin_turns((float)f * 0.09f) * (md ? 0.25f : 0.3f + 0.7f * tb) * pic_lvl;
        int32_t nh = h * 3 / 10;                     /* (the nut and the bridge) */
        cv_round(x0 + 2, (int32_t)cy - nh / 2, 6, nh, 2, K_DIM);
        cv_round(x0 + w - 8, (int32_t)cy - nh / 2, 6, nh, 2, K_DIM);
        pen_to(&pn, xl, cy, ink);
        if (md == 0) {
            pen_to(&pn, xp, cy - a, ink);
        } else {
            for (int k = 1; k <= 16; k++) {           /* the bowed string's swing, a lens */
                float t = (float)k / 16.0f;
                pen_to(&pn, xl + t * (xr - xl), cy - a * fm_sin_turns(t * 0.5f), ink);
            }
            cv_round((int32_t)xp - 2 - (int32_t)(tb * 3.0f), y0 + 4, 4 + (int32_t)(tb * 6.0f), h - 8, 3, K_DIM);
        }
        pen_to(&pn, xr, cy, ink);
    } else if (md <= 3) {                            /* a tube, its holes; the breath at its mouth */
        int32_t th = md == 2 ? h * 46 / 100 : h * 3 / 10, tx = x0 + 34, tw = w - 40;
        cv_frame(tx, (int32_t)cy - th / 2, tw, th, th / 2, ink, K_BG);
        for (int k = 0; k < 6; k++)
            cv_dotf((float)(tx + tw / 3 + k * (tw * 2 / 3 - 12) / 5), cy, md == 2 ? 4.5f : 3.2f, ink);
        if (md == 2) {                               /* the reed's mouthpiece */
            pen_to(&pn, (float)tx, cy - (float)th * 0.35f, ink);
            pen_to(&pn, (float)(tx - 16), cy - (float)th * 0.12f, ink);
            pen_to(&pn, (float)(tx - 16), cy + (float)th * 0.12f, ink);
            pen_to(&pn, (float)tx, cy + (float)th * 0.35f, ink);
        } else {                                     /* the embouchure, at color's place along the head */
            cv_round(tx + 6 + (int32_t)(co * 16.0f), (int32_t)cy - 6, 12, 12, 6, K_DIM);
        }
        for (int k = 0; k < 4 + (int)((1.0f - tb) * 20.0f); k++) {
            r = r * 1664525u + 1013904223u;
            cv_rect(x0 + 2 + (int32_t)((r >> 8) % 26u), (int32_t)cy - th / 2 + (int32_t)((r >> 20) % (uint32_t)th), 2, 2, K_DIM);
        }
    } else if (md == 4) {                            /* the bell, its clapper swinging, its rings */
        float bx = (float)(x0 + w / 2), sw = 3.0f * fm_sin_turns((float)f * 0.05f);
        for (int k = 0; k <= 20; k++) {
            float t = (float)k / 20.0f, half = 1.4f * (8.0f + 26.0f * t * t * t + 6.0f * t);
            pen_to(&pn, bx - half, (float)(y0 + 6) + t * (float)(h - 22), ink);
        }
        pen_up(&pn);
        for (int k = 0; k <= 20; k++) {
            float t = (float)k / 20.0f, half = 1.4f * (8.0f + 26.0f * t * t * t + 6.0f * t);
            pen_to(&pn, bx + half, (float)(y0 + 6) + t * (float)(h - 22), ink);
        }
        cv_line(x0 + w / 2 - 56, y0 + h - 16, x0 + w / 2 + 56, y0 + h - 16, ink);
        cv_dotf(bx + sw, (float)(y0 + h - 10), 4.5f, K_DIM);
        for (int k = 0; k < 1 + (int)(tb * 4.0f); k++) {
            float rr = 66.0f + (float)((int)(f * 2u + (uint32_t)k * 9u) % 36);
            cv_rect((int32_t)(bx + rr), y0 + h / 2 - 4, 1, 8, K_FAINT);
            cv_rect((int32_t)(bx - rr), y0 + h / 2 - 4, 1, 8, K_FAINT);
        }
    } else {                                         /* the drum: its head, the ripples a strike sends */
        float dx = (float)(x0 + w / 2), dy = (float)(y0 + 24), ex = 92.0f, ey = 16.0f;
        for (int k = 0; k <= 32; k++)
            pen_to(&pn, dx + ex * fm_sin_turns((float)k / 32.0f + 0.25f), dy + ey * fm_sin_turns((float)k / 32.0f), ink);
        cv_line((int32_t)(dx - ex), (int32_t)dy, (int32_t)(dx - ex + 6), y0 + h - 6, ink);
        cv_line((int32_t)(dx + ex), (int32_t)dy, (int32_t)(dx + ex - 6), y0 + h - 6, ink);
        cv_line((int32_t)(dx - ex + 6), y0 + h - 6, (int32_t)(dx + ex - 6), y0 + h - 6, ink);
        {
            float g = (float)(f % 24u) / 24.0f;
            pen_up(&pn);
            for (int k = 0; k <= 24; k++)
                pen_to(&pn, dx + g * ex * fm_sin_turns((float)k / 24.0f + 0.25f), dy + g * ey * fm_sin_turns((float)k / 24.0f),
                       co > 0.5f ? K_DIM : K_FAINT);
        }
    }
}
/* voile: the voice's spectrum: its formants as peaks over the note's harmonics (vosim: timbre's and color's;
 * vowel and choir: the vowel's along timbre, color moving them; whisper: two, sharper with timbre, apart by
 * color), the breath as specks under them */
static void pic_voile(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    int md = p[TP_E1] < NVOILE ? p[TP_E1] : 0, np = md == 0 || md == 3 ? 2 : md == 1 ? 3 : 5;
    float tb = (float)p[TP_E2] / 127.0f, co = (float)p[TP_E3] / 127.0f, cx[5], wd, base = (float)(y0 + h - 4);
    uint32_t r = 31u ^ (f / 3);
    pen_t pn = {0};
    if (md == 0) {
        cx[0] = tb;
        cx[1] = co;
    } else if (md == 3) {
        cx[0] = 0.3f;
        cx[1] = fm_clampf(0.3f + (co - 0.5f) * 0.9f, 0.02f, 0.98f);
    } else {
        float sh = 0.8f + 0.4f * co;
        for (int k = 0; k < np; k++)
            cx[k] = fm_minf((0.08f + 0.19f * (float)k + 0.08f * fm_sin_turns(tb * 0.8f + (float)k * 0.31f)) * sh, 0.97f);
    }
    wd = md == 3 ? 0.012f + (1.0f - tb) * 0.05f : 0.035f;
    if (md != 3)
        for (int32_t x = 6; x < w; x += 12)          /* the harmonics */
            cv_rect(x0 + x, y0 + 30, 1, h - 34, K_PANEL2);
    for (int32_t x = 0; x <= w; x += 2) {
        float t = (float)x / (float)w, y = 0.0f;
        for (int k = 0; k < np; k++) {
            float d = (t - cx[k]) / wd;
            y += fm_expf(-d * d) / (1.0f + 0.5f * (float)k);
        }
        pen_to(&pn, (float)(x0 + x), base - fm_minf(y, 1.2f) * (float)(h - 14), K_NOW);
    }
    for (int k = 0; k < p[TP_E4] / 3; k++) {
        r = r * 1664525u + 1013904223u;
        cv_rect(x0 + (int32_t)((r >> 8) % (uint32_t)w), y0 + h - 4 - (int32_t)((r >> 20) % 24u), 2, 2, K_DIM);
    }
}
/* the sample engine: the sample's waveform (each column its lowest and highest), the region that plays bright,
 * the rest faint, the loop's ends marked; its name, root and the mode above */
static int8_t smp_col_lo[200], smp_col_hi[200];
static int smp_col_for = -1;
static uint32_t smp_col_bank;
#define SLV_W 200                                    /* (the three sample pictures' width) */
static void smp_columns(int idx, const smp_t *sm, int vw, int vx)   /* SLV_W columns from vx, of vw for the whole sample
                                                  * (3,200 at most: in 32 bits), kept till others are asked for */
{
    smp_cache_t c;
    const int key = idx | vw << 7 | vx << 19;
    if (key == smp_col_for && smp_gen == smp_col_bank)
        return;
    smp_col_for = key;
    smp_col_bank = smp_gen;
    smp_cache_reset(&c);
    for (int x = 0; x < SLV_W; x++) {
        int32_t i0 = (int32_t)((uint32_t)(vx + x) * sm->n / (uint32_t)vw);
        int32_t i1 = (int32_t)((uint32_t)(vx + x + 1) * sm->n / (uint32_t)vw);
        float lo = 0.0f, hi = 0.0f;
        for (int32_t i = i0; i < i1 || i == i0; i++) {
            float v = smp_one(&c, sm, i);
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
        smp_col_lo[x] = (int8_t)(lo * 127.0f);
        smp_col_hi[x] = (int8_t)(hi * 127.0f);
    }
}
/* what an empty sample's picture says: a moved factory sample (a break since 0.7, the rest on the FM-1 since 0.8:
 * the installer puts them in the bank) is installed from the samples page */
static const char *smp_missing(int idx)
{
    return idx >= smp_factory() ? "load a sample on the samples page"
         : idx >= SMP_BREAK && idx < SMP_BREAK + SMP_NBREAK ? "add the breaks on the samples page"
         : "add sounds on the samples page";
}
static __attribute__((noinline)) void smp_col(int32_t x0, int32_t x, int32_t cy, int32_t wh, uint16_t c)
{                                                /* (the waveform's column x, in color c) */
    int32_t yl = cy - smp_col_hi[x] * (wh / 2 - 1) / 127, yh = cy - smp_col_lo[x] * (wh / 2 - 1) / 127;
    cv_rect(x0 + x, yl, 1, yh - yl + 1, c);
}
static __attribute__((noinline)) void smp_none(int32_t xm, int32_t cy, int idx)   /* (the three sample pictures') */
{
    text_c(xm, cy - 16, &FONT_S, smp_name(idx), K_DIM);
    const char *m = smp_missing(idx);            /* (large type without its faces: the widest reaches the edges) */
    text_c(xm, cy + 4, &FONT_S, m, K_DIM);
}
static void pic_sample(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p)
{
    int idx = smp_index(p), mode = p[TP_E4] % NSM;
    const smp_t *sm = smp_get(idx);
    int32_t wy = y0 + 20 + LARGE, wh = h - 22, cy = wy + wh / 2;
    char t[40], *e;
    static const char *const MODE_ARROW[NSM] = {"one-shot", "loop", "reverse", "back and forth"};
    if (!sm) {
        smp_none(x0 + w / 2, cy, idx);
        return;
    }
    e = s_cat(t, sm->name);
    e = s_cat(e, ", root ");
    e = note_name(sm->root, e);
    s_cat(pg_a, t);
    s_cat(pg_b, MODE_ARROW[mode]);
    smp_columns(idx, sm, SLV_W, 0);
    {
        float n = (float)sm->n, s0 = (float)p[TP_E2] * (1.0f / 127.0f), s1;
        int32_t xa, xb, la = -1, lb = -1;
        s0 = (s0 > 0.99f ? 0.99f : s0) * n;
        s1 = s0 + (n - s0) * (float)p[TP_E3] * (1.0f / 127.0f);
        if (s1 < s0 + 32.0f)
            s1 = s0 + 32.0f;
        xa = (int32_t)(s0 * (float)w / n);
        xb = (int32_t)(s1 * (float)w / n);
        if ((mode == SM_LOOP || mode == SM_PINGPONG) && sm->le > sm->ls && (float)sm->ls >= s0 && (float)sm->le <= s1) {
            la = (int32_t)((float)sm->ls * (float)w / n);
            lb = (int32_t)((float)sm->le * (float)w / n);
        }
        if ((mode == SM_LOOP || mode == SM_PINGPONG) && (p[TP_X1] || p[TP_X2])) {   /* the loop page's (synth.c smp_prep) */
            float ls = s0 + (s1 - s0 - 32.0f) * (float)p[TP_X1] * (1.0f / 127.0f), le;
            if (p[TP_X2])
                le = ls + (s1 - ls) * (float)p[TP_X2] * (1.0f / 127.0f);
            else if (sm->le > sm->ls && (float)sm->ls >= ls && (float)sm->le <= s1)
                le = (float)sm->le;
            else
                le = s1;
            if (le < ls + 32.0f)
                le = ls + 32.0f;
            la = (int32_t)(ls * (float)w / n);
            lb = (int32_t)(le * (float)w / n);
        }
        cv_rect(x0, cy, w, 1, K_LINE);
        if (xb > xa)
            cv_rect(x0 + xa, wy, xb - xa, wh, K_TINT);
        for (int32_t x = 0; x < w && x < 200; x++) {
            smp_col(x0, x, cy, wh, x >= xa && x < xb ? K_NOW : K_FAINT);
        }
        if (la >= 0) {
            cv_rect(x0 + la, wy, 1, wh, K_TEXT);
            cv_rect(x0 + lb - 1, wy, 1, wh, K_TEXT);
        }
        if (mode == SM_REVERSE)                      /* where it starts: the region's end */
            cv_round(x0 + xb - 3, wy, 6, 6, 3, K_TEXT);
        else
            cv_round(x0 + xa - 3 < x0 ? x0 : x0 + xa - 3, wy, 6, 6, 3, K_TEXT);
    }
}

/* tulle: the sample's waveform (faint), where its grains come from tinted (the position, spray's width about it) and
 * bright, a grain's length marked under the position; above, the sample's name and the grains: how many a second, how
 * long, and the scan's arrow when it moves */
#define TL_SHOWN 16                                  /* grains drawn at most (four notes of four) */
static int32_t tl_gpos[TL_SHOWN];                    /* the grains sounding, as draw_engine read them */
static uint8_t tl_glvl[TL_SHOWN];
static int tl_ng;
static void pen_oval(float cx, float cy, float rx, float ry, uint16_t c)   /* an ellipse, 24 strokes */
{
    pen_t pn = {0};
    for (int k = 0; k <= 24; k++)
        pen_to(&pn, cx + rx * fm_sin_turns((float)k / 24.0f + 0.25f), cy + ry * fm_sin_turns((float)k / 24.0f), c);
}
/* lace: the thing that rings, by its material (a bar on its cords, the marimba's over its tube, a wood block, a church
 * bell on its headstock and wheel, a wine glass, a plate with sand on it, a string, a gong on its frame), shaking as it
 * sounds (pic_lvl), and what sets it ringing at the struck place (position): a mallet that falls as a note strikes (its
 * head soft and fuzzy or small and hard by hardness), a breath of noise, a bow sawing. bright: sparks off the struck
 * place as it sounds, more and longer; damp: a felt pad pressed on it, wider */
static void pic_lace(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    int m = p[TP_E1] < NLACE ? p[TP_E1] : NLACE - 1, ex = p[TP_X1] % 3;
    float lv = pic_lvl, pos = 0.03f + 0.47f * (float)p[TP_E4] / 127.0f, cx = (float)(x0 + w / 2);
    float cy = (float)(y0 + h / 2), sh = lv * fm_sin_turns((float)f * 0.37f), sx = cx, sy = cy, k8 = (float)h / 88.0f;
    float br = (float)p[TP_E2] / 127.0f, dp = (float)p[TP_E3] / 127.0f, hd = (float)p[TP_X4] / 127.0f, dx = cx, dy = cy;
    uint16_t ink = K_NOW;
    pen_t a = {0}, b = {0};
    if (m == 0 || m == 1 || m == 6) {            /* a bar (its first mode: the ends up, the middle down) */
        float len = m == 6 ? 110.0f : 196.0f, t = m == 6 ? (float)h * 0.4f : (float)h * 0.2f, l = cx - len * 0.5f,
              top = cy - (m == 1 ? 14.0f * k8 : t * 0.5f);
        if (m == 1)                              /* (the marimba's tube) */
            cv_frame((int32_t)cx - 11, (int32_t)(top + t + 4.0f), 22, y0 + h - 4 - (int32_t)(top + t + 4.0f), 6, K_DIM, K_BG);
        for (int k = 0; k <= 20; k++) {
            float u = (float)k / 20.0f, d = (m == 6 ? 2.0f : 7.0f) * sh * fm_sin_turns(u + 0.25f);
            pen_to(&a, l + u * len, top + d, ink);
            pen_to(&b, l + u * len, top + t + d, ink);
        }
        cv_line((int32_t)l, (int32_t)(top + 7.0f * sh), (int32_t)l, (int32_t)(top + t + 7.0f * sh), ink);
        cv_line((int32_t)(l + len), (int32_t)(top + 7.0f * sh), (int32_t)(l + len), (int32_t)(top + t + 7.0f * sh), ink);
        if (m == 6)                              /* (the block's slit, its base) */
            cv_rect((int32_t)l + 8, (int32_t)(top + t * 0.5f), (int32_t)len - 16, 2, K_DIM),
            cv_rect((int32_t)l - 10, (int32_t)(top + t + 3.0f), (int32_t)len + 20, 1, K_LINE);
        else
            for (int k = 0; k < 2; k++)          /* (the cords at its nodes) */
                cv_dotf(l + len * (k ? 0.776f : 0.224f), top + t + 4.0f, 3.0f, K_DIM);
        sx = l + pos * len;
        sy = top;
        dx = l + len * 0.88f;
        dy = top + 7.0f * sh;
    } else if (m == 2) {                         /* a church bell: squat, hung from its headstock on a beam, its wheel
                                                  * beside, swinging on the pivot */
        float tp = (float)y0 + 12.0f * k8, ht = (float)h - 20.0f * k8, sw = 5.0f * sh;
        cv_rect((int32_t)cx - 50, y0 + 3, 100, 4, K_DIM);                       /* the beam */
        cv_round((int32_t)cx - 12, (int32_t)tp - 6, 24, 6, 2, K_DIM);          /* the headstock */
        pen_oval(cx + 34.0f, (float)y0 + 5.0f + 9.0f * k8, 9.0f * k8, 9.0f * k8, K_FAINT);   /* the wheel */
        for (int k = 0; k <= 8; k++)             /* (its crown, rounded) */
            pen_to(&a, cx - 20.0f + 5.0f * (float)k, tp - 5.0f * k8 * fm_sin_turns(0.0625f * (float)k), ink);
        pen_up(&a);
        for (int k = 0; k <= 16; k++) {          /* (its waist, then the flare to the lip) */
            float t = (float)k / 16.0f, t2 = t * t, hw = 20.0f + 6.0f * t + 15.0f * t2 * t2 * t, x = cx + sw * t;
            pen_to(&a, x - hw, tp + t * ht, ink);
            pen_to(&b, x + hw, tp + t * ht, ink);
        }
        cv_line((int32_t)(cx + sw - 41.0f), (int32_t)(tp + ht), (int32_t)(cx + sw + 41.0f), (int32_t)(tp + ht), ink);
        cv_line((int32_t)(cx + sw - 38.0f), (int32_t)(tp + ht - 4.0f), (int32_t)(cx + sw + 38.0f), (int32_t)(tp + ht - 4.0f),
                K_DIM);                                                         /* (its sound bow) */
        sx = cx + sw + 39.0f - 22.0f * pos;
        sy = tp + ht - 8.0f;
        dx = cx + sw - 30.0f;
        dy = tp + ht - 8.0f;
    } else if (m == 3) {                         /* a wine glass: its rim an ellipse breathing in and out (its mode) */
        float rim = (float)y0 + 14.0f * k8, rx = 26.0f + 3.0f * sh, bh = 36.0f * k8;
        pen_oval(cx, rim, rx, 4.0f - 1.5f * sh, ink);
        for (int k = 0; k <= 14; k++) {
            float u = (float)k / 14.0f, hw = rx * fm_sqrtf(fm_maxf(1.0f - u * u, 0.0f)) * (1.0f - 0.1f * u);
            pen_to(&a, cx - hw, rim + u * bh, ink);
            pen_to(&b, cx + hw, rim + u * bh, ink);
        }
        cv_line((int32_t)cx, (int32_t)(rim + bh), (int32_t)cx, y0 + h - 8, ink);
        pen_oval(cx, (float)(y0 + h - 7), 16.0f, 2.5f, ink);
        sx = cx + rx * (1.0f - 2.0f * pos);
        sy = rim;
        dx = cx - rx * 0.6f;
        dy = rim + bh * 0.5f;
    } else if (m == 4) {                         /* a plate seen from above, sand gathering on its nodal lines */
        float pl = cx - 100.0f, pt = (float)y0 + 8.0f, pw = 200.0f, ph = (float)h - 18.0f;
        int na = 1 + (int)(pos * 6.0f), nb = na + 2;
        cv_frame((int32_t)pl, (int32_t)(pt + sh), (int32_t)pw, (int32_t)ph, 3, ink, K_BG);
        for (int gx = 1; gx < 52; gx++)
            for (int gy = 1; gy < 18; gy++) {
                float u = (float)gx / 52.0f, v = (float)gy / 18.0f;
                float z = fm_sin_turns(0.5f * (float)na * u) * fm_sin_turns(0.5f * (float)nb * v) -
                          fm_sin_turns(0.5f * (float)nb * u) * fm_sin_turns(0.5f * (float)na * v);
                if (fm_fabsf(z) < 0.12f + 0.1f * lv)
                    cv_rect((int32_t)(pl + u * pw), (int32_t)(pt + sh + v * ph), 1, 1, lv > 0.1f ? K_NOW : K_DIM);
            }
        sx = pl + pw * pos;
        sy = pt;
        dx = pl + pw * 0.85f;
        dy = pt + sh;
    } else if (m == 5) {                         /* a string between its pegs, its first two modes */
        float l = cx - 100.0f, len = 200.0f, sy0 = cy + 8.0f;
        cv_round((int32_t)l - 6, (int32_t)sy0 - 12, 6, 24, 2, K_DIM);
        cv_round((int32_t)(l + len), (int32_t)sy0 - 12, 6, 24, 2, K_DIM);
        for (int k = 0; k <= 24; k++) {
            float u = (float)k / 24.0f;
            pen_to(&a, l + u * len, sy0 + 14.0f * sh * fm_sin_turns(0.5f * u) +
                                    5.0f * lv * fm_sin_turns(u) * fm_sin_turns((float)f * 0.21f), ink);
        }
        sx = l + pos * len;
        sy = sy0;
        dx = l + len * 0.92f;
        dy = sy0;
    } else if (m == 8) {                         /* a singing bowl on its cushion, its rim breathing (its pairs beat) */
        float rim = cy - 14.0f * k8, rx = 62.0f + 4.0f * sh, bh = 38.0f * k8;
        pen_oval(cx, rim, rx, 7.0f - 2.5f * sh, ink);
        for (int k = 0; k <= 14; k++) {
            float u = (float)k / 14.0f, hw = rx * fm_sqrtf(fm_maxf(1.0f - u * u * 0.85f, 0.0f));
            pen_to(&a, cx - hw, rim + u * bh, ink);
            pen_to(&b, cx + hw, rim + u * bh, ink);
        }
        cv_line((int32_t)(cx - 22.0f), (int32_t)(rim + bh), (int32_t)(cx + 22.0f), (int32_t)(rim + bh), ink);
        cv_round((int32_t)cx - 46, (int32_t)(rim + bh + 1.0f), 92, (int32_t)(8.0f * k8) + 2, 4, K_DIM);   /* its cushion */
        sx = cx + rx * (1.0f - 2.0f * pos);
        sy = rim;
        dx = cx - rx * 0.5f;
        dy = rim + bh * 0.6f;
    } else {                                     /* a gong on its frame, its rim trembling */
        float gy = cy + 3.0f * k8, r = 32.0f * k8;
        cv_rect((int32_t)cx - 84, y0 + 4, 168, 2, K_DIM);
        cv_rect((int32_t)cx - 84, y0 + 4, 2, h - 6, K_DIM);
        cv_rect((int32_t)cx + 82, y0 + 4, 2, h - 6, K_DIM);
        cv_line((int32_t)cx - 40, y0 + 6, (int32_t)cx - 10, (int32_t)(gy - r), K_DIM);   /* (the cords) */
        cv_line((int32_t)cx + 40, y0 + 6, (int32_t)cx + 10, (int32_t)(gy - r), K_DIM);
        for (int k = 0; k <= 32; k++) {
            float t = (float)k / 32.0f, rr = r + 2.0f * sh * fm_sin_turns(3.0f * t + (float)f * 0.05f);
            pen_to(&a, cx + rr * fm_sin_turns(t + 0.25f), gy + rr * fm_sin_turns(t), ink);
        }
        pen_oval(cx, gy, 7.0f * k8, 7.0f * k8, ink);
        pen_oval(cx, gy, (18.0f + 2.0f * lv) * k8, (18.0f + 2.0f * lv) * k8, K_FAINT);
        sx = cx - r * (1.0f - 2.0f * pos) * 0.9f;
        sy = gy;
        dx = cx + r * 0.5f;
        dy = gy + r * 0.6f;
    }
    if (dp > 0.08f)                              /* damp: a felt pad on it */
        cv_round((int32_t)(dx - 2.0f - 7.0f * dp), (int32_t)dy - 3, (int32_t)(4.0f + 14.0f * dp), 6, 3, K_DIM);
    if (lv > 0.05f)                              /* bright: sparks off the struck place */
        for (int k = 0; k < 2 + (int)(br * 6.0f); k++) {
            float an = 0.55f + 0.4f * ((float)k / 7.0f) + 0.03f * fm_sin_turns((float)f * 0.13f + (float)k),
                  r0 = 6.0f, r1 = 6.0f + (4.0f + 12.0f * br) * lv;
            cv_line((int32_t)(sx + r0 * fm_sin_turns(an + 0.25f)), (int32_t)(sy - r0 * fm_sin_turns(an)),
                    (int32_t)(sx + r1 * fm_sin_turns(an + 0.25f)), (int32_t)(sy - r1 * fm_sin_turns(an)), K_FAINT);
        }
    if (ex == 0) {                               /* the mallet: down on the strike, lifting as it rings; its head soft
                                                  * and fuzzy, or small and hard */
        float lift = (1.0f - lv) * 14.0f * k8, hr = 3.0f + 3.0f * (1.0f - hd), hy = sy - 3.0f - hr - lift;
        cv_linef(sx + 26.0f, sy - 30.0f * k8 - lift * 0.5f, sx + 2.0f, hy, K_DIM, 2.0f);
        cv_dotf(sx, hy, hr, K_NOW);
        if (hd < 0.6f)                           /* (yarn) */
            for (int k = 0; k < 10; k++) {
                float t = (float)k / 10.0f, fz = hr + 1.0f + (0.6f - hd) * 3.0f * (0.5f + 0.5f * fm_sin_turns(t * 3.0f + (float)f * 0.05f));
                cv_rect((int32_t)(sx + fz * fm_sin_turns(t + 0.25f)), (int32_t)(hy + fz * fm_sin_turns(t)), 1, 1, K_DIM);
            }
    } else if (ex == 1) {                        /* a breath: specks drifting in */
        for (int k = 0; k < 10; k++) {
            float t = (float)k / 10.0f + (float)f * 0.02f;
            t -= fm_floorf(t);
            cv_dotf(sx - 34.0f + 30.0f * t, sy - 12.0f + 8.0f * t + 3.0f * fm_sin_turns(t * 2.0f + (float)k * 0.3f),
                    1.2f, lv > 0.1f ? K_NOW : K_DIM);
        }
    } else {                                     /* the bow, sawing across the struck place */
        float o = (8.0f + 18.0f * lv) * fm_sin_turns((float)f * 0.03f);
        cv_line((int32_t)(sx - 40.0f + o), (int32_t)sy - 3, (int32_t)(sx + 40.0f + o), (int32_t)sy - 3, K_NOW);
        cv_line((int32_t)(sx - 40.0f + o), (int32_t)sy - 8, (int32_t)(sx + 40.0f + o), (int32_t)sy - 6, K_DIM);
        cv_round((int32_t)(sx + 36.0f + o), (int32_t)sy - 9, 7, 7, 2, K_DIM);
    }
}
/* tartan: the chord as an aurora (after Chordism's): over a few twinkling stars on the background, each voice a curtain of
 * light in the track's ink, hanging at its place in the field, its foot higher for a higher note,
 * as tall and bright as its level (the morphs: the relative levels read first), drifting as the sound plays (pic_f: at
 * rest in silence), more by sway; the chord's name above */
static void tt_curtain(float cx, float half, float foot0, float level, uint16_t ink, float t, float seed, int32_t ytop)
{
    if (level <= 0.01f)
        return;
    for (int32_t x = ((int32_t)(cx - half) + 1) & ~1; x <= (int32_t)(cx + half); x += 2) {   /* (two pixels a column) */
        float u = ((float)x - cx) / half, env, sway;
        int32_t foot, hgt, a0;
        if (x < 0 || x >= 239 || u <= -1.0f || u >= 1.0f)
            continue;
        env = 1.0f - u * u;
        sway = fm_sin_turns((float)x * 0.011f + t * 0.21f + seed) * 0.5f + fm_sin_turns((float)x * 0.031f - t * 0.37f + seed * 2.0f) * 0.5f;
        foot = (int32_t)(foot0 + 5.0f * sway);
        hgt = (int32_t)(level * env * (42.0f + 30.0f * (0.5f + 0.5f * fm_sin_turns((float)x * 0.02f + t * 0.13f + seed * 3.0f))));
        if (foot - hgt < ytop)
            hgt = foot - ytop;
        a0 = (int32_t)(255.0f * fm_minf(1.2f * env, 1.0f) * (0.6f + 0.4f * level));
        for (int32_t y = 0; y <= hgt; y++) {     /* bright at the foot, fading upward (the square of the way up) */
            int32_t k = hgt - y, a = a0 * k / (hgt + 1) * k / (hgt + 1);
            cv_blend(x, foot - y, ink, (uint32_t)a);
            cv_blend(x + 1, foot - y, ink, (uint32_t)a);
        }
        cv_blend(x, foot, K_TEXT, (uint32_t)(80.0f * env * level));   /* (the bright hem) */
        cv_blend(x + 1, foot, K_TEXT, (uint32_t)(80.0f * env * level));
    }
}
static void pic_tartan(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    float semis[4], lvl[4], pan[4], top = 12.0f, t = (float)f * (0.03f + 0.05f * (float)p[TP_KSUB] / 127.0f);
    float life = 0.35f + 0.65f * pic_lvl;
    const uint16_t ink[4] = {K_NOW, K_NOW, K_NOW, K_NOW};   /* (the track's own ink, every voice: its place, height and
                                                      * brightness tell them apart) */
    tartan_voices(p, semis, lvl, pan);
    for (uint32_t i = 0; i < 22u; i++) {         /* the stars, a few twinkling */
        uint32_t r = (i + 7u) * 2654435761u, a = 60u + (r >> 25);
        if ((r >> 12 & 3u) == 0)
            a = (uint32_t)((float)a * (0.55f + 0.45f * fm_sin_turns((float)f * 0.011f + (float)(r & 255u) * 0.01f)));
        cv_blend((int32_t)(r % 240u), y0 + (int32_t)((r >> 8) % (uint32_t)(h / 2)), K_TEXT, a);
    }
    for (int k = 0; k < 4; k++)
        top = fm_maxf(top, semis[k]);
    for (int k = 0; k < 4; k++) {
        float cx = (float)(x0 + 18) + pan[k] * (float)(w - 36), foot = (float)(y0 + h - 8) - semis[k] / top * (float)(h / 3);
        tt_curtain(cx, 40.0f, foot, lvl[k] * life, ink[k], t, (float)k * 0.37f, y0 + 2);
    }
}
static void pic_tulle(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p)
{
    int idx = smp_index(p);
    const smp_t *sm = smp_get(idx);
    int32_t wy = y0 + 20 + LARGE, wh = h - 30, cy = wy + wh / 2;
    char t[40], *e;
    if (w > 200)
        w = 200;
    if (!sm) {
        smp_none(x0 + w / 2, cy, idx);
        return;
    }
    {
        int ms = (int)(10.0f * fm_exp2f((float)p[TP_X1] * (5.643856f / 127.0f)) + 0.5f);
        int gs = (int)(2.0f * fm_exp2f((float)p[TP_X2] * (4.906891f / 127.0f)) + 0.5f);
        s_cat(pg_a, sm->name);
        e = s_cat(num_i(gs, t), " grains/s, ");
        s_cat(num_i(ms, e), " ms");
        s_cat(pg_b, t);
    }
    smp_columns(idx, sm, SLV_W, 0);
    {
        float n = (float)sm->n, pos = (float)p[TP_E2] * (1.0f / 127.0f), spr = (float)p[TP_E3] * (0.5f / 127.0f);
        float ms = 10.0f * fm_exp2f((float)p[TP_X1] * (5.643856f / 127.0f));
        int32_t xp = (int32_t)(pos * (float)w), xa = (int32_t)((pos - spr) * (float)w), xb = (int32_t)((pos + spr) * (float)w);
        int32_t gw = (int32_t)(ms * 0.001f * (float)sm->rate * (float)w / n);
        xa = xa < 0 ? 0 : xa;
        xb = xb > w - 1 ? w - 1 : xb;
        if (xb > xa)
            cv_rect(x0 + xa, wy, xb - xa + 1, wh, K_TINT);
        cv_rect(x0, cy, w, 1, K_LINE);
        for (int32_t x = 0; x < w; x++) {
            smp_col(x0, x, cy, wh, x >= xa && x <= xb ? K_NOW : K_FAINT);
        }
        cv_round(x0 + xp - 3 < x0 ? x0 : x0 + xp - 3, wy, 6, 6, 3, K_TEXT);
        for (int k = 0; k < tl_ng; k++) {            /* each grain sounding: a line where it reads, as tall as it is
                                                      * loud (its window rising and falling) */
            int32_t gx = (int32_t)((float)tl_gpos[k] * (float)w / n), gh = 4 + tl_glvl[k] * (wh - 4) / 255;
            if (gx >= 0 && gx < w) {
                cv_rect(x0 + gx - 1, cy - gh / 2, 3, gh, K_TEXT);
                cv_round(x0 + gx - 3, cy - gh / 2 - 3, 7, 7, 3, K_TEXT);   /* (its head: easy to follow) */
            }
        }
        gw = gw < 2 ? 2 : gw > w - xp ? w - xp : gw;
        cv_rect(x0 + xp, wy + wh + 3, gw, 2, K_TEXT);  /* a grain's length */
        if (p[TP_E4])                                 /* the scan moves on: an arrow after the position */
            text_c(x0 + xp + 12 > x0 + w - 6 ? x0 + w - 6 : x0 + xp + 12, wy + wh - 1, &FONT_S, ">", K_DIM);
    }
}
/* the slice engine: the loop's waveform cut by its slice lines (where it plays them: smp_cut_at), each slice's gated
 * part drawn and what the gate leaves out faint; what plays tinted and bright (its own start and end: an edit since
 * moves neither), a line where it plays; a dot on slice 1 (the root's). Above: the loop's name and bars (or its own
 * speed), the count or the slice playing. The Slices page's: the slice selected shaded, its start a line with a dot, and
 * of x2 .. x16 the part around it, an arrow at a side where there is more; above, "edited" (the track has its own
 * points) and "5 of 11". Its view moves by quarters of the picture, so the start moves in it as it is turned and few
 * turns decode another part */
typedef struct {
    const smp_t *sm;
    smp_pts_t pt;
    int idx, ns, from, sel, sl;                      /* the slice selected, the one playing (its start is in it), -1 none */
    int32_t vw, vx, px, a, b;                        /* the whole sample's columns, the first one shown; in the picture:
                                                      * the position (-1: none in it), what plays (b 0: nothing) */
    int16_t cx[SMP_NCUT + 1u];                       /* each cut's column in the picture, the end's too */
} slv_t;
static int32_t slv_col(const slv_t *v, int32_t at)   /* sample at's column: a cut's, where it is one */
{
    for (int k = 0; k <= v->ns; k++)
        if ((int32_t)smp_cut_at(v->pt, v->sm->n, v->ns, k) == at)
            return v->cx[k];
    return (int32_t)((float)at * (float)v->vw / (float)v->sm->n) - v->vx;
}
static uint32_t slv_make(slv_t *v, const uint8_t *p, int trk)   /* what the picture shows: all of it is in the hash */
{
    const int page = ui.page == P_SUB, e2 = page ? SL_CUSTOM : p[TP_E2];
    uint32_t h = 0;
    synth_slice_t q;
    v->idx = smp_index(page ? proj.trk[trk].par : p);   /* (the page's: the knob's, as its edits are for) */
    v->sm = smp_get(v->idx);
    if (!v->sm)
        return h;
    v->pt.n = 0;
    v->from = CUTS_EVEN;
    if (e2 == SL_CUSTOM)
        v->pt = engine_cuts_pts(trk, v->sm, &v->from);
    v->ns = sl_slices(v->pt, e2);                /* (read once, the last cut the picture's end: whatever a bank sent
                                                  * meanwhile does to the others, the columns stay within) */
    v->sel = v->sl = v->px = -1;
    v->a = v->b = v->vx = 0;
    v->vw = SLV_W;
    if (page && cuts_smp(trk)) {
        v->sel = ui.sl_k < v->ns ? ui.sl_k : v->ns - 1;
        v->vw <<= ui.sl_zoom;
        v->vx = clampi((int)smp_cut_at(v->pt, (uint32_t)v->vw, v->ns, v->sel) - SLV_W * 3 / 8, 0, v->vw - SLV_W) /
                (SLV_W / 4) * (SLV_W / 4);
    }
    for (int k = 0; k < v->ns; k++)
        h = hash_u(h, (uint32_t)(v->cx[k] = (int16_t)((int32_t)smp_cut_at(v->pt, (uint32_t)v->vw, v->ns, k) - v->vx)));
    v->cx[v->ns] = (int16_t)(v->vw - v->vx);
    if (engine_slice_at(trk, &q) && q.smp == v->idx) {
        while (v->sl + 1 < v->ns && (int32_t)smp_cut_at(v->pt, v->sm->n, v->ns, v->sl + 1) <= q.a)
            v->sl++;
        v->a = slv_col(v, q.a);
        v->b = slv_col(v, q.b);
        v->px = (int32_t)((float)q.pos * (float)v->vw / (float)v->sm->n) - v->vx;
        if (v->px >= SLV_W || v->px < 0)
            v->px = -1;
        if (v->a >= SLV_W || v->b <= 0)          /* (out of the picture: it is not drawn again for it) */
            v->a = v->b = 0;
    }
    h = hash_u(hash_u(h, (uint32_t)v->px), (uint32_t)v->a << 16 ^ (uint32_t)v->b);
    h = hash_u(h, (uint32_t)(v->sel + 1) | (uint32_t)(page ? 0 : v->sl + 1) << 8 | (uint32_t)v->ns << 16 |
                      (uint32_t)v->from << 24 | (uint32_t)page << 28);
    return hash_u(hash_u(h, (uint32_t)v->vx << 16 | (uint32_t)v->vw), (uint32_t)smp_gen);
}
static void slv_tint(int32_t x0, int32_t y, int32_t h, int32_t a, int32_t b, uint16_t c)   /* columns a .. b - 1 in it */
{
    a = a < 0 ? 0 : a;
    b = b > SLV_W ? SLV_W : b;
    if (b > a)
        cv_rect(x0 + a, y, b - a, h, c);
}
static void pic_slice(int32_t x0, int32_t y0, int32_t h, const uint8_t *p, const slv_t *v)
{
    const int page = ui.page == P_SUB;
    const smp_t *sm = v->sm;
    const int16_t *cx = v->cx;
    const int32_t w = SLV_W;
    int32_t wy = y0 + 20 + LARGE, wh = h - 22, cy = wy + wh / 2, sx = 0;
    int32_t gate = (p[TP_E4] > 127 ? 127 : p[TP_E4]) * 1000 / 127;
    char t[40], *e;
    if (gate < 20)
        gate = 20;                                   /* (as the engine: 2 % at least) */
    if (!sm) {
        smp_none(x0 + w / 2, cy, v->idx);
        return;
    }
    e = s_cat(t, sm->name);
    if (page) {
        if (v->from == CUTS_TRK)
            s_cat(e, ", edited");
    } else if (sm->bars) {
        e = num_s(sm->bars, s_cat(e, ", "));
        e = s_cat(e, sm->bars > 1 ? " bars" : " bar");
    } else {
        e = s_cat(e, ", own speed");
    }
    s_cat(pg_a, t);
    if (page ? v->sel >= 0 : v->sl >= 0) {
        e = num_s((uint32_t)(page ? v->sel : v->sl) + 1u, s_cat(t, page ? "" : "slice "));
        num_s((uint32_t)v->ns, s_cat(e, " of "));
    } else {
        s_cat(num_s((uint32_t)v->ns, t), " slices");
    }
    s_cat(pg_b, t);
    smp_columns(v->idx, sm, v->vw, v->vx);
    if (v->sel < 0)
        sx = cx[0];
    else {
        slv_tint(x0, wy, wh, cx[v->sel], cx[v->sel + 1], K_PANEL2);
        sx = cx[v->sel];
    }
    slv_tint(x0, wy, wh, v->a, v->b, K_TINT);
    cv_rect(x0, cy, w, 1, K_LINE);
    for (int32_t x = 0, k = 0; x < w; x++) {
        while (x >= cx[k + 1])                       /* (k < ns: cx[ns] is w or more) */
            k++;
        int on = x >= v->a && x < v->b;
        int32_t a = on ? v->a : cx[k], b = on ? v->b : cx[k + 1], in = x >= a && (x - a) * 1000 < gate * (b - a);   /* (before slice 1: none) */
        smp_col(x0, x, cy, wh, !in ? K_FAINT : on ? K_NOW : K_DIM);
    }
    for (int k = cx[0] <= 0; k < v->ns; k++)         /* the cuts: a gap through the wave, a tick above and below */
        if (cx[k] >= 0 && cx[k] < w) {
            cv_rect(x0 + cx[k], wy, 1, wh, K_BG);
            cv_rect(x0 + cx[k], wy, 1, 3, K_LINE);
            cv_rect(x0 + cx[k], wy + wh - 3, 1, 3, K_LINE);
        }
    if (v->sel >= 0)
        cv_rect(x0 + sx, wy, 1, wh, K_TEXT);
    if (v->px >= 0)
        cv_rect(x0 + v->px, wy, 1, wh, K_TEXT);
    cv_round(x0 + clampi(sx - 3, 0, w - 6), wy, 6, 6, 3, K_TEXT);   /* slice 1; the page's: the one selected */
    for (int32_t j = 0; j < 4; j++) {                /* more to its left, to its right */
        if (v->vx > 0)
            cv_rect(x0 - 8 + j, cy - j, 1, 2 * j + 1, K_DIM);
        if (v->vx < v->vw - w)
            cv_rect(x0 + w + 7 - j, cy - j, 1, 2 * j + 1, K_DIM);
    }
}

/* the drumline: eleven pads, each key's model, the shown one ringed, hits flashing */
static uint8_t pad_lvl[NDRUM];                       /* each pad's flash as draw_engine last eased it */
static uint32_t pad_a(int k) { return pad_lvl[k] >= 200u ? 16u : pad_lvl[k] * 16u / 200u; }   /* its ink, of 16 */
#define PIC_VEILED 0xFFFFFFFFu                      /* pic_drumline's f: a silent kit's faint pads */
static void pic_drumline(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, uint32_t f)
{
    int32_t pw = w / 4, ph = h / 3;
    for (int k = 0; k < DL_NSOUND; k++) {
        int32_t x = x0 + (k % 4) * pw + 2, y = y0 + (k / 4) * ph + 2;
        if (f == PIC_VEILED) {                       /* a silent kit: the pads faint and bare, under kit_silent_veil */
            cv_rect(x, y, pw - 4, ph - 4, col_mix(K_PANEL, K_BG, 10));
            continue;
        }
        uint32_t a = pad_a(k);                       /* the flash fades (a retrigger brightens it: no dark frame
                                                      * between two hits); the text dark on a pad lit past half */
        uint16_t base = k == ui.dsound ? K_PANEL2 : K_PANEL;
        static const char *const PAD[] = {"kick", "snare", "hat", "clap", "shakr", "tamb", "strng", "cong", "tom", "fm",
                                             "smpl", "xkick", "xsnr", "xhat", "xclap", "xtom", "xrim", "xfm",
                                             "xnois", "clang", "sophi", "9kick", "9snr", "9tom", "9rim", "9clap",
                                             "9hat", "9open", "9ride", "9crsh"};
        _Static_assert(sizeof PAD / sizeof PAD[0] == NDM, "a pad name for each model");
        const char *nm = PAD[p[TP_DRUM(k, DP_MODEL)] % NDM];
        cv_round(x, y, pw - 4, ph - 4, 4, col_mix(base, K_NOW, a));
        if (k == ui.dsound)
            cv_frame(x, y, pw - 4, ph - 4, 4, K_SEL, col_mix(K_PANEL2, K_NOW, a));
        text_c(x + (pw - 4) / 2, cap_y(y, ph - 4, &FONT_S), &FONT_S, nm, a >= 8u ? K_BG : K_TEXT);
    }
}
static void pic_clock(int trk)                       /* (the clock eases out: its speed follows the sound up at once and
                                                      * down over ~half a second, so a picture slows to rest, not stops) */
{
    static uint32_t last;
    static float ft, spd;
    static int shown = -1;
    float q = (float)ui_peak[trk] * (1.0f / 16383.5f);   /* (meters_take's) */
    if (trk != shown) {                              /* another track: its own level and speed, not the last one's fade */
        shown = trk;
        pic_lvl = 0.0f;
        spd = q > 0.005f ? 1.0f : 0.0f;
    }
    pic_lvl = fm_maxf(fm_minf(q * 2.0f, 1.0f), pic_lvl * 0.86f);
    if (pic_lvl < 0.01f)
        pic_lvl = 0.0f;
    spd += ((pic_lvl > 0.0f ? 1.0f : 0.0f) - spd) * (pic_lvl > 0.0f ? 0.5f : 0.06f);
    if (spd < 0.02f && pic_lvl <= 0.0f)
        spd = 0.0f;
    ft += spd * (float)(ui.frame - last);
    if (ft >= 16777216.0f)                           /* (a float counts whole frames exactly to 2^24) */
        ft -= 16777216.0f;
    pic_f = (uint32_t)ft;
    last = ui.frame;
}
/* a track's parameters as they sound now: its own, a lock's or a motion's value over each (engine_live): what the
 * pages' pictures draw, so a recorded motion moves them as it plays back (one buffer: one track at a time) */
static const uint8_t *par_now(int trk)
{
    static uint8_t now[NTP];
    const uint8_t *par = proj.trk[trk].par;
    for (int i = 0; i < NTP; i++) {
        int lv = engine_live(trk, i);
        now[i] = lv >= 0 ? (uint8_t)lv : par[i];
    }
    for (int k = 0; mv.of == trk && k < 2; k++)  /* MOD VIEW: a mod envelope's knob where it sounds (the scan's frame) */
        if (mv.mp[k] >= 0 && mv.mp[k] < NTP) {
            const tp_info_t *in = tp_info_par(mv.mp[k], par);
            now[mv.mp[k]] = (uint8_t)clampi(now[mv.mp[k]] + f_floor(mv.moff[k] + 0.5f), in->lo, in->hi);
        }
    return now;
}
/* the MIDI engine: a MIDI port in the middle, lit as a note goes out; its eight knobs' values as thin bars either
 * side, four and four, each with its CC under it, the page's four bright */
static void pic_midi(int32_t x0, int32_t y0, int32_t w, int32_t h, const uint8_t *p, int second)
{
    const int32_t cw = w / 8, bh = h - 19;
    char t[8];
    for (int k = 0; k < 8; k++) {
        int v = p[k < 4 ? TP_E1 + k : TP_X1 + k - 4], hb = 1 + v * (bh - 1) / 127, on = (k >= 4) == (second != 0);
        int32_t x = x0 + k * cw + (cw - 10) / 2;
        cv_round(x, y0, 10, bh, 3, K_LINE);
        cv_round(x, y0 + bh - hb, 10, hb, 3, on ? K_NOW : K_FAINT);
        num_s(p[midi_cc_par(k)] % NMIDI_CC, t);
        text_c(x + 5, y0 + bh + 3, &FONT_S, t, on ? K_TEXT : K_DIM);
    }
    cv_rect(x0 + 4 * cw, y0 + 4, 1, bh - 8, K_LINE);   /* (the left four are one page's, the right four the next's) */
}
/* a silent kit (three kits sound at once): over its faint pads (pic_drumline PIC_VEILED), a box saying why */
static void kit_silent_veil(int32_t x0, int32_t y0, int32_t w, int32_t h)
{
    int32_t bw = w - 40, bh = LARGE ? 64 : 46, bx = x0 + (w - bw) / 2, by = y0 + (h - bh) / 2;
    cv_frame(bx, by, bw, bh, 6, K_REC, K_PANEL2);
    text_c(bx + bw / 2, by + (LARGE ? 8 : 6), &FONT_B, "SILENT", K_REC);
    text_c(bx + bw / 2, by + (LARGE ? 36 : 26), &FONT_S, "only 3 kits play", K_TEXT);
}
static void draw_engine(void)
{
    int trk = sel_trk(), eg = proj.trk[trk].par[TP_ENGINE] % NENGINE;
    const uint8_t *p = par_now(trk);
    slv_t slv;
    uint32_t h;
    if (!main_r0)                                    /* (its clock moves once a frame, not once a strip) */
        pic_clock(trk);
    h = hash_u(hash_u(2166136261u, 0xE0u), (uint32_t)trk | (uint32_t)eg << 4 | (uint32_t)ui.dsound << 8 |
                                          (eg == EG_SAMPLE || eg == EG_SLICE || eg == EG_TULLE ? 0u : (pic_f / 2) << 12));
    h = hash_u(h, (uint32_t)(pic_lvl * 32.0f));
    for (int i = 0; i < 4; i++)
        h = hash_u(h, p[TP_E1 + i]);
    if (eg == EG_ACID)                               /* (its picture draws its filter page too) */
        h = hash_u(h, (uint32_t)p[TP_CUT] | (uint32_t)p[TP_RES] << 8 | (uint32_t)p[TP_FENV] << 16 | (uint32_t)p[TP_D] << 24);
    if (eg == EG_MIDI) {                             /* (the second page's values, the eight CCs, which page; a note
                                                      * out: the port lit, easing out) */
        if (!main_r0)
            eng_midi_hit[trk] = (uint8_t)(eng_midi_hit[trk] > 20 ? eng_midi_hit[trk] - 20 : 0);
        h = hash_u(h, eng_midi_hit[trk] > 40);
    }
    if (eg == EG_MIDI)
        for (int k = 0; k < 8; k++)
            h = hash_u(h, (uint32_t)p[k < 4 ? TP_E1 + k : TP_X1 + k - 4] | (uint32_t)p[midi_cc_par(k)] << 8 |
                              (uint32_t)ui.page << 16);
    if (eg == EG_SAMPLE || eg == EG_SLICE || eg == EG_TULLE)   /* (the bank: an upload changes what the picture shows) */
        h = hash_u(h, (uint32_t)smp_user_count() << 16 ^ smp_user_bytes());
    if (eg == EG_TULLE) {                            /* (its Sub page's spray and scan are drawn; its grains, live) */
        h = hash_u(h, (uint32_t)p[TP_X1] | (uint32_t)p[TP_X2] << 8);
        tl_ng = engine_tulle_grains(trk, tl_gpos, tl_glvl, TL_SHOWN);
        for (int k = 0; k < tl_ng; k++)
            h = hash_u(h, (uint32_t)tl_gpos[k] >> 6 | (uint32_t)(tl_glvl[k] >> 4) << 24);
    }
    if (eg == EG_SAMPLE)                             /* (its loop page's knobs mark the loop) */
        h = hash_u(h, (uint32_t)p[TP_X1] | (uint32_t)p[TP_X2] << 8 | (uint32_t)ui.page << 16);
    if (eg == EG_SLICE)                              /* (its cuts, what plays and where, the Slices page's view) */
        h = hash_u(h, slv_make(&slv, p, trk));
    if (eg == EG_DRUMLINE) {                         /* the flashes ease out by 0.6 a millisecond (10 a frame at 60
                                                      * frames a second), however often this runs */
        static uint32_t fade_ms, fade_acc;
        uint32_t now = plat_ms(), el = now - fade_ms, d;
        fade_ms = now;
        fade_acc += (el > 1000u ? 1000u : el) * 3u;
        d = fade_acc / 5u;
        fade_acc %= 5u;
        for (int k = 0; k < DL_NSOUND; k++) {
            uint32_t v = eng_drum_hit[k];
            eng_drum_hit[k] = (uint8_t)(v > d ? v - d : 0u);
            pad_lvl[k] = eng_drum_hit[k];            /* (what the pads draw: the engine may hit again meanwhile) */
            h = hash_u(h, p[TP_DRUM(k, DP_MODEL)] | pad_a(k) << 8);
        }
    }
    if (eg == EG_TARTAN)                             /* (its Morph page is drawn too: the voices' levels and places) */
        h = hash_u(h, (uint32_t)p[TP_KSYNC] | (uint32_t)p[TP_KSWEEP] << 8 | (uint32_t)p[TP_KCROSS] << 16 |
                          (uint32_t)p[TP_KSUB] << 24);
    if (eg == EG_LACE || eg == EG_TARTAN)   /* (their second pages are drawn: the exciter, stretch;
                                                      * shape, width, detune; the waves, width) */
        h = hash_u(h, (uint32_t)p[TP_X1] | (uint32_t)p[TP_X2] << 8 | (uint32_t)p[TP_X3] << 16 | (uint32_t)p[TP_X4] << 24);
    if (eg == EG_DRUMLINE)
        h = hash_u(h, eng_kit_silent >> trk & 1u);
    if (eg == EG_KNIT)                               /* (osc 2 and which page: Engine and Osc 2 share the picture) */
        h = hash_u(hash_u(h, (uint32_t)p[TP_X1] | (uint32_t)p[TP_X2] << 8 | (uint32_t)p[TP_O2FINE] << 16 |
                                 (uint32_t)p[TP_O2WAVE] << 24), (uint32_t)p[TP_O2SHAPE] | (uint32_t)(ui.page == P_OSC2) << 8);
    h = hash_s(h, proj.trk[trk].name);
    if (!begin_main(h))
        return;
    {                                                /* the engine's name a title, the sound's name beside it, the picture
                                                      * across, what the picture says at the foot */
        char l1[40], nm[NAME_LEN + 1];
        const int32_t py = PG_Y, ph = PG_H;
        l1[0] = 0;
        pg_a[0] = pg_b[0] = 0;
        switch (eg) {                                /* (a waveform keeps its 200 px; its lines' room above it is the foot's now) */
        case EG_JACQUARD: pic_wave(12, py, 216, ph, p, pic_f); break;
        case EG_RAYON: pic_rayon(12, py, 216, ph, p, pic_f); break;
        case EG_BELLOWS: pic_organ(12, py, 216, MAIN_H - 4 - py, p, pic_f); break;   /* (no rows of text: all the room) */
        case EG_SAMPLE: pic_sample(20, py - 20, 200, ph + 22, p); break;
        case EG_SLICE: pic_slice(20, py - 20, ph + 22, p, &slv); break;
        case EG_TULLE: pic_tulle(20, py - 20, 200, ph + 30, p); break;
        case EG_CANE: pic_cane(12, py, 216, ph, p, pic_f); break;
        case EG_LACE: pic_lace(12, py, 216, ph, p, pic_f); break;
        case EG_TARTAN: pic_tartan(12, py, 216, ph, p, pic_f); break;
        case EG_VOILE: pic_voile(12, py, 216, ph, p, pic_f); break;
        case EG_KNIT: pic_knit(12, py, 216, ph, p, pic_f, ui.page == P_OSC2); break;
        case EG_MIDI: pic_midi(12, py, 216, ph, p, ui.page == P_SUB); break;
        case EG_ACID: pic_acid(12, py, 216, ph, p); break;
        default:                                     /* the kit */
        {
            int silent = eng_kit_silent >> trk & 1u; /* a fourth kit: no drum unit for it (engine.c NDL) */
            pic_drumline(12, py, 216, MAIN_H - 4 - py, p, silent ? PIC_VEILED : pic_f);
            if (silent)
                kit_silent_veil(12, py, 216, MAIN_H - 4 - py);
        }
            break;
        }
        s_cat(l1, pg_a);
        if (eg == EG_KNIT) {                         /* the page's oscillator: osc 1, or osc 2's tuning */
            char *e = l1;
            int st = clampi((int)p[TP_X1] - 64, -24, 24), ct = (int)p[TP_O2FINE] - 64;
            if (ui.page != P_OSC2)
                s_cat(l1, "osc 1");
            else if (!p[TP_X2])
                s_cat(l1, "osc 2 is off");
            else {
                e = s_cat(l1, "osc 2 ");
                if (st)
                    e = s_cat(num_i(st, s_cat(e, st > 0 ? "+" : "")), " st");
                else
                    e = s_cat(e, "in unison");
                if (ct)
                    s_cat(num_i(ct, s_cat(e, ct > 0 ? ", +" : ", ")), " ct");
            }
        }
        if (eg == EG_TARTAN)                         /* its chord */
            s_cat(l1, tp_info(TP_E1, EG_TARTAN)->names[p[TP_E1] % TT_NCHORD]);
        if (eg == EG_LACE) {                         /* what sets it ringing */
            static const char *const EX[3] = {"struck", "blown", "bowed"};
            s_cat(l1, EX[p[TP_X1] % 3]);
        }
        if (eg == EG_MIDI)                           /* where its notes and CCs go */
            num_s((uint32_t)trk + 1u, s_cat(l1, "channel "));
        pg_head(EG_NAME[eg], l1, pg_b);
        for (int i = 0; i < NAME_LEN; i++)
            nm[i] = proj.trk[trk].name[i];
        nm[NAME_LEN] = 0;
        if (eg == EG_DRUMLINE)
            text_r(228, 8, &FONT_S, DL_SOUND_NAME[ui.dsound % DL_NSOUND], K_DIM);   /* (the slot: the foot's row is gone) */
        else if (nm[0])
            text_r(228, 8, &FONT_S, nm, K_DIM);
    }
    main_blit();
}

static void draw_play(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    uint32_t h = hash_u(hash_u(2166136261u, 0x9Au), (uint32_t)trk | (uint32_t)p[TP_VMODE] << 4 | (uint32_t)eng_voices << 24);
    char t[40];
    if (!begin_main(h))
        return;
    const char *sub = p[TP_ENGINE] == EG_ACID ? "one voice, held notes slide" : p[TP_VMODE] % 4 == VM_POLY ? (p[TP_ENGINE] == EG_TARTAN ? "one chord at a time, with a tail" : "up to 6 notes at once")
                    : p[TP_VMODE] % 4 == VM_MONO ? "one voice, every key restarts it"
                    : p[TP_VMODE] % 4 == VM_RETRIG ? "one voice, each note from silence" : "one voice, held keys glide";
    {                                                /* the sixteen voices, two rows of eight pads, as many lit as sound */
        const int32_t pw = 23, ph = (PG_H - 5) / 2;
        for (int v = 0; v < NVOICE; v++)
            cv_round(12 + (v % 8) * (pw + 4), PG_Y + (v / 8) * (ph + 5), pw, ph, 5, v < eng_voices ? K_NOW : K_LINE);
    }
    num_s((uint32_t)eng_voices, s_cat(t, "voices sounding "));
    pg_head(tp_info_par(TP_VMODE, p)->names[p[TP_VMODE] % 4], sub, t);
    main_blit();
}
/* Play 2: the track's volume alone, a wedge of sixteen bars lit up to it (as the knob turns, or motion moves it) */
static void draw_volume(void)
{
    int trk = sel_trk(), v = par_now(trk)[TP_VOLUME], lit = (v * 16 + 63) / 127;
    uint32_t h = hash_u(hash_u(2166136261u, 0x0Du), (uint32_t)trk | (uint32_t)v << 4);
    char t[12];
    if (!begin_main(h))
        return;
    for (int i = 0; i < 16; i++) {                   /* (each bar taller: louder to the right) */
        int32_t bh = 6 + (PG_H - 6) * i / 15;
        cv_round(12 + i * 216 / 16, PG_Y + PG_H - bh, 10, bh, 3, i < lit ? K_NOW : K_LINE);
    }
    s_cat(num_i((v * 100 + 63) / 127, t), "%");
    pg_head("volume", "this sound's level, before Mix", t);
    main_blit();
}
/* a MIDI track's Play 2: the sound's octave, five places, the one now lit */
static void draw_play2(void)
{
    static const char *const WHAT[5] = {"two octaves down (sub)", "an octave down (bass)", "as played",
                                        "an octave up", "two octaves up"};
    static const char *const LAB[5] = {"-2", "-1", "0", "+1", "+2"};
    int trk = sel_trk(), o = proj.trk[trk].par[TP_OCT] % 5;
    uint32_t h = hash_u(hash_u(2166136261u, 0x0Cu), (uint32_t)trk | (uint32_t)o << 4);
    if (!begin_main(h))
        return;
    for (int i = 0; i < 5; i++) {
        cv_round(12 + i * 44, PG_Y, 40, PG_H, 6, i == o ? K_NOW : K_LINE);
        text_c(12 + i * 44 + 20, PG_Y + (PG_H - 24) / 2, &FONT_M, LAB[i], i == o ? K_BG : K_DIM);
    }
    pg_head("octave", WHAT[o], "");
    main_blit();
}
/* orbit's Sub page: the FM index from the note's start over two seconds (fall, floor), and how keyscale lowers it
 * up the keyboard (a second, fainter curve: two octaves up) */
static void draw_rayon_fall(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int fl = p[TP_X1], fo = p[TP_X2], ks = p[TP_X3];
    uint32_t h = hash_u(hash_u(2166136261u, 0x0Fu), (uint32_t)trk | (uint32_t)fl << 4 | (uint32_t)fo << 12 |
                                                    (uint32_t)ks << 20);
    float tau = 0.02f * fm_exp2f((float)fl * (7.64f / 127.0f)), floor_ = (float)fo / 127.0f;
    float hi = fm_exp2f(-2.0f * (float)ks / 127.0f);
    int32_t x0 = 12, y0 = PG_Y, w = 216, hh = PG_H;
    pen_t pa = {0}, pb = {0};
    if (!begin_main(h))
        return;
    pg_head("fm decay", fl ? "the brightness falls" : "the brightness holds",
            fl ? "from the start, over two seconds" : "with fm decay at 0, it stays");
    cv_rect(x0, y0 + hh, w, 1, K_LINE);
    for (int i = 0; i <= w; i++) {
        float t = 2.0f * (float)i / (float)w, e = fl ? floor_ + (1.0f - floor_) * fm_expf(-t / tau) : 1.0f;
        pen_to(&pb, (float)(x0 + i), (float)(y0 + hh) - e * hi * (float)hh, K_FAINT);
        pen_to(&pa, (float)(x0 + i), (float)(y0 + hh) - e * (float)hh, K_NOW);
    }
    main_blit();
}
/* knit's wave at phase fr (0..1), as pic_knit draws it: osc 1's (its wave knob: saw .. square .. pulse), or osc 2's
 * (osc2: its own wave, O2W_*) */
static float knit_y(float fr, const uint8_t *p, int osc2)
{
    int w = osc2 ? p[TP_O2WAVE] % NO2W : O2W_SAME;
    float wv = (float)p[w == O2W_SAME ? TP_E1 : TP_O2SHAPE] / 127.0f;
    float mix = wv < 0.5f ? wv * 2.0f : 1.0f, pw = wv < 0.5f ? 0.5f : 0.5f - (wv - 0.5f) * 0.8f;
    if (w == O2W_TRI)
        return fr < 0.5f ? 4.0f * fr - 1.0f : 3.0f - 4.0f * fr;
    if (w == O2W_SINE)
        return fm_sin_turns(fr);
    return (1.0f - 2.0f * fr) + ((fr < pw ? 1.0f : -1.0f) - (1.0f - 2.0f * fr)) * mix;
}
/* knit's Levels page (P_SUB): its layers stacked, each as tall as its level: the wave (faint: the first page's), osc 2
 * at its interval (its own wave), the sub an octave down, the noise */
static void draw_knit_x(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int st = clampi((int)p[TP_X1] - 64, -24, 24);
    uint32_t h = hash_u(hash_u(2166136261u, 0xA4u), (uint32_t)trk | (uint32_t)p[TP_X1] << 4 | (uint32_t)p[TP_X2] << 12 |
                                                    (uint32_t)p[TP_X3] << 20);
    float ratio = fm_exp2f((float)st * (1.0f / 12.0f)), lv[4] = {1.0f, (float)p[TP_X2] / 127.0f, (float)p[TP_X3] / 127.0f,
                                                                   (float)p[TP_X4] / 127.0f};
    static const char *const NM[4] = {"wave", "osc 2", "sub", "noise"};
    uint32_t r = 12345u;
    char t[24];
    h = hash_u(h, p[TP_X4]);
    h = hash_u(h, (uint32_t)p[TP_E1] | (uint32_t)p[TP_O2WAVE] << 8 | (uint32_t)p[TP_O2SHAPE] << 16);
    if (!begin_main(h))
        return;
    for (int l = 0; l < 4; l++) {
        pen_t pn = {0};
        float cy = (float)(4 + (PG_Y + PG_H - 4) * (2 * l + 1) / 8), amp = (float)((PG_Y + PG_H - 4) / 8 - 2) * lv[l];
        cv_text(12, (int32_t)cy - 8, &FONT_S, NM[l], lv[l] > 0.0f ? K_DIM : K_FAINT);   /* (no title: the header says it) */
        for (int32_t x = 0; x <= 170; x++) {
            float ph = (float)x / 170.0f * 3.0f * (l == 1 ? ratio : l == 2 ? 0.5f : 1.0f), fr = ph - fm_floorf(ph), y;
            if (l == 2)
                y = fm_sin_turns(ph);
            else if (l == 3)
                r = r * 1664525u + 1013904223u, y = (float)(int32_t)r * (1.0f / 2147483648.0f);
            else
                y = knit_y(fr, p, l == 1);
            pen_to(&pn, (float)(56 + x), cy - y * amp, l == 0 ? K_FAINT : K_NOW);
        }
    }
    if (st)
        num_i(st, s_cat(t, st > 0 ? "osc 2 +" : "osc 2 ")), s_cat(t + s_len(t), " st");
    else
        s_cat(t, "osc 2 in unison");
    pg_head("", t, "");
    main_blit();
}
/* knit's Mod page (P_KMOD): osc 2 (bright) over osc 1 (faint), two of osc 1's cycles, synced (starting again with
 * each of osc 1's) or free; with a sweep, osc 2 at the filter envelope's top too (faint); under them two cycles of the
 * sub's wave (its type) */
static void draw_knit_mod(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int st = clampi((int)p[TP_X1] - 64, -24, 24), sync = p[TP_KSYNC] != 0, sw = p[TP_KSWEEP], cr = p[TP_KCROSS];
    int sub = p[TP_KSUB] % NKS;
    uint32_t h = hash_u(hash_u(2166136261u, 0xA8u), (uint32_t)trk | (uint32_t)p[TP_X1] << 4 | (uint32_t)sync << 12 |
                                                    (uint32_t)sw << 13 | (uint32_t)cr << 20);
    float ratio = fm_exp2f((float)st * (1.0f / 12.0f)), top = ratio * fm_exp2f((float)sw * (1.0f / 12.0f));
    float cy = (float)(PG_Y + PG_H * 36 / 100), amp = (float)(PG_H * 22 / 100), sy = (float)(PG_Y + PG_H * 85 / 100),
          samp = (float)(PG_H / 9);
    pen_t a = {0}, b = {0}, c = {0}, d = {0};
    char t[48], xt[24], *e;
    h = hash_u(hash_u(h, (uint32_t)sub | (uint32_t)p[TP_E1] << 4 | (uint32_t)p[TP_O2WAVE] << 12),
               (uint32_t)p[TP_O2SHAPE]);
    if (!begin_main(h))
        return;
    cv_text(12, (int32_t)cy - 8, &FONT_S, "osc 2", K_DIM);
    cv_text(12, (int32_t)sy - 8, &FONT_S, "sub", K_DIM);
    for (int32_t x = 0; x <= 170; x++) {
        float ph = (float)x / 85.0f, fr = ph - fm_floorf(ph);   /* (osc 1: two cycles) */
        float q = sync ? fr * ratio : ph * ratio, q2 = sync ? fr * top : ph * top;
        pen_to(&a, (float)(56 + x), cy - knit_y(fr, p, 0) * amp, K_FAINT);
        if (sw)
            pen_to(&c, (float)(56 + x), cy - knit_y(q2 - fm_floorf(q2), p, 1) * amp, K_FAINT);
        pen_to(&b, (float)(56 + x), cy - knit_y(q - fm_floorf(q), p, 1) * amp, K_NOW);
        {   /* the sub: two of its own cycles (its name says how far down) */
            float s = ph, sf = s - fm_floorf(s);
            float y = sub == KS_SINE ? fm_sin_turns(s) : sf < (sub == KS_LOW_PULSE ? 0.25f : 0.5f) ? 1.0f : -1.0f;
            pen_to(&d, (float)(56 + x), sy - y * samp, K_NOW);
        }
    }
    e = s_cat(t, sync ? "synced" : "free");
    if (sw)
        s_cat(num_i(sw, s_cat(e, ", sweep +")), " st");
    e = cr ? num_i((cr * 100 + 64) / 128, s_cat(xt, "cross ")) : s_cat(xt, "no cross modulation");
    (void)e;
    pg_head("osc 2 mod", t, xt);
    main_blit();
}
/* rayon's Ops page (P_KMOD): its four operators as boxes, each with its ratio, the modulators (dim) above what they
 * move, the carriers (bright) on the bottom row into the output line, op 4's feedback a loop when it is up; ops 3 and 4
 * faint when off */
static void draw_rayon_ops(void)
{
    /* per mode (RO_*): op 1..4's column and row (0 top .. 3 bottom), what modulates each (bit j: op j + 1), the
     * carriers */
    static const uint8_t POS[NRO][4][2] = {{{1, 3}, {1, 2}, {2, 3}, {2, 2}}, {{1, 3}, {1, 2}, {1, 1}, {1, 0}},
                                           {{0, 3}, {0, 2}, {2, 3}, {2, 2}}};
    static const uint8_t MOD[NRO][4] = {{0x2, 0, 0, 0}, {0x2, 0x4, 0x8, 0}, {0x2, 0, 0x8, 0}};
    static const uint8_t CAR[NRO] = {0x1, 0x1, 0x5};
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int ro = p[TP_ROPS] % NRO, fb = p[TP_RFB];
    uint32_t h = hash_u(hash_u(2166136261u, 0xA9u), (uint32_t)trk | (uint32_t)ro << 4 | (uint32_t)p[TP_RRATIO] << 8 |
                                                    (uint32_t)(fb > 0) << 16 | (uint32_t)p[TP_E2] << 20);
    int32_t bw = 56, bh = 17, rs = 18, cs = 62, ox = 30, oy = PG_Y, bx[4], by[4];
    char rt[4][12], num[16], unit[6], cap[48];
    if (!begin_main(h))
        return;
    s_cat(rt[0], "1");
    tp_text(TP_E2, p[TP_E2], EG_RAYON, num, unit);
    s_cat(rt[1], num);
    tp_text(TP_RRATIO, p[TP_RRATIO], EG_RAYON, num, unit);
    s_cat(rt[2], num);
    s_cat(rt[3], num);
    for (int k = 0; k < 4; k++)
        bx[k] = ox + POS[ro][k][0] * cs, by[k] = oy + POS[ro][k][1] * rs;
    for (int d = 0; d < 4; d++)
        for (int s = 0; s < 4; s++)
            if (MOD[ro][d] >> s & 1u)
                cv_linef((float)(bx[s] + bw / 2), (float)(by[s] + bh), (float)(bx[d] + bw / 2), (float)by[d], K_DIM, 1.2f);
    {
        int32_t lo = 9999, hi = 0, yo = oy + 3 * rs + bh + 5;
        for (int k = 0; k < 4; k++)
            if (CAR[ro] >> k & 1u) {
                cv_rect(bx[k] + bw / 2, by[k] + bh, 1, yo - by[k] - bh, K_DIM);
                lo = bx[k] + bw / 2 < lo ? bx[k] + bw / 2 : lo;
                hi = bx[k] + bw / 2 > hi ? bx[k] + bw / 2 : hi;
            }
        cv_rect(lo, yo, hi - lo + 1, 1, K_DIM);
    }
    if (ro && fb) {                                  /* op 4's feedback: a loop on its right */
        int32_t fx = bx[3] + bw, fy = by[3] + bh / 2;
        cv_rect(fx, fy, 6, 1, K_DIM);
        cv_rect(fx + 6, by[3] - 4, 1, fy - by[3] + 5, K_DIM);
        cv_rect(bx[3] + bw / 2, by[3] - 4, fx + 6 - bx[3] - bw / 2, 1, K_DIM);
        cv_rect(bx[3] + bw / 2, by[3] - 4, 1, 4, K_DIM);
    }
    for (int k = 0; k < 4; k++) {
        int car = CAR[ro] >> k & 1u, off = !ro && k >= 2;
        if (off)
            continue;
        cv_round(bx[k], by[k], bw, bh, 3, car ? K_NOW : K_PANEL2);
        text_c(bx[k] + bw / 2, cap_y(by[k], bh, &FONT_S), &FONT_S, rt[k], car ? K_BG : K_DIM);
    }
    s_cat(cap, ro == RO_OFF ? "ops 1 and 2 only" : ro == RO_STACK ? "3 and 4 modulate the pair" : "two pairs side by side");
    pg_head("operators", cap, "");
    main_blit();
}
/* tulle's Grain page (P_KMOD): a grain's window as its shape makes it (synth.c tl_win: its peak from the middle toward
 * its start), and the share of the grains played backwards: arrows, forward and back, as many of each */
static void draw_tulle_grain(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int sh = p[TP_KSYNC], rv = p[TP_KSWEEP];
    uint32_t h = hash_u(hash_u(2166136261u, 0xAAu), (uint32_t)trk | (uint32_t)sh << 4 | (uint32_t)rv << 12);
    float att = 0.5f - 0.47f * (float)sh / 127.0f, x0 = 12.0f, w = 216.0f, base = (float)(PG_Y + PG_H - 17), hh = (float)(PG_H - 17);
    pen_t pn = {0};
    char t[32];
    if (!begin_main(h))
        return;
    cv_rect((int32_t)x0, (int32_t)base, (int32_t)w, 1, K_LINE);
    for (int i = 0; i <= 216; i++) {
        float ph = (float)i / 216.0f, u = ph < att ? 0.5f * ph / att : 0.5f + 0.5f * (ph - att) / (1.0f - att);
        float v = 4.0f * u * (1.0f - u);
        pen_to(&pn, x0 + (float)i, base - v * v * hh, K_NOW);
    }
    {   /* ten grains as arrows: the backward ones by the knob's share */
        int back = (rv * 10 + 63) / 127;
        for (int k = 0; k < 10; k++)
            text_c(22 + k * 21, PG_Y + PG_H - 15, &FONT_S, k < 10 - back ? ">" : "<", k < 10 - back ? K_DIM : K_NOW);
    }
    s_cat(num_i((rv * 100 + 63) / 127, t), "% of the grains play backwards");
    pg_head(sh < 20 ? "smooth" : sh < 90 ? "sharp" : "plucked", t, "");
    main_blit();
}
/* acid's Sub page: its drive (TP_X1 amount, TP_X2 off / soft / rat; bass303.c drive_block) on two cycles of a sine,
 * the input faint and what comes out bright, each scaled to the picture's height (the shape, not the level) */
static void draw_acid_x(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int ty = p[TP_X2] % 3;
    float d = (float)p[TP_X1] / 127.0f, g = ty == 1 ? fm_exp2f(d * 24.0f * 0.166096405f) : 1.0f + d * 40.0f;
    float cy = (float)(PG_Y + PG_H / 2), amp = (float)(PG_H / 2 - 3), y[171], top = 0.0f;
    uint32_t h = hash_u(hash_u(2166136261u, 0xA7u), (uint32_t)trk | (uint32_t)p[TP_X1] << 4 | (uint32_t)ty << 12 |
                                                    (uint32_t)p[TP_X3] << 16);
    pen_t a = {0}, b = {0};
    char t[32];
    if (!begin_main(h))
        return;
    for (int x = 0; x <= 170; x++) {                 /* the curve, then its height to scale it to the picture */
        float v = fm_sin_turns((float)x / 85.0f), u = v * g;
        if (ty == 1)
            u = fm_tanhf(u + 0.15f) - 0.14888503f;   /* soft: tanh, a little asymmetric */
        else if (ty == 2) {
            float x2 = u * u, sq = fm_rsqrtf(1.0f + x2 * x2);
            u *= sq * fm_rsqrtf(sq);                 /* rat: x / (1 + x^4)^(1/4) */
        } else
            u = v;
        y[x] = u;
        top = fm_maxf(top, fm_fabsf(u));
    }
    cv_rect(56, (int32_t)cy, 171, 1, K_LINE);
    for (int x = 0; x <= 170; x++) {
        pen_to(&a, (float)(56 + x), cy - fm_sin_turns((float)x / 85.0f) * amp, K_FAINT);
        pen_to(&b, (float)(56 + x), cy - y[x] / (top > 0.0f ? top : 1.0f) * amp, ty && d > 0.0f ? K_NOW : K_DIM);
    }
    cv_text(12, 33, &FONT_S, "in", K_FAINT);
    cv_text(12, 51, &FONT_S, "out", ty && d > 0.0f ? K_NOW : K_DIM);
    if (!ty || d <= 0.0f)
        s_cat(t, "no drive");
    else
        s_cat(num_i((int32_t)(d * 100.0f + 0.5f), s_cat(t, "drive ")), " %");
    pg_head(!ty || d <= 0.0f ? "off" : ty == 1 ? "soft" : "rat", t, "shaper sharpens the square");
    main_blit();
}
/* the Sub page: the engine's second page of knobs (TP_X1..X4): knit's Levels (its layers), rayon's fall, acid's
 * drive */
static void draw_sub(void)
{
    int eg = proj.trk[sel_trk()].par[TP_ENGINE];
    if (eg == EG_RAYON)
        draw_rayon_fall();
    else if (eg == EG_ACID)
        draw_acid_x();
    else if (eg == EG_SAMPLE || eg == EG_SLICE || eg == EG_MIDI || eg == EG_TULLE || eg == EG_LACE || eg == EG_TARTAN)
        draw_engine();                           /* (the sample's Loop page: the waveform, its loop marked; Slices; MIDI's
                                                  * knobs 5..8: its eight bars) */
    else
        draw_knit_x();
}
/* a drum key's own envelope: its lag (flat), the attack's rise, the hold, the decay's fall (or, off, the level
 * held to the right edge: the sound's own length rules), the key's colour under it */
static void draw_key_env(void)
{
    int trk = sel_trk(), key = ui.dsound % DL_NSOUND;
    const uint8_t *p = par_now(trk) + TP_DRUM(key, 0);
    uint32_t h = hash_u(hash_u(2166136261u, 0xE8u), (uint32_t)trk | (uint32_t)key << 4 | (uint32_t)p[DP_ATTACK] << 8 |
                                          (uint32_t)p[DP_HOLD] << 16 | (uint32_t)p[DP_DECAY] << 24);
    float x0 = 12.0f, w = 216.0f, hh = (float)PG_H, base = (float)PG_Y + hh, x = x0, px[48], py[48];
    int n = 0, open = p[DP_DECAY] >= 127;
    pen_t pn = {0};
    char t[48];
    h = hash_u(h, p[DP_LAG] | (uint32_t)p[DP_MODEL] << 8);
    if (!begin_main(h))
        return;
    cv_rect((int32_t)x0, (int32_t)base, (int32_t)w, 1, K_LINE);
    px[n] = x, py[n++] = base;
    x += (float)p[DP_LAG] * 20.0f / 127.0f;          /* the lag */
    px[n] = x, py[n++] = base;
    {
        float a = p[DP_ATTACK] ? 2.0f + (float)p[DP_ATTACK] * 42.0f / 127.0f : 0.0f;
        for (int i = 1; i <= 8; i++)
            px[n] = x + a * (float)i / 8.0f, py[n++] = base - hh * (float)i / 8.0f;
        x += a;
    }
    x += (float)p[DP_HOLD] * 36.0f / 127.0f;         /* the hold */
    px[n] = x, py[n++] = base - hh;
    if (open) {
        px[n] = x0 + w, py[n++] = base - hh;
    } else {
        float d = 6.0f + (float)p[DP_DECAY] * 98.0f / 127.0f;
        for (int i = 1; i <= 24; i++) {
            float u = (float)i / 24.0f;
            px[n] = x + d * u, py[n++] = base - hh * ease_exp(u);
        }
    }
    for (int i = 1; i < n; i++)                      /* under the curve, the track's colour thinned */
        for (int32_t xi = f_floor(px[i - 1] + 0.5f); xi < f_floor(px[i] + 0.5f); xi++) {
            float u = px[i] > px[i - 1] ? (xi - px[i - 1]) / (px[i] - px[i - 1]) : 0.0f;
            int32_t yt = f_floor(py[i - 1] + (py[i] - py[i - 1]) * u + 1.5f);
            if (yt < (int32_t)base)
                cv_rect(xi, yt, 1, (int32_t)base - yt, K_TINT);
        }
    for (int i = 0; i < n; i++)
        pen_to(&pn, px[i], py[i], K_NOW);
    s_cat(s_cat(t, DL_SOUND_NAME[key]), " envelope");
    pg_head(t, open ? "decay off: it plays its full length" : "from the key's lag to its decay", "");
    main_blit();
}
/* a filter's response in dB at x px from its cutoff (an octave every 22 px): a resonant two-pole section,
 * squared for the 24 dB types; hp mirrors it, bp is its band-pass with the peak at unity */
static float filt_db(float dx, float q, int hp, int bp, int steep)
{
    float wn = fm_exp2f(dx / 22.0f), m2;
    if (hp)
        wn = 1.0f / wn;
    m2 = (1.0f - wn * wn) * (1.0f - wn * wn) + wn * wn / (q * q);   /* 1 / |H|^2 */
    if (bp)
        m2 = m2 * q * q / (wn * wn > 1e-6f ? wn * wn : 1e-6f);
    return -3.0103f * fm_log2f(m2 > 1e-6f ? m2 : 1e-6f) * (steep ? 2.0f : 1.0f);
}
/* the y of db on a filter picture: 0 dB sits 22 px under the top, -48 dB at the bottom; a peak eases into the top
 * rather than running into it (a resonant 24 dB filter reaches +30 dB: cut off flat, it would look square) */
static float filt_y(float db, int32_t y0, int32_t hh)
{
    float s = (float)(hh - 22) / 48.0f;
    if (db > 0.0f)
        return (float)y0 + 22.0f - 22.0f * (1.0f - fm_exp2f(-db * s * (1.0f / 22.0f) * 1.4427f));
    return (float)y0 + 22.0f - db * s;
}
/* a drum key's own filter: its response at the cutoff (bright), at where the envelope takes the cutoff
 * (faint), the cutoff's mark; off: a flat line */
static void draw_key_filter(void)
{
    int trk = sel_trk(), key = ui.dsound % DL_NSOUND;
    const uint8_t *p = par_now(trk) + TP_DRUM(key, 0);
    int ft = p[DP_FTYPE] % NDF;
    uint32_t h = hash_u(hash_u(2166136261u, 0xF2u), (uint32_t)trk | (uint32_t)key << 4 | (uint32_t)ft << 8 |
                                          (uint32_t)p[DP_CUT] << 12 | (uint32_t)p[DP_RES] << 20);
    int32_t x0 = 12, y0 = PG_Y, w = 216, hh = PG_H, fc = x0 + 10 + p[DP_CUT] * (w - 20) / 127;
    char t[48];
    h = hash_u(h, p[DP_FENV] | (uint32_t)p[DP_DRIVE] << 8);
    if (!begin_main(h))
        return;
    cv_rect(x0, y0 + hh, w, 1, K_LINE);
    if (ft == DF_OFF) {
        cv_rect(x0, y0 + 22, w, 2, K_DIM);
        s_cat(s_cat(t, DL_SOUND_NAME[key]), " has no filter");
        pg_head("off", t, "press PRESET to add one");
        main_blit();
        return;
    }
    {
        float q = 0.7f + (float)p[DP_RES] * 6.0f / 127.0f, ys[217], ye[217];
        float reach = ((float)p[DP_FENV] - 64.0f) * (6.0f / 64.0f) * 22.0f;   /* the envelope's reach, px */
        int hp = ft == DF_HP, bp = ft == DF_BP;
        pen_t pn = {0}, pe = {0};
        for (int32_t x = 0; x <= w; x++) {
            float y = filt_y(filt_db((float)(x0 + x - fc), q, hp, bp, 0), y0, hh);
            float z = filt_y(filt_db((float)(x0 + x - fc) - reach, q, hp, bp, 0), y0, hh);
            ys[x] = y < (float)y0 ? (float)y0 : y > (float)(y0 + hh) ? (float)(y0 + hh) : y;
            ye[x] = z < (float)y0 ? (float)y0 : z > (float)(y0 + hh) ? (float)(y0 + hh) : z;
        }
        for (int32_t x = 0; x < w; x++) {
            int32_t yt = f_floor(ys[x] + 1.5f);
            if (yt < y0 + hh)
                cv_rect(x0 + x, yt, 1, y0 + hh - yt, K_TINT);
        }
        if (p[DP_FENV] != 64)
            for (int32_t x = 0; x <= w; x++)
                pen_to(&pe, (float)(x0 + x), ye[x], K_DIM);
        for (int32_t x = 0; x <= w; x++)
            pen_to(&pn, (float)(x0 + x), ys[x], K_NOW);
    }
    cv_rect(fc, y0, 1, hh, K_FAINT);
    {                                                /* its type the title, then what it is on and what shapes it */
        char b[48], *e = b;
        s_cat(s_cat(t, DL_SOUND_NAME[key]), "'s filter");
        b[0] = 0;
        if (p[DP_DRIVE])
            e = s_cat(e, "driven");
        if (p[DP_FENV] != 64)
            s_cat(e, p[DP_FENV] > 64 ? (p[DP_DRIVE] ? ", the envelope opens it" : "the envelope opens it")
                                     : (p[DP_DRIVE] ? ", the envelope closes it" : "the envelope closes it"));
        pg_head(tp_info_par(TP_DRUM(key, DP_FTYPE), proj.trk[trk].par)->names[ft], t, b);
    }
    main_blit();
}
static void draw_env(int which)                      /* 0 the amp's, 1 the filter's, 2 + e mod envelope e */
{
    int trk = sel_trk(), filter = which == 1, b = which == 0 ? TP_A : filter ? TP_FA : TP_ME(which - 2, ME_A);
    int drum = is_drum(trk) && filter;
    const uint8_t *p = par_now(trk);
    char l1[40], l2[40], num[12], unit[6];
    uint32_t h = hash_u(hash_u(2166136261u, 0xE7u), (uint32_t)trk | (uint32_t)which << 4 | (uint32_t)p[b] << 8 |
                                          (uint32_t)p[b + 1] << 16 | (uint32_t)p[b + 2] << 24);
    float x0 = 12.0f, y0 = (float)PG_Y, w = 216.0f, hh = (float)PG_H, base = y0 + hh, x = x0, a, d, r, s;
    float px[64], py[64], dy;
    int n = 0, st;
    pen_t pn = {0};
    h = hash_u(h, p[b + 3] | (uint32_t)drum << 8);
    l1[0] = l2[0] = 0;
    if (which >= 2) {                                /* a mod envelope's: "to cutoff", "+50 %, loop" */
        const int e = which - 2;
        h = hash_u(h, p[TP_ME(e, ME_TGT)] | (uint32_t)p[TP_ME(e, ME_AMT)] << 8 | (uint32_t)p[TP_ME(e, ME_LOOP)] << 16);
        tp_text_par(TP_ME(e, ME_TGT), p[TP_ME(e, ME_TGT)], p, num, unit);
        if (!p[TP_ME(e, ME_TGT)])
            s_cat(l1, "press SEL to choose a target");
        else {
            char *c;
            s_cat(s_cat(l1, "to "), num);
            tp_text_par(TP_ME(e, ME_AMT), p[TP_ME(e, ME_AMT)], p, num, unit);
            c = s_cat(s_cat(l2, num), unit);
            if (p[TP_ME(e, ME_LOOP)])
                s_cat(c, ", loop");
        }
    } else
        s_cat(l1, drum ? "shapes every sound in the kit" : filter ? "how the filter opens and closes" : "how loud a note is as it plays");
    if (is_acid(trk) && !which) {                   /* the 303's: over 3 s, the filter's opening (its attack's rise,
                                                      * its decay), an accented note's dimmer, the held note's level */
        const float ta = 0.3f * fm_exp2f(p[TP_A] * (13.28771238f / 127.0f)), td = 200.0f * fm_exp2f(p[TP_D] * (3.321928095f / 127.0f));
        const float tc = 30.0f + p[TP_S] * (2970.0f / 127.0f), tl = 30.0f + p[TP_R] * (2970.0f / 127.0f);
        pen_t pa = {0}, pc = {0}, pl = {0};
        if (!begin_main(hash_u(h, 0xAC1Du)))
            return;
        cv_rect((int32_t)x0, (int32_t)base, (int32_t)w, 1, K_LINE);
        for (int32_t xi = 0; xi <= (int32_t)w; xi++) {
            float ms = (float)xi * (3000.0f / w);
            float rise = 1.0f - fm_expf(-ms / ta), fl = rise * fm_expf(-ms / td), ac = fm_expf(-ms / tc);
            pen_to(&pl, x0 + (float)xi, base - hh * 0.9f * fm_expf(-ms / tl), K_LINE);
            pen_to(&pc, x0 + (float)xi, base - hh * ac * (1.0f - fm_expf(-ms / 15.0f)), K_DIM);
            if (xi)
                cv_rect((int32_t)x0 + xi, (int32_t)(base - hh * fl + 1.5f), 1, (int32_t)(hh * fl), K_TINT);
            pen_to(&pa, x0 + (float)xi, base - hh * fl, K_NOW);
        }
        pg_head("303 envelope", "filter bright, accent dim,", "level as a line");
        main_blit();
        return;
    }
    st = mv.of != trk ? 0 : which >= 2 ? mv.mst[which - 2] : filter ? mv.fst : mv.ast;   /* MOD VIEW: the newest note's
                                                      * stage and level, a dot (a mod envelope's too) */
    dy = base - hh * fm_clampf(which >= 2 ? mv.mlv[which - 2] : filter ? mv.flv : mv.alv, 0.0f, 1.0f);
    /* the shape as points: each stage a curve (attack easing in, decay and release falling exponentially) */
    if (drum) {                                      /* lag (a delay), attack, then the hit's length */
        a = 2.0f + p[TP_A] * 40.0f / 127.0f;
        d = 4.0f + p[TP_D] * 40.0f / 127.0f;
        r = 20.0f + p[TP_R] * 100.0f / 127.0f;
        px[n] = x, py[n++] = base;
        x += a;
        px[n] = x, py[n++] = base;
        for (int i = 1; i <= 12; i++) {
            float t = i / 12.0f;
            px[n] = x + d * t, py[n++] = base - hh * (1.0f - (1.0f - t) * (1.0f - t));
        }
        x += d;
        for (int i = 1; i <= 24; i++) {
            float t = i / 24.0f;
            px[n] = x + r * t, py[n++] = base - hh * ease_exp(t);
        }
    } else {
        a = 4.0f + p[b] * 60.0f / 127.0f;
        d = 4.0f + p[b + 1] * 60.0f / 127.0f;
        r = 4.0f + p[b + 3] * 60.0f / 127.0f;
        s = p[b + 2] / 127.0f;
        px[n] = x, py[n++] = base;
        for (int i = 1; i <= 12; i++) {
            float t = i / 12.0f;
            px[n] = x + a * t, py[n++] = base - hh * (1.0f - (1.0f - t) * (1.0f - t));
        }
        x += a;
        for (int i = 1; i <= 16; i++) {
            float t = i / 16.0f;
            px[n] = x + d * t, py[n++] = base - hh * (s + (1.0f - s) * ease_exp(t));
        }
        x += d;
        x = x0 + w - r;                              /* the sustain, then the release */
        px[n] = x, py[n++] = base - hh * s;
        for (int i = 1; i <= 16; i++) {
            float t = i / 16.0f;
            px[n] = x + r * t, py[n++] = base - hh * s * ease_exp(t);
        }
    }
    mv_dot = -1;
    mv_sus = st == 3 ? (mv_sus ? mv_sus : plat_ms() | 1u) : 0;
    if (st) {                                        /* the dot where its stage's curve is at its level (sustain: the
                                                      * decay's end; a release from above the sustain: its start),
                                                      * between the curve's points, so it glides rather than steps */
        int i = st == 4 ? 30 : st == 1 ? 1 : 13, e = st == 4 ? 45 : st == 1 ? 12 : 28;
        float sg = st == 1 ? -1.0f : 1.0f, g;        /* (the attack rises: its y falls) */
        while (i < e && (py[i] - dy) * sg < 0.0f)
            i++;
        g = py[i] - py[i - 1];
        mv_dot = (int32_t)(px[i] - (px[i] - px[i - 1]) * (g != 0.0f ? fm_maxf((py[i] - dy) / g, 0.0f) : 0.0f) + 0.5f);
        if (st == 3)                                 /* sustain: along its line over 7 s, then it waits at the end */
            mv_dot = (int32_t)(px[28] + (px[29] - px[28]) * fm_minf((float)(int32_t)(plat_ms() - mv_sus) * (1.0f / 7000.0f), 1.0f) + 0.5f);
        dy = (float)(int32_t)(dy + 0.5f);
        h = hash_u(h, (uint32_t)st | (uint32_t)dy << 4 | (uint32_t)mv_dot << 16);
    }
    if (!begin_main(h))
        return;
    cv_rect((int32_t)x0, (int32_t)base, (int32_t)w, 1, K_LINE);
    for (int i = 1; i < n; i++)                      /* under the curve, the track's colour thinned */
        for (int32_t xi = f_floor(px[i - 1] + 0.5f); xi < f_floor(px[i] + 0.5f); xi++) {
            float t = px[i] > px[i - 1] ? (xi - px[i - 1]) / (px[i] - px[i - 1]) : 0.0f;
            int32_t yt = f_floor(py[i - 1] + (py[i] - py[i - 1]) * t + 1.5f);
            if (yt < (int32_t)base)
                cv_rect(xi, yt, 1, (int32_t)base - yt, K_TINT);
        }
    for (int i = 0; i < n; i++)
        pen_to(&pn, px[i], py[i], K_NOW);
    if (st)
        cv_round(mv_dot - 2, (int32_t)dy - 2, 5, 5, 2, K_NOW);   /* (a bead on the line, its colour) */
    pg_head(which == 0 ? "amp envelope" : drum ? "kit envelope" : filter ? "filter envelope" : which == 2 ? "mod env 1" : "mod env 2",
            l1, l2);
    main_blit();
}
static void draw_filter(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int ft = p[TP_FTYPE] % NFT, cut = p[TP_CUT], res = p[TP_RES], dyn = ft == FT_DYNAMIC;
    uint32_t h = hash_u(hash_u(2166136261u, 0xF1u), (uint32_t)trk | (uint32_t)ft << 4 | (uint32_t)cut << 8 | (uint32_t)res << 16 |
                                          (uint32_t)p[TP_KTRK] << 24);
    int32_t x0 = 12, y0 = PG_Y, w = 216, hh = PG_H, fc = x0 + 10 + cut * (w - 20) / 127, py = -1, fm = fc;
    if (is_drum(trk) && ui.page == P_FILTER) {       /* a kit's Filter page: the key's own */
        draw_key_filter();
        return;
    }
    if (mv.of == trk)                                /* MOD VIEW: the curve at the cutoff as it sounds (the line: the knob) */
        fm = x0 + 10 + f_floor(fm_clampf((float)cut + mv.cut, 0.0f, 127.0f) * (float)(w - 20) * (1.0f / 127.0f));
    mv_fc = fm;
    if (fm != fc)
        h = hash_u(h, (uint32_t)fm);
    if (!begin_main(h))
        return;
    cv_rect(x0, y0 + hh, w, 1, K_LINE);
    if (is_drum(trk) && !dyn) {                      /* the kit's bus filter, switched off */
        cv_rect(x0, y0 + 22, w, 2, K_DIM);
        pg_head("off", "no kit filter", "press PRESET to add one");
        main_blit();
        return;
    }
    if (dyn) {                                       /* low cut .. hi cut: the band that passes */
        int32_t lo = x0 + p[TP_CUT] * (w - 20) / 127, hi = x0 + 20 + p[TP_KTRK] * (w - 20) / 127;
        cv_round(lo, y0 + 10, hi > lo ? hi - lo : 2, hh - 10, 4, K_NOW_T);
        cv_rect(lo, y0 + 10, 2, hh - 10, K_NOW);
        cv_rect(hi, y0 + 10, 2, hh - 10, K_NOW);
        pg_head("kit filter", "low cut, compression,", "drive, hi cut");
        main_blit();
        return;
    }
    {
        /* the response: a resonant two-pole section (squared for the 24 dB types) on a log frequency axis, an
         * octave every 22 px, in dB, 0 dB 22 px under the top, -48 at the bottom */
        float q = 0.7f + (float)res * 6.0f / 127.0f, ys[217];
        int steep = ft == FT_LP24 || ft == FT_LADDER, hp = ft == FT_HP12, bp = ft == FT_BP12;
        pen_t pn = {0};
        (void)py;
        for (int32_t x = 0; x <= w; x++) {
            float y = filt_y(filt_db((float)(x0 + x - fm), q, hp, bp, steep), y0, hh);
            ys[x] = y < (float)y0 ? (float)y0 : y > (float)(y0 + hh) ? (float)(y0 + hh) : y;
        }
        for (int32_t x = 0; x < w; x++) {            /* under the curve, the track's colour thinned */
            int32_t yt = f_floor(ys[x] + 1.5f);
            if (yt < y0 + hh)
                cv_rect(x0 + x, yt, 1, y0 + hh - yt, K_TINT);
        }
        for (int32_t x = 0; x <= w; x++)
            pen_to(&pn, (float)(x0 + x), ys[x], K_NOW);
    }
    cv_rect(fc, y0, 1, hh, K_FAINT);
    pg_head(tp_info_par(TP_FTYPE, p)->names[ft], is_acid(trk) ? "" : p[TP_KTRK] ? "key tracking on" : "", "");
    main_blit();
}
static float pic_atan(float x)                       /* atan x, x >= 0 (a picture's: about 0.001 rad) */
{
    int inv = x > 1.0f;
    float y, x2;
    if (inv)
        x = 1.0f / x;
    x2 = x * x;
    y = x * (0.99997726f + x2 * (-0.33262347f + x2 * (0.19354346f + x2 * (-0.11643287f + x2 * (0.05265332f - x2 * 0.01172120f)))));
    return inv ? 1.57079633f - y : y;
}
/* a slot page (Insert 1: a track's slot 1, Insert 2: its slot 2; FX I / II: the effect track's; Master FX the
 * master's): its effect (the reverb with its type), what it does, where it is, and a picture of it, from its knobs as
 * its effect names them: the dirt and the color their curves (synth.c slot_picture: the transfer, a crushed or
 * ring-modulated wave, the tilt's response, the dry dimmed behind); tremolo each side's level over two of its cycles
 * (the left bright, the right faint: apart by pan); the phaser, univibe and autowah their response; chorus and juno
 * their two taps' delays crossing; the delay its repeats; rumble its ducked tail; rat its clip; lofi its steps; the
 * reverb rings spreading. An effect without its memory says so (slot_memo) */
/* "memory full, so it's silent": a slot page's effect without its memory (set by a project, a preset, a lock or MIDI
 * where none was free; "": it has it) */
static void slot_memo(char *t, int pg)
{
    int st, q = slot_page(pg, &st);
    *t = 0;
    if (!(st < 0 ? engine_master_room() : is_fx(st) ? engine_fx_room(st - AUX_FX1) : engine_slot_room(st, q)))
        s_cat(t, "memory full, so it's silent");
}
static void draw_slot(int pg)
{
    static const char *const ABOUT[NEF] = {"no effect", "a soft saturation", "a distortion pedal",
                                           "a sine wavefolder", "fewer bits, lower sample rate", "a ring modulator",
                                           "a tilt EQ", "worn tape's warmth and wow", "an old sampler's grain",
                                           "a lofi sampler's grit", "the level rising and falling",
                                           "sweeping notches", "a throbbing vintage phase", "two voices swaying apart",
                                           "the Juno's chorus", "a filter your playing opens", "echoes in time with the tempo",
                                           "a low, dark tail that ducks", ""};   /* (the reverb: its type) */
    uint8_t mp[NTP], ms[NTP];
    int trk, q;
    const uint8_t *p = slot_vals(pg, mp, &trk, &q);
    const int mst = trk < 0, drum = !mst && is_drum(trk), send = !mst && is_fx(trk);
    if (!mst)                                        /* (MOD VIEW: at the values the MOD lanes play) */
        p = mod_shown(trk, p, ms, NTP);
    const int pe = TP_SLOT[q][SL_EF], ef = p[pe] < NEF ? p[pe] : EF_OFF;
    const float k0 = (float)p[TP_SLOT[q][SL_K1]] / 127.0f, k1 = (float)p[TP_SLOT[q][SL_K2]] / 127.0f;
    const float k2 = (float)p[TP_SLOT[q][SL_K3]] / 127.0f, mix = (float)p[TP_SLOT[q][SL_MIX]] / 127.0f;
    uint32_t h = hash_u(hash_u(2166136261u, 0xC4u + (uint32_t)q),
                        (uint32_t)(trk + 1) | (uint32_t)ef << 5 | (uint32_t)drum << 10);
    const int32_t x0 = 12, w = 216, y0 = 31, hh = MAIN_H - 73, cy = y0 + hh / 2;   /* (the picture across the band, from
                                                      * under the title to the two lines of text at the foot) */
    char t[64];
    for (int j = SL_K1; j <= SL_X1; j++)
        h = hash_u(h, p[TP_SLOT[q][j]]);
    h = hash_u(h, (uint32_t)mst | (uint32_t)send << 1 | (uint32_t)(send || mst ? 0 : ui.last_inst) << 4);
    slot_memo(t, pg);
    h = hash_s(h, t);
    if (!begin_main(h))
        return;
    const int nomem = t[0] != 0;
    s_cat(t, EFX[ef].name);
    cv_text(12, 4, &FONT_M, upcase(t), K_TEXT);      /* (its name a title: "REVERB") */
    {                                                /* under the picture, 15 px: what it does ("Reverb · hall": its type;
                                                      * without memory, that it is silent), then where it is */
        const int32_t r1 = MAIN_H - 36, r2 = MAIN_H - 19;
        if (nomem)
            text_fit(12, r1, &FONT_S, "memory full, so it's silent", 216, K_TEXT);
        else if (ef != EF_REVERB)
            text_fit(12, r1, &FONT_S, ABOUT[ef], 216, K_DIM);
        else {
            cv_round(12, r1 + FONT_B.h / 2 - 2, 4, 4, 2, K_DIM);
            text_fit(20, r1, &FONT_B, RV_NAME[p[TP_SLOT[q][SL_X1]] % NRV], 208, K_TEXT);
        }
        if (mst)
            s_cat(t, "on the whole mix");
        else if (send)
            s_cat(s_cat(t, trk == AUX_FX1 ? "send 1, keys play " : "send 2, keys play "), TRACK_NAME[inst_trk()]);
        else
            s_cat(s_cat(s_cat(t, drum && !q ? "on all of " : "after "), TRACK_NAME[trk]),
                  q ? "'s insert 1" : drum ? "'s keys" : "'s filter");
        text_fit(12, r2, &FONT_S, t, 216, K_DIM);
    }
    if (efx_is_char(ef) || ef == EF_OFF) {           /* the curve, the dry one faint behind */
        const int pt = ef == EF_TILT || ef == EF_CRUSH || ef == EF_RING || ef == EF_SAMPLER;
        int16_t ys[217], ds[217];                    /* (a pixel's height in 16ths) */
        pen_t pd = {0}, pn = {0};
        int32_t i;
        cv_rect(x0, cy, w, 1, K_LINE);
        if (!pt)
            cv_rect(x0 + w / 2, y0, 1, hh, K_LINE);
        for (i = 0; i <= w; i++) {
            float u = pt ? (float)i / (float)w : (float)i * 2.0f / (float)w - 1.0f;
            float y = fm_clampf(slot_picture(p, q, -1, u), -1.05f, 1.05f), d = fm_clampf(slot_picture(p, q, 0, u), -1.05f, 1.05f);
            y = (float)cy - y * (float)(hh / 2 - 3) / 1.05f;   /* (a full swing fills the picture to 3 px from its edge) */
            d = (float)cy - d * (float)(hh / 2 - 3) / 1.05f;
            ys[i] = (int16_t)(y * 16.0f + 0.5f);
            ds[i] = (int16_t)(d * 16.0f + 0.5f);
        }
        if (ef != EF_OFF)
            for (i = 0; i <= w; i++)
                pen_to(&pd, (float)(x0 + i), (float)ds[i] / 16.0f, K_FAINT);
        for (i = 0; i < w; i++) {                /* between the curve and the axis, the track's colour thinned */
            int32_t yt = f_floor((float)ys[i] / 16.0f + 0.5f);
            if (yt < cy)
                cv_rect(x0 + i, yt, 1, cy - yt, K_TINT);
            else if (yt > cy)
                cv_rect(x0 + i, cy + 1, 1, yt - cy, K_TINT);
        }
        for (i = 0; i <= w; i++)
            pen_to(&pn, (float)(x0 + i), (float)ys[i] / 16.0f, ef == EF_OFF ? K_DIM : K_NOW);
    } else if (ef == EF_TREMOLO) {
        float d = k1 * 0.5f, pn = k2 * 0.5f;
        pen_t pl = {0}, pr = {0};
        cv_rect(x0, y0 + hh - 4, w, 1, K_LINE);
        for (int32_t i = 0; i <= w; i++) {
            float ph = 2.0f * (float)i / (float)w;
            float gl = 1.0f - d - d * fm_sin_turns(ph), gr = 1.0f - d - d * fm_sin_turns(ph + pn);
            pen_to(&pr, (float)(x0 + i), (float)(y0 + hh - 4) - gr * (float)(hh - 12), K_FAINT);
            pen_to(&pl, (float)(x0 + i), (float)(y0 + hh - 4) - gl * (float)(hh - 12), K_NOW);
        }
    } else if (ef == EF_PHASER || ef == EF_UNIVIBE || ef == EF_AUTOWAH) {   /* the response, 20 Hz .. 20 kHz: the
                                                      * sweep's middle bright, its ends faint */
        static const float UV[4] = {1.0f, 0.068f, 0.032f, 3.19f};
        const float fq = ef == EF_PHASER ? 100.0f * fm_exp2f(k0 * 5.64f) : 0.0f;   /* (the send's: dsp/efx.c) */
        cv_rect(x0, y0 + hh - 4, w, 1, K_LINE);
        for (int c = 0; c < 3; c++) {
            pen_t pn = {0};
            float u = c == 0 ? 0.5f : c == 1 ? 0.0f : 1.0f;   /* (where in the sweep) */
            float fc = ef == EF_PHASER ? fq * fm_exp2f(k1 * 3.0f * (2.0f * u - 1.0f))
                     : ef == EF_UNIVIBE ? 220.0f * fm_exp2f(k1 * 3.2f * u * u) : 180.0f * fm_exp2f(4.3f * u);
            for (int32_t i = 0; i <= w; i++) {
                float f = 20.0f * fm_exp2f((float)i / (float)w * 9.97f), m;
                if (ef == EF_AUTOWAH) {
                    float r = f / fc, kq = 2.0f - 1.9f * k1, a = 1.0f - r * r;
                    m = fm_minf(fm_rsqrtf(a * a + kq * kq * r * r) * 0.35f, 1.0f);
                } else {
                    float ph = 0.0f, wet = ef == EF_PHASER ? 0.5f : 0.5f + 0.5f * k2;
                    for (int st = 0; st < 4; st++)
                        ph -= 2.0f * pic_atan(f / (fc * (ef == EF_PHASER ? 1.0f : UV[st])));
                    {
                        float re = 1.0f - wet + wet * fm_cosf(ph), im = wet * fm_sinf(ph);
                        m = fm_sqrtf(re * re + im * im);
                    }
                }
                pen_to(&pn, (float)(x0 + i), (float)(y0 + hh - 4) - m * (float)(hh - 12), c ? K_FAINT : K_NOW);
            }
        }
    } else if (ef == EF_CHORUS || ef == EF_JUNO) {   /* its two taps' delays over two cycles, crossing */
        float dm = ef == EF_JUNO ? (p[TP_SLOT[q][SL_K1]] % 3 == 2 ? 0.15f : 0.9f) : 0.1f + 0.9f * k1;
        pen_t pl = {0}, pr = {0};
        cv_rect(x0, cy, w, 1, K_LINE);
        for (int32_t i = 0; i <= w; i++) {
            float ph = 2.0f * (float)i / (float)w, tri = 4.0f * fm_fabsf(ph - fm_floorf(ph + 0.5f)) - 1.0f;
            pen_to(&pr, (float)(x0 + i), (float)cy + tri * dm * (float)(hh / 2 - 8), K_FAINT);
            pen_to(&pl, (float)(x0 + i), (float)cy - tri * dm * (float)(hh / 2 - 8), K_NOW);
        }
    } else if (ef == EF_DELAY) {                     /* the note, then its repeats at its time, each lower by repeats */
        const int dv = fx_delay_div(p[TP_SLOT[q][SL_K1]]);
        float fb = fx_delay_fb(p[TP_SLOT[q][SL_K2]]), lv = 1.0f;
        int32_t gap = (int32_t)(160.0f / (float)FX_DL_NOTE[dv] * (FX_DL_MARK[dv] == 'T' ? 0.667f : FX_DL_MARK[dv] ? 1.5f : 1.0f)) + 3;
        cv_rect(x0, y0 + hh - 4, w, 1, K_LINE);
        for (int32_t x = 0; x <= w && lv > 0.02f; x += gap) {
            int32_t bh = (int32_t)(lv * (float)(hh - 12));
            cv_rect(x0 + x, y0 + hh - 4 - bh, 3, bh, x ? K_NOW : K_DIM);
            lv = (x ? lv : mix) * (x ? fm_minf(fb, 0.97f) : 1.0f);
        }
    } else if (ef == EF_RUMBLE) {                    /* the hit, then the low tail rising as the duck lets go and fading
                                                      * by its decay (2 s across), its waves slower lower */
        float rt = 0.4f * fm_exp2f(k0 * 4.3f), cyc = 3.0f + 9.0f * k1;
        pen_t pt = {0}, pb = {0};
        cv_rect(x0, cy, w, 1, K_LINE);
        cv_rect(x0, y0 + 4, 3, hh - 8, K_DIM);
        for (int32_t i = 4; i <= w; i++) {
            float tt = 2.0f * (float)(i - 4) / (float)(w - 4), du = fm_minf(tt * 8.0f, 1.0f);
            float a = mix * du * du * fm_exp2f(-9.966f * tt / rt) * (float)(hh / 2 - 6), wv = fm_sin_turns(tt * cyc);
            pen_to(&pt, (float)(x0 + i), (float)cy - a * wv, K_NOW);
            pen_to(&pb, (float)(x0 + i), (float)cy + a * wv * 0.6f, K_FAINT);
        }
    } else if (ef == EF_LOFI) {                      /* a sine held in steps, the rate's */
        const int32_t st = 4 + (int32_t)((1.0f - k0) * 12.0f);
        for (int32_t x = 0; x < w; x += st)
            cv_rect(x0 + x, cy - (int32_t)(fm_sin_turns((float)x / (float)w) * (float)(hh / 2 - 8)), st, 3, K_NOW);
    } else if (ef == EF_REVERB) {                    /* rings spreading out, fainter as they go, wider by its size */
        const float sc = (float)(hh / 2 - 3) / 24.0f;   /* (the largest ring, size 100, fills the picture's height) */
        for (int k = 0; k < 6; k++) {
            float rr = sc * (8.0f + (float)k * (4.0f + 4.0f * k0));
            pen_t pn = {0};
            for (int i = 0; i <= 64; i++) {
                float u = (float)i / 64.0f;
                pen_to(&pn, (float)(x0 + w / 2) + rr * fm_sin_turns(u + 0.25f), (float)cy + rr * 0.5f * fm_sin_turns(u),
                       k & 1 ? K_DIM : K_NOW);
            }
        }
    } else if (ef == EF_RAT) {                       /* the clip's curve at its gain, the dry line faint */
        float g = 1.0f + 60.0f * k0, top;
        pen_t pd = {0}, pn = {0};
        {
            float a2 = g * g, sq = fm_rsqrtf(1.0f + a2 * a2);
            top = g * sq * fm_rsqrtf(sq);
        }
        cv_rect(x0, cy, w, 1, K_LINE);
        cv_rect(x0 + w / 2, y0, 1, hh, K_LINE);
        for (int32_t i = 0; i <= w; i++) {
            float x = (float)i * 2.0f / (float)w - 1.0f, u = g * x, a2 = u * u, sq = fm_rsqrtf(1.0f + a2 * a2);
            pen_to(&pd, (float)(x0 + i), (float)cy - x * (float)(hh / 2 - 6), K_FAINT);
            pen_to(&pn, (float)(x0 + i), (float)cy - u * sq * fm_rsqrtf(sq) / top * (float)(hh / 2 - 6), K_NOW);
        }
    }
    main_blit();
}
static void draw_sends(void)                         /* the instrument's two sends (a kit's: the key's), named with
                                                      * the effects on them */
{
    int trk = inst_trk(), key = ui.dsound % DL_NSOUND, drum = is_drum(trk);
    const uint8_t *p = par_now(trk), *sv = drum ? p + TP_DRUM(key, DP_SEND1) : p + TP_SEND1;
    uint32_t h = hash_u(hash_u(2166136261u, 0x5Eu), (uint32_t)trk | (uint32_t)sv[0] << 4 | (uint32_t)sv[1] << 12 |
                                          (uint32_t)p[TP_LEVEL] << 28);
    char t[32];
    h = hash_u(h, (uint32_t)fx_ef(AUX_FX1) | (uint32_t)fx_ef(AUX_FX2) << 5 | (uint32_t)fx_mode(AUX_FX1) << 10 |
                      (uint32_t)fx_mode(AUX_FX2) << 14 | (uint32_t)(drum ? key + 1 : 0) << 18);
    if (!begin_main(h))
        return;
    s_cat(s_cat(t, drum ? DL_SOUND_NAME[key] : TRACK_NAME[trk]), " sends");
    for (int i = 0; i < 2; i++) {
        int32_t y = 33 + i * 37, v = sv[i] * 136 / 127;
        cv_text(12, y - 1, &FONT_B, i == 0 ? "FX1" : "FX2", K_TEXT);
        cv_text(12, y + 16, &FONT_S, fx_label(AUX_FX1 + i), K_DIM);
        cv_round(92, y + 4, 136, 14, 5, K_LINE);
        if (v > 0)
            cv_round(92, y + 4, v < 14 ? 14 : v, 14, 5, K_NOW);
    }
    pg_head(t, "set up FX1 and FX2 on GLO", "");   /* (the effects are shared: a tester looked for them here, 2026-12-04) */
    main_blit();
}
/* an LFO shape at phase ph (0..1), -1..1: 0 sine, 1 saw (falling), 2 exponential, 3 square, 4 blip, 5 ramp (rising) */
static float lfo_shape_v(int shape, float ph)
{
    switch (shape) {
    case 1: return 1.0f - 2.0f * ph;
    case 2: return 2.0f * fm_exp2f(-8.0f * ph) - 1.0f;
    case 3: return ph < 0.5f ? 1.0f : -1.0f;
    case 4: return ph < 0.08f ? 1.0f : -1.0f;
    case 5: return 2.0f * ph - 1.0f;
    default: return fm_sin_turns(ph);
    }
}
static void draw_lfo(void)
{
    int trk = sel_trk();
    const uint8_t *p = par_now(trk);
    int lt = p[TP_LTYPE] % NLT, sh = p[TP_LX2];
    uint32_t h = hash_u(hash_u(2166136261u, 0x1Fu), (uint32_t)trk | (uint32_t)lt << 4 | (uint32_t)p[TP_LAMT] << 8 |
                                          (uint32_t)sh << 16 | (lt ? ui.frame / 2 : 0u) << 24);
    int32_t x0 = 12, y0 = PG_Y, w = 216, hh = PG_H, cy = y0 + hh / 2, amp = 6 + p[TP_LAMT] * (hh / 2 - 8) / 127;
    uint32_t r = 12345u;
    if (!begin_main(h))
        return;
    cv_rect(x0, cy, w, 1, K_LINE);
    {
        pen_t pn = {0};
        float scroll = (float)(ui.frame / 2u) * 2.0f;     /* the curve slides left as it runs */
        (void)r;
        for (int32_t x = 0; lt && x <= w; x++) {
            float u = (float)x + scroll, v;              /* v: -1..1 */
            if (lt == LT_WAVE && sh == 4) {              /* random: a held value a cycle (128 px), stepped */
                uint32_t k = (uint32_t)(u / 128.0f), h0 = (k * 2654435761u) >> 8;
                v = (float)(h0 & 1023u) / 511.5f - 1.0f;
            } else if (lt == LT_WAVE || lt == LT_WOBBLE) /* their shapes (synth.c lfo_wave_value, lfo_wave_trem) */
                v = lfo_shape_v(lt == LT_WAVE ? (sh & 3) == 1 ? 0 : (sh & 3) == 0 ? 3 : (sh & 3) == 2 ? 5 : 1 : sh,
                                u / 128.0f - fm_floorf(u / 128.0f));
            else if (lt == LT_DRIFT) {                   /* a held random value every 24 px, slewed between */
                uint32_t k = (uint32_t)(u / 24.0f), h0 = (k * 2654435761u) >> 8, h1 = ((k + 1u) * 2654435761u) >> 8;
                float t = (u - (float)k * 24.0f) / 24.0f, s0 = (float)(h0 & 1023u) / 511.5f - 1.0f,
                      s1 = (float)(h1 & 1023u) / 511.5f - 1.0f;
                t = t * t * (3.0f - 2.0f * t);
                v = s0 + (s1 - s0) * t;
            } else {                                     /* pump: down at once, back up exponentially */
                float t = (u - fm_floorf(u / 48.0f) * 48.0f) / 48.0f;
                v = 1.0f - 2.0f * ease_exp(t);
            }
            pen_to(&pn, (float)(x0 + x), (float)cy - v * (float)amp, K_NOW);
        }
    }
    {                                                /* its type the title, then where it goes, or what it does */
        char t[40], num[16], unit[6], *e = t;
        t[0] = 0;
        if (lt == LT_WAVE || lt == LT_DRIFT) {
            e = s_cat(t, "to ");
            tp_text_par(TP_LDEST, p[TP_LDEST], p, num, unit);
            e = s_cat(s_cat(e, num), " ");
            tp_text_par(TP_LX, p[TP_LX], p, num, unit);
            s_cat(e, num);
        } else if (lt == LT_WOBBLE)
            s_cat(t, "the volume swells and dips");
        else if (lt == LT_PUMP)
            s_cat(t, "ducks when another track plays");
        else
            s_cat(t, "turn TYPE to start the LFO");
        pg_head(tp_info_par(TP_LTYPE, p)->names[lt], t, lt == LT_DRIFT ? "a slow random wander" : "");
    }
    main_blit();
}
static void draw_players(void)
{
    int trk = sel_trk(), pl = pl_type(trk);
    const player_t *pr = &seq.player[trk < NTRK ? trk : 0];
    const int pool_on = pl == PL_RAND || (pl == PL_ARPX && trk < NTRK && proj.trk[trk].par[TP_P3]);   /* (arp+: its pool, in chord mode) */
    const uint16_t pool = pool_on ? lane_pool_get(pats.lane, trk, cur_pat(trk)) : 0;
    uint32_t h = hash_u(hash_u(2166136261u, 0x9Cu), (uint32_t)trk | (uint32_t)pl << 4 | (uint32_t)pr->nheld << 8 |
                                          (uint32_t)pr->nchord << 12 | (uint32_t)pr->arp_note << 16 | (uint32_t)pr->chord[0] << 24);
    char t[64], *e;
    for (int i = 0; i < 16; i++)
        h = hash_u(h, pr->held[i] | (uint32_t)(i < pr->nsounding ? pr->sounding[i] : 0) << 8);
    for (int i = 0; i < SN * 2; i++)
        h = hash_u(h, pr->chord[i]);
    for (int i = 0; i < 4; i++)
        h = hash_u(h, pr->phys[i]);
    h = hash_u(h, (uint32_t)ui.oct + 8u);
    uint8_t ord[12];
    const int nord = pool_on && pl == PL_ARPX ? lane_pool_order(pats.lane, trk, cur_pat(trk), ord) : 0;   /* (arp+: the order picked) */
    h = hash_u(h, pool | (uint32_t)cur_pat(trk) << 16);
    for (int i = 0; i < nord; i++)
        h = hash_u(h, ord[i] + 1u);
    h = hash_u(h, (uint32_t)ui.page | (uint32_t)arp_alt() << 8 | (uint32_t)pool_on << 9);   /* (arp+'s text follows its page) */
    if (!begin_main(h))
        return;
    if (is_drum(trk)) {
        pg_head("no player", "kit keys play their sounds", "");
        main_blit();
        return;
    }
    {
        const char *what = pl == PL_OFF ? "keys play normally"
                         : pl == PL_ARP ? arp_chords(trk) ? "each key adds its chord" : "held notes play in turn"
                         : pl == PL_STRUM ? "one key strums, more set the chord"
                         : pl == PL_ARPX ? ui.page == P_PLAYERS2 ? arp_alt() ? "same seed, same bar"
                                                                                  : "how far each one wanders"
                                         : ui.page == P_PLAYERS3 ? "bars until each repeats"
                                         : pool_on ? "a key starts the pool on its note" : "held notes, with a loose beat"
                         : pl == PL_RAND ? "SEL + a key: add or remove" : "each note holds until the next";
        pg_head(tp_info_par(TP_PLAYER, proj.trk[trk].par)->names[pl], what, "");
    }
    e = s_cat(t, pl == PL_STRUM ? "chord: " : "held: ");
    if (pool_on) {                                       /* the pattern's pool */
        e = s_cat(num_s((uint32_t)cur_pat(trk) + 1u, s_cat(t, nord > 10 ? "P" : "pool P")), ": ");   /* (twelve names need the room) */
        if (pl == PL_ARPX && !pool)                  /* (arp+: none picked, a key plays itself) */
            e = s_cat(e, "SEL + keys to pick");
        else if (!pool || (pool == 0xFFFu && pl != PL_ARPX))   /* (random: none picked, or all twelve, the same; the
                                                      * twelve would not fit) */
            e = s_cat(e, "all notes");
        else if (pl == PL_ARPX)                      /* (arp+: in the order picked, the first being its root) */
            for (int j = 0; j < nord; j++)
                e = s_cat(s_cat(e, NOTE_NAME[ord[j]]), " ");
        else
            for (int i = 0; i < 12; i++)
                if (pool >> i & 1u)
                    e = s_cat(s_cat(e, NOTE_NAME[i]), " ");
    } else if (pl == PL_STRUM) {
        e = chord_name(pr->chord, pr->nchord < SN * 2 ? pr->nchord : SN * 2, e);
        for (int i = 0; i < pr->nchord && i < SN * 2; i++) {
            if (i)
                e = s_cat(e, " ");
            e = note_name(pr->chord[i], e);
        }
    } else {
        for (int i = 0; i < pr->nheld && i < 8; i++) {
            if (i)
                e = s_cat(e, " ");
            e = note_name(pr->held[i], e);
        }
        if (!pr->nheld)
            e = s_cat(e, "-");
    }
    text_fit(12, MAIN_H - 19, &FONT_S, t, 216, K_TEXT);
    {   /* the keys as they are under the hands (F3 .. G5 at this octave): down (held, or latched by hold) in the track's
         * ink, the notes the player sounds now bright, the strum's chord marked under its keys (large type: shorter) */
        int base = KEY_BASE + ui.oct * 12, wi = 0;
        int32_t wx[24], wwid[24], y0 = PG_Y + 4, wh = PG_H - 14, bh = wh * 3 / 5, bw = 11;
        uint16_t ink = trk_ink(trk);
#define KEY_X(i) ((i) * 241 / 14)                    /* 14 white keys across the whole 240 px, a 1 px gap between */
        for (int k = 0; k < 24; k++) {               /* the white keys first, then the black on top */
            if (BLACK_KEY(base + k)) {               /* a black key sits over the gap before the next white one */
                wx[k] = KEY_X(wi) - bw / 2;
                wwid[k] = bw;
            } else {
                wx[k] = KEY_X(wi);
                wwid[k] = KEY_X(wi + 1) - KEY_X(wi) - 1;
                wi++;
            }
        }
        for (int pass = 0; pass < 2; pass++)
            for (int k = 0; k < 24; k++) {
                int n = base + k, blk = BLACK_KEY(n), down = 0, snd = 0, ch = 0;
                if (blk != pass)
                    continue;
                for (int i = 0; i < pr->nheld && i < 16; i++)
                    down |= pr->held[i] == n;
                down |= n < 128 && (pr->phys[n >> 5] >> (n & 31) & 1u);
                for (int i = 0; i < pr->nsounding && i < 16; i++)
                    snd |= pr->sounding[i] == n;
                snd |= pr->arp_note == n;
                for (int i = 0; i < pr->nchord && i < SN * 2; i++)
                    ch |= pr->chord[i] == n;
                uint16_t c = snd ? K_TEXT : down ? ink : blk ? K_PANEL : K_PANEL2;   /* flat colours: no outline */
                cv_rect(wx[k], y0, wwid[k], blk ? bh : wh, c);
                if (pool >> (n % 12) & 1u)           /* random: a dot on each note of the pool */
                    cv_round(wx[k] + (wwid[k] - 7) / 2, (blk ? y0 + bh : y0 + wh) - 10, 7, 7, 3, snd || down ? K_BG : ink);
                if (ch && pl == PL_STRUM)            /* the chord a key strums: a dot under each of its notes */
                    cv_round(wx[k] + (wwid[k] - 5) / 2, blk ? y0 + bh + 3 : y0 + wh + 3, 5, 4, 2, ink);
            }
#undef KEY_X
        for (int i = 0; i < pr->nheld && i < 16; i++)    /* a held note off these keys (another octave): an arrow */
            if (pr->held[i] < base || pr->held[i] >= base + 24)
                cv_text(pr->held[i] < base ? 0 : 232, y0 + wh / 2 - 8, &FONT_S, pr->held[i] < base ? "<" : ">", ink);
    }
    main_blit();
}
/* the pitch classes a random track may use at present (the pool picker's dots): its follow mode's notes */
static int rand_in_scale(int t, int pc)
{
    (void)t;
    (void)pc;
    return 0;
}
/* the random pool picker (chord mode on a PL_RAND track): the keys toggle pitch classes of the current
 * pattern's pool; a dot under a key marks the notes the track's follow mode allows */
static void draw_step_pool(void)
{
    int trk = sel_trk(), pat = ui.chord_pat % NPATT;
    uint16_t pool = lane_pool_get(pats.lane, trk, pat);
    uint32_t h = hash_u(hash_u(hash_u(2166136261u, 0xC4u),
                               (uint32_t)trk | (uint32_t)pat << 4 | (uint32_t)ui.oct << 12), pool);
    char t[48], *e;
    for (int i = 0; i < NKEYS; i++)
        h = hash_u(h, ui.kmode[i] == KM_STEPCHORD ? (uint32_t)ui.knote[i] + 1u : 0u);
    if (!begin_main(h))
        return;
    num_s((uint32_t)pat + 1u, s_cat(t, "POOL P"));
    cv_text(12, 4, &FONT_B, t, K_REC);
    cv_text(12 + text_w(&FONT_B, t) + 8, 4, &FONT_XS, "SEQ to exit", K_DIM);
    e = s_cat(t, "notes: ");
    if (!pool)
        e = s_cat(e, "all");
    else {
        int any = 0;
        for (int i = 0; i < 12; i++)
            if (pool >> i & 1u) {
                if (any)
                    e = s_cat(e, " ");
                e = note_name(60 + i, e);
                any = 1;
            }
    }
    text_fit(12, 24, &FONT_S, t, 216, K_TEXT);
    {
        int base = KEY_BASE + ui.oct * 12, wi = 0;
        int32_t wx[27], y0 = 48, wh = 44, bh = 27, ww = 13;
        uint16_t ink = trk_ink(trk);
        for (int k = 0; k < 27; k++)
            wx[k] = BLACK_KEY(base + k) ? 6 + wi * ww + 2 - 4 : 6 + (wi++) * ww + 2;
        for (int pass = 0; pass < 2; pass++)
            for (int k = 0; k < 27; k++) {
                int n = base + k, blk = BLACK_KEY(n), on = 0, down = 0, sc = rand_in_scale(trk, n % 12);
                if (blk != pass)
                    continue;
                on = (pool >> (n % 12)) & 1u;
                for (int i = 0; i < NKEYS; i++)
                    down |= ui.kmode[i] == KM_STEPCHORD && ui.knote[i] == n;
                {
                    uint16_t c = down ? K_TEXT : on ? ink : blk ? K_BG : K_PANEL2;
                    if (blk) {
                        cv_round(wx[k], y0, 9, bh, 2, c);
                        if (!down)
                            cv_frame(wx[k], y0, 9, bh, 2, K_LINE, c);
                    } else
                        cv_round(wx[k], y0, ww - 1, wh, 2, c);
                    if (sc)                           /* a note the follow mode allows: a dot under its key */
                        cv_rect(wx[k] + (blk ? 2 : 3), y0 + wh + 3, 5, 3, K_NOW);
                }
            }
    }
    main_blit();
}
/* chord mode (a step held, SEQ tapped), on Steps: the keys are a keyboard (Players') writing the held step's chord
 * instead of playing it. Shown in red (K_REC), as every lock is: the step's own notes lit in the track's ink, a key
 * still down bright, so the chord being built is always legible, not "in limbo" */
static void draw_step_chord(void)
{
    int trk = sel_trk(), first = 0;
    const step_t *st;
    uint32_t h;
    int s;
    for (int i = 0; i < 16; i++)
        if (ui.chord_held >> i & 1u) {
            first = i;
            break;
        }
    s = ui.chord_bar * 16 + first;
    st = chord_step(trk, first);
    h = hash_u(hash_u(2166136261u, 0xC2u), (uint32_t)trk | (uint32_t)s << 5 | (uint32_t)ui.oct << 13);
    char t[48], *e;
    uint8_t nt[SN];
    int any = 0;
    for (int i = 0; i < SN; i++)
        h = hash_u(h, st->note[i]);
    for (int i = 0; i < NKEYS; i++)
        h = hash_u(h, ui.kmode[i] == KM_STEPCHORD ? (uint32_t)ui.knote[i] + 1u : 0u);
    if (!begin_main(h))
        return;
    num_s((uint32_t)s + 1u, s_cat(t, "STEP "));
    cv_text(12, 4, &FONT_B, t, K_REC);
    cv_text(12 + text_w(&FONT_B, t) + 8, 4, &FONT_XS, "SEQ to exit", K_DIM);
    for (int i = 0; i < SN; i++)
        if (st->note[i])
            nt[any++] = st->note[i];
    e = chord_name(nt, any, s_cat(t, "chord: "));
    any = 0;
    for (int i = 0; i < SN; i++)
        if (st->note[i]) {
            if (any)
                e = s_cat(e, " ");
            e = note_name(st->note[i], e);
            any = 1;
        }
    if (!any)
        e = s_cat(e, "-");
    text_fit(12, 24, &FONT_S, t, 216, K_TEXT);
    {
        int base = KEY_BASE + ui.oct * 12, wi = 0;
        int32_t wx[27], y0 = 48, wh = 44, bh = 27, ww = 13;
        uint16_t ink = trk_ink(trk);
        for (int k = 0; k < 27; k++)
            wx[k] = BLACK_KEY(base + k) ? 6 + wi * ww + 2 - 4 : 6 + (wi++) * ww + 2;
        for (int pass = 0; pass < 2; pass++)
            for (int k = 0; k < 27; k++) {
                int n = base + k, blk = BLACK_KEY(n), on = 0, down = 0;
                if (blk != pass)
                    continue;
                for (int i = 0; i < SN; i++)
                    on |= st->note[i] == n;
                for (int i = 0; i < NKEYS; i++)
                    down |= ui.kmode[i] == KM_STEPCHORD && ui.knote[i] == n;
                {
                    uint16_t c = down ? K_TEXT : on ? ink : blk ? K_BG : K_PANEL2;
                    if (blk) {
                        cv_round(wx[k], y0, 9, bh, 2, c);
                        if (!on && !down)
                            cv_frame(wx[k], y0, 9, bh, 2, K_LINE, c);
                    } else
                        cv_round(wx[k], y0, ww - 1, wh, 2, c);
                }
            }
    }
    main_blit();
}
/* the Mix page (2026-12-14): a row a track, as the Song page's, T1-T8 on screen, FX I and FX II scrolled to. A row's
 * bar is one dB scale, -48 at its left end to +6 at its right, with faint lines at 0, -12 and -24 (no names): the
 * track's meter fills it in its colour (after the fader, eng_peak; it falls 24 dB a second), its fader is a white
 * block, and its level in dB stands after it. Muted (or out of a solo): the row in grey; wet only: "W" */
#define MIX_ROWS 8
#define MIX_LH 18
#define MIX_X 22
#define MIX_W 176
#define MIX_DB_HI 6.0f
#define MIX_DB_LO (-48.0f)
static int32_t mix_x(float db)                   /* a level in dB: its place on the bar */
{
    db = db > MIX_DB_HI ? MIX_DB_HI : db < MIX_DB_LO ? MIX_DB_LO : db;
    return MIX_X + (int32_t)((db - MIX_DB_LO) * (float)MIX_W / (MIX_DB_HI - MIX_DB_LO) + 0.5f);
}
static float lin_db(float g) { return g > 1e-6f ? fm_log2f(g) * 6.0206f : -120.0f; }
static int lev_now(int t)                             /* a track's level now (a lock's, a motion's; an FX track's return) */
{
    const int p = is_fx(t) ? TP_CMIX : TP_LEVEL, lv = engine_live(t, p);
    return lv >= 0 ? lv : proj.trk[t].par[p];
}
static void draw_mix(void)
{
    static float m_db[NALLTRK];
    static uint32_t m_last;
    static uint8_t top;                          /* the first row shown: the selected track's always on screen */
    static const uint8_t ROW[10] = {0, 1, 2, 3, 4, 5, 6, 7, AUX_FX1, AUX_FX2};
    static const int8_t MARK[3] = {0, -12, -24};
    const int sel = sel_trk();
    uint32_t h = hash_u(hash_u(2166136261u, 0x3Cu), (uint32_t)sel);
    if (!main_r0) {                              /* (the first strip: the meters and the scroll move on) */
        const uint32_t now = plat_ms(), dt = now - m_last;
        const float fall = (float)(dt > 1000u ? 1000u : dt) * 0.024f;
        m_last = now;
        for (int t = 0; t < NALLTRK; t++) {      /* the engine's loudest since the last look, then the fall */
            const float db = lin_db((float)ui_peak[t] * (1.0f / 16383.5f));   /* (meters_take's) */
            if (dt > 250u)                       /* (back on the page: what piled up meanwhile is old) */
                m_db[t] = MIX_DB_LO - 1.0f;
            m_db[t] = fm_maxf(db, m_db[t] - fall);
        }
        for (int i = 0; i < 10; i++)
            if (ROW[i] == sel)
                top = (uint8_t)(i < top ? i : i >= top + MIX_ROWS ? i - MIX_ROWS + 1 : top);
    }
    h = hash_u(h, top);
    for (int t = 0; t < NTRK; t++)               /* (the mixer's mutes) */
        h = hash_u(h, eng_amix[t]);
    for (int i = 0; i < 10; i++)
        h = hash_u(h, (uint32_t)mix_x(m_db[ROW[i]]) | (uint32_t)lev_now(ROW[i]) << 16);
    if (!begin_main(h))
        return;
    for (int i = 0; i < MIX_ROWS; i++) {
        const int r = ROW[top + i], on = r == sel, fx = r >= NTRK, lv = lev_now(r);
        const int off = !fx && eng_amix[r] == AMIX_MUTE, wet = !fx && eng_amix[r] == AMIX_WET;
        const int32_t y = 2 + i * MIX_LH, by = y + 1, bh = MIX_LH - 3;
        const int32_t mx = mix_x(m_db[r]);
        const uint16_t ink = trk_ink(r);
        const uint16_t bar = off ? grey_at(K_TEXT, 8) : on ? K_PANEL2 : col_mix(K_PANEL, K_PANEL2, 5u);
        char t[16], unit[8];
        if (on)
            cv_rect(0, y, 240, MIX_LH - 1, K_PANEL);
        if (fx) {
            t[0] = 'F';
            t[1] = r == AUX_FX1 ? '1' : '2';
            t[2] = 0;
        } else
            num_s((uint32_t)r + 1u, t);
        text_c(11, cap_y(y, MIX_LH - 1, &FONT_B), &FONT_B, t, off ? grey_at(ink, 50) : ink);
        if (top + i == NTRK)                     /* (the line the FX tracks sit under) */
            cv_rect(0, y - 1, 240, 1, K_DIM);
        cv_round(MIX_X, by, MIX_W, bh, 2, bar);
        if (!off && mx > MIX_X + 2)
            cv_round(MIX_X, by, mx - MIX_X, bh, 2, ink_mix(ink, 9));
        for (int k = 0; k < 3; k++)              /* 0, -12, -24 dB */
            for (int32_t j = 0; j < bh; j++)
                cv_blend(mix_x((float)MARK[k]), by + j, K_TEXT, off ? 30u : 56u);
        if (wet)
            text_r(MIX_X + MIX_W - 4, cap_y(by, bh, &FONT_S), &FONT_S, "W", ink);
        cv_round(clampi(mix_x(lv ? lin_db(tp_level_gain(lv)) : MIX_DB_LO) - 3, MIX_X, MIX_X + MIX_W - 6), by, 6, bh, 1,
                 off ? grey_at(K_TEXT, 24) : K_TEXT);   /* the fader */
        tp_text(TP_LEVEL, lv, 0, t, unit);       /* (the number alone: "off", "-12", "+6.2") */
        text_r(237, cap_y(y, MIX_LH - 1, &FONT_B), &FONT_B, t, off ? K_FAINT : on ? K_TEXT : K_DIM);
    }
    main_blit();
}
static void draw_master(void)
{
    int pg = ui.page == P_MASTER ? 0 : 2;
    uint8_t ms[NMS];
    const uint8_t *m = mod_shown(MODT_MST, proj.master, ms, NMS);   /* (MOD VIEW: as the MOD lanes play them) */
    uint32_t h = hash_u(hash_u(2166136261u, 0x3Au), (uint32_t)pg);
    int32_t x0 = 16, y0 = 12, w = 208, hh = 84, cy = y0 + hh / 2;
    int pv = pg == 2 ? (int)(eng_pump_db * (float)(hh - 10) / 24.0f)   /* the pump's duck, now (pixels) */
                     : (int)(eng_clip * (float)(hh - 10));   /* how deep CLIP is clipping, now (its ceiling: all) */
    for (int i = 0; i < NMS; i++)
        h = hash_u(h, m[i]);
    h = hash_u(h, (uint32_t)pv);
    if (!begin_main(h))
        return;
    if (pg == 0)
        w = 150;                                     /* (CLIP, KNOB 4, its column on the right) */
    cv_rect(x0, cy, w, 1, K_LINE);
    if (pg == 0) {
        pen_t pn = {0};
        const int32_t cx = 186, v = m[MS_CLIP] * (hh - 10) / 127;
        cv_round(cx, y0, 30, hh, 4, K_PANEL);        /* CLIP: its drive up from the bottom, as Master out's knobs; */
        cv_round(cx, y0 + hh - v, 30, v, 4, K_NOW);
        if (pv > 0)                                  /* how deep it clips now, hanging from the top, as the pump's
                                                      * duck */
            cv_round(cx + 4, y0 + 2, 22, pv < hh - 4 ? pv : hh - 4, 3, K_NOW_M);
        text_c(cx + 15, y0 + hh + 2, &FONT_S, m[MS_CLIP] ? "drive" : "drive off", K_DIM);
        for (int32_t x = 0; x <= w; x++) {           /* the three bands, eased into each other */
            float u = (float)x / (float)w * 3.0f - 0.5f, g0, g1, t, b;
            int i = u < 0.0f ? 0 : u >= 2.0f ? 2 : (int)u;
            static const uint8_t BAND[3] = {MS_EQ_LO, MS_EQ_MID, MS_EQ_HI};
            t = u - (float)i;
            t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
            t = t * t * (3.0f - 2.0f * t);
            g0 = (float)m[BAND[i]];
            g1 = (float)m[BAND[i < 2 ? i + 1 : 2]];
            b = g0 + (g1 - g0) * t;
            pen_to(&pn, (float)(x0 + x), (float)cy - (b - 64.0f) * (float)(hh / 2 - 6) / 64.0f, K_NOW);
        }
        cv_text(x0, y0 + hh + 2, &FONT_S, "64 keeps a band flat", K_DIM);
    } else {
        static const char *const NM[4] = {"drums", "melodic", "comp", "pump"};   /* (the knobs' names, MS_NAME) */
        for (int i = 0; i < 4; i++) {
            int32_t x = x0 + i * 52, v = m[MS_PERC + i] * (hh - 10) / 127;
            cv_round(x + 8, y0, 30, hh, 4, K_PANEL);
            cv_round(x + 8, y0 + hh - v, 30, v, 4, i == 2 ? K_NOW_M : K_NOW);
            if (i == 3 && pv > 0)                    /* the pump: its duck now, hanging from the top */
                cv_round(x + 12, y0 + 2, 22, pv < hh - 4 ? pv : hh - 4, 3, K_NOW_M);
            text_c(x + 23, y0 + hh + 2, &FONT_S, NM[i], K_DIM);
        }
    }
    main_blit();
}
/* Master filter: each filter's response (fx.c master_filter_db), 20 Hz .. 20 kHz across, +12 .. -24 dB down; the
 * drums', the melodic group's and the mix's, one above the other, their knobs' values beside */
static void draw_mfilt(void)
{
    static const char *const NM[3] = {"drums", "melodic", "mix"};
    uint8_t ms[NMS];
    const uint8_t *m = mod_shown(MODT_MST, proj.master, ms, NMS);   /* (MOD VIEW: as the MOD lanes play them) */
    uint32_t h = hash_u(hash_u(2166136261u, 0x3Bu), (uint32_t)m[MS_DFILT] | (uint32_t)m[MS_MELF] << 8 |
                                                     (uint32_t)m[MS_MFILT] << 16 | (uint32_t)m[MS_FRES] << 24);
    const int32_t x0 = 16, w = 208, y0 = LARGE ? 2 : 10, gap = 4;
    const int32_t ph = (MAIN_H - y0 - 2 * gap - 6) / 3 < 30 ? (MAIN_H - y0 - 2 * gap - 6) / 3 : 30;
    if (!begin_main(h))
        return;
    for (int j = 0; j < 3; j++) {
        const int v = m[j == 0 ? MS_DFILT : j == 1 ? MS_MELF : MS_MFILT], r = m[MS_FRES];
        const int32_t top = y0 + j * (ph + gap), zero = top + ph / 3;   /* (0 dB a third down: +12 above, -24 below) */
        const int on = master_filter_hz(v) != 0.0f;
        pen_t pn = {0};
        char t[16];
        cv_round(x0, top, w, ph, 4, K_PANEL);
        cv_rect(x0 + 78, zero, w - 84, 1, K_LINE);
        for (int32_t x = 0; x <= w - 84; x += 2) {
            float hz = 20.0f * fm_exp2f((float)x * (9.9657843f / (float)(w - 84))), db = master_filter_db(v, r, hz);
            db = db > 12.0f ? 12.0f : db < -24.0f ? -24.0f : db;
            pen_to(&pn, (float)(x0 + 78 + x), (float)zero - db * ((float)ph / 36.0f), on ? K_NOW : K_DIM);
        }
        mfilt_text(v, t);
        cv_text(x0 + 8, top + 1, &FONT_S, NM[j], on ? K_TEXT : K_DIM);   /* (the name, and under it the filter) */
        cv_text(x0 + 8, top + 15, &FONT_S, t, on ? K_TEXT : K_DIM);
    }
    main_blit();
}
static const felucca_font_t *setup_f;                /* setup_row's face (0: FONT_S) */
static void setup_row(int32_t y, const char *name, const char *val)
{
    const felucca_font_t *f = setup_f ? setup_f : &FONT_S;
    cv_text(12, y, f, name, K_DIM);
    text_r(228, y, f, val, K_TEXT);
}
/* the shared LFO: its shape across a cycle, a dot where it is now; the tracks it moves, lit */
static void draw_glfo(void)
{
    const uint8_t *g = proj.trk[AUX_GLFO].par;
    int sh = g[TP_LTYPE] % (NGS + 1), now = (int)(engine_glfo_now() * 24.0f), route = (int)glfo_route();
    uint32_t h = hash_u(hash_u(2166136261u, 0x6F0u), (uint32_t)sh | (uint32_t)route << 4 | (uint32_t)g[TP_LDEST] << 12 |
                                           (uint32_t)(now + 32) << 16 | (uint32_t)g[TP_LAMT] << 24);
    h = hash_u(h, g[TP_P1]);
    const int32_t x0 = 12, w = 204, cy = PG_Y + 26;
    pen_t pn = {0};
    char t[24], kt[24];
    if (!begin_main(h))
        return;
    if (!sh) {
        s_cat(t, "the shared LFO is off");
        s_cat(kt, "turn KNOB 1 to pick a shape");
    } else {
        cv_rect(x0, cy, w, 1, K_LINE);
        for (int i = 0; i <= 52; i++) {           /* (the random shape: a few steps, as it holds a value a cycle) */
            float ph = (float)i / 52.0f, v;
            switch (sh - 1) {
            case GS_TRI: v = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph; break;
            case GS_UP: v = 2.0f * ph - 1.0f; break;
            case GS_DOWN: v = 1.0f - 2.0f * ph; break;
            case GS_SQUARE: v = ph < 0.5f ? 1.0f : -1.0f; break;
            case GS_RANDOM: v = (float)((i / 13 * 5 + 3) % 7 - 3) / 3.0f; break;
            default: v = fm_sin_turns(ph); break;
            }
            pen_to(&pn, (float)x0 + ph * (float)w, (float)cy - v * 23.0f, K_NOW);
        }
        cv_round(x0 + w + 4, cy - now - 3, 6, 6, 3, K_TEXT);   /* (where it is now, at the right) */
        s_cat(s_cat(t, "moves "), GLFO_DEST[g[TP_LDEST] % NGD]);
        {                                             /* (on a kit: the sound it moves) */
            int ks = g[TP_P1];
            s_cat(s_cat(kt, "on kits: "), ks >= 1 && ks <= NDRUM ? DL_SOUND_NAME[ks - 1] : "all sounds");
        }
    }
    for (int i = 0; i < NTRK; i++) {             /* the tracks it moves: black keys 1-8 */
        int32_t x = 14 + i * 26, on = route >> i & 1;
        cv_round(x, PG_Y + PG_H - 18, 22, 18, 4, on ? trk_ink(i) : K_PANEL);
        text_c(x + 11, cap_y(PG_Y + PG_H - 18, 18, &FONT_S), &FONT_S, TRACK_NAME[i], on ? K_BG : K_DIM);
    }
    pg_head(GLFO_SHAPE[sh], t, kt);
    main_blit();
}
static void setup_slot(int i, int on, int act, int have, uint32_t tx, uint32_t bars)
{
    static const char *const ACT[NSA] = {"OPEN", "SAVE", "NEW"};
    const int32_t y = 3 + i * 49, h = 46;
    const int open = i == proj_slot, ask = on && setup_asking();
    char n[2] = {(char)('1' + i), 0}, t[16];
    if (on)
        cv_frame(4, y, 232, h, 8, ask ? RGB(235, 170, 50) : K_TEXT, K_PANEL);
    else
        cv_round(4, y, 232, h, 8, K_PANEL);
    if (ask) {
        static const char *const Q[4] = {"", "LOSE UNSAVED CHANGES?", "REPLACE PROJECT ", "WIPE PROJECT "};
        t[0] = 0;
        if (ui.slot_q == SQ_LOSE)
            s_cat(t, Q[SQ_LOSE]);
        else
            s_cat(s_cat(s_cat(t, Q[ui.slot_q]), n), "?");
        cv_text(12, y + 7, &FONT_B, t, K_TEXT);              /* (the question; under it the two answers, at the left) */
        cv_text(12 + text_w(&FONT_S, "SEL yes") + 16, y + 25, &FONT_S, "HOME no", K_DIM);
        cv_text(12, y + 25, &FONT_S, "SEL yes", K_TEXT);
        return;
    }
    if (open)
        cv_round(9, y + 11, 23, 24, 5, K_NOW);
    text_c(20, cap_y(y + 11, 24, &FONT_M), &FONT_M, n, open ? K_BG : have ? K_TEXT : K_DIM);
    if (have) {
        bpm_text(tx, t);
        s_cat(t + s_len(t), " BPM");
        cv_text(39, y + 7, &FONT_B, t, K_TEXT);
        if (bars)
            s_cat(num_s(bars, t), bars == 1u ? " BAR" : " BARS");
        else {
            t[0] = 0;
            s_cat(t, "NO SONG");
        }
        cv_text(39, y + 25, &FONT_S, t, K_DIM);
    } else
        cv_text(39, y + 15, &FONT_B, "EMPTY", K_DIM);
    if (!on)
        return;
    for (int a = 0; a < NSA; a++) {                  /* all three, the one picked white */
        const int32_t x = 104 + a * 44;
        const int pick = a == act, off = !have && a == SA_OPEN;
        cv_round(x, y + 9, 42, 28, 6, pick ? (off ? K_DIM : K_TEXT) : K_LINE);
        text_c(x + 21, cap_y(y + 9, 28, &FONT_S), &FONT_S, ACT[a], pick ? K_BG : off ? K_FAINT : K_TEXT);
    }
}
static void draw_setup(void)
{
    const int row = slot_row(), act = ui.slot_act % NSA;
    uint16_t tx[NPROJ];
    uint8_t bars[NPROJ], have[NPROJ];
    uint32_t h = hash_u(2166136261u, 0x5E700u | (uint32_t)row << 1 | (uint32_t)act << 4);
    h = hash_u(h, (uint32_t)proj_slot | (uint32_t)K_NOW << 8);   /* (the open one's mark, in the track's colour) */
    h = hash_u(h, (uint32_t)setup_asking() | (uint32_t)ui.slot_q << 1 | (uint32_t)ui.dirty << 4);
    for (int s = 0; s < NPROJ; s++) {
        have[s] = (uint8_t)project_slot_info(s, &tx[s], &bars[s]);
        if (s == proj_slot) {                        /* (the open one: as it is now, not as last saved) */
            have[s] = 1;
            tx[s] = proj.tempo_x10;
            bars[s] = (uint8_t)song_len(&pats.song);
        }
        h = hash_u(h, have[s] ? (uint32_t)tx[s] | (uint32_t)bars[s] << 16 | 1u << 30 : 0u);
    }
    if (!begin_main(h))
        return;
    for (int s = 0; s < NPROJ; s++)
        setup_slot(s, s == row, act, have[s], tx[s], bars[s]);
    main_blit();
}
static uint32_t status_peak;                          /* the highest peak shown since the screen reader said it (ui.c) */
static void draw_status(void)
{
    char t[24], *e;
    uint32_t cpu = plat_cpu_pct(), peak = plat_cpu_peak_pct(), xr = plat_xruns();
    if (peak > status_peak)
        status_peak = peak;
    uint32_t h = hash_u(2166136261u, 0x57A00u | cpu | peak << 8 | (uint32_t)eng_voices << 16 | (uint32_t)eng_voices_max << 24);
    h = hash_u(h, xr ^ eng_guard_count << 8 ^ (uint32_t)engine_core2_state() << 28 ^ (uint32_t)d909_res_ok() << 31);
    if (!begin_main(h))
        return;
    if (LARGE)                                       /* (large type: the debug build's seven rows at 12 px) */
        setup_f = &LFONT_XS;
    e = num_s(cpu, t);
    e = s_cat(e, "%, peak ");
    e = num_s(peak, e);
    s_cat(e, "%");
    setup_row(LY(2, 1), "audio load", t);
    e = num_s((uint32_t)eng_voices, t);
    e = s_cat(e, " of ");
    e = num_s((uint32_t)eng_voices_max, e);
    setup_row(LY(18, 14), "voices", t);
    setup_row(LY(34, 27), "second core", CORE2_NAME[engine_core2_state() & 3]);
    if (LARGE) {                                     /* (large type: the guard and the dropouts one row) */
        s_cat(num_s(xr, s_cat(num_s(eng_guard_count, t), " / ")), "");
        setup_row(40, "guard trips / dropouts", t);
    } else {
        num_s(eng_guard_count, t);
        setup_row(50, "guard trips", t);
        num_s(xr, t);
        setup_row(66, "dropouts", t);
    }
    setup_row(LY(82, 53), "version", APP_VERSION);
    setup_row(LY(98, 66), "909 cymbals", d909_res_ok() ? "installed" : "reinstall LOOM-8");
    setup_f = 0;   /* (the resource region: the
                                                                                     * installer writes them) */
    main_blit();
}

/* step record on a play page: the cursor's bar as a strip of 16 cells along the main band's foot, so the
 * keys' writes are not blind */
#define RS_H 16
static void draw_rec_strip(void)
{
    int trk = sel_trk(), b = ui.cursor / 16;
    const tpat_t *tp;
    uint32_t h;
    if (!srec_on() || !is_seqt(trk) || lst.open || ui.page < P_ENGINE || ui.page > P_PLAYERS3)
        return;
    tp = tpat(trk);
    h = hash_u(hash_u(2166136261u, 0x55u), (uint32_t)ui.cursor | (uint32_t)trk << 8);
    for (int i = 0; i < 16; i++)
        h = hash_u(h, !step_empty(pat_st(&pats, tp, b * 16 + i)));
    if (h == ui.sig[5])
        return;
    ui.sig[5] = h;
    cv_begin(240, RS_H, K_BG);
    for (int i = 0; i < 16; i++) {
        int st = b * 16 + i;
        int32_t x = 8 + i * 14;
        uint16_t c = st >= tp_len(tp) ? K_BG : !step_empty(pat_st(&pats, tp, st)) ? K_TINT : K_PANEL;   /* (as Steps draws them) */
        cv_round(x, 3, 12, 11, 2, c);
        if (st == ui.cursor)
            cv_frame(x - 1, 2, 14, 13, 3, K_REC, c);
    }
    cv_blit(0, MAIN_Y + MAIN_H - RS_H);
}
static void ink_follow(void)                         /* another track: its ink, every band drawn again */
{
    int trk = sel_trk();
    const int big = loom_type(large_type());             /* (gfx_loom.c) */
    const bands_t *b = &BANDS[!big ? (lst.open ? 0 : roll_page() || (ui.page >= P_ENGINE && ui.page <= P_MENV2) || ui.page == P_LFO || ui.page == P_LFO2 || ui.page == P_SENDS || ui.page == P_SONG || ui.page == P_MOD || ui.page == P_MIX || ui.page == P_SETUP ||
                                           ui.page == P_PLAYERS || ui.page == P_PLAYERS2 || ui.page == P_PLAYERS3 || ui.page == P_GLFO ? 3
                                      : glo_tab_n(ui.page) ? 4 : ui.page == P_INSERT || ui.page == P_CHARACTER ? 3 : 0)
                              : steps_page(ui.page) && is_seqt(trk) ? 2 : 1];
    theme = THEME_OF_PROJ();
    const int it = mod_sel() ? NTRK : trk;           /* (MOD: the aux ink) */
    if (k_th == theme && k_now == trk_ink(it) && band == b)
        return;
    if (k_th != theme || band != b)                  /* another theme or type: the whole screen, the gaps between the
                                                      * bands too */
        lcd_fill(0, 0, 240, 240, K_BG);
    band = b;
    large_on = (uint8_t)big;
    k_th = theme;
    k_now = trk_ink(it);
    k_tint = trk_tint(it);
    k_mid = ink_mix(k_now, theme->mid);
    for (uint32_t i = 0; i < sizeof ui.sig / sizeof ui.sig[0]; i++)
        ui.sig[i] ^= 0x5A5A5A5Au;
}
/* the MOD page: the lane picked as it plays over the pattern's steps (a glide's line, a step's stairs; its values dots,
 * the held step outlined, the keys' 16 steps shaded, the playhead), its name and kind above, the pattern below */
static void mod_curve(const lane_t *L, const uint8_t *val, int len, int v0, int16_t *out)   /* each step's value as it plays (-1 none) */
{
    int last = -1, lv = v0;
    for (int s = 0, q; s < len; s++) {
        if (val[s] != LOCK_NONE) {
            out[s] = (int16_t)(lv = val[s]);
            last = s;
            continue;
        }
        for (q = s + 1; q < len && val[q] == LOCK_NONE; q++)
            ;
        if (!lane_glide(L) || q >= len)              /* a step lane, or past the last value: held (none before) */
            out[s] = (int16_t)(last >= 0 ? lv : -1);
        else if (last < 0)                           /* moving to the first value, from where the target is */
            out[s] = (int16_t)(v0 + (int)((float)(val[q] - v0) * lane_curve(lane_shape(L), (float)s / (float)q)));
        else
            out[s] = (int16_t)(lv + (int)((float)(val[q] - lv) * lane_curve(lane_shape(L), (float)(s - last) /
                                                                                   (float)(q - last))));
    }
}
/* a moving lane's value at p (steps, a step's centre at its index: between them, in its shape; mod_curve's) */
static float mod_curve_at(const lane_t *L, const uint8_t *val, int len, int v0, float p)
{
    int a, q, la;
    float va;
    if (p < 0.0f)
        p = 0.0f;
    a = (int)p;
    for (la = a; la >= 0 && val[la] == LOCK_NONE; la--)
        ;
    for (q = a + 1; q < len && val[q] == LOCK_NONE; q++)
        ;
    va = la >= 0 ? (float)val[la] : (float)v0;
    if (q >= len)                                    /* (past the last value: held) */
        return va;
    if (la < 0)
        la = 0;
    return va + ((float)val[q] - va) * lane_curve(lane_shape(L), (p - (float)la) / (float)(q - la));
}
/* the Lanes page (2026-12-11): the lane picked, its values as dots and what plays as a line, the steps shown (KNOB 3)
 * scrolling with the cursor (ALGORITHM; the see-through column) */
static void draw_mod(void)
{
    uint8_t ix[NMODL];
    const int pt = mod_pat_now(), n = mod_lanes_now(ix), l = mod_lane_now();
    const modpat_t *mp = &pats.mod[pt];
    const int len = mod_len_now(), pos = playing() && seq.mod_pat == pt ? seq.mod_pos : -1;
    const int six = mod_scale_six(mp->scale), at = lane_at(), vis = lane_vis();
    const int first = clampi(ui.lane_first, 0, len - vis);
    const lane_t *L = l >= 0 ? &pats.lane[l] : 0;
    const int tg = L ? lane_mod_tgt(L) : 0, v0 = L ? mod_val(tg, L->param) : 0;
    const int32_t gx = 8, gw = 224, gy = 36, gh = MAIN_H - 36 - 4;
    uint32_t h = hash_u(hash_u(2166136261u, 0x4Du), (uint32_t)pt | (uint32_t)(l + 1) << 4 | (uint32_t)len << 12 |
                                          (uint32_t)(pos + 1) << 20);
    int16_t cv[MOD_STEPS];
    uint8_t mv[MOD_STEPS];                           /* (the lane's values, its pages' lanes together) */
    char t[40];
    for (int i = 0; i < MOD_STEPS; i++)
        mv[i] = L ? (uint8_t)mod_val_at(pats.lane, l, i) : LOCK_NONE;
    h = hash_u(h, (uint32_t)at | (uint32_t)vis << 10 | (uint32_t)first << 20);
    h = hash_u(h, ms_live() ? 1u << 16 | (uint32_t)ui.ms_c1 << 8 | ui.ms_c0 : 0u);
    h = hash_u(h, (uint32_t)n | (uint32_t)v0 << 8 | (uint32_t)mp->scale << 16);
    h = hash_u(h, (uint32_t)pats.song.mod | (uint32_t)(L ? L->pat : 0) << 8 | (uint32_t)ui.mod_lane << 16);
    h = hash_u(h, L ? (uint32_t)L->param | (uint32_t)L->trk << 16 : 0u);
    for (int i = 0; L && i < MOD_STEPS; i += 4)
        h = hash_u(h, (uint32_t)mv[i] | (uint32_t)mv[i + 1] << 8 | (uint32_t)mv[i + 2] << 16 | (uint32_t)mv[i + 3] << 24);
    if (!begin_main(h))
        return;
    /* the bars, as the song's and the piano roll's line: a segment each 16 steps, bright the one playing (stopped: the
     * cursor's; playing elsewhere, the cursor's in MOD's ink) */
    for (int b = 0; b * 16 < len; b++) {
        const int32_t x0 = gx + gw * (b * 16) / len, x1 = gx + gw * (b * 16 + 16 < len ? b * 16 + 16 : len) / len;
        const int on = pos >= 0 ? pos / 16 : at / 16;
        cv_rect(x0 + 1, 0, x1 - x0 - 2, 3, b == on ? K_TEXT : b == at / 16 ? K_NOW : K_LINE);
    }
    if (!L) {
        num_s((uint32_t)pt + 1u, s_cat(t, "NO LANES ON P"));
        text_c(120, 38, &FONT_M, t, K_TEXT);
        text_c(120, 78, &FONT_S, "Hold SEQ on a sound page", K_DIM);
        text_c(120, 100, &FONT_S, "and turn a knob", K_DIM);
        main_blit();
        return;
    }
    const uint16_t ink = tg < NTRK ? trk_ink(tg) : K_TEXT;   /* (a track's colour; the master, FX I and II white) */
    {                                                /* its name, large; the cursor's step */
        char nm[40], *e;
        const felucca_font_t *f = &FONT_M;
        int32_t w;
        mod_tgt_name(tg, L->param, nm);
        for (e = nm; *e; e++)                        /* (the large face: capitals only) */
            if (*e >= 'a' && *e <= 'z')
                *e = (char)(*e - 32);
        num_s((uint32_t)at + 1u, s_cat(t, "step "));
        w = gw - text_w(&FONT_S, t) - 8;
        if (text_w(f, nm) > w)                       /* (a long name: the smaller bold) */
            f = &FONT_B;
        text_fit(gx, f == &FONT_M ? 8 : 8 + FONT_M.base - FONT_B.base, f, nm, w, ink);
        text_r(gx + gw, 8 + FONT_M.base - FONT_S.base, &FONT_S, t, K_DIM);
    }
    {                                                /* the grid: bars, beats, and (few shown) the steps */
        const int big = six >= 8;                    /* (a step half a bar or more: lines every 4 bars, beats' the bars) */
        const int lu = big ? 64 : 16, tu = big ? 16 : 4;
        for (int c = 0; c <= vis; c++) {
            const int u = (first + c) * six;
            const int32_t x = gx + gw * c / vis - (c == vis);
            if (!(u % lu))
                cv_rect(x, gy, 1, gh, K_DIM);
            else if (!(u % tu) && vis <= 64)
                cv_rect(x, gy, 1, gh, K_LINE);
            else if (vis <= 16)
                cv_rect(x, gy + gh - 4, 1, 4, K_LINE);
        }
        cv_rect(gx, gy + gh, gw, 1, K_LINE);
    }
    const int sa = ms_live() ? clampi(ui.ms_c0 - first, 0, vis) : 0;   /* the selection: tinted, framed below */
    const int sb = ms_live() ? clampi(ui.ms_c1 - first + 1, 0, vis) : 0;
    const int32_t sx = gx + gw * sa / vis, sw = sa < sb ? clampi(gw * sb / vis - gw * sa / vis + 1, 4, 240) : 0;
    if (sw)
        sel_tint(sx, gy, sw, gh);
    mod_curve(L, mv, len, v0, cv);
    {
        const int lo = mod_lo(tg, L->param), hi = mod_hi(tg, L->param), spn = hi > lo ? hi - lo : 1;
        const int32_t foot = gy + gh - 3, rise = gh - 6;
        int32_t py = -1;
#define LN_Y(v) (foot - (int32_t)(clampi((v), lo, hi) - lo) * rise / spn)
        if (lane_glide(L)) {                         /* a moving shape: a smooth line, a point every 2 pixels */
            float lx = -1.0f, ly = 0.0f;
            for (int32_t x = 0; x <= gw; x += 2) {
                const float sp = (float)first + (float)x * (float)vis / (float)gw;
                const int c = (int)sp < len ? (int)sp : len - 1;
                float y;
                if (cv[c] < 0) {
                    lx = -1.0f;
                    continue;
                }
                y = (float)foot - (fm_clampf(mod_curve_at(L, mv, len, v0, sp - 0.5f), (float)lo, (float)hi) -
                                   (float)lo) * (float)rise / (float)spn;
                if (lx >= 0.0f)
                    cv_linef(lx, ly, (float)(gx + x), y, ink, 1.6f);
                lx = (float)(gx + x);
                ly = y;
            }
        }
        for (int32_t x = 0; !lane_glide(L) && x < gw; x++) {   /* a step lane: stairs */
            const float sp = (float)first + (float)x * (float)vis / (float)gw;
            const int c = (int)sp;
            int v;
            if (c >= len)
                break;
            v = cv[c];
            if (v < 0) {
                py = -1;
                continue;
            }
            const int32_t y = LN_Y(v), a = py < 0 || py > y ? y : py, b = py < 0 || py < y ? y : py;
            cv_rect(gx + x, a, 1, b - a + 1 + (a == b), ink);
            py = y;
        }
        for (int c = first; c < first + vis && c < len; c++)   /* the values: dots */
            if (mv[c] != LOCK_NONE)
                cv_dotf((float)gx + ((float)(c - first) + 0.5f) * (float)gw / (float)vis, (float)LN_Y(mv[c]) + 0.5f,
                        vis <= 16 ? 3.2f : vis <= 32 ? 2.4f : 1.6f, K_TEXT);
#undef LN_Y
    }
    if (sw)                                          /* (no side where it runs on past the screen) */
        sel_frame(sx, gy, sw, gh, ui.ms_c0 >= first, ui.ms_c1 < first + vis, 1, 1);
    if (at >= first && at < first + vis) {           /* the cursor: a see-through column, as the piano roll's */
        const int32_t x0 = gx + gw * (at - first) / vis, x1 = gx + gw * (at - first + 1) / vis;
        for (int32_t j = gy - 4; j < gy + gh; j++)
            for (int32_t i = x0; i < (x1 - x0 < 3 ? x0 + 3 : x1); i++)
                cv_blend(i, j, K_TEXT, 80u);
    }
    if (pos >= first && pos < first + vis)           /* the playhead */
        cv_rect(gx + gw * (pos - first) / vis + gw / vis / 2, gy - 4, 2, gh + 4, K_TEXT);
    main_blit();
}
static void draw_main(int trk);
/* GLO's FX and Master: their tabs under the header, the one shown solid white (2026-12-14) */
#define TABS_H 22
static void draw_tabs(void)
{
    const int n = glo_tab_n(ui.page), a = glo_tab_at(ui.page);
    const uint32_t h = 0x7AB00000u | (uint32_t)ui.page;
    if (!n || LARGE) {                               /* (a page with no tabs forgets them: ink_follow's XOR on a band change
                                                      * is undone by the way back, and the tabs would then look drawn) */
        ui.sig[6] = 0;
        return;
    }
    if (h == ui.sig[6])
        return;
    ui.sig[6] = h;
    cv_begin(240, TABS_H, K_BG);
    const int32_t gap = KT_GAP, w = (KT_W - gap * (n - 1)) / n;
    for (int i = 0; i < n; i++) {
        const int32_t x = KT_X + i * (w + gap);
        const int on = i == glo_tab(ui.page);
        cv_round(x, 1, w, TABS_H - 3, 4, on ? K_TEXT : K_PANEL);
        text_c(x + w / 2, cap_y(1, TABS_H - 3, &FONT_B), &FONT_B, GLO_TAB_NAME[a + i], on ? K_BG : K_DIM);
    }
    cv_blit(0, (uint32_t)HDR_H);
}
static void draw_page(void)
{
    if (!lst.open)
        draw_tabs();
    else
        ui.sig[6] = 0;
    if (lst.open) {
        draw_list();
        return;
    }
    main_r0 = 0;                                     /* the first strip decides; the rest, if it drew */
    main_drawn = 0;
    draw_main(sel_trk());
    for (main_r0 = CV_ROWS; main_drawn && main_r0 < MAIN_H; main_r0 += CV_ROWS)
        draw_main(sel_trk());
    main_r0 = 0;
}
static void draw_main(int trk)
{
    switch (ui.page) {
    case P_ARRANGE: draw_home(); break;
    case P_SONG: draw_song(); break;
    case P_STEPS: case P_BAR:                        /* (P_BAR: SEQ's second page of knobs, the same steps; 2026-12-04) */
        if (ui.chordmode && is_seqt(trk) && !is_drum(trk))
            if (ui.chord_pool)
                draw_step_pool();
            else
                draw_step_chord();
        else if (roll_page() && !LARGE)
            draw_roll();
        else
            draw_steps();
        break;
    case P_CHARACTER: case P_INSERT: case P_FX1: case P_FX2: draw_slot(ui.page); break;
    case P_SEND1: case P_SEND2: draw_slot(fx_of_send(ui.page)); break;   /* (the effect's own screen) */
    case P_SENDS: draw_sends(); break;
    case P_ENGINE: case P_PLAY: case P_PLAY2: case P_SUB: case P_OSC2: case P_KMOD: case P_ENV: case P_ENV2: case P_KITF:
    case P_MENV1: case P_MENV2:
    case P_FILTER: case P_LFO: case P_LFO2: case P_PLAYERS: case P_PLAYERS2: case P_PLAYERS3:
        if (is_aux(trk))
            draw_slot(trk == AUX_FX1 ? P_FX1 : P_FX2);
        else if (ui.page == P_ENGINE || ui.page == P_OSC2 || (is_drum(trk) && (ui.page == P_PLAY || ui.page == P_SUB)))
            draw_engine();
        else if (ui.page == P_KMOD && is_rayon(trk))
            draw_rayon_ops();
        else if (ui.page == P_KMOD && is_tulle(trk))
            draw_tulle_grain();
        else if (ui.page == P_KMOD && is_tartan(trk))
            draw_engine();                       /* (its morphs: the chord's levels and places, the Engine page's) */
        else if (ui.page == P_KMOD)
            draw_knit_mod();
        else if (ui.page == P_PLAY)
            draw_play();
        else if (ui.page == P_PLAY2 && is_drum(trk))
            draw_sends();
        else if (ui.page == P_PLAY2 && is_midi(trk))
            draw_play2();
        else if (ui.page == P_PLAY2)
            draw_volume();
        else if (ui.page == P_SUB)
            draw_sub();
        else if (ui.page == P_ENV && is_drum(trk))
            draw_key_env();
        else if (ui.page == P_ENV || ui.page == P_ENV2 || ui.page == P_MENV1 || ui.page == P_MENV2)
            draw_env(ui.page == P_ENV ? 0 : ui.page == P_ENV2 ? 1 : 2 + ui.page - P_MENV1);
        else if (ui.page == P_FILTER || ui.page == P_KITF)
            draw_filter();
        else if (ui.page == P_LFO || ui.page == P_LFO2)
            draw_lfo();
        else
            draw_players();
        break;
    case P_MIX: draw_mix(); break;
    case P_MOD: draw_mod(); break;
    case P_MASTER: case P_MASTER3: draw_master(); break;
    case P_MFILT: draw_mfilt(); break;
    case P_MASTER2: draw_slot(P_MASTER2); break;
    case P_GLFO: draw_glfo(); break;
    case P_SETUP: draw_setup(); break;
    default: draw_status(); break;
    }
}
