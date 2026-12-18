/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8's input: the panel's buttons, keys and encoders, what they do on each page, and the screen reader.
 * Part of the unity build, after pages.c; the host simulator includes it too. The gestures are the OP-XY
 * notebook's, with HOME as shift and a held step as "what is on it":
 *
 *   HOME   its page; held: + step + white key = a component (black
 *          key = its value), + REC undo, + PLAY redo, + SELECT tempo, + black key on Mix = mute
 *   SEQ    Steps (page 2 Bar)      EDIT Engine (Play; a drum key's pages)   ENV Envelope (filter envelope)
 *   FX     Filter (Sends)          LFO  LFO (LFO 2)        ARP  Players (its page 2, hold)
 *   GLO    Mix, Master, Setup, Status
 *   PLAY   start (from the top: every track's step 1) / stop; REC + PLAY = live recording (stopped: waits for the
 *          first key; playing: keeps REC on)
 *   REC    held while playing: records while held; stopped: a tap arms step record
 *   SAVE   save (held + white key: a slot, or a user preset on the sound pages)
 *   SELECT the track (roll: rows)  ALGORITHM by context  PRESETS the page's preset (page button held: its pages) */

static void step_rec_start(void);
#ifdef PLAT_HOST
static void sp_msg(const char *a, const char *b, uint32_t flags)   /* host only: a message as the tests' "said" sees it */
{
    char t[100];
    uint32_t i, k = 0;
    if (!ann_on())
        return;
    for (i = 0; i < 48u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0] && k)
        t[k++] = ' ';
    for (i = 0; i < 48u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')
        k--;
    t[k] = 0;
    ann_say(t, 0, flags);
}
#else
#define sp_msg(a, b, f) ((void)0)
#endif

static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    sp_msg(a, b, flags);
    for (i = 0; i < sizeof ui.msg[0] - 1u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < sizeof ui.msg[1] - 1u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    upcase(ui.msg[0]);
    upcase(ui.msg[1]);
    ui.msg_until = plat_ms() + 1300u;
    ui.msg_no = 0;
    {
        static const char *const DONE[] = {"SAVED", "CLEARED", "COPIED", "PASTED", "ROTATED", "DUPLICATED", "RECORDED",
                                           "LOCKS CLEARED", "NEW PROJECT", "LOADED", "SCRAMBLED",
                                           "RESET", "INSERTED", "DELETED", "PRESET SAVED", "ALL NOTES OFF", "REMOVED", "WOVEN"};
        const char *m = ui.msg[0];
        ui.msg_kind = AL_INFO;
        if (m[0] == 'U' && m[1] == 'N' && m[2] == 'D' && m[3] == 'O')
            ui.msg_kind = AL_UNDO;
        else if (m[0] == 'R' && m[1] == 'E' && m[2] == 'D' && m[3] == 'O')
            ui.msg_kind = AL_REDO;
        else
            for (uint32_t k = 0; k < sizeof DONE / sizeof DONE[0]; k++) {
                const char *p = DONE[k], *q = m;
                while (*p && *p == *q)
                    p++, q++;
                if (!*p) {
                    ui.msg_kind = AL_DONE;
                    break;
                }
            }
        ui.undo_tip = 0;
        if (ui.msg_kind != AL_UNDO && ui.msg_kind != AL_REDO) {   /* an edit undo takes back: the footer says how,
                                                      * a while */
            static const char *const UNDOABLE[] = {"CLEARED", "PASTED", "ROTATED", "DUPLICATED", "DOUBLED", "REMOVED",
                                                   "SCRAMBLED", "RESET", "DELETED", "INSERTED", "SHIFTED", "WOVEN"};
            for (uint32_t k = 0; k < sizeof UNDOABLE / sizeof UNDOABLE[0]; k++) {
                const char *p = UNDOABLE[k], *q = m;
                while (*p && *p == *q)
                    p++, q++;
                if (!*p) {
                    ui.undo_tip = plat_ms() + 3500u;
                    break;
                }
            }
        }
    }
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    if (!LARGE && AL_X + text_w(&FONT_B, ui.msg[0]) + 8 + text_w(&FONT_XS, ui.msg[1]) > 236) {   /* (large type: the
                                                     * header's own check, pages.c hdr_cut) */
        printf("  FAIL message too wide for the header: %s %s\n", ui.msg[0], ui.msg[1]);
        msg_too_wide++;
    }
#endif
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
static void say_no(const char *a, const char *b)
{
    say_as(a, b, ANN_NOW | ANN_KEEP);
    ui.msg_no = 1;
    ui.msg_until = plat_ms() + 2000u;
}
static void say_not_saved(void)                 /* "flash error 7": the number says why (project.c store_err) */
{
    char t[24];
    num_s((uint32_t)project_store_err(), s_cat(t, "flash error "));
    say_no("NOT SAVED", t);
}
void ui_say(const char *a, const char *b) { say(a, b); }
const char *ui_page_name(void) { return page_name_of(ui.page, sel_trk()); }   /* (the header's: a kit's Key, Sends ...) */

static void mark_dirty(void)
{
    ui.dirty = 1;
    ui.act_t = plat_ms();
}
int ui_dirty(void) { return ui.dirty; }
int ui_asking(void) { return ui.ask; }

static uint8_t accel_off;
#ifdef PLAT_HOST
#define ACCEL_OFF (accel_off || plat_host_exact)  /* the simulator's "spin": exactly the steps given */
#else
#define ACCEL_OFF accel_off
#endif
static int32_t accel(int role, int32_t s)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (!a || ACCEL_OFF)
        return s;
    if (a > 1)
        dt /= a;
    m = dt < 15u ? 6u : dt < 30u ? 4u : dt < 60u ? 2u : 1u;
    return s * (int32_t)m;
}
static void touch(int k)
{
    ui.touched = (int8_t)k;
    ui.touch_until = plat_ms() + 900u;
}
static int ordinal(const uint8_t *t, int n, int k)
{
    for (int i = 0; i < n; i++)
        if (t[i] == k)
            return i;
    return -1;
}
static int key_note(int k) { return KEY_BASE + k + ui.oct * 12; }
/* a drum track's keys: the 11 keys on the black keys, spread over the white keys too (a key is note 1..11,
 * as the steps hold it) */
static int key_sound(int k)
{
    int b = ordinal(BLACK_K, 11, k);
    if (b >= 0)
        return b + 1;
    return ordinal(WHITE_K, 16, k) % DL_NSOUND + 1;
}

/* ---------------------------------------------------- the engine glue --- */
static void apply_aux(int trk)                   /* (an FX track's values reach its send by engine_set) */
{
    (void)trk;
}
static void undo_keep(void);
static void undo_sound(int trk);
static void undo_sounds(int first, int n);
static void undo_master(void);
static void undo_arr(void);
static void cc_in_drain(void);                    /* midicc.c: MIDI in's CCs, Program Changes, scene notes */
static void cc_out_param(int trk, int p);         /* midicc.c: a parameter changed (sent when by hand, CC OUT on) */
static void cc_out_master(int m);
static void cc_out_mutes(void);                   /* midicc.c: a track's mute changed: its CC 9 */
static void kits_check(void)                      /* three kits sound at once (engine.c NDL): one gone silent, however
                                                  * (the engine list, a preset, a kit, a load), is said */
{
    static uint8_t seen;
    uint8_t m = eng_kit_silent, n = (uint8_t)(m & ~seen);
    seen = m;
    for (int t = 0; t < NTRK; t++)
        if (n >> t & 1u) {
            char a[16];
            s_cat(s_cat(a, TRACK_NAME[t]), " SILENT");
            say_no(a, "only 3 kits play");
            break;
        }
}
static uint8_t cc_hand;                           /* (midicc.c's: knob() and list_change() running) */
static void sound_reset(uint8_t *par, int engine)   /* the engine's defaults; MIDI OUT stays (routing, not sound) */
{
    int out = par[TP_CHAN];
    sound_default(par, engine);
    par[TP_CHAN] = (uint8_t)out;
}
static int lane_trk(void);
static void cursor_move(int d, int bars);
static void mod_from_song(void);
static void mod_grow(int p, int bars);
static void set_tp(int trk, int p, int v)
{
    uint8_t *par = proj.trk[trk].par;
    int was_rand;
    if (p < 0 || p >= NTP)
        return;
    if (!is_aux(trk)) {
        const tp_info_t *in = tp_info_par(p, par);
        v = clampi(v, in->lo, in->hi);
    } else
        v = clampi(v, 0, 127);
    if (par[p] == v)
        return;
    undo_sound(trk);
    was_rand = !is_aux(trk) && !is_drum(trk) && (par[TP_PLAYER] % NPL == PL_RAND || par[TP_PLAYER] % NPL == PL_ARPX);
    if (p == TP_LTYPE && !is_aux(trk)) {         /* another LFO type: a knob that means the same there keeps its
                                                  * value (wave and drift share speed, amount, dest, param); one
                                                  * that means another thing starts from its default */
        static const uint8_t LQ[5] = {TP_LSPEED, TP_LAMT, TP_LDEST, TP_LX, TP_LX2};
        const char *was[5];
        for (int i = 0; i < 5; i++)
            was[i] = tp_info_par(LQ[i], par)->name;
        par[p] = (uint8_t)v;
        engine_set(trk, p, v);
        for (int i = 0; i < 5; i++) {
            const tp_info_t *in = tp_info_par(LQ[i], par);
            if (!s_eq(was[i], in->name) || par[LQ[i]] < in->lo || par[LQ[i]] > in->hi)
                par[LQ[i]] = in->def;
            engine_set(trk, LQ[i], par[LQ[i]]);
        }
        mark_dirty();
        return;
    }
    if (p == TP_PLAYER && !is_aux(trk) && !is_drum(trk)) {   /* another player: as the LFO's types above, a knob
                                                  * that means the same there keeps its value, another starts from its
                                                  * default (the arp's gate after random's late %, or after none) */
        const char *was[8];
        for (int i = 0; i < 8; i++)
            was[i] = tp_info_par(TP_P1 + i, par)->name;
        par[p] = (uint8_t)v;
        for (int i = 0; i < 8; i++) {
            const tp_info_t *in = tp_info_par(TP_P1 + i, par);
            if (!s_eq(was[i], in->name) || par[TP_P1 + i] < in->lo || par[TP_P1 + i] > in->hi) {
                par[TP_P1 + i] = in->def;
                engine_set(trk, TP_P1 + i, in->def);
            }
        }
    }
    par[p] = (uint8_t)v;
    if (is_drum(trk) && tp_is_dkey(p) && (p - TP_DRUM0) % DP_N == DP_MODEL) {   /* another model on a key: its
                                                                                * own knobs from its defaults */
        int key = (p - TP_DRUM0) / DP_N;
        engine_set(trk, p, v);
        for (int k = 0; k < 4; k++) {
            par[TP_DRUM(key, DP_K1 + k)] = DM_DEFAULT[v % NDM][k];
            engine_set(trk, TP_DRUM(key, DP_K1 + k), par[TP_DRUM(key, DP_K1 + k)]);
            par[TP_DRUMX(key, k)] = DM_DEFAULT2[v % NDM][k];   /* (knobs 5..8: a model's with eight; else 0) */
            engine_set(trk, TP_DRUMX(key, k), par[TP_DRUMX(key, k)]);
        }
        if (v % NDM >= DM_909CH && v % NDM <= DM_909CRASH && !d909_res_ok())
            say_no("NO SAMPLES", "reinstall LOOM-8");   /* (the 909 cymbals: the installer writes them beside it) */
        mark_dirty();
        return;
    }
    if (p == TP_ENGINE && !is_aux(trk)) {
        sound_reset(par, v);
        memset(proj.trk[trk].name, 0, NAME_LEN);
        engine_set_all(trk);
        {                                        /* a kit has a page more under ENV: off it, back to the first */
            int g = page_group(ui.page);
            if (grp_index(ui.page) < 0)
                ui.page = (uint8_t)grp_page(g, 0);
        }
    } else
        engine_set(trk, p, v);
    if (p == TP_PLAYER && !is_aux(trk) && !is_drum(trk) && v == PL_RAND) {
        static const uint8_t SD[8] = {64, 32, 32, 0, 0, 16, 0, 0};   /* note, pitch, rhythm, oct down, time, length, vel, gate */
        for (int i = 0; i < 8; i++) {                                /* a new random track makes a phrase at once */
            par[TP_P1 + i] = SD[i];
            engine_set(trk, TP_P1 + i, SD[i]);
        }
        par[TP_RUP] = 0;                                             /* (oct up) */
        engine_set(trk, TP_RUP, 0);
    }
    if (p == TP_PLAYER && !is_aux(trk) && !is_drum(trk)) {           /* arp+'s seeds and bars: their defaults (the others' 0) */
        for (int i = 0; i < NAX; i++) {
            par[TP_AX0 + i] = (uint8_t)tp_info_par(TP_AX0 + i, par)->def;
            engine_set(trk, TP_AX0 + i, par[TP_AX0 + i]);
        }
    }
    if (p == TP_LDEST && !is_aux(trk) && par[TP_LX] > tp_info_par(TP_LX, par)->hi) {   /* another module: a control
                                                  * past its last (the synth's extras, #52) from its first */
        par[TP_LX] = 0;
        engine_set(trk, TP_LX, 0);
    }
    if (p == TP_O2WAVE && !is_aux(trk) && o2w_shaped(v)) {          /* knit's osc 2: its shape where the wave sits */
        static const uint8_t AT[3] = {0, 64, 127};                   /* (saw, square, pulse) */
        par[TP_O2SHAPE] = AT[v - O2W_SAW];
        engine_set(trk, TP_O2SHAPE, par[TP_O2SHAPE]);
    }
    if (was_rand && (is_drum(trk) || (par[TP_PLAYER] % NPL != PL_RAND && par[TP_PLAYER] % NPL != PL_ARPX)))
        lane_pool_free(pats.lane, trk);              /* (another player, or an engine without one) */
    if (is_aux(trk))
        apply_aux(trk);
    cc_out_param(trk, p);
    mark_dirty();
}
static void set_tempo_x10(int x10)
{
    x10 = clampi(x10, 400, 2200);
    proj.tempo_x10 = (uint16_t)x10;
    engine_tempo(x10);
    mark_dirty();
}
static void set_groove_type(int g)
{
    proj.groove = (uint8_t)clampi(g, 0, NGROOVE - 1);
    engine_groove();
    mark_dirty();
}
static void set_groove_amt(int a)               /* one amount for every pattern */
{
    proj.groove_amt = (int8_t)clampi(a, -99, 99);
    engine_groove();
    mark_dirty();
}
/* the Mix page's audio mutes (proj.mixm, mixk: the project's): a track's channel on, muted (its dry
 * and its sends off: FX I and II ring out what they have) or wet only (its dry off, its sends on); a kit's keys one by
 * one. The notes play on. Into the engine every frame (mix_send), a solo's
 * others muted there, and a kit's: the sounds its own solo leaves out */
static int mix_keys(int t) { return proj.mixk[t][0] | proj.mixk[t][1] << 8; }
static void mix_send(void)
{
    for (int t = 0; t < NTRK; t++) {
        int st = proj.mixm[t] % 3u;
        if (ui.solo)                             /* (a solo: the others muted; one soloed is heard, wet only kept) */
            st = !(ui.solo >> t & 1u) ? MIX_MUTE : st == MIX_MUTE ? MIX_ON : st;
        engine_amix(t, st, ui.ksolo[t] ? ~ui.ksolo[t] & ((1 << NDRUM) - 1) : mix_keys(t));
    }
}
static void mix_say(int t)
{
    say(proj.mixm[t] == MIX_MUTE ? "MUTED" : proj.mixm[t] == MIX_WET ? "WET ONLY" : "UNMUTED", TRACK_NAME[t]);
}
static void solo_end(void);
static void mix_put(int t, int st)
{
    if (ui.solo_lat) {                           /* a mute changed: a double tap's solo ends first */
        ui.solo_lat = 0;
        solo_end();
    }
    proj.mixm[t] = (uint8_t)st;
    mark_dirty();
}
static void mix_sound(int t, int snd)            /* a kit's key muted at the mixer, or back */
{
    const int m = mix_keys(t) ^ 1 << snd;
    proj.mixk[t][0] = (uint8_t)m;
    proj.mixk[t][1] = (uint8_t)(m >> 8);
    mark_dirty();
    say(m >> snd & 1 ? "MUTED" : "UNMUTED", DL_SOUND_NAME[snd]);
}
/* a preset is the sound (its sends too); the track's level and pan stay its own */
static void load_preset(int trk, const preset_t *pr)
{
    uint8_t *par = proj.trk[trk].par;
    undo_sound(trk);
    preset_sound(par, pr);                       /* (knit's Osc 2 page too) */
    {                                            /* (the name's string ends at its 0: nothing read past it) */
        int i = 0;
        for (; i < NAME_LEN && pr->name[i]; i++)
            proj.trk[trk].name[i] = pr->name[i];
        for (; i < NAME_LEN; i++)
            proj.trk[trk].name[i] = 0;
    }
    engine_sound_new(trk);                       /* (its next notes afresh: no last sound ringing under them) */
    engine_set_all(trk);
    mark_dirty();
}
static int presets_all(void) { return NPRESETS + NUSER_PRESETS; }
static const char *preset_name(int i, char *t)
{
    if (i < NPRESETS)
        return PRESETS[i].name;
    {
        int u = i - NPRESETS;
        char *e = num_s((uint32_t)u + 1u, s_cat(t, "U"));
        if (user_name[u][0]) {
            e = s_cat(e, " ");
            for (int k = 0; k < NAME_LEN && user_name[u][k]; k++)
                *e++ = user_name[u][k];
            *e = 0;
        }
        return t;
    }
}
static int preset_engine(int i)                  /* a preset's engine (a user slot never saved: -1) */
{
    if (i < NPRESETS)
        return PRESETS[i].engine;
    i -= NPRESETS;
    return user_name[i][0] ? user_engine[i] : -1;
}
static int name_is(const char *a, const char *b) /* two preset names (NAME_LEN, maybe unterminated) */
{
    for (int i = 0; i < NAME_LEN; i++) {
        if (a[i] != b[i])
            return 0;
        if (!a[i])
            return 1;
    }
    return 1;
}
static int preset_apply(int trk, int i);
/* PRESETS: the next sound of the track's own engine (its factory presets, then the user presets saved from it);
 * the message says what it is for and where: "PAD 3/16 MUSLIN PAD" (a user preset: "PRESET 17/18") */
static void preset_step(int trk, int d)
{
    int eng = proj.trk[trk].par[TP_ENGINE], n = 0, at = -1, i, to, all, last = ui.preset_i;
    char a[16], b[24];
    /* where it is: the preset picked last while the track still has its name (a user preset keeps the name of the
     * factory sound it came from: by name alone it is that sound, and its neighbours came next), else the first of
     * that name */
    if (last >= presets_all() || preset_engine(last) != eng ||
        !name_is(last < NPRESETS ? PRESETS[last].name : user_name[last - NPRESETS], proj.trk[trk].name))
        last = -1;
    for (i = 0; i < presets_all(); i++)
        if (preset_engine(i) == eng) {
            if (last >= 0 ? i == last : at < 0 && i < NPRESETS && name_is(PRESETS[i].name, proj.trk[trk].name))
                at = n;
            n++;
        }
    if (!n) {
        say_no("NO PRESETS", "for this engine");
        return;
    }
    all = n;
    to = at < 0 ? (d > 0 ? 0 : n - 1) : ((at + d) % n + n) % n;
    for (i = 0, n = 0; i < presets_all(); i++)
        if (preset_engine(i) == eng && n++ == to)
            break;
    preset_apply(trk, i);
    ui.preset_i = (uint16_t)i;
    ui.pick_preset = (uint16_t)(i < NPRESETS ? i : 0);
    num_s((uint32_t)all, s_cat(num_s((uint32_t)to + 1u, s_cat(s_cat(a, i < NPRESETS ? RL_NAME[PRESETS[i].role % NRL] : "PRESET"), " ")), "/"));
    say(a, preset_name(i, b));
}
static void preset_apply_u(int trk, const user_preset_t *up)   /* a user preset's sound on track trk */
{
    undo_sound(trk);
    memcpy(proj.trk[trk].par, up->par, NTP_SOUND);
    proj.trk[trk].par[TP_ENGINE] = up->engine;
    for (int k = 0; k < PS_N - NTP_SOUND; k++)   /* (the sound past par[0..NTP_SOUND): its fields in PS_X's order) */
        proj.trk[trk].par[PS_X[k]] = (&up->o2fine)[k];
    memcpy(proj.trk[trk].name, up->name, NAME_LEN);
    engine_sound_new(trk);
    engine_set_all(trk);
    mark_dirty();
}
static int preset_apply(int trk, int i)
{
    user_preset_t up;                            /* (a user preset read from the flash: project.c user_preset_get) */
    if (i < NPRESETS) {
        load_preset(trk, &PRESETS[i]);
        return 1;
    }
    if (user_preset_get(i - NPRESETS, &up))
        return 0;
    preset_apply_u(trk, &up);
    return 1;
}

/* ------------------------------------------------------------- undo --- */
#define UNDO_RUN_MS 1000u
#define UNDO_REC_MS 3000u
static void swap_bytes(void *a, void *b, size_t n)
{
    uint8_t *x = a, *y = b;
    while (n--) {
        uint8_t c = *x;
        *x++ = *y;
        *y++ = c;
    }
}
static int undo_run(int kind, int trk, int n, int pt, uint32_t ms)   /* 1: the stage there goes on (kept as it is) */
{
    uint32_t now = plat_ms();
    if (undo.valid && !undo.redo && undo.kind == kind && undo.trk == trk && undo.n == n && undo.pt == pt && now - undo.t < ms) {
        undo.t = now;
        return 1;
    }
    for (int q = 0; q < NQUART; q++)
        pat_held[q] = 0;                         /* (the last stage's pages of steps 64..255 free again) */
    undo.kind = (uint8_t)kind;
    undo.trk = (uint8_t)trk;
    undo.n = (uint8_t)n;
    undo.pt = (uint8_t)pt;
    undo.valid = 1;
    undo.redo = 0;
    undo.t = now;
    return 0;
}
static int lanes_get(int trk, int pt, lane_t *out, int max)   /* a pattern's lanes: how many (-1: more than max) */
{
    int n = 0;
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && pats.lane[k].trk == trk && pats.lane[k].pat == pt) {
            if (n < max)
                out[n] = pats.lane[k];
            n++;
        }
    return n > max ? -1 : n;
}
static void lanes_set(int trk, int pt, const lane_t *src, int n)   /* a pattern's lanes become these */
{
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && pats.lane[k].trk == trk && pats.lane[k].pat == pt) {
            int keep = 0;
            for (int i = 0; i < n; i++)
                keep |= src[i].param == pats.lane[k].param && lane_page(&src[i]) == lane_page(&pats.lane[k]);
            if (!keep)
                lane_clear(pats.lane, k);
        }
    for (int i = 0; i < n; i++) {
        int k = lane_alloc(pats.lane, trk, pt, src[i].param, lane_page(&src[i]) * PAGE_STEPS);
        if (k >= 0)
            memcpy(pats.lane[k].val, src[i].val, PAGE_STEPS);
    }
}
static void undo_pat(int trk, int pt, uint32_t ms)
{
    if (!is_seqt(trk) || undo_run(U_PAT, trk, 0, pt, ms))
        return;
    const tpat_t *tp = &pats.pat[trk][pt];
    undo.u.p.pat = *tp;
    undo.u.p.pat.pg[0] = (uint8_t)pat_has(tp, 0);
    for (int i = 0; i < PAGE_STEPS; i++)
        undo.u.p.st[i] = *pat_st(&pats, tp, i);
    for (int q = 1; q < NQUART; q++)              /* steps 64..255: a copy of each page in a page of the pool */
        if (tp->pg[q]) {
            int g = pat_hold(&pats, q);
            if (g < 0) {                          /* (no page free: no undo for this edit) */
                undo.valid = 0;
                for (int j = 0; j < NQUART; j++)
                    pat_held[j] = 0;
                return;
            }
            pats.page[g] = pats.page[tp->pg[q] - 1];
        }
    undo.nl = (uint8_t)lanes_get(trk, pt, undo.u.p.lane, UNDO_LANES);   /* (-1 = 255: the locks stay out of it) */
}
static void undo_keep(void)
{
    undo_pat(sel_trk(), cur_pat(sel_trk()), UNDO_RUN_MS);
}
static void undo_sounds(int first, int n)         /* tracks first.. (n of them) before a change to their sound */
{
    if (seq.rec || seq.rec_wait || undo_run(U_SOUND, first, n, 0, UNDO_RUN_MS))
        return;
    undo.nl = 0;
    for (int i = 0; i < n; i++)
        undo.u.s[i] = proj.trk[first + i];
}
static void undo_sound(int trk) { undo_sounds(trk, 1); }
static void undo_cuts(int trk, int k, int move)   /* before a change to a track's points: a run of moves of slice k is
                                                   * one, each other change its own (a take keeps its undo, as above) */
{
    if (seq.rec || seq.rec_wait || undo_run(U_CUTS, trk, move, k, move ? UNDO_RUN_MS : 0))
        return;
    engine_cuts_get(trk, &undo.u.sc.cut);
}
static int undo_cuts_swap(void)                   /* the stage's points with the track's: 0, -1 no lane (said) */
{
    cuts_t now;
    engine_cuts_get(undo.trk, &now);
    if (engine_cuts_set(undo.trk, &undo.u.sc.cut)) {
        say_no("NO LANE LEFT", 0);
        return -1;
    }
    undo.u.sc.cut = now;
    ui.sl_last = 0;                              /* (Slices: a key held is its own slice's again, by these points) */
    return 0;
}
/* an edit of slice k (from 0) of the points in effect on slice track trk with its knob's sample (cuts_smp), stored as
 * the track's own (sample.h CE_*: cuts_edit; CE_CLEAR its own gone; CE_RESET slice k's start where the points the first
 * edit copies have it: the sample's own, or 8 even slices): CE_OK, or why nothing changed */
static int cuts_change(int trk, int what, int k, int d)
{
    const smp_t *sm = cuts_smp(trk);
    cuts_t c;
    int why;
    if (!sm)
        return CE_NOSMP;
    if (what == CE_CLEAR) {
        engine_cuts_get(trk, &c);
        if (!c.v[0])
            return CE_SAME;
        c.v[0] = 0;
    } else {
        int from;
        smp_pts_t pt = engine_cuts_pts(trk, sm, &from);
        memset(c.v, 0xFF, sizeof c.v);           /* (a track's whole: slice 1's start is in the last place) */
        if (pt.n)
            memcpy(c.v, pt.p, from == CUTS_TRK ? sizeof c.v : 2u * pt.n);
        c.v[0] = (uint8_t)pt.n;
        if (!pt.n)                               /* (8 even ones, too short for some samples: cuts_edit then says so) */
            cuts_edit(&c, CE_START, 0, SL_NONE, sm->n);
        if (what == CE_RESET) {
            const smp_pts_t org = smp_pts(sm, 0, smp_from(sm, 0)), now = smp_pts(0, c.v, CUTS_TRK);
            const int n = c.v[0];
            int at;
            if (k && sl_slices(org, SL_CUSTOM) != n)
                return CE_COUNT;
            at = (int)smp_cut_at(org, 65536u, n, k);
            d = at - (int)smp_cut_at(now, 65536u, n, k);
            why = cuts_edit(&c, CE_MOVE, k, d, sm->n);
            if ((int)smp_cut_at(now, 65536u, n, k) != at)
                return CE_ROOM;
        } else
            why = cuts_edit(&c, what, k, d, sm->n);
        if (why != CE_OK)
            return why;
        c.v[1] = smp_check(sm);
    }
    if (!engine_cuts_room(trk))
        return CE_LANES;
    undo_cuts(trk, k, what == CE_MOVE);
    engine_cuts_set(trk, &c);
    mark_dirty();
    return CE_OK;
}
static void undo_master(void)
{
    if (undo_run(U_MASTER, 0, 0, 0, UNDO_RUN_MS))
        return;
    memcpy(undo.u.master, proj.master, NMS);
}
static void undo_mod(int l)                       /* before a change to the values of Lanes' lane l */
{
    const lane_t *L = &pats.lane[l];
    if (undo_run(U_MOD, L->trk, L->param, lane_mod_pat(L), UNDO_RUN_MS))
        return;
    for (int s = 0; s < MOD_STEPS; s++)
        undo.u.mod[s] = (uint8_t)mod_val_at(pats.lane, l, s);
}
static void undo_arr(void)                        /* before a change to the song */
{
    if (undo_run(U_ARR, 0, 0, 0, UNDO_RUN_MS))
        return;
    undo.u.a.song = pats.song;
}
/* ---- the Slices page (pages.c slices_on) */
static void sl_select(int k)                      /* the slice selected (a key's: ui.sl_last after it) */
{
    ui.sl_k = (uint8_t)k;
    ui.sl_new = ui.sl_last = ui.sl_fixed = 0;
}
static void sl_step(int d)                        /* KNOB 1, PRESETS: the next or the one before, to the first and last */
{
    sl_t v;
    if (sl_now(&v))
        sl_select(clampi(v.k + d, 0, v.n - 1));
}
static void sl_fixed(void)                        /* (once, till another slice is selected) */
{
    if (!ui.sl_fixed)
        say_no("SLICE 1 CAN'T MOVE", "at 32 slices");
    ui.sl_fixed = 1;
}
/* an edit of the slice selected (cuts_change): the new count, or why nothing changed, said; 0: nothing to show (a move's
 * end too) */
static int sl_edit(int what, int d)
{
    const int trk = sel_trk(), key = ui.sl_last;
    char t[16];
    sl_t v;
    int why;
    v.k = v.n = 0;
    if (sl_now(&v) && !v.pt.n && v.s->n < SL_NONE * SMP_CUT_MIN && what < CE_START)
        why = CE_SHORT;                          /* (a sample too short for the 8 even ones it would copy) */
    else
        why = cuts_change(trk, what, v.k, d);
    switch (why) {
    case CE_OK:
        if (what == CE_MOVE || what == CE_RESET)
            return 1;
        ui.sl_last = 0;
        if (what == CE_ADD || what == CE_REMOVE) {
            sl_select(v.k + (what == CE_ADD ? 1 : -1));
            ui.sl_last = (uint8_t)key;           /* (a key held goes on from the one selected) */
        }
        sl_now(&v);
        s_cat(num_s((uint32_t)v.n, t), " SLICES");
        say(t, 0);
        return 1;
    case CE_SAME:
        if (what == CE_CLEAR)
            say_no("NOTHING TO RESET", 0);
        return what == CE_RESET;
    case CE_FIRST:
        if (what == CE_REMOVE)
            say_no("CAN'T MERGE", "slice 1");
        else
            sl_fixed();
        break;
    case CE_MIN: say_no("CAN'T MERGE", "need 2 slices"); break;
    case CE_MAX: say_no("NO ROOM", v.n < (int)SMP_NCUT ? "reset slice 1 first" : "32 slices is the limit"); break;
    case CE_SHORT:
        if (what == CE_ADD && (v.pt.n || v.s->n >= SL_NONE * SMP_CUT_MIN))
            say_no("SLICE TOO SHORT", "to split");
        else if (what != CE_START && v.s->n >= 4u * SMP_CUT_MIN)
            say_no("TOO SHORT", "set EVEN SLICES to 4");
        else
            say_no("SAMPLE TOO SHORT", 0);
        break;
    case CE_NOSMP:
        say_no(smp_get(smp_index(proj.trk[trk].par)) ? "SAMPLE TOO SHORT" : "NO SAMPLE", 0);   /* (smp_missing's words,
                                                  * too long for the header, are in the picture) */
        break;
    case CE_LANES: say_no("NO LANE LEFT", "clear locks first"); break;
    default: say_no("CAN'T RESET", why == CE_COUNT ? "count changed" : "slices in the way"); break;
    }
    return 0;
}
/* after the input: the page gone (SLICES, another engine or track: not another page in its place), Engine is shown; a
 * key pressed here selects the slice it played, once it has played (engine_key_heard) */
static int sl_key_slice(int k)                    /* 0: not yet */
{
    const int note = engine_key_heard(ui.knote[k]);
    sl_t v;
    if (note < 0)
        return 0;
    sl_select(sl_now(&v) ? (note - (int)v.s->root + 128 * v.n) % v.n : ui.sl_k);   /* (as slc_find) */
    ui.sl_last = (uint8_t)(k + 1);
    return 1;
}
static void sl_tick(void)
{
    const int on = sl_page();
    if (ui.sl_on && !on && ui.page == P_SUB)
        ui.page = P_ENGINE;
    ui.sl_on = (uint8_t)on;
    if (!on)
        ui.sl_new = ui.sl_last = 0;
    else if (ui.sl_new)
        sl_key_slice(ui.sl_new - 1);
}
/* a slice's key held and OCT+ or OCT- pressed (OCT's own job when it is let go doesn't follow): the last key pressed of
 * those held; its slice, or where the last edit with it left the selection. 0: OCT as ever */
static int sl_oct(int d)
{
    int k = -1;
    if (!sl_page() || lst.open || ui.ask || srec_on() ||
        (ui.btn & (1u << B_HOME | 1u << B_SAVE | 1u << B_SEQ | 1u << (d > 0 ? B_OCTDN : B_OCTUP))))
        return 0;
    for (int i = 0; i < NKEYS; i++)
        if ((ui.keys & ui.sl_keys) >> i & 1u && (k < 0 || (int32_t)(ui.key_t[i] - ui.key_t[k]) >= 0))
            k = i;
    if (k < 0)
        return 0;
    if (ui.sl_last == k + 1 || sl_key_slice(k))
        sl_edit(d > 0 ? CE_ADD : CE_REMOVE, 0);
    return 1;
}
static void sl_knob(int k, int32_t e)
{
    sl_t v;
    const int d = e > 0 ? 1 : -1;
    if (k == 0)
        sl_step(d);
    else if (k == 3) {
        if (sl_now(&v))
            ui.sl_zoom = (uint8_t)clampi(ui.sl_zoom + d, 0, SL_ZOOM);
    } else                                       /* START: 1/128 of what the picture shows; FINE: 1/65536 of the sample */
        sl_edit(CE_MOVE, (int)e * (k == 1 ? 512 >> ui.sl_zoom : 1));
}
static void do_undo(int redo)
{
    char t[24];
    if (!undo.valid || (redo && !undo.redo) || (!redo && undo.redo)) {
        say_no(redo ? "NOTHING TO REDO" : "NOTHING TO UNDO", 0);
        return;
    }
    switch (undo.kind) {
    case U_PAT: {
        tpat_t *tp = &pats.pat[undo.trk][undo.pt], tmp = *tp;
        int had = pat_has(tp, 0);
        for (unsigned k = 0; k < TPAT_SET; k++)    /* (the settings, the pattern keeping its pages) */
            ((uint8_t *)tp)[k] = ((const uint8_t *)&undo.u.p.pat)[k];
        for (int i = 0; i < PAGE_STEPS; i++) {     /* the steps swapped */
            step_t st = *pat_st(&pats, tp, i);
            if (undo.u.p.pat.pg[0])
                *pat_stw(&pats, tp, i) = undo.u.p.st[i];
            undo.u.p.st[i] = st;
        }
        if (!undo.u.p.pat.pg[0])
            tp->pg[0] = 0;
        for (int q = 1; q < NQUART; q++) {         /* steps 64..255: the held pages and the pattern's swap places */
            uint8_t g = tp->pg[q];
            tp->pg[q] = pat_held[q];
            pat_held[q] = g;
        }
        undo.u.p.pat = tmp;
        undo.u.p.pat.pg[0] = (uint8_t)had;
        if (undo.nl != 0xFFu) {
            lane_t cur[UNDO_LANES];
            int cn = lanes_get(undo.trk, undo.pt, cur, UNDO_LANES);
            if (cn >= 0) {
                lanes_set(undo.trk, undo.pt, undo.u.p.lane, undo.nl);
                memcpy(undo.u.p.lane, cur, (size_t)cn * sizeof cur[0]);
                undo.nl = (uint8_t)cn;
            }
        }
        trk_pat(t, undo.trk, undo.pt);
        break;
    }
    case U_MOD: {
        const int l = mod_lane_find(pats.lane, undo.pt, undo.trk - (int)LANE_MOD, undo.n);
        if (l < 0) {                             /* (the lane removed since) */
            say_no(redo ? "NOTHING TO REDO" : "NOTHING TO UNDO", 0);
            return;
        }
        for (int s = 0; s < MOD_STEPS; s++) {    /* the values swapped */
            const int v = mod_val_at(pats.lane, l, s), w = undo.u.mod[s];
            const int j = v == w ? -1 : w == LOCK_NONE ? mod_lane_pg(pats.lane, l, s) : mod_lane_pgw(pats.lane, l, s);
            if (j < 0)
                continue;
            pats.lane[j].val[LV(s)] = (uint8_t)w;
            undo.u.mod[s] = (uint8_t)v;
        }
        seq.mod_edit = 1;
        mod_tgt_name(undo.trk - (int)LANE_MOD, undo.n, t);
        break;
    }
    case U_CUTS:
        if (undo_cuts_swap())
            return;
        s_cat(s_cat(t, TRACK_NAME[undo.trk]), " slices");
        break;
    case U_SOUND:
        if (undo.nl && undo_cuts_swap())         /* (PASTE SOUND: no lane for its points, its sound stays too) */
            return;
        for (int i = 0; i < undo.n; i++) {
            int tr = undo.trk + i;
            swap_bytes(&proj.trk[tr], &undo.u.s[i], sizeof proj.trk[0]);
            engine_set_all(tr);
            if (is_aux(tr))
                apply_aux(tr);
        }
        if (grp_index(ui.page) < 0)              /* (a kit has a page more under ENV: off it, back to the first) */
            ui.page = (uint8_t)grp_page(page_group(ui.page), 0);
        if (undo.n > 1)
            s_cat(s_cat(s_cat(t, TRACK_NAME[undo.trk]), " to "), TRACK_NAME[undo.trk + undo.n - 1]);
        else
            s_cat(s_cat(t, TRACK_NAME[undo.trk]), " sound");
        break;
    case U_MASTER:
        swap_bytes(proj.master, undo.u.master, NMS);
        for (int m = 0; m < NMS; m++)
            engine_master(m, proj.master[m]);
        s_cat(t, "master");
        break;
    default: {
        uint8_t cur[NSEQT];                      /* (each track's chosen pattern is live: it stays) */
        memcpy(cur, pats.song.cur, sizeof cur);
        swap_bytes(&pats.song, &undo.u.a.song, sizeof pats.song);
        memcpy(pats.song.cur, cur, sizeof cur);
        s_cat(t, "song");
        break;
    }
    }
    undo.redo = (uint8_t)!redo;
    undo.t = 0;
    mark_dirty();
    say(redo ? "REDO" : "UNDO", t);
}

/* -------------------------------------------------------- transport --- */
#define PLAY_TWICE_MS 400u
/* the count-in: REC's knobs; 0, 1 or 2 bars, or CIN_NOTE: the transport waits for the first note, which lands on step 1 */
static int count_in(void) { return proj.rsv[0] < NCIN ? proj.rsv[0] : 0; }
static void rec_begin(void)                      /* a take: one undo for it (and the punches close after it) */
{
    undo_pat(sel_trk(), cur_pat(sel_trk()), UNDO_REC_MS);
    seq_rec(&seq, !playing() && count_in() == CIN_NOTE ? 2 : 1);
}
static void rec_end(void)
{
    undo.t = plat_ms();
    seq_rec(&seq, 0);
}
static void rec_off(void)
{
    ui.rec_latched = 0;
    ui.rec_held = 0;
    if (seq.rec || seq.rec_wait || seq.rec_pend)
        rec_end();
}
static int rec_live(void) { return seq.rec || seq.rec_wait || seq.rec_pend; }
/* ---- a MOD take (REC on a MOD block): the keys only play; a knob turned gets a lane on the take's pattern and is
 * written from there to the end of that pass (so a hold records as a hold). Before it a new lane keeps the knob's own
 * value, and that value comes back when the take ends */
static int take_rolling(void)                     /* writing now */
{
    return ui.take && seq.rec && playing() && !seq.count_in && !seq.rec_pend && seq.mod_pat == ui.take - 1;
}
static int take_find(int tg, int p)
{
    for (int i = 0; i < ui.ntake; i++)
        if (ui.tk[i].tg == tg && ui.tk[i].p == p)
            return i;
    return -1;
}
static void take_orig(int tg, int p)              /* before a hand changes it: the knob's own value, to give back */
{
    if (!take_rolling() || !mod_target_ok(tg, p) || take_find(tg, p) >= 0 || ui.ntake >= NMODL)
        return;
    const int i = ui.ntake++;
    ui.tk[i].tg = (uint8_t)tg;
    ui.tk[i].p = (uint16_t)p;
    ui.tk[i].orig = ui.tk[i].v = (uint8_t)mod_val(tg, p);
    ui.tk[i].l = 0xFF;
    ui.tk[i].on = 0;
}
static int take_lane(int i)                       /* its lane (made, every page of the pattern's steps), -1 no room */
{
    const int pt = ui.take - 1, tg = ui.tk[i].tg, p = ui.tk[i].p, len = md_len(&pats.mod[pt]);
    int l = ui.tk[i].l, fresh = 0;
    char t[24];
    if (l < NLANE && pats.lane[l].used && lane_is_mod(&pats.lane[l]) && lane_mod_pat(&pats.lane[l]) == pt &&
        lane_mod_tgt(&pats.lane[l]) == tg && pats.lane[l].param == p)
        return l;
    l = mod_lane_find(pats.lane, pt, tg, p);
    if (l < 0) {
        const int sel = mod_pat_now() == pt ? mod_lane_now() : -1;   /* (the lane picked stays picked: replace) */
        l = mod_lane_add(pats.lane, pt, tg, p, LS_LINEAR);
        if (l < 0) {
            say_no(l == -2 ? "EIGHT LANES" : "LANES FULL", l == -2 ? "the limit" : "96 at most");
            return -1;
        }
        fresh = 1;
        if (sel >= 0) {
            uint8_t ix[NMODL];
            for (int n = mod_lanes_now(ix), k = 0; k < n; k++)
                if (ix[k] == sel)
                    ui.mod_lane = (uint8_t)k;
        }
        mod_tgt_name(tg, p, t);
        say("MOD REC", t);
    }
    for (int s = 0; s < len; s += PAGE_STEPS) {
        const int j = mod_lane_pgw(pats.lane, l, s);
        if (j < 0) {
            say_no("NO LANE LEFT", "clear locks first");
            break;
        }
        if (fresh)                                /* (up to where it is turned: the knob's own) */
            for (int k = s; k < len && k < s + PAGE_STEPS; k++)
                pats.lane[j].val[LV(k)] = ui.tk[i].orig;
    }
    ui.tk[i].l = (uint8_t)l;
    return l;
}
static void take_put(int i, int step)             /* its value onto a step */
{
    const int j = mod_lane_pg(pats.lane, ui.tk[i].l, step);
    if (j >= 0 && pats.lane[j].val[LV(step)] != ui.tk[i].v) {
        pats.lane[j].val[LV(step)] = ui.tk[i].v;
        seq.mod_edit = 1;
        mark_dirty();
    }
}
/* where a pass of the take's pattern ends: its end, or a shorter block loop's */
static int take_pass_end(void)
{
    const modpat_t *mp = &pats.mod[ui.take - 1];
    int end = md_len(mp);
    if (seq.block_on) {
        const int b = (seq.block_to - seq.block_from) * 16 / mod_scale_six(mp->scale);
        if (b && b < end)
            end = b;
    }
    return end;
}
/* MODE replace: the lane picked on Lanes goes flat, at its knob's own value, on the steps the playhead passes (and the
 * one ahead), unless its knob is writing it now */
static void take_erase(void)
{
    const int at = ui.rep_at, pos = seq.mod_pos;
    int l, k, end, tg, p, own, from, n;
    ui.rep_at = 0;
    if (rec_mode() != 2 || !take_rolling() || mod_pat_now() != ui.take - 1 || (l = mod_lane_now()) < 0)
        return;
    ui.rep_at = (uint16_t)(pos + 1);
    tg = lane_mod_tgt(&pats.lane[l]);
    p = pats.lane[l].param;
    k = take_find(tg, p);
    if (k >= 0 && ui.tk[k].on)
        return;
    own = k >= 0 ? ui.tk[k].orig : mod_val(tg, p);
    end = take_pass_end();
    if (!(ui.rep_l[l / 32] >> (l % 32) & 1u)) {   /* (a lane with no values: nothing to clear) */
        const int len = md_len(&pats.mod[ui.take - 1]);
        for (n = 0; n < len && mod_val_at(pats.lane, l, n) == LOCK_NONE; n++)
            ;
        if (n == len)
            return;
        ui.rep_l[l / 32] |= 1u << (l % 32);
    }
    from = (at ? at - 1 : pos) % end;
    n = (pos + 1 - from + end) % end + 1;
    for (int i = 0; i < n; i++) {
        const int st = (from + i) % end, j = mod_lane_pgw(pats.lane, l, st);
        if (j >= 0 && pats.lane[j].val[LV(st)] != own) {
            pats.lane[j].val[LV(st)] = (uint8_t)own;
            seq.mod_edit = 1;
            mark_dirty();
        }
    }
}
/* the take over: a lane replace cleared that is flat at its knob's own value is emptied */
static void take_erased(void)
{
    const int pt = ui.take - 1, len = md_len(&pats.mod[pt]);
    for (int l = 0; l < NLANE; l++) {
        const lane_t *L = &pats.lane[l];
        int st, own;
        if (!(ui.rep_l[l / 32] >> (l % 32) & 1u) || !L->used || !lane_is_mod(L) || lane_mod_pat(L) != pt)
            continue;
        own = mod_val(lane_mod_tgt(L), L->param);
        for (st = 0; st < len; st++) {
            const int v = mod_val_at(pats.lane, l, st);
            if (v != own && v != LOCK_NONE)
                break;
        }
        if (st < len)
            continue;
        for (st = 0; st < len; st++) {
            const int j = mod_lane_pg(pats.lane, l, st);
            if (j >= 0)
                pats.lane[j].val[LV(st)] = LOCK_NONE;
        }
        seq.mod_edit = 1;
        mark_dirty();
    }
    ui.rep_at = 0;
    memset(ui.rep_l, 0, sizeof ui.rep_l);
}
/* the steps passed since the last write, and one ahead (there when the sequencer gets to it); the pass over: done.
 * end: where the pass ends */
static void take_write(int i)
{
    const int pos = seq.mod_pos, end = take_pass_end();
    if (pos < ui.tk[i].at) {
        for (int s = ui.tk[i].at; s < end; s++)
            take_put(i, s);
        ui.tk[i].on = 0;
        return;
    }
    for (int s = ui.tk[i].at; s <= pos + 1 && s < end; s++)
        take_put(i, s);
    ui.tk[i].at = (uint8_t)pos;
}
static void take_set(int tg, int p, int v)        /* a knob turned by hand, now at v */
{
    int i;
    if (!take_rolling() || !mod_target_ok(tg, p))
        return;
    if ((i = take_find(tg, p)) < 0) {
        say_no("EIGHT LANES", "the limit");
        return;
    }
    if (take_lane(i) < 0)
        return;
    ui.tk[i].v = (uint8_t)v;
    if (!ui.tk[i].on) {
        ui.tk[i].on = 1;
        ui.tk[i].at = seq.mod_pos;
    }
    take_write(i);
}
static void take_end(void)                        /* the knobs' own values back */
{
    for (int i = 0; i < ui.ntake; i++) {
        const int tg = ui.tk[i].tg, p = ui.tk[i].p, v = ui.tk[i].orig;
        if (mod_val(tg, p) == v)
            continue;
        if (tg == MODT_MST) {
            proj.master[p % NMS] = (uint8_t)v;
            engine_master(p, v);
        } else {
            proj.trk[tg % NALLTRK].par[p % NTP] = (uint8_t)v;
            engine_set(tg, p, v);
        }
        mark_dirty();
    }
    take_erased();                                /* (the knobs' own values back first) */
    ui.take = ui.ntake = 0;
    seq.rec_mod = 0;
}
static void take_tick(void)                       /* each frame */
{
    if (!ui.take)
        return;
    if (!rec_live()) {
        take_end();
        return;
    }
    take_erase();                                 /* (before the writes: a turned knob's end of pass stays) */
    for (int i = 0; i < ui.ntake; i++)
        if (ui.tk[i].on) {
            if (take_rolling())
                take_write(i);
            else
                ui.tk[i].on = 0;
        }
}
static void rec_switch_off(void)                 /* REC: recording off, the music on */
{
    const int waiting = seq.rec_wait;
    rec_off();
    if (waiting)                                 /* ("first note", none played: nothing has moved, so a stop) */
        engine_transport(0);
    say("RECORD OFF", 0);
}
static void rec_say_on(void)
{
    if (!playing() && count_in() == CIN_NOTE)
        say("RECORDING", "play a note to start");
    else if (!playing() && count_in())
        say("COUNT-IN", "then recording");
    else
        say("RECORDING", "press REC to stop");
}
/* Which START rules PLAY: the song's on the song screen (and on the pages after it), Steps' on the piano roll (and
 * on the pages after that); the aux tracks' step pages have none */
static int song_family(void) { return ui.page == P_SONG || (!ui.last_roll && !steps_page(ui.page)); }
/* the song's bar PLAY starts on, and which START that was (0 song, 1 pattern, 2 bar, 3 loop: its first bar; a pattern
 * with no block there: the cursor's bar) */
static int song_from(int *what)
{
    int from = 0, to;
    int s = start_song();
    if (s == 3) {
        loop_get(1, &from, &to);
        *what = 3;
        return from;
    }
    if (s == 1 && !(song_cur_row() >= 0 && song_at(&pats.song, song_cur_row(), ui.song_bar, &from, &to) >= 0))
        s = 2;
    *what = s;
    return s == 0 ? 0 : s == 1 ? from : ui.song_bar;
}
/* the block's step PLAY starts on (the piano roll's cursor), and which START (0 pattern, 1 bar: the first step of its
 * bar, as the grid and the header count them, 16 steps; 2 step; 3 loop: its first bar's) */
static int step_from(int *what)
{
    const int s = start_steps(), at = roll_at(inst_trk());
    int a = 0, b;
    if (s == 3)
        loop_get(0, &a, &b);
    *what = s;
    return s == 0 ? 0 : s == 1 ? at & ~15 : s == 3 ? a * 16 : at;
}
/* REC on the song screen: a block recorded, looped, the screen staying; recording already: off, and the song plays on.
 * Stopped: it plays, the count-in first, from START: "song", the track's block at bar 1; "pattern", the block at the
 * cursor from its beginning; "bar", that block from the cursor's bar. Playing: the block at the cursor, without a restart (seq_rec_block) */
static void song_rec(void)
{
    const int t = song_cur_row(), md = t == SONG_MOD;
    int from, to, p;
    if (rec_live()) {
        seq_loop_off(&seq);
        rec_switch_off();
        return;
    }
    take_tick();                                 /* (a take just stopped: closed first) */
    const int lp = start_song() == 3, top = !playing() && !lp && (proj.rsv[RSV_REC] & REC_TOP);
    int la = 0, lb;
    if (lp)
        loop_get(1, &la, &lb);                   /* (START loop: the row's block at the loop's first bar) */
    p = t >= 0 ? song_at(&pats.song, t, lp ? la : top ? 0 : ui.song_bar, &from, &to) : -1;
    if (p < 0) {
        say_no("PATTERN NOT SELECTED", 0);
        return;
    }
    if (top)
        ui.song_bar = 0;                         /* (the cursor on the block being recorded) */
    ui.rec_latched = 1;
    if (md) {                                    /* MOD: the knobs, into its pattern */
        if (pats.song.mod != p + 1) {
            pats.song.mod = (uint8_t)(p + 1);
            ui.mod_lane = 0;
        }
        mod_grow(p, to - from);
        ui.take = (uint8_t)(p + 1);
        ui.ntake = 0;
        seq.rec_mod = 1;
        say("MOD RECORD", "turn knobs");
    } else {
        if (pats.song.cur[t] != p) {             /* (the one SEQ's editor then shows, and the block loop plays) */
            pats.song.cur[t] = (uint8_t)p;
            mark_dirty();
        }
        undo_pat(t, p, UNDO_REC_MS);             /* (a take: one undo for it) */
        seq.rec_target = (uint8_t)t;
        rec_say_on();
    }
    if (playing()) {
        if (lp)
            seq_rec(&seq, 1);                    /* (the loop goes on, recording from now) */
        else
            seq_rec_block(&seq, t, ui.song_bar);
        return;
    }
    if (!md)
        seq_cue_pattern(&seq, t, p);             /* (stopped: at once) */
    const int note = count_in() == CIN_NOTE && !md;   /* (MOD: no first note to wait for) */
    seq.count_in = (uint8_t)(count_in() == CIN_NOTE ? 0 : count_in());
    seq_rec(&seq, note ? 2 : 1);
    if (lp)
        seq_start_song(&seq, la);                /* (the song loops its looped stretch) */
    else
        seq_start_block(&seq, t, proj.rsv[RSV_REC] & (REC_TOP | REC_PAT) ? from : ui.song_bar, -1);
}
/* PLAY from a stop, from START. The song screen (and the pages after it): the song, from the song's START: its bar 1,
 * the block at the cursor's beginning, or the cursor's bar. The pattern editor (a sound track's), and the pages after
 * it: the block at the cursor again and again, from Steps' START: its beginning, the cursor's bar or step. top: from
 * the start instead (PLAY twice quickly). loud: the toast says where it started (not for a recording's) */
static void play_here(int top, int loud)
{
    char t[12];
    int w = 0;
    if (ui.page == P_MOD && mod_sel()) {         /* the Lanes page: the block at the cursor again and again */
        seq_start_block(&seq, SONG_MOD, ui.song_bar, 0);
        if (loud)
            say("PLAY FROM PATTERN", 0);
    } else if (song_family()) {
        const int bar = top ? 0 : song_from(&w);
        seq_start_song(&seq, bar);
        num_s((uint32_t)bar + 1u, t);
        if (w == 3 && !top) {                    /* (the loop: "1-3") */
            int a, b;
            loop_get(1, &a, &b);
            num_s((uint32_t)b, s_cat(num_s((uint32_t)a + 1u, t), "-"));
        }
        if (loud)
            say(w == 3 && !top ? "PLAY FROM LOOP" : w == 2 ? "PLAY FROM BAR" : w == 1 ? "PLAY FROM PATTERN" : "PLAY FROM SONG",
                w == 2 || (w == 3 && !top) ? t : 0);
    } else if (inst_trk() >= 0 && (roll_page() || !steps_page(ui.page))) {
        const int step = top ? 0 : step_from(&w);
        if (w == 3 && !top) {                    /* the pattern's loop: its bars of the block, again and again */
            int a, b;
            loop_get(0, &a, &b);
            seq_start_loop(&seq, inst_trk(), ui.song_bar, a, b);
            num_s((uint32_t)b, s_cat(num_s((uint32_t)a + 1u, t), "-"));
        } else {
            seq_start_block(&seq, inst_trk(), ui.song_bar, step);
            num_s((uint32_t)(w == 1 ? step / 16 : step) + 1u, t);
        }
        if (loud)
            say(top || w == 0 ? "PLAY FROM PATTERN" : w == 3 ? "PLAY FROM LOOP" : w == 1 ? "PLAY FROM BAR" : "PLAY FROM STEP",
                top || w == 0 ? 0 : t);
    } else
        seq_start(&seq, 1);
}
static void play_press(void)
{
    uint32_t now = plat_ms();
    int twice = now - ui.play_t < PLAY_TWICE_MS, rec_down = ui.btn >> B_REC & 1u;
    ui.play_t = now;
    if ((ui.page == P_SONG || mod_sel()) && rec_down) {   /* REC + PLAY on the song and MOD: as REC there */
        ui.btn_used |= 1u << B_REC;
        if (!rec_live())
            song_rec();
        else
            ui.rec_latched = 1;
        return;
    }
    if (playing()) {
        if (rec_down) {                          /* REC + PLAY while playing: recording stays on */
            ui.rec_latched = 1;
            ui.btn_used |= 1u << B_REC;
            rec_begin();
            say("RECORDING", "press REC to stop");
            return;
        }
        engine_transport(0);
        rec_off();
        return;
    }
    if (rec_down || ui.rec_armed) {              /* REC on (or held) and PLAY: live recording, from REC's START */
        if (rec_down)
            ui.btn_used |= 1u << B_REC;
        ui.rec_armed = 0;
        ui.rec_latched = 1;
        seq.count_in = (uint8_t)(count_in() == CIN_NOTE ? 0 : count_in());
        rec_say_on();
        rec_begin();
        play_here(0, 0);
        return;
    }
    if (roll_page() && (ui.btn >> B_SEQ & 1u))
        ui.btn_used |= 1u << B_SEQ;              /* (SEQ's release then stays on this page) */
    if ((ui.btn >> B_SEQ & 1u) && steps_page(ui.page) && !roll_page() && is_seqt(sel_trk()) && ui.bar && !seq.rec &&
        !seq.rec_wait) {
        char t[8];                               /* SEQ + PLAY: from the bar on screen (each track where it would be) */
        ui.btn_used |= 1u << B_SEQ;
        seq_start_at(&seq, sel_trk(), ui.bar * 16);
        num_s((uint32_t)ui.bar + 1u, t);
        say("PLAY FROM BAR", t);
        return;
    }
    play_here(twice, 1);                         /* (twice quickly: the top) */
}
/* SEQ held, KNOB 2 (START "loop"): turned left, the loop's first bar is the cursor's; right, its last. An end before the
 * start (or a start past the end) makes the loop that one bar, the start's, and says so. Undoable (one run) */
static void loop_turn(int d)
{
    const int song = ui.page == P_SONG;
    int a, b, bad = 0;
    const int c = song ? ui.song_bar : roll_at(sel_trk()) / 16;
    if ((song ? start_song() : start_steps()) != 3)
        return;
    loop_get(song, &a, &b);
    undo_arr();
    if (d < 0) {
        a = c;
        if (a >= b)
            b = a + 1, bad = 1;
    } else if (c < a)
        b = a + 1, bad = 1;
    else
        b = c + 1;
    if (song)
        pats.song.loop_from = (uint8_t)a, pats.song.loop_to = (uint8_t)b;
    else {
        uint8_t *q = steps_loop_at(sel_trk(), cur_pat(sel_trk()));
        q[0] = (uint8_t)a, q[1] = (uint8_t)b;
    }
    mark_dirty();
    if (bad)
        say_no("INVALID LOOP", 0);
}
static void rec_tap(void)                        /* REC clicked: released, nothing done while it was held */
{
    if (plat_ms() - ui.btn_t[B_REC] >= HOLD_MS)      /* (held, to see its knobs) */
        return;
    if (ui.page == P_SONG || mod_sel()) {
        song_rec();
        return;
    }
    if (playing()) {                             /* recording on or off, the music going on */
        if (rec_live())
            rec_switch_off();
        else {
            ui.rec_latched = 1;
            rec_say_on();
            rec_begin();
        }
        return;
    }
    ui.rec_armed = (uint8_t)!ui.rec_armed;
    if (ui.rec_armed) {
        step_rec_start();
        say("RECORD ON", roll_page() ? "keys write notes" : srec_on() ? "play to add notes" : "PLAY records");
    } else
        say("RECORD OFF", 0);
}
/* REC pressed while playing. The song and Steps: a click's job, at the release (rec_tap), and held it only shows the
 * record settings. The sound pages: recording at once, for as long as it is held (a click: it stays on) */
static void rec_down(void)
{
    if (!playing() || ui.page == P_SONG || steps_page(ui.page) || mod_sel())
        return;
    if (ui.rec_latched) {                        /* latched: a press turns it off */
        rec_switch_off();
        ui.btn_used |= 1u << B_REC;
        return;
    }
    ui.rec_held = 1;
    rec_begin();
}
static void rec_up(void)
{
    if (ui.rec_held && !ui.rec_latched) {
        if (!(ui.btn_used >> B_REC & 1u) && plat_ms() - ui.btn_t[B_REC] < HOLD_MS) {
            ui.rec_latched = 1;                  /* (a click, nothing played or turned meanwhile) */
            rec_say_on();
        } else
            rec_end();
    }
    ui.rec_held = 0;
}
/* REC held: the knobs are the record settings (turning one means the release does nothing else) */
static void rec_knob(int k, int32_t e)
{
    const int d = e > 0 ? 1 : -1;
    ui.btn_used |= 1u << B_REC;
    if (k == 0) {                                    /* CLICK */
        proj.metronome = (uint8_t)clampi(proj.metronome + d, 0, 2);
        engine_metronome(proj.metronome);
    } else if (k == 1)                               /* COUNT-IN */
        proj.rsv[0] = (uint8_t)clampi(count_in() + d, 0, NCIN - 1);
    else if (k == 2)                                 /* REC MODE */
        rec_mode_set(clampi(rec_mode() + d, 0, 3));
    else if (sel_trk() >= NTRK || mod_sel() || ui.page == P_SONG)
        return;
    else                                             /* +STEP (the piano roll's) */
        proj.rsv[3] = (uint8_t)(e > 0 ? proj.rsv[3] | REC_STEP : proj.rsv[3] & ~REC_STEP);
    mark_dirty();
}

/* ------------------------------------------------------------ steps --- */
static void step_fresh_if_empty(step_t *st)      /* a step with no notes left forgets its length, nudge and comps */
{
    if (step_empty(st)) {
        memset(st, 0, sizeof *st);
        st->vel = 100;
    }
}
static void step_toggle(int i)
{
    int trk = sel_trk(), s = step_shown(i);
    step_t *st = pat_stw(&pats, tpat(trk), s);
    if (!is_seqt(trk))
        return;
    undo_keep();
    if (is_drum(trk)) {
        if (step_empty(st))                      /* (a step added back starts fresh: no length or comps of the one removed) */
            memset(st, 0, sizeof *st);
        kit_toggle(st, ui.dsound + 1);
        if (!kit_has(st, ui.dsound + 1))
            hit_sound_off(trk, cur_pat(trk), s, ui.dsound % NDRUM);
        step_fresh_if_empty(st);
    } else if (step_empty(st)) {
        uint8_t one = 0;
        if (pl_type(trk) == PL_RAND)
            one = ui.nrem ? ui.rem[0] : 60;      /* (a random slot's note only sets its register: the pitch is drawn) */
        if (one)
            step_set_notes(st, &one, 1, 100);
        else
            step_set_notes(st, ui.rem, ui.nrem ? ui.nrem : 1, 100);
    } else {
        memset(st, 0, sizeof *st);
        st->vel = 100;
    }
    if (s >= tp_len(tpat(trk)))
        tp_len_set(tpat(trk), (s + 1));
    mark_dirty();
}
static void step_length_to(int j)
{
    int trk = sel_trk(), s = step_shown(ui.held_first), e = step_shown(j);
    step_t *st = pat_stw(&pats, tpat(trk), s);
    char t[24];
    if (e <= s)
        return;
    undo_keep();
    st->len = (uint8_t)step_len_code((e - s + 1) * 4);
    ui.held_used = 1;
    num_s((uint32_t)(e - s + 1), s_cat(t, "to step "));
    say("LENGTH", t + 3);
    mark_dirty();
}
static void hit_said(int r)                      /* hit_put's refusal, said */
{
    if (r == HIT_NO_LANE)
        say_no("NO LANE LEFT", "clear locks first");
    else if (r == HIT_NO_ROOM)
        say_no("NO ROOM", "too many different hits");
}
/* KNOB 4 on a held kit step: the pitch of the sound shown (ui.dsound), semitones from its key's pitch (apart from the
 * key's own pitch and its locks). With other sounds on the step its own (a LANE_TUNE0 lane, only while it differs
 * from the step's), alone (or not on the step) the step's (LANE_TUNE), as KNOB 1's velocity (kit_vel) */
static void kit_pitch(int trk, int s, int e)
{
    step_t *st = pat_stw(&pats, tpat(trk), s);
    int snd = ui.dsound % NDRUM, pt = cur_pat(trk), on = lane_find(pats.lane, trk, pt, (int)(LANE_TUNE0 + (unsigned)snd), s);
    int ln = lane_find(pats.lane, trk, pt, LANE_TUNE, s), step = ln >= 0 && pats.lane[ln].val[LV(s)] != LOCK_NONE ?
                                                                   pats.lane[ln].val[LV(s)] : TUNE_0;
    int own = on >= 0 ? pats.lane[on].val[LV(s)] : LOCK_NONE, v = clampi((own != LOCK_NONE ? own : step) + e,
                                                                      TUNE_0 - TUNE_MAX, TUNE_0 + TUNE_MAX);
    int alone = !kit_has(st, snd + 1) || __builtin_popcount(kit_mask(st)) < 2;
    if (on >= 0 && (alone || v == step)) {
        pats.lane[on].val[LV(s)] = LOCK_NONE;
        lane_drop_empty(on);
    }
    if (!alone && v == step)
        return;
    if (alone ? ln < 0 && v != TUNE_0 && (ln = lane_alloc(pats.lane, trk, pt, LANE_TUNE, s)) < 0 :
                on < 0 && (on = lane_alloc(pats.lane, trk, pt, (int)(LANE_TUNE0 + (unsigned)snd), s)) < 0) {
        say_no("NO LANE LEFT", "clear locks first");
        return;
    }
    if (alone && ln >= 0)
        pats.lane[ln].val[LV(s)] = (uint8_t)(v == TUNE_0 ? LOCK_NONE : v);
    else if (!alone)
        pats.lane[on].val[LV(s)] = (uint8_t)v;
}
/* KNOB 4 on a held step: its pitch. A synth step's notes move together by semitones (a chord keeps its shape, and
 * stops at the keyboard's ends); a kit's, the sound shown's (kit_pitch) */
static void step_pitch(int trk, int s, int e)
{
    step_t *st = pat_stw(&pats, tpat(trk), s);
    if (is_drum(trk)) {
        kit_pitch(trk, s, e);
        return;
    }
    for (int i = 0; i < SN; i++)
        if (st->note[i] && (st->note[i] + e < 1 || st->note[i] + e > 127))
            return;
    for (int i = 0; i < SN; i++)
        if (st->note[i])
            st->note[i] = (uint8_t)(st->note[i] + e);
}
/* KNOB 1 on a held kit step: the velocity of the sound shown (ui.dsound). With other sounds on the step its own (a
 * LANE_VEL0 lane, only while it differs from the step's), alone (or not on the step) the step's */
static void kit_vel_set(int trk, int s, int snd, int v)
{
    if (kit_sound_vel(&pats, pat_stw(&pats, tpat(trk), s), trk, cur_pat(trk), s, snd, v) < 0)
        say_no("NO LANE LEFT", "clear locks first");
}
static void kit_vel(int trk, int s, int e)
{
    const int snd = ui.dsound % NDRUM, own = step_vel(pats.lane, trk, cur_pat(trk), s, snd);
    kit_vel_set(trk, s, snd, clampi((own ? own : pat_st(&pats, tpat(trk), s)->vel) + e, 1, 127));
}
static void step_knob(int k, int32_t e)          /* k 4: the nudge (OCT-/OCT+) */
{
    int trk = sel_trk(), r = HIT_OK;
    undo_keep();
    for (int i = 0; i < 16; i++)
        if (ui.held >> i & 1u) {
            step_t *st = pat_stw(&pats, tpat(trk), step_shown(i));
            if (k == 0 && is_drum(trk))
                kit_vel(trk, step_shown(i), (int)e);
            else if (k == 0)
                st->vel = (uint8_t)clampi(st->vel + e, 1, 127);
            else if (k == 1)
                st->len = (uint8_t)clampi(st->len + e, 0, step_len_code(tp_len(tpat(trk)) * 4));   /* (the pattern's
                                                                                                * length at most) */
            else if (k == 2) {                   /* the chance: a kit's sound shown's own (hit_edits) */
                int sh = step_shown(i), mine = hit_edits(trk, sh), c;
                hit_t h;
                if (is_drum(trk) && !mine && !step_empty(st))
                    continue;
                if (mine)
                    hit_get(trk, cur_pat(trk), sh, ui.dsound % NDRUM, &h);
                c = mine ? h.cond : st->cond;
                c = c < COND_AB ? c + (int)e : COND_AB + clampi(c - COND_AB + (int)e, -1, COND_END - COND_AB);
                if (c < 0)
                    c = 0;
                if (c >= 100 && c < COND_AB)
                    c = COND_AB;
                if (c == COND_AB - 1 && e < 0)
                    c = 99;
                if (c >= COND_END)
                    c = COND_END - 1;
                if (!mine)
                    st->cond = (uint8_t)c;
                else if (r == HIT_OK) {
                    h.cond = (uint8_t)c;
                    r = hit_put(trk, cur_pat(trk), sh, ui.dsound % NDRUM, &h);
                }
            } else if (k == 3)
                step_pitch(trk, step_shown(i), (int)e);
            else
                st->nudge = (int8_t)clampi(st->nudge + e, -12, 12);
        }
    ui.held_used = 1;
    if (k < 4)
        touch(k);
    hit_said(r);
    mark_dirty();
}
static void step_nudge(int d)                    /* a step held + OCT-/OCT+ */
{
    char t[8], *e = t;
    step_knob(4, d);
    {
        const step_t *st = pat_st(&pats, tpat(sel_trk()), step_shown(ui.held_first));
        if (st->nudge > 0)
            e = s_cat(e, "+");
        num_i(st->nudge, e);
    }
    say("NUDGE", t);
}
static void lock_knob(int k, int32_t e)
{
    int trk = sel_trk(), pt = cur_pat(trk), p = tp_page_param(ui.lockpg - 1, k, trk), ln;
    const tp_info_t *in;
    if (p < 0)
        return;
    in = tp_info_par(p, proj.trk[trk].par);
    undo_keep();
    ln = lane_find(pats.lane, trk, pt, p, step_shown(0));   /* (the steps held: the bar shown's, one page) */
    if (ln < 0)
        ln = lane_alloc(pats.lane, trk, pt, p, step_shown(0));
    if (ln < 0) {
        say_no("NO LANE LEFT", "clear locks first");
        return;
    }
    for (int i = 0; i < 16; i++)
        if (ui.held >> i & 1u) {
            int s = step_shown(i), v = pats.lane[ln].val[LV(s)];
            if (is_drum(trk) && !steps_page(ui.page)) {   /* (a kit's EDIT pages: the key shown put on the step) */
                step_t *st = pat_stw(&pats, tpat(trk), s);
                if (!kit_has(st, ui.dsound + 1)) {
                    if (step_empty(st))
                        memset(st, 0, sizeof *st);
                    kit_toggle(st, ui.dsound + 1);
                }
            }
            if (v == LOCK_NONE)
                v = proj.trk[trk].par[p];
            pats.lane[ln].val[LV(s)] = (uint8_t)clampi(v + e, in->lo, in->hi);
        }
    ui.held_used = 1;
    touch(k);
    mark_dirty();
}
static void step_clear_locks_held(void)
{
    int trk = sel_trk(), pt = cur_pat(trk);
    undo_keep();
    for (int i = 0; i < 16; i++)
        if (ui.held >> i & 1u)
            step_clear_locks(pats.lane, trk, pt, step_shown(i));
    ui.held_used = 1;
    say("LOCKS CLEARED", 0);
    mark_dirty();
}
/* step record: the cursor starts after the pattern's last written step (step 1 if it is empty or full) */
static void step_rec_start(void)
{
    int trk = sel_trk(), last = -1;
    const tpat_t *tp;
    ui.cursor = 0;
    ui.srec_down = 0;
    if (!is_seqt(trk))
        return;
    tp = tpat(trk);
    if (roll_page()) {                           /* (the piano roll: from the playhead) */
        ui.cursor = (uint8_t)(ui.roll_pos < tp_len(tp) ? ui.roll_pos : tp_len(tp) - 1);
        ui.bar = (uint8_t)(ui.cursor / 16);
        return;
    }
    for (int i = 0; i < tp_len(tp); i++)
        if (!step_empty(pat_st(&pats, tp, i)))
            last = i;
    if (last >= 0 && last < tp_len(tp) - 1)
        ui.cursor = (uint8_t)(last + 1);
    ui.bar = (uint8_t)(ui.cursor / 16);
}
/* a key while step record is armed: the first of a chord replaces the cursor step (a drum track adds its sound),
 * the others held with it join the same step; v is what the step holds (a note, a sound, an effect + 1, a
 * segment + 1) */
static void step_rec_key(int v)
{
    int trk = sel_trk();
    step_t *st;
    if (!is_seqt(trk) || v <= 0 || v > 255)
        return;
    if (ui.cursor >= tp_len(tpat(trk)))
        ui.cursor = 0;
    st = pat_stw(&pats, tpat(trk), ui.cursor);
    undo_keep();
    if (!ui.srec_down && !is_drum(trk)) {
        memset(st, 0, sizeof *st);                    /* (the step's components and locks go with it: a new note) */
        st->vel = 100;
    }
    if (is_drum(trk)) {
        if (kit_add(st, v))                           /* (a sound new on the step: none of an old one's settings) */
            hit_sound_off(trk, cur_pat(trk), ui.cursor, v - 1);
        if (!st->vel)
            st->vel = 100;
    } else {
        int has = 0, k;
        for (k = 0; k < SN; k++)
            has |= st->note[k] == v;
        for (k = 0; !has && k < SN; k++)
            if (!st->note[k]) {
                st->note[k] = (uint8_t)v;
                break;
            }
        if (!st->vel)
            st->vel = 100;
    }
    ui.srec_down++;
    mark_dirty();
}
static void step_rec_move(int d)                  /* the cursor a step on (a rest, or the chord written) or back */
{
    int trk = sel_trk(), len;
    if (!is_seqt(trk))
        return;
    len = tp_len(tpat(trk)) ? tp_len(tpat(trk)) : 1;
    ui.cursor = (uint8_t)((ui.cursor + d + len) % len);
    ui.bar = (uint8_t)(ui.cursor / 16);
    if (trk < NTRK)
        ui.roll_pos = ui.cursor;                  /* (the playhead stays where step record leaves off) */
}
static void step_rec_clear(void)                  /* REC held + OCT: the cursor's step emptied (a kit's: its sounds' own settings too) */
{
    int trk = sel_trk();
    step_t *st = pat_stw(&pats, tpat(trk), ui.cursor);
    undo_keep();
    if (is_drum(trk))
        for (int k = 0; k < NDRUM; k++)
            if (kit_has(st, k + 1))
                hit_sound_off(trk, cur_pat(trk), ui.cursor, k);
    memset(st, 0, sizeof *st);
    st->vel = 100;
    mark_dirty();
}
static void step_rec_key_up(void)
{
    if (ui.srec_down && !--ui.srec_down)
        step_rec_move(1);
}
/* ---- the piano roll (SEQ's pages on T1-T8, 2026-12-07): SELECT its rows, ALGORITHM the playhead, the keys its notes */
static void roll_row(int d)                       /* (a turn right: down, as down a list; a kit's rows: its sounds) */
{
    if (is_drum(sel_trk()))
        ui.dsound = (uint8_t)clampi(ui.dsound + d, 0, DL_NSOUND - 1);
    else
        ui.roll_note = (uint8_t)clampi(ui.roll_note - d, 0, 127);
}
static void roll_move(int d)                      /* the cursor d steps, round the pattern */
{
    const int len = tp_len(tpat(sel_trk()));
    if (playing() && !ui.roll_free) {             /* taken from the music: off the screen, it comes onto it (where */
        const int at = roll_at(sel_trk()), f = ui.roll_first;   /* the grid need not move), which then stays */
        if (at < f || at > f + 15)
            ui.roll_pos = (uint8_t)clampi(clampi(at, f + 4, f + 11), 0, len - 1);
        ui.roll_free = 1;
    }
    ui.roll_pos = (uint8_t)(((roll_at(sel_trk()) + d) % len + len) % len);
    ui.bar = ui.bar_want = (uint8_t)(ui.roll_pos / 16);
    ui.bar_cut = 0xFF;
}
/* SEQ held and ALGORITHM: the playhead d bars, stopping at the first and the last step (never round: a fast turn lands
 * on one end or the other) */
static void roll_jump(int d)
{
    const int len = tp_len(tpat(sel_trk())), at = roll_at(sel_trk()), n = clampi(at + d * 16, 0, len - 1) - at;
    if (n)
        roll_move(n);
}
/* the piano roll with REC on, stopped: note v (a kit: its sound) written at the playhead, its step; -1: no room */
static int roll_put(int v, int vel)
{
    const int trk = sel_trk(), drum = is_drum(trk), s = roll_at(trk);
    int n = 0;
    step_t *st;
    for (int i = 0; !drum && i < SN; i++)
        n += pat_st(&pats, tpat(trk), s)->note[i] != 0;
    if (n >= SN) {
        say_no("STEP FULL", "4 notes at most");
        return -1;
    }
    undo_keep();
    st = pat_stw(&pats, tpat(trk), s);
    if (step_empty(st)) {                         /* (fresh: no length or tricks of one removed) */
        memset(st, 0, sizeof *st);
        st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
    }
    if (!drum)
        step_toggle_note(st, v);
    else if (kit_add(st, v)) {
        hit_sound_off(trk, cur_pat(trk), s, v - 1);
        kit_vel_set(trk, s, v - 1, vel);
    }
    ui.roll_added = 1;
    mark_dirty();
    return s;
}
static void roll_erase(int s, int v)              /* note v off step s, where it starts */
{
    const int trk = sel_trk();
    step_t *st;
    if (roll_find(trk, v, s) != s)
        return;
    undo_keep();
    st = pat_stw(&pats, tpat(trk), s);
    if (is_drum(trk)) {
        kit_toggle(st, v);
        hit_sound_off(trk, cur_pat(trk), s, v - 1);
    } else
        step_toggle_note(st, v);
    step_fresh_if_empty(st);
    mark_dirty();
}
static void roll_step(void)                       /* the keys all up: +STEP, a step on after a note written */
{
    if (ui.roll_added && (proj.rsv[3] & REC_STEP) && ui.rec_armed)
        roll_move(1);
    ui.roll_added = 0;
}
/* key k: its note written at the playhead; one sounding there already goes when the key is let go, unless ALGORITHM
 * was turned meanwhile (its length then) */
static void roll_write(int k, int v)
{
    int s = roll_find(sel_trk(), v, roll_at(sel_trk()));
    if (s >= 0)
        ui.roll_rm |= 1u << k;
    else if ((s = roll_put(v, 100)) < 0)
        return;
    ui.roll_keys |= 1u << k;
    ui.key_t[k] = (uint32_t)s;                    /* (its step, for the release and ALGORITHM) */
}
static void roll_key_up(int k)
{
    const int v = ui.knote[k], s = (int)(ui.key_t[k] % NSTEP);
    const uint32_t m = 1u << k, rm = ui.roll_rm & m;
    ui.roll_keys &= ~m;
    ui.roll_rm &= ~m;
    if (rm)
        roll_erase(s, v);
    if (!ui.roll_keys)
        roll_step();
}
/* a note's key held and ALGORITHM turned: its step's length (every note starting there has the one), a step a click
 * (past 64: a beat); one step: the pattern's own note length again */
static void roll_length(int d)
{
    const int len = tp_len(tpat(sel_trk()));
    int n = 1;
    char t[16];
    ui.roll_rm = 0;
    for (int k = 0; k < NKEYS; k++) {
        const int s = (int)(ui.key_t[k] % NSTEP);
        int done = 0;
        step_t *st;
        for (int j = 0; j < k; j++)               /* (a chord's keys: their step once) */
            done |= (ui.roll_keys >> j & 1u) && (int)(ui.key_t[j] % NSTEP) == s;
        if (!(ui.roll_keys >> k & 1u) || done)
            continue;
        undo_keep();
        st = pat_stw(&pats, tpat(sel_trk()), s);
        n = st->len ? (step_len_q(st->len) + 3) / 4 : 1;
        for (int i = d; i > 0; i--)
            n += n >= 64 ? 4 : 1;
        for (int i = d; i < 0; i++)
            n -= n > 64 ? 4 : 1;
        n = clampi(n, 1, len);
        st->len = (uint8_t)(n > 1 ? step_len_code(n * 4) : 0);
        mark_dirty();
    }
    s_cat(num_s((uint32_t)n, t), n == 1 ? " step" : " steps");
    say("LENGTH", t);
}
/* chord mode (a step held, SEQ tapped to turn it on): the keys write the chord onto chord_held's steps instead
 * of playing or picking a step (a drum track already toggles its sounds with the held step's black keys: this
 * is melodic tracks only) - on, even past the step's own release, until SEQ turns it off. A fresh group of keys
 * (none of this chord's still down) replaces the notes the steps held (not their length, tricks, nudge or
 * locks: this edits an existing step, unlike step record's brand-new one); held together, they all land on it */
static void step_chord_key(int v)
{
    int trk = sel_trk();
    if (!is_seqt(trk) || is_drum(trk) || v <= 0 || v > 127)
        return;
    undo_pat(trk, ui.chord_pat % NPATT, UNDO_RUN_MS);
    for (int i = 0; i < 16; i++)
        if (ui.chord_held >> i & 1u) {
            step_t *st = chord_step(trk, i);
            int has = 0, k;
            if (!ui.chord_down)
                memset(st->note, 0, sizeof st->note);
            if (!st->vel)
                st->vel = 100;
            for (k = 0; k < SN; k++)
                has |= st->note[k] == v;
            for (k = 0; !has && k < SN; k++)
                if (!st->note[k]) {
                    st->note[k] = (uint8_t)v;
                    break;
                }
        }
    ui.chord_down++;
    ui.held_used = 1;
    mark_dirty();
}
static void step_chord_key_up(void)
{
    if (ui.chord_down)
        ui.chord_down--;
}

/* the random pool picker's key: a pitch class of the current pattern's pool (pattern.h LANE_POOL) */
static void pool_toggle(int trk, int pat, int pc)
{
    uint16_t m;
    if (!is_seqt(trk) || is_drum(trk))
        return;
    m = lane_pool_get(pats.lane, trk, pat) ^ (uint16_t)(1u << pc);   /* (the pool keeps the order picked: pattern.c) */
    undo_pat(trk, pat, UNDO_RUN_MS);
    if (lane_pool_set(pats.lane, trk, pat, m) < 0)
        say_no("NO LANE LEFT", "clear locks first");
    else
        mark_dirty();
}

/* ------------------------------------------------------------- keys --- */
static void chord_add(int note)
{
    for (int i = 0; i < ui.nchord; i++)
        if (ui.chord[i] == note)
            return;
    if (ui.nchord < 8)
        ui.chord[ui.nchord++] = (uint8_t)note;
}
static void chord_remember(int note)   /* the key's note into the chord down, and the chord is what a step writes next */
{
    chord_add(note);
    for (int i = 0; i < SN && i < ui.nchord; i++)
        ui.rem[i] = ui.chord[i];
    ui.nrem = (uint8_t)(ui.nchord > SN ? SN : ui.nchord);
}
static void chord_del(int note)
{
    for (int i = 0; i < ui.nchord; i++)
        if (ui.chord[i] == note) {
            for (int j = i; j + 1 < ui.nchord; j++)
                ui.chord[j] = ui.chord[j + 1];
            ui.nchord--;
            return;
        }
}
static void track_select(int t)
{
    const int was_mod = mod_sel();
    if (t != AUX_MOD)
        t = (t % NALLTRK + NALLTRK) % NALLTRK;
    if (t == proj.trk_sel)
        return;
    engine_keys_off(sel_trk());
    ui.sl_keys = 0;
    ui.roll_keys = ui.roll_rm = 0;
    ui.roll_added = 0;
    ui.nchord = 0;
    ui.held = 0;
    ui.lockpg = 0;
    ui.chordmode = 0;
    proj.trk_sel = (uint8_t)t;
    if (!is_aux(t))
        ui.last_inst = (uint8_t)t;
    if (t == AUX_MOD) {                          /* the MOD track: its page (Arrange, Song and GLO's stay) */
        int b = PAGE_BTN[page_group(ui.page)].btn;
        if (b != B_HOME && b != B_GLO)
            ui.page = P_MOD;
    } else if (was_mod && ui.page == P_MOD)
        ui.page = P_STEPS;
    else {                                       /* a track with fewer pages: back to the button's first */
        int g = page_group(ui.page);
        if (grp_index(ui.page) < 0)
            ui.page = (uint8_t)grp_page(g, 0);
    }
    ui.touched = -1;
    if (ui.bar != ui.bar_cut)                    /* the bar shown inside the new track's pattern: past its end, a tap
                                                 * wrote a step there and made it longer, unasked (a tester's T2 grew
                                                 * to 32 from T1's bar 2, 2026-12-04). The bar chosen is kept, so a
                                                 * longer track further on shows it again (bar 2 of T3 and T5, past a
                                                 * 16-step T4); moved on the shorter one, the bar moved there counts */
        ui.bar_want = ui.bar;
    ui.bar_cut = 0xFF;
    ui.bar = ui.bar_want;
    if (is_seqt(t) && ui.bar * 16 >= tp_len(tpat(t)))
        ui.bar = ui.bar_cut = (uint8_t)((tp_len(tpat(t)) - 1) / 16);
    if (ui.rec_armed)
        step_rec_start();
    if (ui.dsound >= DL_NSOUND)
        ui.dsound = 0;
}
/* SELECT (and PRESETS on Mix) through the tracks the page has: Mix its rows (T1-T8, FX I, FX II), every other page the
 * tracks that play (T1-T8), both stopping at each end (SEQ's editors have MD too: editor_track) */
static void track_step(int e)
{
    static const uint8_t MIXT[10] = {0, 1, 2, 3, 4, 5, 6, 7, AUX_FX1, AUX_FX2};
    int i, d = e > 0 ? 1 : -1, n = e > 0 ? e : -e;
    if (ui.page != P_MIX) {
        const int cur = mod_sel() || sel_trk() >= NTRK ? ui.last_inst : sel_trk();
        track_select(clampi(cur + d * n, 0, NTRK - 1));
        return;
    }
    const int cur = sel_trk();
    for (i = 0; i < 10 && MIXT[i] != cur; i++)
        ;
    if (i == 10) {                               /* (not in the list: from where it would sit) */
        for (i = 0; i < 10 && MIXT[i] < cur; i++)
            ;
        if (d > 0)
            n--;
    }
    track_select(MIXT[clampi(i + d * n, 0, 9)]);
}
static void solo_begin(int trk) { ui.solo |= (uint16_t)(1u << trk); }   /* a track joins the solo (Mix: the others
                                                  * muted at the mixer while it lasts, mix_send) */
static void solo_end(void)
{
    ui.solo_lat = 0;
    ui.solo = 0;
}
#define SOLO_TWICE_MS 350u                       /* Mix: a track's key pressed again this soon after a tap: a double tap */
/* the keys as a keyboard for the selected track (the play pages; Steps with SEQ held or while recording): they
 * play it and set what a step press writes; step record writes the cursor step */
/* a sound page's own button held on its pages (EDIT on Engine...): the keys play (a kit's, not writing steps) */
static int page_btn_held(int b)
{
    return (ui.btn >> b & 1u) && PAGE_BTN[page_group(ui.page)].btn == b;
}
static int tk_take(int k, int trk, int note);   /* (below: the keys on time) */
static void keyboard_down(int k)
{
    int trk = sel_trk(), b = ordinal(BLACK_K, 11, k), srec = srec_on();
    if (is_aux(trk))
        trk = inst_trk();                        /* FX tracks: the keys audition the instrument selected last */
    if (ui.page == P_MOD)
        trk = lane_trk();                        /* (Lanes: the lane's track) */
    if (b >= 0 && is_drum(trk) && (ui.btn >> B_SEQ & 1u) && !srec && !seq.rec && !seq.rec_wait && !steps_page(ui.page)) {
        ui.kmode[k] = KM_IDLE;                   /* a kit's page, SEQ held: a black key picks the key it edits without a
                                                  * sound (as on Steps; alone it picks and plays it, playing too) */
        ui.btn_used |= 1u << B_SEQ;              /* (SEQ's release then stays on this page) */
        ui.dsound = (uint8_t)(key_sound(k) - 1);
        say("KEY", DL_SOUND_NAME[ui.dsound]);
        return;
    }
    {
        int note = is_drum(trk) ? key_sound(k) : key_note(k);
        ui.kmode[k] = KM_PLAY;
        ui.knote[k] = (uint8_t)note;
        ui.ktrk[k] = (uint8_t)trk;
        if (!tk_take(k, trk, note))              /* (the tick played it at its press: app_tick) */
            engine_key(trk, note, 1, 127);
        chord_add(note);
        if (is_drum(trk)) {                      /* a drum key: its sound is the one shown (Steps with SEQ held; a
                                                  * black key on the sound pages picks the key the knobs edit) */
            if ((steps_page(ui.page) || b >= 0) && ui.page != P_MOD && !mm_on() && ui.dsound != note - 1) {   /* (a black key on a kit's page picks
                                                  * the key it edits and plays it, playing too: as on Steps, 2026-12-04) */
                ui.dsound = (uint8_t)(note - 1);
                if (!roll_page() && (!steps_page(ui.page) || !playing()))   /* (the piano roll: its row shows it) */
                    say("KEY", DL_SOUND_NAME[ui.dsound]);
            }
        } else if (!is_aux(sel_trk())) {
            chord_remember(note);
        }
        if (srec && !is_aux(sel_trk()))
            step_rec_key(note);
        else if (sl_page() && !lst.open && !(ui.btn >> B_SEQ & 1u)) {   /* Slices: its slice is selected (sl_tick) */
            ui.sl_keys |= 1u << k;
            ui.sl_new = (uint8_t)(k + 1);
        }
    }
}
/* LENGTH turned by e: a step at a time to 64, then a bar (16) at a time to 256 */
static int len_turn(int n, int e)
{
    for (; e > 0; e--)
        n += n >= 64 ? 16 - n % 16 : 1;
    for (; e < 0; e++)
        n -= n > 64 ? (n % 16 ? n % 16 : 16) : 1;
    return clampi(n, 1, NSTEP);
}
/* the last bar OCT reaches: the first four bars always, else one past the pattern's (to write one more), 16 at most */
static int bar_last(void)
{
    if (!is_seqt(sel_trk()))
        return NBAR - 1;                         /* (the WEAVE track: 64 steps) */
    int n = (tp_len(tpat(sel_trk())) + 15) / 16;
    return n < NBAR ? NBAR - 1 : n < NSTEP / 16 ? n : NSTEP / 16 - 1;
}
static void ask_end(int yes);
static void act_save_slot(int slot);
static void pattern_octave(int t, int d);          /* (below) */
/* ---- the keys on time: the 1 kHz tick (app_tick, the timer interrupt, nested in the render) reads them and plays a
 * key's note the moment it goes down, so a late render (the main loop waiting for it: a busy scene) never delays the
 * keys' sound or where live recording puts them (seq_key, in the render, takes the note as it drains it). The main loop
 * says a frame ahead what each key would play (tk_route: key_plays, key_down's order and conditions); it reads the keys
 * as the tick saw them (tk_keys), so it finds each press already played (tk_on) and does the rest (the chord, the
 * display, the reader). A press it routes elsewhere after all has its note taken back (tk_settle: tk_miss, which the
 * host's scenarios keep at 0). Step record while stopped stays the main loop's (a tap must never be missed there). */
#define TK_PACK(t, n) ((uint16_t)(((unsigned)(t) << 8 | (unsigned)(n)) + 1u))
static volatile uint16_t tk_route[NKEYS];   /* (main loop -> tick) what each key's press plays now, packed; 0 none */
static volatile uint16_t tk_on[NKEYS];      /* (tick -> main loop) what the tick played at the key's last press; 0 none */
static volatile uint32_t tk_keys;           /* (tick -> main loop) the keys down, as the tick last read them */
static uint32_t tk_mine;                    /* (main loop) the keys held whose note the tick plays (KM_PLAY's) */
static uint32_t tk_miss, tk_fast;           /* (host) presses the tick played wrongly / played at once */
static int key_plays(int k, int *tr, int *nt);
void app_tick(void)
{
    static uint32_t was;
    uint32_t now = plat_keys(), ch = now ^ was;
    was = now;
    for (int k = 0; ch; k++, ch >>= 1) {
        uint16_t r;
        if (!(ch & 1u))
            continue;
        if (now >> k & 1u) {                     /* down: its note now, if it plays one */
            r = tk_route[k];
            tk_on[k] = r;
            if (r)
                engine_key((r - 1u) >> 8, (r - 1u) & 0xFFu, 1, 127);
        } else if ((r = tk_on[k]) != 0)          /* up: what it played, off */
            engine_key((r - 1u) >> 8, (r - 1u) & 0xFFu, 0, 0);
    }
    tk_keys = now;                               /* (after: the main loop never sees a press the tick has not) */
}
/* keyboard_down's own note: the tick's if it played exactly this one (the main loop then sends nothing) */
static int tk_take(int k, int trk, int note)
{
    if (tk_on[k] != TK_PACK(trk, note))
        return 0;
    tk_mine |= 1u << k;
    tk_fast++;
    return 1;
}
/* after key_down: a note the tick played that the press did not turn out to play, taken back */
static void tk_settle(int k)
{
    uint16_t r = tk_on[k];
    if (!r || (tk_mine >> k & 1u))
        return;
    tk_on[k] = 0;                                /* (its release then sends nothing) */
    engine_key((r - 1u) >> 8, (r - 1u) & 0xFFu, 0, 0);
    tk_miss++;
}
/* every key's prediction, for the tick (the main loop, after its input) */
static void tk_predict(void)
{
    for (int k = 0; k < NKEYS; k++) {
        int t, n;
        tk_route[k] = key_plays(k, &t, &n) ? TK_PACK(t, n) : 0;
    }
}
/* the piano roll's key: played, its row picked; with REC on and stopped, written at the playhead too (SEQ held:
 * played only) */
static void roll_key(int k)
{
    const int drum = is_drum(sel_trk()), v = drum ? key_sound(k) : key_note(k);
    const int write = !playing() && ui.rec_armed && !seq.rec && !seq.rec_wait && !(ui.btn >> B_SEQ & 1u);
    keyboard_down(k);
    if (v < 1 || v > 127 || mm_on())             /* (mod mode: the keys only play, the rows stay) */
        return;
    if (!drum)                                   /* (a kit's row is dsound: keyboard_down) */
        ui.roll_note = (uint8_t)v;
    if (write)
        roll_write(k, v);
}
/* the random player's pool is picked on the ARP pages: SEL held, a key puts its note in or out (any octave: the pool
 * is pitch classes, pattern.h LANE_POOL) */
static int pool_page(void)
{
    const int t = sel_trk();
    return (ui.page == P_PLAYERS || ui.page == P_PLAYERS2 || ui.page == P_PLAYERS3) &&
           (pl_type(t) == PL_RAND || (pl_type(t) == PL_ARPX && proj.trk[t].par[TP_P3]));   /* (arp+: in chord mode) */
}
static int pool_pick(void) { return (ui.btn >> B_SEL & 1u) && !ui.ask && !lst.open && !home_held() && pool_page(); }
/* the song's mix keys: SEQ held, the keys play nothing. White keys 1-8 are T1-T8: the song's cursor goes to the track
 * (not while recording), a tap mutes it or brings it back, a hold solos it, a double tap solos it and it stays (the
 * release and holds(), as on Mix) */
static int deck(void) { return ui.page == P_SONG && (ui.btn >> B_SEQ & 1u) && !ui.ask && !lst.open && !home_held(); }
static void deck_key(int k, int w)
{
    ui.btn_used |= 1u << B_SEQ;                  /* (letting SEQ go turns no page) */
    ui.kmode[k] = KM_IDLE;
    if (w < 0 || w >= NTRK)
        return;
    ui.kmode[k] = KM_SOLO;
    ui.knote[k] = (uint8_t)w;
    if (!rec_live()) {
        ui.song_mod = 0;
        track_select(w);
    }
}
/* Mix's keys are the mixer's: they play nothing. White keys 1-8 are T1-T8 (the track selected; a tap mutes it or
 * brings it back, a hold solos it, a double tap solos it and it stays; SEL held: wet only, again: on). A kit selected:
 * its black keys are its eleven sounds, the same way, soloed within the kit (the release, holds()) */
static void mix_key(int k, int w, int b)
{
    ui.kmode[k] = KM_IDLE;
    if (w >= 0 && w < NTRK) {
        track_select(w);
        if (ui.btn >> B_SEL & 1u) {
            ui.solo_tap_trk = 0xFF;
            mix_put(w, proj.mixm[w] == MIX_WET ? MIX_ON : MIX_WET);
            mix_say(w);
            return;
        }
        ui.kmode[k] = KM_SOLO;
        ui.knote[k] = (uint8_t)w;
        return;
    }
    const int trk = sel_trk();
    if (b >= 0 && trk < NTRK && is_drum(trk)) {
        ui.kmode[k] = KM_KSOLO;
        ui.knote[k] = ui.dsound = (uint8_t)b;
        ui.ktrk[k] = (uint8_t)trk;
    }
}
static void key_down(int k)
{
    int trk = sel_trk(), w = ordinal(WHITE_K, 16, k), b = ordinal(BLACK_K, 11, k), p = ui.page;
    ui.kmode[k] = KM_NONE;
    ui.sl_keys &= ~(1u << k);
    ui.key_t[k] = plat_ms();
    if (ui.ask) {
        return;
    }
    if (ui.btn >> B_SAVE & 1u) {
        ui.kmode[k] = KM_SAVE;
        ui.knote[k] = (uint8_t)(w < 0 ? 255 : w);
        return;
    }
    if (lst.open) {                              /* (the keys play under a list: a preset auditioned as it is picked) */
        keyboard_down(k);
        return;
    }
    if (home_held())                             /* (HOME shifts the knobs and buttons, not the keys) */
        return;
    if (deck()) {
        deck_key(k, w);
        return;
    }
    if (pool_pick()) {
        pool_toggle(trk, cur_pat(trk), key_note(k) % 12);
        ui.btn_used |= 1u << B_SEL;              /* (SEL's release then opens no list) */
        if (!seq.rec && !seq.rec_wait)           /* (heard as it is picked; recording: silent, not recorded) */
            keyboard_down(k);
        return;
    }
    if (p == P_GLFO && w >= 0 && w < NDRUM + 1) {   /* the shared LFO on a kit: white keys 1-11 its sound, 12 every one */
        set_tp(AUX_GLFO, TP_P1, w == NDRUM ? 0 : w + 1);
        say("KIT SOUND", w == NDRUM ? "all" : DL_SOUND_NAME[w]);
        return;
    }
    if (p == P_GLFO && b >= 0 && b < NTRK) {     /* the shared LFO: black keys 1-8 the tracks it moves */
        int q = b < 4 ? TP_LX : TP_LX2, bit = 1 << (b & 3);
        uint8_t v = proj.trk[AUX_GLFO].par[q];
        set_tp(AUX_GLFO, q, (v & 15) ^ bit);
        say(proj.trk[AUX_GLFO].par[q] & bit ? "LFO ON" : "LFO OFF", TRACK_NAME[b]);
        return;
    }
    if (roll_page()) {                           /* the piano roll (T1-T8): the keys play and write notes */
        roll_key(k);
        return;
    }
    if (steps_page(p)) {                         /* Steps and Bar */
        if (!is_seqt(trk))
            return;
        if (p == P_STEPS && ui.chordmode && !is_drum(trk)) {   /* chord mode: a key writes the chord */
            int note = key_note(k);
            ui.kmode[k] = KM_STEPCHORD;
            ui.knote[k] = (uint8_t)note;
            engine_key(trk, note, 1, 127);
            if (ui.chord_pool)
                pool_toggle(trk, ui.chord_pat % NPATT, note % 12);
            else
                step_chord_key(note);
            return;
        }
        if (b >= 0 && is_drum(trk) && !ui.held && (ui.btn >> B_SEQ & 1u) && !ui.rec_armed && !seq.rec && !seq.rec_wait) {
            ui.kmode[k] = KM_IDLE;               /* a kit, SEQ held: a black key picks its sound without a sound (the
                                                  * keys' other way round: below, a black key alone plays it) */
            ui.dsound = (uint8_t)b;
            say("SOUND", DL_SOUND_NAME[ui.dsound]);
            return;
        }
        if ((ui.btn >> B_SEQ & 1u) || ui.rec_armed || seq.rec || seq.rec_wait) {   /* a keyboard: SEQ held, recording */
            keyboard_down(k);
            return;
        }
        if (w >= 0) {
            ui.kmode[k] = KM_STEP;
            ui.touched = -1;
            if (ui.held) {                       /* another step: held with the others (an edit now is on them
                                                  * all). The one held alone, a later key let go with nothing
                                                  * edited meanwhile was its length instead (key_up): len_key */
                int alone = !(ui.held & (ui.held - 1u));
                ui.len_key = (uint8_t)(alone && !ui.len_key && w > ui.held_first ? w + 1 : 0);
                if (ui.len_key)
                    ui.held_used = 0;            /* (what is edited from here decides it) */
                ui.held |= (uint16_t)(1u << w);
                ui.held_multi = 1;
                return;
            }
            ui.held = (uint16_t)(1u << w);
            ui.held_first = (uint8_t)w;
            ui.held_used = 0;
            ui.held_multi = 0;
            ui.len_key = 0;
            return;
        }
        if (b >= 0 && ui.held && is_drum(trk)) {   /* the sound on the held steps, or off them (as on the first) */
            int on = !kit_has(pat_st(&pats, tpat(trk), step_shown(ui.held_first)), b + 1);
            undo_keep();
            for (int i = 0; i < 16; i++)
                if (ui.held >> i & 1u) {
                    step_t *st = pat_stw(&pats, tpat(trk), step_shown(i));
                    if (kit_has(st, b + 1) != on) {
                        kit_toggle(st, b + 1);
                        if (!on)
                            hit_sound_off(trk, cur_pat(trk), step_shown(i), b);
                    }
                }
            ui.kmode[k] = KM_STEPSOUND;
            ui.held_used = 1;
            say(DL_SOUND_NAME[b], ui.held & (ui.held - 1u) ? (on ? "added to steps" : "removed from steps")
                                                              : on ? "added to step" : "removed from step");
            mark_dirty();
            return;
        }
        if (b >= 0 && is_drum(trk) && !ui.held) {   /* a drum track: pick and hear the sound, playing too (a tester
                                                  * couldn't preview while it played, 2026-12-04; SEQ held: a pick
                                                  * alone, above) */
            ui.kmode[k] = KM_SOUND;
            ui.dsound = (uint8_t)b;
            ui.knote[k] = (uint8_t)(b + 1);
            engine_key(trk, b + 1, 1, 127);
            return;
        }
        ui.kmode[k] = KM_IDLE;                   /* (the other tracks' black keys: nothing, SELECT picks a track) */
        return;
    }
    if (p == P_MIX) {
        mix_key(k, w, b);
        return;
    }
    if (p >= P_MASTER) {                         /* (the master pages, Setup: the keys play) */
        keyboard_down(k);
        return;
    }
    if (w >= 0 && kit_edit_steps()) {             /* a kit's EDIT pages: the key shown on the bar's steps. A tap toggles
                                                  * it (at the release, as on Steps); held, the knobs lock this page's
                                                  * knobs on the step (lock_knob: the key put on it if it has not) */
        ui.kmode[k] = KM_STEP;
        ui.touched = -1;
        if (!ui.held) {
            ui.held_first = (uint8_t)w;
            ui.held_used = 0;
            ui.held_multi = 0;
        } else
            ui.held_multi = 1;
        ui.len_key = 0;
        ui.held |= (uint16_t)(1u << w);
        ui.lockpg = (uint8_t)(ui.page + 1);
        return;
    }
    keyboard_down(k);
}
/* what key_down(k) would play now: 1, the track and the note, when the press goes to keyboard_down's own note (KM_PLAY).
 * key_down's order and conditions, nothing else (no side effects): the tick plays it at once (app_tick). Keep in step
 * with key_down and keyboard_down: the host counts a press predicted wrongly (tk_miss) and the scenarios expect none */
static int key_plays(int k, int *tr, int *nt)
{
    int trk = sel_trk(), w = ordinal(WHITE_K, 16, k), b = ordinal(BLACK_K, 11, k), p = ui.page;
    const int recording = (ui.btn >> B_SEQ & 1u) || ui.rec_armed || seq.rec || seq.rec_wait;
    if (ui.ask || (ui.btn >> B_SAVE & 1u))
        return 0;
    if (!lst.open) {
        if (home_held() || deck() || p == P_MIX || (pool_pick() && (seq.rec || seq.rec_wait)))
            return 0;
        if (p == P_GLFO && ((w >= 0 && w < NDRUM + 1) || (b >= 0 && b < NTRK)))
            return 0;
        if (steps_page(p) && !roll_page()) {
            if (!is_seqt(trk) || (p == P_STEPS && ui.chordmode && !is_drum(trk)) || !recording)
                return 0;
            if (b >= 0 && is_drum(trk) && (ui.btn >> B_SEQ & 1u) && !ui.held && !ui.rec_armed && !seq.rec &&
                !seq.rec_wait)
                return 0;                        /* (a kit, SEQ held: a black key picks its sound, silent: key_down) */
        } else if (p < P_MASTER) {
            if (w >= 0 && kit_edit_steps())
                return 0;
        }
    }
    /* keyboard_down */
    if (ui.rec_armed && !playing())             /* (step record: the main loop's) */
        return 0;
    if (is_aux(trk))
        trk = inst_trk();
    if (p == P_MOD)
        trk = lane_trk();
    if (b >= 0 && is_drum(trk) && (ui.btn >> B_SEQ & 1u) && !seq.rec && !seq.rec_wait && !steps_page(ui.page))
        return 0;                                /* (a kit's page, SEQ held: a black key picks, silent: keyboard_down) */
    *tr = trk;
    *nt = is_drum(trk) ? key_sound(k) : key_note(k);
    return 1;
}
#define STEP_TAP_MS 700u                         /* a step's key let go sooner: a tap (toggles the step) */
static void key_up(int k)
{
    int trk = sel_trk(), m = ui.kmode[k];
    ui.kmode[k] = KM_NONE;
    switch (m) {
    case KM_PLAY:
        if (tk_mine >> k & 1u)                   /* (the tick sent its off at the release: app_tick) */
            tk_mine &= ~(1u << k);
        else
            engine_key(ui.ktrk[k], ui.knote[k], 0, 0);
        chord_del(ui.knote[k]);
        if (ui.roll_keys >> k & 1u)
            roll_key_up(k);
        if (srec_on())
            step_rec_key_up();
        break;
    case KM_STEPCHORD:
        engine_key(trk, ui.knote[k], 0, 0);
        if (!ui.chord_pool)
            step_chord_key_up();
        break;
    case KM_STEP: {
        int w = ordinal(WHITE_K, 16, k);
        if (w < 0)
            break;
        if (ui.len_key && (ui.held >> (ui.len_key - 1) & 1u) && (w == ui.len_key - 1 || w == ui.held_first)) {
            if (!ui.held_used)                   /* a later step let go (or the first) with nothing edited: the
                                                  * first's length to it; else both were edited, as a pair */
                step_length_to(ui.len_key - 1);
            ui.held_used = 1;
            ui.len_key = 0;
        }
        if (!ui.held_used && !ui.held_multi && plat_ms() - ui.key_t[k] < STEP_TAP_MS)
            step_toggle(w);                      /* a tap; a longer hold only looked at the step */
        ui.held &= (uint16_t)~(1u << w);
        if (!ui.held) {                          /* (chord mode stays on past the step's own release) */
            ui.lockpg = 0;
            lst.open = 0;                        /* its SEL list is the held step's: let go, and it goes */
        } else
            for (int i = 0; i < 16; i++)
                if (ui.held >> i & 1u) {
                    ui.held_first = (uint8_t)i;
                    break;
                }
        ui.touched = -1;
        break;
    }
    case KM_SOUND:
        engine_key(trk, ui.knote[k], 0, 0);
        break;
    case KM_SOLO: {                               /* a track's mix key (Mix; SEQ held on the song): audio */
        int b = ui.knote[k];
        uint32_t now = plat_ms();
        if (now - ui.key_t[k] < STEP_TAP_MS && (!ui.solo || ui.solo_lat)) {   /* a tap (not while others are held) */
            int twice = ui.solo_tap_trk == b && ui.key_t[k] - ui.solo_tap_t < SOLO_TWICE_MS, was = ui.solo_tap_mut;
            ui.solo_tap_trk = twice ? 0xFF : (uint8_t)b;
            ui.solo_tap_t = now;
            ui.solo_tap_mut = (uint8_t)(!twice && !ui.solo_lat ? proj.mixm[b] + 1u : 0u);   /* (the state this tap
                                                  * changes: a second tap puts it back) */
            if (twice) {                         /* a double tap: this track soloed, and it stays (the first tap's
                                                  * mute undone; a solo it ended is not brought back) */
                if (was)
                    mix_put(b, was - 1);
                solo_end();
                solo_begin(b);
                ui.solo_lat = (uint16_t)(1u << b);
                say("SOLO", TRACK_NAME[b]);
            } else if (ui.solo_lat) {            /* a tap while a solo stays: the solo ends */
                solo_end();
                say("SOLO OFF", 0);
            } else {                             /* a tap: muted, or on again (from muted or wet only) */
                mix_put(b, proj.mixm[b] == MIX_ON ? MIX_MUTE : MIX_ON);
                mix_say(b);
            }
        } else                                   /* let go: that track leaves the solo (unless a double tap's) */
            ui.solo &= (uint16_t)~((1u << b) & ~ui.solo_lat);
        break;
    }
    case KM_KSOLO: {                              /* Mix: a kit's sound, its black key: as a track's, within the kit */
        const int t = ui.ktrk[k], s = ui.knote[k], id = NALLTRK + t * NDRUM + s;   /* (a tap's: no track's) */
        const uint16_t bit = (uint16_t)(1u << s);
        uint32_t now = plat_ms();
        if (now - ui.key_t[k] < STEP_TAP_MS && (!ui.ksolo[t] || ui.ksolo_lat[t])) {
            int twice = ui.solo_tap_trk == id && ui.key_t[k] - ui.solo_tap_t < SOLO_TWICE_MS, was = ui.solo_tap_mut;
            ui.solo_tap_trk = twice ? 0xFF : (uint8_t)id;
            ui.solo_tap_t = now;
            ui.solo_tap_mut = (uint8_t)(!twice && !ui.ksolo_lat[t] ? (mix_keys(t) >> s & 1) + 1 : 0);
            if (twice) {
                if (was && (mix_keys(t) >> s & 1) != was - 1)
                    mix_sound(t, s);
                ui.ksolo[t] = ui.ksolo_lat[t] = bit;
                say("SOLO", DL_SOUND_NAME[s]);
            } else if (ui.ksolo_lat[t]) {
                ui.ksolo[t] = ui.ksolo_lat[t] = 0;
                say("SOLO OFF", 0);
            } else
                mix_sound(t, s);
        } else
            ui.ksolo[t] &= (uint16_t)~(bit & ~ui.ksolo_lat[t]);
        break;
    }
    default:
        break;
    }
}

/* --------------------------------------------------------- buttons --- */
static void list_open(void);
static void bt_audio_set(int on);
static void bt_midi_set(int on);
static void list_sel(void);
static int save_project(int slot);
static void save_user_preset(int slot);
static void page_turn(int d);
static void page_button_go(int b)
{
    if (mod_sel() && b == B_SEQ && (ui.page == P_SONG || ui.page == P_MOD)) {   /* the MOD row: song, Lanes, song */
        if (ui.page == P_SONG) {
            mod_from_song();
            ui.page = P_MOD;
        } else
            ui.page = P_SONG;
        ui.touched = -1;
        ui.held = 0;
        return;
    }
    for (uint32_t i = 0; i < NPAGE_BTN; i++)     /* 2026-12-07: a button pressed on one of its own pages goes on to the
                                                  * next of them (SELECT no longer turns the pages), round to the first;
                                                  * the track stays as it is (its page is already one it has) */
        if (PAGE_BTN[i].btn == b) {
            if (page_group(ui.page) == (int)i && group_n((int)i) > 1) {
                page_turn(1);
                ui.held = 0;
                ui.lockpg = 0;
                ui.chordmode = 0;
                return;
            }
            break;
        }
    if (mod_sel() && b != B_SEQ)                 /* (the track played last) */
        track_select(ui.last_inst);
    if (b != B_GLO && is_fx(sel_trk()) && !mod_sel())   /* (FX I and FX II are Mix's strips: elsewhere the instrument
                                                       * again) */
        track_select(ui.last_inst);
    if (is_aux(sel_trk()) && (b == B_ENV || b == B_LFO || b == B_ARP))
        track_select(ui.last_inst);              /* (the shared LFO's slot has no such page: the track
                                                  * played last, as Mix's FX strips do) */
    if ((b == B_ENV || b == B_LFO || b == B_FX) && is_midi(sel_trk()))
        say_no(b == B_ENV ? "NO ENVELOPE" : b == B_LFO ? "NO LFO" : "NO FX", "on a MIDI track");
    for (uint32_t i = 0; i < NPAGE_BTN; i++)
        if (PAGE_BTN[i].btn == b) {
            const int p = ui.last_pg[i];             /* the page it was last on (2026-12-10: every button), if the
                                                      * track has it now; else its first */
            ui.page = (uint8_t)grp_page((int)i, 0);
            if (!host_firstpage && b == B_SEQ && p == P_MOD) {   /* Lanes: the MD row's again, whatever the track now */
                track_select(AUX_MOD);
                ui.page = P_MOD;
                if (ui.bar > (md_len(&pats.mod[mod_pat_now()]) - 1) / 16)
                    ui.bar = 0;
            } else if ((!host_firstpage || b == B_GLO) && p && page_group(p) == (int)i && grp_index(p) >= 0)
                ui.page = (uint8_t)p;
            ui.touched = -1;
            ui.held = 0;
            ui.lockpg = 0;
            ui.chordmode = 0;
            return;
        }
}
static void page_button(int b)
{
    page_button_go(b);
    if (b == B_SEQ && ui.page == P_SONG && ui.song_mod && !mod_sel()) {   /* back to the song: MOD's cursor kept */
        track_select(AUX_MOD);
        ui.page = P_SONG;
    }
}
static void page_turn(int d)
{
    int g = page_group(ui.page), n = group_n(g), i = grp_index(ui.page);
    ui.page = (uint8_t)grp_page(g, ((i < 0 ? 0 : i + d) % n + n) % n);
    ui.touched = -1;
}
static void button_down(int b)
{
    if (b == B_PLAY)
        play_press();
}
static void box_tap(void);
static void setup_act(void);
static void sbox_tap(void);
static void button_up(int b)
{
    if (lst.open && b == PAGE_BTN[page_group(ui.page)].btn && b != B_HOME) {
        ui.ask = 0;
        lst.open = 0;
        return;
    }
    if (b != B_HOME && b != B_SEL && b != B_SAVE && b != B_REC && b != B_PLAY && b != B_OCTDN && b != B_OCTUP) {
        ui.ask = 0;
        lst.open = 0;
        page_button(b);
        return;
    }
    switch (b) {
    case B_REC:
        rec_tap();
        break;
    case B_SEL:
        if (ui.ask)
            ask_end(1);
        else if (lst.open)
            list_sel();
        else
            list_open();
        break;
    case B_HOME:
        if (ui.ask)
            ask_end(0);
        else if (lst.open)
            lst.open = 0;
        else if (ui.page == P_SETUP)
            setup_act();
        else
            box_tap();
        break;
    case B_SAVE:
        if (lst.open && lst.bt && !ui.ask && lst.n && lst.row[lst.sel].id == A_BT_DEV) {   /* (a device: connect) */
            list_sel();
            break;
        }
        if (proj_slot >= NPROJ)                  /* no slot (another format's project): project 1, asked if it holds
                                                  * one (SETUP's SAVE picks any) */
            act_save_slot(0);
        else if (save_project(proj_slot) == 0)
            say("SAVED", 0);
        break;
    case B_OCTDN: case B_OCTUP: {
        int d = b == B_OCTUP ? 1 : -1;
        char t[12];
        if (ui.chordmode && ui.page == P_STEPS) {   /* chord mode: the keyboard's octave, not the step's nudge or bar */
            ui.oct = (int8_t)clampi(ui.oct + d, -4, 4);
            t[0] = ui.oct < 0 ? '-' : '+';
            t[1] = (char)('0' + (ui.oct < 0 ? -ui.oct : ui.oct));
            t[2] = 0;
            say("OCTAVE", t);
            break;
        }
        if (ui.held && steps_page(ui.page) && is_seqt(sel_trk())) {   /* a step held: its nudge */
            step_nudge(d);
            break;
        }
        if (roll_page() && !home_held() && !(ui.btn >> B_SEQ & 1u) &&
            !(srec_on() && (ui.btn >> B_REC & 1u))) {   /* the piano roll: the keys' octave, the
                                                  * view with it; a kit (no octaves): a bar back or on */
            if (is_drum(sel_trk())) {
                roll_move(d * 16);
                num_s((uint32_t)roll_at(sel_trk()) / 16u + 1u, t);
                say("BAR", t);
                break;
            }
            if (ui.oct + d >= -4 && ui.oct + d <= 4) {
                ui.oct = (int8_t)(ui.oct + d);
                ui.roll_note = (uint8_t)clampi(ui.roll_note + 12 * d, 0, 127);
            }
            t[0] = ui.oct < 0 ? '-' : '+';
            t[1] = (char)('0' + (ui.oct < 0 ? -ui.oct : ui.oct));
            t[2] = 0;
            say("OCTAVE", t);
            break;
        }
        if (srec_on() && is_seqt(sel_trk())) {   /* OCT+ a step on, OCT- back a step, the steps kept;
                                                                    * REC held: OCT+ clears the step and goes on (a
                                                                    * rest), OCT- goes back and clears that one */
            int clr = ui.btn >> B_REC & 1u;
            if (clr) {
                ui.btn_used |= 1u << B_REC;         /* (REC's release: not a tap, step record stays on) */
                if (d < 0)
                    step_rec_move(-1);
                num_s((uint32_t)ui.cursor + 1u, s_cat(t, "step "));
                step_rec_clear();
                if (d > 0)
                    step_rec_move(1);
                say("CLEARED", t);
                break;
            }
            step_rec_move(d);
            num_s((uint32_t)ui.cursor + 1u, t);
            say(d > 0 ? "SKIP" : "BACK", t);
            break;
        }
        if (steps_page(ui.page) && (ui.btn >> B_SEQ & 1u) && !home_held()) {
            pattern_octave(sel_trk(), d);           /* SEQ held: the pattern's notes an octave down or up */
            break;
        }
        if (ui.page == P_MOD && is_drum(lane_trk())) {   /* (Lanes, a kit's lane: a bar back or on) */
            cursor_move(d, 1);
            num_s((uint32_t)lane_at() / 16u + 1u, t);
            say("BAR", t);
            break;
        }
        if (steps_page(ui.page) && !(ui.btn >> B_SEQ & 1u)) {
            ui.bar_cut = 0xFF;                   /* (a bar pressed for is the one chosen: track_select) */
            ui.bar = (uint8_t)clampi(ui.bar + d, 0, bar_last());   /* (SEQ held: the keyboard's octave, below) */
            num_s((uint32_t)ui.bar + 1u, t);
            say("BAR", t);
            break;
        }
        ui.oct = (int8_t)clampi(ui.oct + d, -4, 4);
        t[0] = ui.oct < 0 ? '-' : '+';
        t[1] = (char)('0' + (ui.oct < 0 ? -ui.oct : ui.oct));
        t[2] = 0;
        say("OCTAVE", t);
        break;
    }
    default:
        break;
    }
}
#define KEY_LONG_MS 900u
static void holds(void)
{
    uint32_t now = plat_ms();
    for (int b = 0; b < NB; b++)
        if (ui.btn == 1u << b && !ui.keys && b != B_HOME && now - ui.btn_t[b] >= HOLD_MS)
            ui.btn_used |= 1u << b;
    if (home_held() && now - ui.btn_t[B_HOME] >= HOLD_MS)
        ui.btn_used |= 1u << B_HOME;
    for (int k = 0; k < NKEYS; k++) {             /* a mix key held: solo while held (more held: more soloed) */
        if (!(ui.keys >> k & 1u) || now - ui.key_t[k] < STEP_TAP_MS)
            continue;
        if (ui.kmode[k] == KM_SOLO && !(ui.solo >> ui.knote[k] & 1u))
            solo_begin(ui.knote[k]);
        else if (ui.kmode[k] == KM_KSOLO)
            ui.ksolo[ui.ktrk[k]] |= (uint16_t)(1u << ui.knote[k]);
    }
}

/* -------------------------------------------------------------- knobs --- */
static int cued_pat(int trk);
static void pattern_pick(int trk, int p);
static int cued_pat(int trk)                     /* the pattern cued to come next, or the one playing */
{
    return playing() && seq.pcue[trk] < NPATT ? seq.pcue[trk] : cur_pat(trk);
}
static void pattern_pick(int trk, int p)
{
    p = clampi(p, 0, NPATT - 1);
    if (p == cued_pat(trk))
        return;
    pats.song.cur[trk] = (uint8_t)p;
    if (playing() && p == cur_pat(trk))
        seq.pcue[trk] = 0xFF;                    /* back to the one playing: nothing to cue */
    else
        seq_cue_pattern(&seq, trk, p);
    ui.bar = 0;
    mark_dirty();
}
/* the pattern's notes N semitones up or down: a kit's (its sounds) not, and nothing when a note
 * would leave MIDI's range. 1: moved. ms: the undo's run (0: a stage of its own) */
static int pattern_shift(int t, int n, uint32_t ms)
{
    int pt = cur_pat(t);
    tpat_t *tp;
    if (!is_seqt(t) || is_drum(t)) {
        say_no(n % 12 ? "NO TRANSPOSE" : "NO OCTAVES", is_drum(t) ? "on a kit" : "on this track");
        return 0;
    }
    tp = &pats.pat[t][pt];
    for (int s = 0; s < NSTEP; s++)
        for (int k = 0; k < SN; k++)
            if (pat_st(&pats, tp, s)->note[k] && (pat_st(&pats, tp, s)->note[k] + n < 1 || pat_st(&pats, tp, s)->note[k] + n > 127)) {
                say_no("OUT OF RANGE", n > 0 ? "a note is too high" : "a note is too low");
                return 0;
            }
    undo_pat(t, pt, ms);
    for (int s = 0; s < NSTEP; s++)
        for (int k = 0; k < SN; k++)
            if (pat_st(&pats, tp, s)->note[k])
                pat_stw(&pats, tp, s)->note[k] = (uint8_t)(pat_st(&pats, tp, s)->note[k] + n);
    mark_dirty();
    return 1;
}
/* the pattern's notes an octave up (d 1) or down (-1): one undo */
static void pattern_octave(int t, int d)
{
    char a[16];
    if (!pattern_shift(t, 12 * d, 0))
        return;
    trk_pat(a, t, cur_pat(t));
    say(d > 0 ? "OCTAVE UP" : "OCTAVE DOWN", a);
}
/* ---- MOVE (KNOB 3): the note, or the song's block, under the cursor along its row; the cursor goes with it; another
 * one, or the end, stops it */
/* ---- the piano roll's selection (2026-12-12): HOME held and the cursor's knobs draw it (held with the cursor in it:
 * drag it); NOTES and FUNC work on it (length, copy and paste, rotate, delete). A note is selected by the step it
 * starts on */
static bnote_t box_drag[NBOX];
static uint16_t box_ndrag;
static uint8_t box_kept;

static uint8_t box_lane(int trk, int pt, int param, int s)
{
    const int l = lane_find(pats.lane, trk, pt, param, s);
    return l < 0 ? LOCK_NONE : pats.lane[l].val[LV(s)];
}
static void box_lane_set(int trk, int pt, int param, int s, uint8_t v)
{
    int l = lane_find(pats.lane, trk, pt, param, s);
    if (v == LOCK_NONE) {
        if (l >= 0 && pats.lane[l].val[LV(s)] != LOCK_NONE) {
            pats.lane[l].val[LV(s)] = LOCK_NONE;
            lane_drop_empty(l);
        }
        return;
    }
    if (l >= 0 || (l = lane_alloc(pats.lane, trk, pt, param, s)) >= 0)
        pats.lane[l].val[LV(s)] = v;
}
/* the notes starting in steps c0..c1, rows lo..hi: into out (rows counted from lo), how many; -1: more than NBOX */
static int box_collect(bnote_t *out, int c0, int c1, int lo, int hi)
{
    const int trk = sel_trk(), pt = cur_pat(trk), drum = is_drum(trk);
    int n = 0;
    for (int s = c0; s <= c1; s++) {
        const step_t *st = pat_st(&pats, tpat(trk), s);
        if (step_empty(st))
            continue;
        for (int k = 0; k < (drum ? hi - lo + 1 : SN); k++) {   /* (a synth's: in the step's own order) */
            const int v = drum ? lo + k : st->note[k];
            bnote_t *b;
            if (v < lo || v > hi || !box_has(st, drum, v))
                continue;
            if (n >= NBOX)
                return -1;
            b = &out[n++];
            b->x = (uint8_t)(s - c0);
            b->y = (uint8_t)(v - lo);
            b->vel = st->vel;
            b->len = st->len;
            b->nudge = (uint8_t)st->nudge;
            b->cond = st->cond;
            b->hv = b->hh = b->ht = LOCK_NONE;
            b->own = 1;
            if (!drum)
                b->at = (uint8_t)k;
            else {
                b->hv = box_lane(trk, pt, (int)LANE_VEL0 + v - 1, s);
                b->hh = box_lane(trk, pt, (int)LANE_HIT0 + v - 1, s);
                b->ht = box_lane(trk, pt, (int)LANE_TUNE0 + v - 1, s);
            }
        }
    }
    return n;
}
static void box_take(int s, int v)               /* note v (a kit: sound v) off step s */
{
    const int trk = sel_trk(), pt = cur_pat(trk), drum = is_drum(trk);
    step_t *st = pat_stw(&pats, tpat(trk), s);
    if (!box_has(st, drum, v))
        return;
    if (drum) {
        kit_set(st, kit_mask(st) & ~(1u << (v - 1)));
        hit_sound_off(trk, pt, s, v - 1);
        box_lane_set(trk, pt, (int)LANE_VEL0 + v - 1, s, LOCK_NONE);
    } else
        step_toggle_note(st, v);
    step_fresh_if_empty(st);
}
/* note (or sound) v onto step s: 1 added, 0 there already, -1 no room. at: a synth note's place among the step's (SN:
 * after what is there), so a note that goes back where it was keeps its turn in the arp's "played" */
static int box_put(int s, int v, const bnote_t *b, int at)
{
    const int trk = sel_trk(), pt = cur_pat(trk), drum = is_drum(trk);
    step_t *st = pat_stw(&pats, tpat(trk), s);
    int n = 0;
    if (!pat_has(tpat(trk), s))
        return -1;
    if (box_has(st, drum, v))
        return 0;
    for (int k = 0; !drum && k < SN; k++)
        n += st->note[k] != 0;
    if (n >= SN)
        return -1;
    if (step_empty(st)) {                        /* (a free step: all the note had; else it takes the step's) */
        memset(st, 0, sizeof *st);
        st->vel = b->vel;
        st->len = b->len;
        st->nudge = (int8_t)b->nudge;
        st->cond = b->cond;
    }
    if (!drum) {
        for (int k = n; k > at; k--)
            st->note[k] = st->note[k - 1];
        st->note[at < n ? at : n] = (uint8_t)v;
        if (!st->vel)
            st->vel = 100;
        return 1;
    }
    kit_add(st, v);
    hit_sound_off(trk, pt, s, v - 1);
    kit_vel_set(trk, s, v - 1, b->hv != LOCK_NONE ? b->hv : b->vel);
    box_lane_set(trk, pt, (int)LANE_HIT0 + v - 1, s, b->hh);
    box_lane_set(trk, pt, (int)LANE_TUNE0 + v - 1, s, b->ht);
    return 1;
}
static int16_t box_dx, box_dy;                       /* how far the drag has taken its notes (0, 0: where they were) */
/* the dragged notes onto the box at (c0, lo): 0, -1 a step has no room (nothing of theirs left there). home: that is
 * where they came from */
static int box_place(int c0, int lo, int home)
{
    for (int i = 0; i < box_ndrag; i++) {
        const int r = box_put(c0 + box_drag[i].x, lo + box_drag[i].y, &box_drag[i], home ? box_drag[i].at : SN);
        box_drag[i].own = r == 1;
        if (r < 0) {
            while (i--)
                if (box_drag[i].own)
                    box_take(c0 + box_drag[i].x, lo + box_drag[i].y);
            return -1;
        }
    }
    return 0;
}
static void box_cursor(int col, int v)           /* the cursor to step col, row v */
{
    if (is_drum(sel_trk()))
        ui.dsound = (uint8_t)(v - 1);
    else
        ui.roll_note = (uint8_t)v;
    roll_move(col - roll_at(sel_trk()));         /* (playing: the view stays with the cursor) */
}
/* HOME held, the cursor's knobs: dr rows (a turn right: down the screen), dc steps */
static void box_turn(int dr, int dc)
{
    const int trk = sel_trk(), drum = is_drum(trk), len = tp_len(tpat(trk)), rows = drum ? DL_NSOUND : 127;
    if (!ui.box_mode) {
        if (box_in()) {                          /* the cursor in the selection: this hold drags it */
            const int n = box_collect(box_drag, ui.box_c0, ui.box_c1, ui.box_lo, ui.box_hi);
            if (n < 0) {
                say_no("TOO MANY NOTES", "select fewer");
                return;
            }
            box_ndrag = (uint16_t)n;
            box_kept = 0;
            box_dx = box_dy = 0;
            ui.box_mode = 2;
        } else {                                 /* else a new one from the cursor */
            ui.box_on = 1;
            ui.box_fit = 0;                      /* (drawn: its size is its own) */
            ui.box_trk = (uint8_t)trk;
            ui.box_pat = (uint8_t)cur_pat(trk);
            ui.box_ac = (uint8_t)roll_at(trk);
            ui.box_av = (uint8_t)roll_v();
            ui.box_mode = 1;
        }
    }
    if (ui.box_mode == 1) {
        const int col = clampi(roll_at(trk) + dc, 0, len - 1);
        const int v = clampi(roll_v() + (drum ? dr : -dr), 1, rows);
        box_cursor(col, v);
        ui.box_c0 = (uint8_t)(col < ui.box_ac ? col : ui.box_ac);
        ui.box_c1 = (uint8_t)(col > ui.box_ac ? col : ui.box_ac);
        ui.box_end = ui.box_c1;
        ui.box_lo = (uint8_t)(v < ui.box_av ? v : ui.box_av);
        ui.box_hi = (uint8_t)(v > ui.box_av ? v : ui.box_av);
    } else if (box_live()) {
        const int tall = ui.box_lo == 1 && ui.box_hi == rows;   /* (every row: up and down the notes move inside
                                                                * it, the selection stays) */
        int low = ui.box_lo, high = ui.box_hi;
        if (tall && box_ndrag) {
            low = rows, high = 1;
            for (int i = 0; i < box_ndrag; i++) {
                const int n = ui.box_lo + box_drag[i].y;
                low = n < low ? n : low;
                high = n > high ? n : high;
            }
        }
        const int x = clampi(dc, -ui.box_c0, len - 1 - ui.box_end);
        const int y = clampi(drum ? dr : -dr, 1 - low, rows - high), by = tall ? 0 : y;   /* (by: the box's) */
        const int col = roll_at(trk) + x, v = clampi(roll_v() + y, 1, rows);
        if (!x && !y)
            return;
        if (box_ndrag) {
            if (!box_kept) {                     /* (the whole drag is one undo) */
                undo.valid = 0;
                undo_keep();
                box_kept = 1;
            }
            for (int i = 0; i < box_ndrag; i++)
                if (box_drag[i].own)
                    box_take(ui.box_c0 + box_drag[i].x, ui.box_lo + box_drag[i].y);
            for (int i = 0; tall && i < box_ndrag; i++)
                box_drag[i].y = (uint8_t)(box_drag[i].y + y);
            if (box_place(ui.box_c0 + x, ui.box_lo + by, !(box_dx + x) && !(box_dy + y))) {
                for (int i = 0; tall && i < box_ndrag; i++)
                    box_drag[i].y = (uint8_t)(box_drag[i].y - y);
                box_place(ui.box_c0, ui.box_lo, !box_dx && !box_dy);
                say_no("BLOCKED", "4 notes on a step");
                return;
            }
            box_dx = (int16_t)(box_dx + x);
            box_dy = (int16_t)(box_dy + y);
            mark_dirty();
        }
        ui.box_c0 = (uint8_t)(ui.box_c0 + x);
        ui.box_c1 = (uint8_t)(ui.box_c1 + x);
        ui.box_end = (uint8_t)(ui.box_end + x);
        ui.box_lo = (uint8_t)(ui.box_lo + by);
        ui.box_hi = (uint8_t)(ui.box_hi + by);
        box_cursor(col, v);
    }
}
/* a tapped note's selection fitted to it again (a drawn one keeps its size); its note gone: gone */
static void box_hug(void)
{
    const int trk = sel_trk();
    if (ui.box_on && ui.box_trk == SONGBOX) {    /* (the song's: a tapped block's) */
        int from, to;
        if (!ui.box_fit || ui.page != P_SONG)
            return;
        if (song_at(&pats.song, ui.box_lo, ui.box_c0, &from, &to) < 0 || from != ui.box_c0)
            ui.box_on = 0;
        else
            ui.box_c1 = ui.box_end = (uint8_t)(to - 1);
        return;
    }
    if (!ui.box_on || !ui.box_fit || !roll_page() || mm_on() || ui.box_trk != trk || ui.box_pat != cur_pat(trk))
        return;
    const int drum = is_drum(trk), len = tp_len(tpat(trk));
    int c0 = NSTEP, c1 = -1, end = -1, lo = 127, hi = 0;
    for (int s = ui.box_c0; s <= ui.box_c1 && s < len; s++) {
        const step_t *st = pat_st(&pats, tpat(trk), s);
        for (int k = 0; !step_empty(st) && k < (drum ? DL_NSOUND : SN); k++) {
            const int v = drum ? k + 1 : st->note[k];
            if (v < ui.box_lo || v > ui.box_hi || (drum && !kit_has(st, v)))
                continue;
            c0 = s < c0 ? s : c0;
            c1 = s;
            end = s + note_cells(st) - 1 > end ? s + note_cells(st) - 1 : end;
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
    }
    if (c1 < 0) {
        ui.box_on = 0;
        return;
    }
    ui.box_c0 = (uint8_t)c0;
    ui.box_c1 = (uint8_t)c1;
    ui.box_end = (uint8_t)clampi(end, c1, len - 1);
    ui.box_lo = (uint8_t)lo;
    ui.box_hi = (uint8_t)hi;
}
/* every row of the cursor's bar, or (all) of the whole pattern, selected (a drawn selection: it keeps its size) */
static void box_wide(int all)
{
    const int trk = sel_trk(), len = tp_len(tpat(trk)), c0 = all ? 0 : roll_at(trk) / 16 * 16;
    const int c1 = all || c0 + 15 >= len ? len - 1 : c0 + 15;
    char t[8];
    ui.box_on = 1;
    ui.box_fit = 0;
    ui.box_trk = (uint8_t)trk;
    ui.box_pat = (uint8_t)cur_pat(trk);
    ui.box_c0 = (uint8_t)c0;
    ui.box_c1 = ui.box_end = (uint8_t)c1;
    ui.box_lo = 1;
    ui.box_hi = (uint8_t)(is_drum(trk) ? DL_NSOUND : 127);
    num_s((uint32_t)c0 / 16u + 1u, s_cat(t, "bar "));
    say("SELECTED", all ? "pattern" : t);        /* (on screen a bar and a longer pattern can look alike) */
}
/* ---- VALUE's steps (Steps' MOD strip, Lanes): at most 32 from a knob's lowest to its top, the curve the knob's own;
 * a centred knob's are counted from its middle, so that is one. Lists, switches, semitones and counts: one at a time */
static int tp_centred(int trk, int p);
static int val_step(int tg, int p, int *mid)
{
    const int lo = mod_lo(tg, p), hi = mod_hi(tg, p);
    int kind = PK_NN;
    *mid = lo;
    if (tg != MODT_MST) {
        kind = tp_info_par(p, proj.trk[tg % NALLTRK].par)->kind;
        if (tp_centred(tg % NALLTRK, p))
            *mid = 64;
    }
    if (kind == PK_NAMES || kind == PK_SWITCH || kind == PK_SAMPLE || kind == PK_SEMI || kind == PK_BIPST ||
        (kind == PK_NUM && hi - lo < 100))
        return 1;
    return hi - lo > 32 ? (hi - lo + 31) / 32 : 1;
}
static int val_snap(int v, int d, int s, int mid, int lo, int hi)   /* v moved d steps of s, onto them */
{
    for (; d > 0 && v < hi; d--)
        v = mid + ((v - mid + 256 * s) / s - 256 + 1) * s;
    for (; d < 0 && v > lo; d++)
        v = mid + ((v - mid + 256 * s + s - 1) / s - 256 - 1) * s;
    return clampi(v, lo, hi);
}
/* ---- the MOD strip's selection (2026-12-13): HOME as on the roll (held with the cursor's knob it draws or drags it,
 * two taps a bar, three the pattern). VALUE with the cursor in it moves all its dots by the same amount; each keeps its
 * own height, so one gone off the bottom, or held at the top, comes back when VALUE is turned back */
#define MS_NONE (-32768)
static int16_t ms_mem[NSTEP];                    /* each step's own height (from ms_c0; MS_NONE: no dot), */
static int16_t ms_off;                           /* the steps of VALUE turned since, */
static uint16_t ms_par;                          /* of this knob (ui.mm_par; a Lanes lane: MS_LANE; 0: nothing held) */
#define MS_LANE 0x8000u
static void cursor_move(int d, int bars);
static uint8_t ms_held[NSTEP], ms_under[NSTEP], ms_kept;   /* a drag: the dots lifted, what each covers */
#define VEL_STEP 4                               /* (VALUE's step on velocity: 32 from end to end) */
static void mod_edited(void);
static void undo_mod(int l);
static void dots_move(int d)                     /* the cursor d steps (0: the view stays with it) */
{
    if (ui.page == P_MOD)
        cursor_move(d, 0);
    else
        roll_move(d);
}
static void dots_undo(void)                      /* before a change to the dots shown */
{
    if (ui.page != P_MOD)
        undo_keep();
    else if (mod_lane_now() >= 0)
        undo_mod(mod_lane_now());
}
static int dots_room(int st)                     /* room for a dot on step st, taken if it is not there; < 0: none */
{
    if (ui.page == P_MOD)
        return mod_lane_pgw(pats.lane, mod_lane_now(), st);
    return lane_alloc(pats.lane, sel_trk(), cur_pat(sel_trk()), ui.mm_par - 1, st);
}
static int ms_get(int st)                        /* the dot on step st of the knob or lane shown */
{
    if (ui.page == P_MOD) {
        const int l = mod_lane_now();
        return l < 0 ? (int)LOCK_NONE : mod_val_at(pats.lane, l, st);
    }
    if (ui.mm_par == MM_VEL)
        return vel_at(sel_trk(), st);
    const int ln = lane_find(pats.lane, sel_trk(), cur_pat(sel_trk()), ui.mm_par - 1, st);
    return ln < 0 ? LOCK_NONE : pats.lane[ln].val[LV(st)];
}
static void ms_set(int st, int v)                /* (the lane stays, empty or not: MOD stays on it) */
{
    const int trk = sel_trk(), pt = cur_pat(trk), p = ui.mm_par - 1;
    if (ui.page == P_MOD) {
        const int l = mod_lane_now();
        if (l < 0)
            return;
        const int j = v == LOCK_NONE ? mod_lane_pg(pats.lane, l, st) : mod_lane_pgw(pats.lane, l, st);
        if (j >= 0) {
            pats.lane[j].val[LV(st)] = (uint8_t)v;
            mod_edited();
        } else if (v != LOCK_NONE)
            say_no("NO LANE LEFT", "clear locks first");
        return;
    }
    if (ui.mm_par == MM_VEL) {                   /* (a note's: never taken away) */
        if (v == LOCK_NONE)
            return;
        if (is_drum(trk))
            kit_vel_set(trk, st, ui.dsound % NDRUM, v);
        else
            pat_stw(&pats, tpat(trk), st)->vel = (uint8_t)v;
        return;
    }
    const int ln = v == LOCK_NONE ? lane_find(pats.lane, trk, pt, p, st) : lane_alloc(pats.lane, trk, pt, p, st);
    if (ln >= 0)
        pats.lane[ln].val[LV(st)] = (uint8_t)v;
    else if (v != LOCK_NONE)
        say_no("NO LANE LEFT", "clear locks first");
}
static void ms_box(int c0, int c1)
{
    ui.ms_on = 1;
    ui.ms_own = (uint8_t)dots_on();
    ui.ms_c0 = (uint8_t)c0;
    ui.ms_c1 = (uint8_t)c1;
    ms_par = 0;                                  /* (new dots: their heights taken at the first turn) */
}
static void ms_wide(int all)                     /* the cursor's bar, or (all) the pattern */
{
    const int len = dots_len(), c0 = all ? 0 : dots_at() / 16 * 16;
    char t[8];
    if (!dots_on())
        return;
    ms_box(c0, all || c0 + 15 >= len ? len - 1 : c0 + 15);
    num_s((uint32_t)c0 / 16u + 1u, s_cat(t, "bar "));
    say("SELECTED", all ? "pattern" : t);
}
static void ms_turn(int dc)                      /* HOME held, the cursor's knob: dc steps */
{
    const int len = dots_len();
    ui.val_gone = 0;
    if (!dots_on())
        return;
    if (!ui.ms_mode) {
        if (ms_in() && ui.mm_par != MM_VEL) {    /* the cursor in the selection: this hold drags its dots (not
                                                  * velocities: they belong to their notes) */
            for (int i = 0; i <= ui.ms_c1 - ui.ms_c0; i++) {
                ms_held[i] = (uint8_t)ms_get(ui.ms_c0 + i);
                ms_under[i] = LOCK_NONE;
            }
            ms_kept = 0;
            ui.ms_mode = 2;
        } else {                                 /* else a new one from the cursor */
            ui.ms_ac = (uint8_t)dots_at();
            ms_box(ui.ms_ac, ui.ms_ac);
            ui.ms_mode = 1;
        }
    }
    if (ui.ms_mode == 1) {
        const int col = clampi(dots_at() + dc, 0, len - 1);
        dots_move(col - dots_at());
        ms_box(col < ui.ms_ac ? col : ui.ms_ac, col > ui.ms_ac ? col : ui.ms_ac);
        return;
    }
    if (!ms_live())
        return;
    const int x = clampi(dc, -ui.ms_c0, len - 1 - ui.ms_c1), w = ui.ms_c1 - ui.ms_c0 + 1;
    int any = 0;
    if (!x)
        return;
    for (int i = 0; i < w; i++)
        any |= ms_held[i] != LOCK_NONE;
    if (any) {
        if (!ms_kept) {                          /* (the whole drag is one undo) */
            undo.valid = 0;
            dots_undo();
            ms_kept = 1;
        }
        for (int i = 0; i < w; i++)              /* (room for the pages they move onto, before anything moves) */
            if (ms_held[i] != LOCK_NONE && dots_room(ui.ms_c0 + x + i) < 0) {
                say_no("NO LANE LEFT", "clear locks first");
                return;
            }
        for (int i = 0; i < w; i++)
            if (ms_held[i] != LOCK_NONE)
                ms_set(ui.ms_c0 + i, ms_under[i]);
    }
    ui.ms_c0 = (uint8_t)(ui.ms_c0 + x);
    ui.ms_c1 = (uint8_t)(ui.ms_c1 + x);
    for (int i = 0; any && i < w; i++)
        if (ms_held[i] != LOCK_NONE) {
            ms_under[i] = (uint8_t)ms_get(ui.ms_c0 + i);
            ms_set(ui.ms_c0 + i, ms_held[i]);
        }
    dots_move(x);
    if (any)
        mark_dirty();
}
static int ms_want(int i, int s, int lo, int hi) /* step i's dot at the height turned to */
{
    const int v = ms_mem[i] + ms_off * s;
    if (ms_mem[i] == MS_NONE || (v < lo && ui.mm_par != MM_VEL))
        return LOCK_NONE;
    return v < lo ? lo : v > hi ? hi : v;        /* (a velocity is held at the bottom: its note stays) */
}
static void ms_value(int d)                      /* VALUE, the cursor in the selection: every dot d steps */
{
    const int l = ui.page == P_MOD ? mod_lane_now() : -1, vel = l < 0 && ui.mm_par == MM_VEL;
    const int trk = l < 0 ? sel_trk() : lane_mod_tgt(&pats.lane[l]), p = l < 0 ? ui.mm_par - 1 : pats.lane[l].param;
    const uint16_t of = (uint16_t)(l < 0 ? ui.mm_par : MS_LANE | (unsigned)l);
    const int w = ui.ms_c1 - ui.ms_c0 + 1;
    const int lo = vel ? 1 : mod_lo(trk, p), hi = vel ? 127 : mod_hi(trk, p);
    int mid, top = MS_NONE, bot = 32767;
    const int s = vel ? VEL_STEP : val_step(trk, p, &mid);
    ui.val_gone = 0;
    if (ms_par != of) {
        for (int i = 0; i < w; i++)
            ms_mem[i] = MS_NONE;
        ms_off = 0;
        ms_par = of;
    }
    for (int i = 0; i < w; i++) {                /* (a step changed by anything else is taken as it is now) */
        const int v = ms_get(ui.ms_c0 + i);
        if (v != ms_want(i, s, lo, hi))
            ms_mem[i] = (int16_t)(v == LOCK_NONE ? MS_NONE : v - ms_off * s);
        if (ms_mem[i] != MS_NONE) {
            top = ms_mem[i] > top ? ms_mem[i] : top;
            bot = ms_mem[i] < bot ? ms_mem[i] : bot;
        }
    }
    if (top == MS_NONE)
        return;
    const int up = (hi - bot + 256 * s + s - 1) / s - 256;   /* (all at the top) */
    const int dn = vel ? -((top - lo + s - 1) / s)           /* (all at the bottom) */
                       : -((top - lo + 256 * s) / s - 256 + 1);      /* (all gone) */
    const int to = clampi(ms_off + d, ms_off < dn ? ms_off : dn, ms_off > up ? ms_off : up);
    if (to == ms_off)
        return;
    dots_undo();
    ms_off = (int16_t)to;
    for (int i = 0; i < w; i++)
        if (ms_mem[i] != MS_NONE)
            ms_set(ui.ms_c0 + i, ms_want(i, s, lo, hi));
    dots_move(0);
    mark_dirty();
}
/* HOME + VALUE: the selection's dots gone (the cursor in it), else the one at the cursor. Velocity: back to 100 */
static void mm_delete(void)
{
    const int in = ms_in(), at = dots_at(), c0 = in ? ui.ms_c0 : at, c1 = in ? ui.ms_c1 : at;
    const int vel = ui.page != P_MOD && ui.mm_par == MM_VEL, gone = vel ? 100 : LOCK_NONE;
    int n = 0;
    char t[16];
    ms_par = 0;                                  /* (the heights held: forgotten) */
    ui.val_gone = 0;
    if (ui.ms_mode == 2)
        ui.ms_mode = 0;
    for (int s = c0; s <= c1; s++)
        n += ms_get(s) != LOCK_NONE && ms_get(s) != gone;
    if (!n)
        return;
    if (in)
        undo.valid = 0;                          /* (a clear: an undo of its own) */
    dots_undo();
    for (int s = c0; s <= c1; s++)
        if (ms_get(s) != LOCK_NONE)
            ms_set(s, gone);
    if (in) {
        s_cat(num_s((uint32_t)n, t), n == 1 ? " dot" : " dots");
        say(vel ? "RESET" : "CLEARED", t);
    }
    dots_move(0);
    mark_dirty();
}
/* HOME tapped on the roll. Taps in a row widen the selection: the first, on a note outside it, that note (the
 * cursor anywhere on it), else the selection dropped; the second the cursor's bar; the third the pattern */
static void box_tap(void)
{
    const int trk = sel_trk();
    const uint32_t now = plat_ms();
    ui.tap_n = (uint8_t)(!ui.tap_n || now - ui.tap_t >= HOLD_MS ? 1 : ui.tap_n < 3 ? ui.tap_n + 1 : 3);
    ui.tap_t = now;
    if (ui.page == P_SONG) {
        sbox_tap();
        return;
    }
    if (mm_on() || ui.page == P_MOD) {           /* (the MOD strip and Lanes: the dots' selection; a tap drops it) */
        ui.box_on = 0;
        if (ui.tap_n > 1)
            ms_wide(ui.tap_n == 3);
        else
            ui.ms_on = 0;
        return;
    }
    if (ui.tap_n > 1 && roll_page()) {
        box_wide(ui.tap_n == 3);
        return;
    }
    const int v = roll_page() && !box_in() ? roll_v() : 0;
    const int s = v ? roll_find(trk, v, roll_at(trk)) : -1;
    if (s < 0) {
        ui.box_on = 0;
        return;
    }
    ui.box_on = 1;
    ui.box_fit = 1;
    ui.box_trk = (uint8_t)trk;
    ui.box_pat = (uint8_t)cur_pat(trk);
    ui.box_c0 = ui.box_c1 = (uint8_t)s;
    ui.box_end = (uint8_t)clampi(s + note_cells(pat_st(&pats, tpat(trk), s)) - 1, s, tp_len(tpat(trk)) - 1);
    ui.box_lo = ui.box_hi = (uint8_t)v;
    if (roll_at(trk) < s || roll_at(trk) > ui.box_end)   /* (a note sounding round from the end: to its start) */
        box_cursor(s, v);
}
static void box_say(const char *a, int n)
{
    char t[16];
    s_cat(num_s((uint32_t)n, t), n == 1 ? " note" : " notes");
    say(a, t);
}
/* CLIP turned left: the selection (the cursor in it), else the note under the cursor, into the clipboard; on an empty
 * step: the clipboard emptied */
static void clip_copy(void)
{
    const int trk = sel_trk(), drum = is_drum(trk);
    int c0 = ui.box_c0, c1 = ui.box_c1, lo = ui.box_lo, hi = ui.box_hi, n;
    int w = ui.box_end - ui.box_c0 + 1, ax = roll_at(trk) - ui.box_c0;
    if (!box_sel()) {
        const int s = roll_find(trk, roll_v(), roll_at(trk));
        if (s < 0) {
            box_nclip = 0;
            say("CLIPBOARD CLEARED", 0);
            return;
        }
        c0 = c1 = s;
        lo = hi = roll_v();
        w = note_cells(pat_st(&pats, tpat(trk), s));
        ax = roll_at(trk) - s + (roll_at(trk) < s ? tp_len(tpat(trk)) : 0);   /* (a tail round from the end) */
    }
    n = box_collect(box_drag, c0, c1, lo, hi);
    if (n <= 0) {
        say_no(n ? "TOO MANY NOTES" : "NOTHING TO COPY", 0);
        return;
    }
    for (int i = 0; i < n; i++) {
        box_clip[i] = box_drag[i];
        if (!drum)                               /* (a note's rows count down from the top, as they are seen) */
            box_clip[i].y = (uint8_t)(hi - lo - box_drag[i].y);
    }
    box_nclip = (uint16_t)n;
    box_clip_drum = (uint8_t)drum;
    box_clip_w = (uint16_t)clampi(w, 1, NSTEP);
    box_clip_h = (uint8_t)(hi - lo + 1);
    box_clip_ax = (uint8_t)clampi(ax, 0, 255);
    box_clip_ay = (uint8_t)(drum ? roll_v() - lo : hi - roll_v());
    box_clip_gen++;
    box_say("COPIED", n);
}
/* CLIP turned right: the clipboard with the cursor where it was in it when it was copied, added to what is there (the
 * selection stays where it was) */
static void clip_paste(void)
{
    const int trk = sel_trk(), drum = is_drum(trk), len = tp_len(tpat(trk)), rows = drum ? DL_NSOUND : 127;
    const int at = roll_at(trk) - box_clip_ax;   /* the clipboard's left step, */
    const int top = roll_v() + (drum ? -box_clip_ay : box_clip_ay);   /* its top row's note (a kit: sound) */
    int added = 0, lost = 0, fresh = 0;
    if (!box_nclip) {
        say_no("NOTHING COPIED", 0);
        return;
    }
    if (drum != box_clip_drum) {
        say_no("CAN'T PASTE", box_clip_drum ? "drum notes" : "synth notes");
        return;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < box_nclip; i++) {
            const int s = at + box_clip[i].x, v = drum ? top + box_clip[i].y : top - box_clip[i].y;
            if (s < 0 || s >= len || v < 1 || v > rows)
                continue;
            if (!pass)
                fresh |= !box_has(pat_st(&pats, tpat(trk), s), drum, v);
            else {
                const int r = box_put(s, v, &box_clip[i], SN);
                added += r == 1;
                lost += r < 0;
            }
        }
        if (!pass && fresh)
            undo_keep();
        if (!fresh)
            break;
    }
    if (added)
        mark_dirty();
    ui.pasted = 1;
    ui.paste_t = plat_ms();
    if (lost)
        say_no("STEP FULL", "some notes left out");
    else
        box_say("PASTED", added);
}
/* ---- FUNC's LENGTH and ROTATE: a run of turns works from the notes as they were when it began (box_drag: x the step,
 * y the row), so turning back restores them; any other control ends the run. One undo a run */
static uint8_t fn_at[NBOX], fn_to[NBOX], fn_n[NBOX];   /* where each is now; where it goes, how long */
static uint8_t fn_len0[NSTEP];                         /* every step's length as it was */

static void fn_off(void)                               /* the run's notes off, the other steps' lengths as they were */
{
    const int trk = sel_trk(), len = tp_len(tpat(trk));
    for (int i = 0; i < box_ndrag; i++)
        if (box_drag[i].own)
            box_take(fn_at[i], box_drag[i].y);
    for (int s = 0; s < len; s++)
        if (!step_empty(pat_st(&pats, tpat(trk), s)))
            pat_stw(&pats, tpat(trk), s)->len = fn_len0[s];
    for (int i = 0; i < box_ndrag; i++)
        box_drag[i].own = 0;
}
static int fn_put(int i, int s, int code)              /* note i onto step s, its length code (-1: the step's) */
{
    bnote_t b = box_drag[i];
    int r;
    if (code >= 0)
        b.len = (uint8_t)code;
    if ((r = box_put(s, b.y, &b, s == box_drag[i].x ? b.at : SN)) < 0)
        return -1;
    box_drag[i].own = r == 1;
    fn_at[i] = (uint8_t)s;
    if (code >= 0)
        pat_stw(&pats, tpat(sel_trk()), s)->len = (uint8_t)code;
    return 0;
}
static void fn_back(void)                              /* the pattern as it was */
{
    fn_off();
    for (int i = 0; i < box_ndrag; i++)
        fn_put(i, box_drag[i].x, -1);
}
static int fn_picked(int s, int v)                     /* the run has the note of row v on step s */
{
    for (int i = 0; i < box_ndrag; i++)
        if (box_drag[i].x == s && box_drag[i].y == v)
            return 1;
    return 0;
}
/* note i after d clicks, the pattern as it was: its length, *at its step. Right: its end moves, up to the next note on
 * its row (a step's notes go together: the rows of those picked). Left: its end pulls back to one step, then it starts
 * earlier, ending where it began, down to the note before on its row */
static int fn_len_at(int i, int d, int *at)
{
    const int trk = sel_trk(), drum = is_drum(trk), len = tp_len(tpat(trk)), a = box_drag[i].x;
    const int l0 = note_cells(pat_st(&pats, tpat(trk), a)), k = l0 + d;
    int low = 0;
    *at = a;
    if (k >= 1) {
        int e = a + k - 1, stop = len - 1;
        if (d <= 0)
            return k;
        for (int q = a + 1; q <= stop; q++)
            for (int j = 0; j < box_ndrag; j++)
                if (box_drag[j].x == a && box_has(pat_st(&pats, tpat(trk), q), drum, box_drag[j].y))
                    stop = q - 1;
        stop = stop < a + l0 - 1 ? a + l0 - 1 : stop;
        return (e > stop ? stop : e) - a + 1;
    }
    for (int j = 0; j < box_ndrag; j++) {
        const int v = box_drag[j].y;
        if (box_drag[j].x != a)
            continue;
        for (int q = a - 1; q >= low; q--) {
            const step_t *st = pat_st(&pats, tpat(trk), q);
            if (box_has(st, drum, v)) {
                const int l = note_cells(st) + (fn_picked(q, v) ? d : 0);
                const int end = q + (l < 1 ? 1 : l);
                low = end > low ? end : low;
                break;
            }
        }
    }
    low = low > a ? a : low;
    *at = a + k - 1 < low ? low : a + k - 1;
    return a - *at + 1;
}
static int fn_length(int d)                            /* the run's notes d clicks from how they were; -1: no room */
{
    fn_back();
    for (int i = 0; i < box_ndrag; i++) {
        int at;
        fn_n[i] = (uint8_t)clampi(fn_len_at(i, d, &at), 1, 255);
        fn_to[i] = (uint8_t)at;
    }
    fn_off();
    for (int i = 0; i < box_ndrag; i++) {
        const int a = box_drag[i].x;
        int n = fn_n[i];
        for (int j = 0; j < box_ndrag; j++)            /* (two on one step: its one length, the longer) */
            n = fn_to[j] == fn_to[i] && fn_n[j] > n ? fn_n[j] : n;
        const step_t was = {.len = fn_len0[a]};
        const int code = fn_to[i] == a && n == note_cells(&was) ? fn_len0[a] : n > 1 ? step_len_code(n * 4) : 0;
        if (fn_put(i, fn_to[i], code))
            return -1;
    }
    return 0;
}
static int fn_rotate(int d)                            /* each d columns on, round the selection's width; -1: no room */
{
    const int c0 = ui.box_c0, w = ui.fn_w;
    fn_off();
    for (int i = 0; i < box_ndrag; i++)
        if (fn_put(i, c0 + ((box_drag[i].x - c0 + d) % w + w) % w, -1))
            return -1;
    return 0;
}
/* a run begun: the selection's notes (the cursor in it), else (LENGTH) the note under the cursor. 0: none */
static int fn_begin(int live)
{
    const int trk = sel_trk(), box = box_sel(), len = tp_len(tpat(trk));
    int c0 = ui.box_c0, c1 = ui.box_c1, lo = ui.box_lo, hi = ui.box_hi, n;
    if (!box) {
        const int s = live == FL_LEN ? roll_find(trk, roll_v(), roll_at(trk)) : -1;
        if (s < 0)
            return 0;
        c0 = c1 = s;
        lo = hi = roll_v();
    }
    n = box_collect(box_drag, c0, c1, lo, hi);
    if (n <= 0) {
        if (n)
            say_no("TOO MANY NOTES", "select fewer");
        return 0;
    }
    box_ndrag = (uint16_t)n;
    for (int i = 0; i < n; i++) {
        box_drag[i].x = (uint8_t)(box_drag[i].x + c0);
        box_drag[i].y = (uint8_t)(box_drag[i].y + lo);
        fn_at[i] = box_drag[i].x;
    }
    for (int s = 0; s < NSTEP; s++)
        fn_len0[s] = s < len ? pat_st(&pats, tpat(trk), s)->len : 0;
    undo.valid = 0;
    undo_keep();
    ui.fn_live = (uint8_t)live;
    ui.fn_trk = (uint8_t)trk;
    ui.fn_pat = (uint8_t)cur_pat(trk);
    ui.fn_box = (uint8_t)box;
    ui.fn_c0 = ui.box_c0;
    ui.fn_d = 0;
    if (live == FL_ROT) {                              /* (held still while the run goes: not hugged) */
        ui.fn_w = (uint16_t)(ui.box_end - ui.box_c0 + 1);
        ui.box_c1 = ui.box_end;
    }
    return 1;
}
static void fn_click(int dir)                          /* a detent of the run */
{
    const int d = ui.fn_d + dir;
    int c0 = NSTEP, c1 = 0, end = 0, moved = 0;
    if (ui.fn_live == FL_ROT) {
        if (ui.fn_w < 2)
            return;
        if (fn_rotate(d)) {
            fn_rotate(ui.fn_d);
            say_no("BLOCKED", "4 notes on a step");
            return;
        }
        ui.fn_d = (int16_t)(d % ui.fn_w);
        mark_dirty();
        return;
    }
    fn_back();
    for (int i = 0; i < box_ndrag; i++) {              /* (nothing more to give: the click not counted) */
        int a0, a1;
        const int n0 = fn_len_at(i, ui.fn_d, &a0), n1 = fn_len_at(i, d, &a1);
        moved |= n0 != n1 || a0 != a1;
    }
    if (fn_length(moved ? d : ui.fn_d)) {
        fn_length(ui.fn_d);
        say_no("BLOCKED", "4 notes on a step");
        return;
    }
    if (!moved)
        return;
    ui.fn_d = (int16_t)d;
    mark_dirty();
    for (int i = 0; i < box_ndrag; i++) {
        const int s = fn_at[i], e = s + note_cells(pat_st(&pats, tpat(sel_trk()), s)) - 1;
        c0 = s < c0 ? s : c0;
        c1 = s > c1 ? s : c1;
        end = e > end ? e : end;
    }
    end = clampi(end, c1, tp_len(tpat(sel_trk())) - 1);
    if (ui.fn_box && !ui.box_fit) {                    /* (drawn: stretched left to keep them, and back) */
        ui.box_c0 = (uint8_t)(c0 < ui.fn_c0 ? c0 : ui.fn_c0);
        c0 = ui.box_c0;
        end = ui.box_end;
    } else if (ui.fn_box) {
        ui.box_c0 = (uint8_t)c0;
        ui.box_c1 = (uint8_t)c1;
        ui.box_end = (uint8_t)end;
    }
    box_cursor(clampi(roll_at(sel_trk()), c0, end), roll_v());   /* (the cursor stays on it) */
}
static void func_delete(void)                          /* the selection's notes gone (a drawn box stays) */
{
    const int trk = sel_trk(), drum = is_drum(trk);
    int n = 0;
    if (!box_sel())
        return;
    undo.valid = 0;
    undo_keep();
    for (int s = ui.box_c0; s <= ui.box_c1; s++)       /* (not collected first: more than NBOX go too) */
        for (int v = ui.box_lo; v <= ui.box_hi; v++)
            if (!step_empty(pat_st(&pats, tpat(trk), s)) && box_has(pat_st(&pats, tpat(trk), s), drum, v)) {
                box_take(s, v);
                n++;
            }
    mark_dirty();
    box_say("DELETED", n);
}
#define FN_REST_MS 400u
/* KNOB 4 on the roll: what NOTES says */
static void func_turn(int e)
{
    const int dir = e > 0 ? 1 : -1, trk = sel_trk();
    const int live = ui.fn == FN_LEN ? FL_LEN : ui.fn == FN_ROT ? FL_ROT : FL_NONE;
    if (ui.fn_mute) {
        const int still = plat_ms() - ui.fn_t < FN_REST_MS;
        ui.fn_t = plat_ms();
        if (still)
            return;
        ui.fn_mute = 0;
    }
    if (ui.fn == FN_CLIP) {
        if (dir < 0)
            clip_copy();
        else
            clip_paste();
        return;
    }
    if (ui.fn == FN_DEL) {
        func_delete();
        return;
    }
    if (ui.fn_live != live || ui.fn_trk != trk || ui.fn_pat != cur_pat(trk)) {
        ui.fn_live = FL_NONE;
        if (live == FL_LEN && !box_sel() && roll_find(trk, roll_v(), roll_at(trk)) < 0) {   /* an empty step: a note */
            if (roll_put(roll_v(), 100) >= 0) {
                ui.roll_added = 0;                     /* (no key: no +STEP) */
                ui.fn_mute = 1;
                ui.fn_t = plat_ms();
            }
            return;
        }
        if (!fn_begin(live))
            return;
    }
    for (; e; e -= dir)
        fn_click(dir);
}
/* KNOB 2 on the roll: CHANCE. The ratios go off, 1/2, 2/2, 1/3, 2/3, 3/3, 1/4 .. 8/8 (cond_ab's order); every note it works
 * on takes the one turned to, whatever it had (notes that differ start from the first: right 1/2, left off). A run of turns
 * is one undo */
static void chance_turn(int e)
{
    const int trk = sel_trk(), drum = is_drum(trk), dir = e > 0 ? 1 : -1, cur = chance_get();
    static uint32_t last;
    int s0, s1, v0, v1, a, b, i, c, r = HIT_OK;
    if (cur == CH_NONE) {
        say_no("NO NOTE", "put one at the cursor");
        return;
    }
    i = cur == CH_MIXED || (cur && !ch_ratio(cur, &a, &b)) ? -1 : cur ? cur - COND_AB + 1 : 0;
    for (; e; e -= dir)
        i = i < 0 ? (dir > 0 ? 1 : 0) : clampi(i + dir, 0, COND_NAB);
    c = i ? COND_AB + i - 1 : 0;
    if (c == cur)
        return;
    ui.fn_live = FL_NONE;                              /* (a LENGTH or ROTATE run works from the notes as they were) */
    if (plat_ms() - last >= UNDO_RUN_MS)
        undo.valid = 0;                                /* (a new run: its own undo) */
    last = plat_ms();
    undo_keep();
    chance_span(&s0, &s1, &v0, &v1);
    for (int s = s0; s <= s1 && r == HIT_OK; s++) {
        step_t *st = pat_stw(&pats, tpat(trk), s);
        for (int v = v0; !step_empty(st) && v <= v1 && r == HIT_OK; v++) {
            hit_t h;
            if (!box_has(st, drum, v))
                continue;
            if (!drum) {
                st->cond = (uint8_t)c;
                break;                                 /* (a chord's notes share it) */
            }
            h.cond = (uint8_t)c;
            r = hit_put(trk, cur_pat(trk), s, v - 1, &h);
            st = pat_stw(&pats, tpat(trk), s);
        }
    }
    hit_said(r);
    mark_dirty();
}
/* recording on the song: the cursor and the blocks stay as they are, until REC again */
static int song_busy(void)
{
    if (!seq.rec && !seq.rec_wait && !seq.rec_pend)
        return 0;
    say_no("RECORDING", "press REC to stop");
    return 1;
}
/* the song's cursor d bars along */
static void song_cursor(int d) { ui.song_bar = (uint8_t)clampi(ui.song_bar + d, 0, NBARS - 1); }
/* SELECT on the song: its rows, T1-T8 */
static void track_select(int t);
static void song_row(int d)
{
    if (mod_sel()) {                             /* on MOD: the tracks above scroll, the cursor stays */
        ui.song_top = (uint8_t)clampi(ui.song_top + d, 0, NTRK - SG_ROWS);
        return;
    }
    const int t = sel_trk() < NTRK ? sel_trk() : d > 0 ? -1 : NTRK;
    track_select(clampi(t + d, 0, NTRK - 1));
}
/* MOD (KNOB 1) on the song: right to the MOD row, left back to the track it came from */
static void song_area(int d)
{
    if (d > 0 && !mod_sel()) {
        ui.song_mod = 1;
        track_select(AUX_MOD);
    } else if (d < 0 && mod_sel()) {
        ui.song_mod = 0;
        track_select(ui.last_inst);
    }
    ui.page = P_SONG;                            /* (track_select's own page for MOD: the song stays) */
}
static void pattern_pick(int trk, int p);
static int mod_empty(int p)
{
    uint8_t ix[NMODL];
    return !mod_lanes(pats.lane, p, ix);
}
static void mod_grow(int p, int bars)            /* a MOD pattern with no lanes takes its block's length (256 steps
                                                  * at most: past that it repeats) */
{
    modpat_t *mp = &pats.mod[p % NPATT];
    if (mod_empty(p)) {
        md_len_set(mp, bars * 16 / mod_scale_six(mp->scale));
        seq.mod_edit = 1;
    }
}
/* the Lanes page opened from the song: the pattern of the block at the cursor, its 16 steps at the cursor's bar */
static void mod_from_song(void)
{
    int from, to, p = song_at(&pats.song, SONG_MOD, ui.song_bar, &from, &to);
    ui.bar = ui.bar_want = 0;
    ui.bar_cut = 0xFF;
    if (p < 0)
        return;
    if (pats.song.mod != p + 1)                  /* (the lane picked stays while the pattern does) */
        ui.mod_lane = 0;
    pats.song.mod = (uint8_t)(p + 1);
    const int st = (ui.song_bar - from) * 16 / mod_scale_six(pats.mod[p].scale) % md_len(&pats.mod[p]);
    ui.bar = ui.bar_want = (uint8_t)(st / 16);
    ui.lane_col = (uint8_t)(st % 16);
    ui.lane_free = 0;
}
/* the song's SEQ-held knobs: 1 PATTERN of the block at the cursor ("-" none: placed, changed, removed), 2 its BARS */
static void song_knob(int k, int32_t e)
{
    const int t = song_cur_row(), md = t == SONG_MOD;
    song_t *sg = &pats.song;
    int from = 0, to = 0, p, want, n;
    if (t < 0 || k > 1 || song_busy())
        return;
    p = song_at(sg, t, ui.song_bar, &from, &to);
    if (k == 0) {
        want = clampi(p + (int)e, -1, NPATT - 1);
        if (want == p)
            return;
        undo_arr();
        if (p < 0)                               /* a new block: as long as the pattern, short of the next one */
            song_place(sg, t, ui.song_bar, row_bars(t, want), want);
        else if (want < 0)
            song_remove(sg, t, ui.song_bar);
        else {
            n = to - from == row_bars(t, p);     /* (still its pattern's length: it takes the new one's) */
            bar_set(sg, t, from, want + 1);
            if (md && mod_empty(want)) {         /* (an empty MOD pattern takes the block's instead) */
                mod_grow(want, to - from);
                n = 0;
            }
            if (n)
                n = song_resize(sg, t, from, row_bars(t, want));
            if (n && ui.song_bar >= from + n)
                ui.song_bar = (uint8_t)(from + n - 1);
        }
        if (want >= 0 && md)                     /* (the one SEQ's editor then shows) */
            pats.song.mod = (uint8_t)(want + 1);
        else if (want >= 0 && t < NTRK)
            pattern_pick(t, want);
    } else if (p < 0) {
        say_no("NO BLOCK HERE", "SEQ + PATTERN");
        return;
    } else {
        undo_arr();
        n = song_resize(sg, t, from, to - from + (int)e);
        if (md && n)
            mod_grow(p, n);
        if (ui.song_bar >= from + n)             /* (the cursor stays on it) */
            ui.song_bar = (uint8_t)(from + n - 1);
    }
    mark_dirty();
}
/* ---- the song's selection (2026-12-13; pages.c sbox_*): HOME and the cursor's knobs draw and drag it, as on the roll;
 * BLOCKS / FUNC work on it. Blocks stay on their own tracks: moved and pasted along the song only */
static void sbox_set(int c0, int c1, int lo, int hi, int fit)
{
    ui.box_on = 1;
    ui.box_fit = (uint8_t)fit;
    ui.box_trk = SONGBOX;
    ui.box_c0 = (uint8_t)c0;
    ui.box_c1 = ui.box_end = (uint8_t)c1;
    ui.box_lo = (uint8_t)lo;
    ui.box_hi = (uint8_t)hi;
}
static void sbox_turn(int dr, int dc)            /* HOME held: dr rows, dc bars */
{
    const int row = song_cur_row();
    if (row < 0 || song_busy())
        return;
    if (!ui.box_mode) {
        if (sbox_in()) {                         /* the cursor in the selection: this hold drags it */
            sg_src = pats.song.grid;
            box_ndrag = (uint16_t)song_pick(&pats, &sg_src, &sg_pick, ui.box_c0, ui.box_c1, ui.box_lo, ui.box_hi);
            box_kept = 0;
            box_dx = box_dy = 0;
            ui.box_mode = 2;
        } else {                                 /* else a new one from the cursor (T1-T8, or along MOD) */
            sbox_set(ui.song_bar, ui.song_bar, row, row, 0);
            ui.box_ac = ui.song_bar;
            ui.box_av = (uint8_t)row;
            ui.box_mode = 1;
        }
    }
    if (ui.box_mode == 1) {
        const int col = clampi(ui.song_bar + dc, 0, NBARS - 1);
        const int r = row == SONG_MOD ? SONG_MOD : clampi(row + dr, 0, NTRK - 1);
        if (r != row)
            track_select(r);
        ui.song_bar = (uint8_t)col;
        sbox_set(col < ui.box_ac ? col : ui.box_ac, col > ui.box_ac ? col : ui.box_ac, r < ui.box_av ? r : ui.box_av,
                 r > ui.box_av ? r : ui.box_av, 0);
    } else if (sbox_live()) {
        const int x = clampi(dc, -ui.box_c0, NBARS - 1 - ui.box_c1);
        if (dr && !box_dy) {                     /* (said once a hold) */
            say_no("CAN'T MOVE", "between tracks");
            box_dy = 1;
        }
        if (!x)
            return;
        if (box_ndrag) {
            if (!box_kept) {                     /* (the whole drag is one undo) */
                undo.valid = 0;
                undo_arr();
                box_kept = 1;
            }
            box_dx = (int16_t)(box_dx + x);
            sg_work = sg_src;                    /* (from as it was: what was passed over is untouched) */
            if (box_dx) {
                song_lift(&sg_work, &sg_pick, ui.box_c0 + x - box_dx);
                song_drop(&sg_work, &sg_pick, ui.box_c0 + x);
            }
            pats.song.grid = sg_work;
            mark_dirty();
        }
        ui.box_c0 = (uint8_t)(ui.box_c0 + x);
        ui.box_c1 = ui.box_end = (uint8_t)(ui.box_c1 + x);
        song_cursor(x);
    }
}
static void sbox_tap(void)                       /* HOME tapped on the song: as box_tap */
{
    int from, to;
    if (ui.tap_n > 1) {                          /* two: the cursor's four bars; three: the song. Every row */
        const int all = ui.tap_n == 3, len = song_len(&pats.song);
        const int c0 = all ? 0 : ui.song_bar / 4 * 4;
        char t[16];
        sbox_set(c0, !all ? c0 + 3 : len ? len - 1 : 0, 0, SONG_MOD, 0);
        num_s((uint32_t)c0 + 4u, s_cat(num_s((uint32_t)c0 + 1u, s_cat(t, "bars ")), "-"));
        say("SELECTED", all ? "song" : t);
    } else if (song_cur_row() >= 0 && !sbox_in() &&
               song_at(&pats.song, song_cur_row(), ui.song_bar, &from, &to) >= 0)
        sbox_set(from, to - 1, song_cur_row(), song_cur_row(), 1);
    else
        ui.box_on = 0;
}
static void blocks_say(const char *a, int n)
{
    char t[16];
    s_cat(num_s((uint32_t)n, t), n == 1 ? " block" : " blocks");
    say(a, t);
}
/* CLIP turned left: the selection (the cursor in it), else the block at the cursor; on an empty bar: emptied */
static void sclip_copy(void)
{
    const int row = song_cur_row();
    int c0 = ui.box_c0, c1 = ui.box_c1, lo = ui.box_lo, hi = ui.box_hi, from, to;
    if (!sbox_sel()) {
        if (song_at(&pats.song, row, ui.song_bar, &from, &to) < 0) {
            sg_nclip = 0;
            say("CLIPBOARD CLEARED", 0);
            return;
        }
        if (sbox_in()) {
            say_no("NO WHOLE PATTERN", "in the box");
            return;
        }
        c0 = from;
        c1 = to - 1;
        lo = hi = row;
    }
    sg_nclip = (uint16_t)song_pick(&pats, &pats.song.grid, &sg_clip, c0, c1, lo, hi);
    sg_clip_w = (uint8_t)(c1 - c0 + 1);
    sg_clip_ax = (uint8_t)clampi(ui.song_bar - c0, 0, NBARS - 1);
    sg_clip_lo = (uint8_t)lo;
    sg_clip_hi = (uint8_t)hi;
    box_clip_gen++;
    blocks_say("COPIED", sg_nclip);
}
/* CLIP turned right: the clipboard with the cursor's bar where it was in it, on the tracks copied from, in place of what
 * is under its blocks */
static void sclip_paste(void)
{
    int lost;
    if (!sg_nclip) {
        say_no("NOTHING COPIED", 0);
        return;
    }
    sg_work = pats.song.grid;
    lost = song_drop(&sg_work, &sg_clip, ui.song_bar - sg_clip_ax);
    if (memcmp(&sg_work, &pats.song.grid, sizeof sg_work)) {
        undo_arr();
        pats.song.grid = sg_work;
        mark_dirty();
    }
    ui.pasted = 1;
    ui.paste_t = plat_ms();
    if (lost)
        say_no("PAST THE SONG", "blocks left out");
    else
        blocks_say("PASTED", sg_nclip);
}
static void sdelete(void)                        /* the selection's blocks gone (a drawn selection stays) */
{
    if (!sbox_sel())
        return;
    undo.valid = 0;
    undo_arr();
    const int n = song_pick(&pats, &pats.song.grid, &sg_pick, ui.box_c0, ui.box_c1, ui.box_lo, ui.box_hi);
    sg_work = pats.song.grid;
    song_lift(&sg_work, &sg_pick, ui.box_c0);
    pats.song.grid = sg_work;
    mark_dirty();
    blocks_say("DELETED", n);
}
static uint8_t srun_c0, srun_c1, srun_lo, srun_hi;   /* what a LENGTH run works on */
static void slen_click(int dir)                  /* a detent of it: the blocks from as they were */
{
    const int d = ui.fn_d + dir;
    int b0, b1;
    if (!song_stretch(&pats, &sg_src, &sg_work, srun_c0, srun_c1, srun_lo, srun_hi, d, &b0, &b1) ||
        !memcmp(&sg_work, &pats.song.grid, sizeof sg_work))
        return;                                  /* (nothing more to give: the click not counted) */
    ui.fn_d = (int16_t)d;
    pats.song.grid = sg_work;
    for (int b = b0, from, to; srun_hi == SONG_MOD && b < b1; b++) {   /* (an empty MOD pattern: its block's) */
        const int p = song_at(&pats.song, SONG_MOD, b, &from, &to);
        if (p >= 0) {
            mod_grow(p, to - from);
            b = to - 1;
        }
    }
    if (ui.fn_box && ui.box_fit) {
        ui.box_c0 = (uint8_t)b0;
        ui.box_c1 = ui.box_end = (uint8_t)(b1 - 1);
    } else if (ui.fn_box)                        /* (drawn: stretched left to keep them, and back) */
        ui.box_c0 = (uint8_t)(b0 < ui.fn_c0 ? b0 : ui.fn_c0);
    ui.song_bar = (uint8_t)clampi(ui.song_bar, ui.fn_box ? ui.box_c0 : b0, ui.fn_box ? ui.box_c1 : b1 - 1);
    mark_dirty();
}
static void sfunc_turn(int e)                    /* KNOB 4 on the song: what BLOCKS says */
{
    const int dir = e > 0 ? 1 : -1, row = song_cur_row();
    int from, to;
    if (row < 0 || song_busy())
        return;
    if (ui.fn_mute) {
        const int still = plat_ms() - ui.fn_t < FN_REST_MS;
        ui.fn_t = plat_ms();
        if (still)
            return;
        ui.fn_mute = 0;
    }
    if (ui.sfn == SF_CLIP) {
        if (dir < 0)
            sclip_copy();
        else
            sclip_paste();
        return;
    }
    if (ui.sfn == SF_DEL) {
        sdelete();
        return;
    }
    if (ui.fn_live != FL_LEN || ui.fn_trk != SONGBOX) {
        const int box = sbox_sel(), p = song_at(&pats.song, row, ui.song_bar, &from, &to);
        ui.fn_live = FL_NONE;
        if (!box && p < 0) {                     /* an empty bar: the track's chosen pattern (one click, one block) */
            const int want = row == SONG_MOD ? (pats.song.mod ? pats.song.mod - 1 : 0) % NPATT
                                             : pats.song.cur[row] % NPATT;
            undo.valid = 0;
            undo_arr();
            song_place(&pats.song, row, ui.song_bar, row_bars(row, want), want);
            mark_dirty();
            ui.fn_mute = 1;
            ui.fn_t = plat_ms();
            return;
        }
        if (!box && sbox_in()) {
            say_no("NO WHOLE PATTERN", "in the box");
            return;
        }
        srun_c0 = box ? ui.box_c0 : (uint8_t)from;
        srun_c1 = box ? ui.box_c1 : (uint8_t)(to - 1);
        srun_lo = box ? ui.box_lo : (uint8_t)row;
        srun_hi = box ? ui.box_hi : (uint8_t)row;
        sg_src = pats.song.grid;
        undo.valid = 0;
        undo_arr();
        ui.fn_live = FL_LEN;
        ui.fn_trk = SONGBOX;
        ui.fn_box = (uint8_t)box;
        ui.fn_c0 = ui.box_c0;
        ui.fn_d = 0;
    }
    for (; e; e -= dir)
        slen_click(dir);
}
/* the pattern editor opened from the song: the pattern of the block at the cursor, the playhead at the cursor's
 * place in it. No block there: the editor as it was */
static void roll_from_song(void)
{
    static const uint8_t HALVES[NTS] = {1, 2, 4, 6, 8, 10, 12, 16, 32};   /* a step in half sixteenths */
    const int t = sel_trk();
    int from, to, p;
    if (t >= NTRK || mod_sel() || (p = song_at(&pats.song, t, ui.song_bar, &from, &to)) < 0)
        return;
    pattern_pick(t, p);
    const tpat_t *tp = &pats.pat[t][p];
    ui.roll_pos = (uint8_t)(((ui.song_bar - from) * 32 / HALVES[tp->scale < NTS ? tp->scale : TS_1]) % tp_len(tp));
    ui.bar = ui.bar_want = (uint8_t)(ui.roll_pos / 16);
    ui.bar_cut = 0xFF;
}
/* SELECT on SEQ's editors (the piano roll, Lanes): T1-T8 and MD after them, stopping at each end */
static void editor_track(int e)
{
    const int cur = mod_sel() ? NTRK : sel_trk() < NTRK ? sel_trk() : ui.last_inst;
    const int t = clampi(cur + e, 0, NTRK);
    if (t == cur)
        return;
    ui.song_mod = t == NTRK;                     /* (the song's cursor goes along) */
    if (t == NTRK) {
        track_select(AUX_MOD);
        mod_from_song();
    } else
        track_select(t);
}
/* the piano roll on another track than it was last (stopped): that track's block's pattern at the song's cursor, the
 * cursor's step kept */
static void roll_track_in(void)
{
    const int t = sel_trk();
    int from, to, p = song_at(&pats.song, t, ui.song_bar, &from, &to);
    if (p >= 0)
        pattern_pick(t, p);
    ui.bar = ui.bar_want = (uint8_t)(ui.roll_pos / 16);
    ui.bar_cut = 0xFF;
}
/* KNOB 4 on Lanes: its lanes, stopping at each end */
static void lane_step(int e)
{
    uint8_t ix[NMODL];
    const int d = e > 0 ? 1 : -1, nl = mod_lanes_now(ix), at = ui.mod_lane < nl ? ui.mod_lane : nl - 1;
    if (!nl || at + d < 0 || at + d >= nl)
        return;
    ui.mod_lane = (uint8_t)(at + d);
}
static void steps_knob(int k, int32_t e)
{
    int trk = sel_trk();
    tpat_t *tp = tpat(trk);
    if (!is_seqt(trk))
        return;
    if (k == 0) {
        pattern_pick(trk, cued_pat(trk) + (int)e);
        if (playing() && roll_page() && seq.pcue[trk] < NPATT) {   /* (the knob is out of sight once SEQ is let go) */
            char t[4];
            num_s((uint32_t)seq.pcue[trk] + 1u, s_cat(t, "P"));
            say("NEXT", t);
        }
        return;
    }
    undo_keep();
    if (k == 1) {
        tp_len_set(tp, len_turn(tp_len(tp), e));
        if (ui.bar * 16 >= tp_len(tp))
            ui.bar = (uint8_t)((tp_len(tp) - 1) / 16);
    } else if (k == (roll_page() ? 3 : 2))
        tp->scale = (uint8_t)clampi(tp->scale + e, 0, NTS - 1);
    mark_dirty();
}
static void bar_knob(int k, int32_t e)
{
    int trk = sel_trk();
    tpat_t *tp = tpat(trk);
    if (!is_seqt(trk))
        return;
    undo_keep();
    if (k == 0)
        tp->quant = (uint8_t)clampi(tp->quant + e, 0, 100);
    else if (k == 1)
        tp->nlen = (uint8_t)clampi(tp->nlen + e, 0, 100);
    else if (k == 3)
        tp->shape = (uint8_t)clampi(tp->shape + e, 0, 100);
    mark_dirty();
}
static void glfo_knob(int k, int32_t e)          /* the shared LFO's knobs (synth.h: AUX_GLFO's LFO slots) */
{
    static const uint8_t P[4] = {TP_LTYPE, TP_LSPEED, TP_LAMT, TP_LDEST};
    static const uint8_t HI[4] = {NGS, 127, 127, NGD - 1};
    const uint8_t *g = proj.trk[AUX_GLFO].par;
    int d = k == 1 || k == 2 ? (int)e : (e > 0 ? 1 : -1);   /* (e: knob() accelerated it) */
    if (k < 0 || k > 3)
        return;
    set_tp(AUX_GLFO, P[k], clampi(g[P[k]] + d, 0, HI[k]));
}
/* a master value set by hand: its undo step, the engine, its CC (fx.h MS_*) */
static void master_to(int m, int v)
{
    if (v == proj.master[m])
        return;                                  /* (a knob past its end: no undo step, no CC) */
    undo_master();
    proj.master[m] = (uint8_t)v;
    engine_master(m, v);
    cc_out_master(m);
    mark_dirty();
}
/* the centre catch (the master filters, a pan, a pitch about its middle): a knob turned through its centre c (or onto
 * it) stops there, off, and holds for the next CATCH_N detents within CATCH_MS of each other (a sweep through the
 * middle rests at off; a value set from MIDI lands as sent). A turn that lands well past the middle, more than
 * CATCH_FAR, goes there (a big turn meant for the other side; one that only starts at the centre is never held unless
 * it landed there). v the value, nv the turn's */
#define CATCH_N 2
#define CATCH_MS 400u
#define CATCH_FAR 16
static uint32_t cat_t;
static int centre_catch(int k, int v, int nv, int c)
{
    const uint32_t now = plat_ms();
    if (ui.cat_k != k + 1 || now - cat_t > CATCH_MS)
        ui.cat_k = 0;                            /* (another knob, or a pause: let go) */
    cat_t = now;
    if (v == c && ui.cat_k && ui.cat_n) {        /* (held: a detent spent) */
        ui.cat_n--;
        return c;
    }
    if (v != c && (nv - c) * (v - c) <= 0 && nv - c <= CATCH_FAR && c - nv <= CATCH_FAR) {   /* (through or onto
                                                  * the centre, not far past: there) */
        ui.cat_k = (uint8_t)(k + 1);
        ui.cat_n = CATCH_N;
        return c;
    }
    ui.cat_k = 0;
    return nv;
}
/* a track's parameter that is centred (a pan, a pitch about its middle: its default 64, bipolar): the catch's */
static int tp_centred(int trk, int p)
{
    const tp_info_t *in = tp_info_par(p, proj.trk[trk].par);
    return in && in->def == 64 && in->lo < 64 && in->hi > 64 &&
           (in->kind == PK_BIP || in->kind == PK_BIPST || in->kind == PK_CENT);
}
static void master_knob(int k, int32_t e)
{
    int m = mst_m(ui.page, k), v = clampi(proj.master[m] + e, 0, master_max(m));
    if (ui.page == P_MFILT && mfilt_k(m) >= 0)   /* (the three filters: off in the middle) */
        v = centre_catch(k, proj.master[m], v, MS_FILT_OFF);
    master_to(m, v);
}
/* a slot page's value j (synth.h SL_*) set: the track's, or the master's (pages.c MS_SLOT) */
static void slot_put(int pg, int j, int v)
{
    int trk, q = slot_page(pg, &trk);
    if (trk < 0)
        master_to(MS_SLOT[j], v);
    else
        set_tp(trk, TP_SLOT[q][j], v);
}
/* the reverb's knobs and damp at its type's defaults (the plate's, the SPU modes', lush's and shimmer's) */
static void rv_defaults(int pg, int md)
{
    static const uint8_t RVD[3][4] = {{100, 40, 44, 72}, {127, 64, 64, 0}, {64, 64, 56, 48}};
    static const uint8_t J[4] = {SL_K1, SL_K2, SL_K3, SL_X2};
    const uint8_t *d = RVD[md == RV_PLATE ? 0 : rv_lush(md) ? 2 : 1];
    for (int i = 0; i < 4; i++)
        slot_put(pg, J[i], d[i]);
}
/* another effect in a slot (its list: ef; PRESETS: d, the next of the catalog that finds its memory there, slot_fits;
 * off needs none; the catalog's first and last stop it, no wrapping round): its knobs and extras at the effect's
 * defaults, its mix kept (a track's or the master's at 0: at its default, so it is heard) */
static void slot_effect(int pg, int ef, int d)
{
    uint8_t mp[NTP];
    int trk, q;
    const uint8_t *par = slot_vals(pg, mp, &trk, &q);
    const uint8_t was = cc_hand;
    if (d) {
        for (ef = par[TP_SLOT[q][SL_EF]] + d; ef >= 0 && ef < NEF && !slot_fits(pg, ef, EFX[ef].xdef[0]); ef += d)
            ;
        if (ef < 0 || ef >= NEF)                 /* (past the first or the last: it stays) */
            return;
    }
    if (ef == par[TP_SLOT[q][SL_EF]])            /* (the one in use: as it is) */
        return;
    cc_hand = 1;                                 /* (by hand: their CCs out, as a knob's) */
    slot_put(pg, SL_EF, ef);
    for (int j = 0; j < 3; j++)
        slot_put(pg, SL_K1 + j, EFX[ef].def[j]);
    for (int j = 0; j < 4; j++)
        slot_put(pg, SL_X1 + j, EFX[ef].xdef[j]);
    /* (the reverb: lush S at its defaults, the catalog's: the user's choice 2026-11-27) */
    if (trk < 0)
        par = slot_vals(pg, mp, &trk, &q);
    if (!par[TP_SLOT[q][SL_MIX]] && ef && (trk < 0 || !is_fx(trk)))
        slot_put(pg, SL_MIX, q ? 127 : 100);
    cc_hand = was;
    say("EFFECT", EFX[ef].name);
}
/* a slot page's value j turned by e: in its range; a list's (juno's mode, the reverb's type), a synced rate's and the
 * delay's time (a division of the tempo, 13 d + 6: fx.h) a step a click; the reverb's type at its defaults */
/* a delay's time turned up past what it can play: said (the user's wording: capped, and what to do). Memory: no run
 * for its time even with its own blocks counted free (engine_fits: else it grows at the next block); the tempo: too
 * slow for the longest line */
static void dl_cap_say(int trk, int q, int time, int fine)
{
    const int send = trk < 0 ? 2 : trk >= NTRK ? 1 : 0;
    const float bpm = seq_tempo(&seq);
    const int need = efx_delay_blocks(time, fine, bpm, 0, send);
    const int32_t len = engine_fits(trk, q, need) ? 0 : engine_delay_len(trk, q);
    const int h = fx_delay_halves(time, fine, bpm, len), ht = fx_delay_halves(time, fine, bpm, 0);
    char t[24];
    if (!h)
        return;
    dl_name(s_cat(t, "CAPPED AT "), fx_delay_div(time), h);
    say_no(t, h > ht ? "REMOVE AN EFFECT" : "LOWER THE TEMPO");
}
static void slot_turn(int pg, int j, int32_t e)
{
    uint8_t mp[NTP];
    int trk, q, v, n, d = e > 0 ? 1 : -1;
    const uint8_t *par = slot_vals(pg, mp, &trk, &q);
    const int p = TP_SLOT[q][j], ef = par[TP_SLOT[q][SL_EF]];
    const tp_info_t *in = tp_info_par(trk >= 0 && is_fx(trk) && j == SL_MIX ? TP_LEVEL : p, par);   /* (a send's
                                                  * return: a level) */
    v = par[p];
    if (in->name[0] == '-')                      /* (no such knob) */
        return;
    if (j == SL_K1 && ef == EF_DELAY) {
        n = fx_delay_at(fx_delay_div(v) + d);
    } else
        n = in->hi < 16 || (in->kind == PK_HZ_SYNC && (v < 8 || v + e < 8)) ? v + d : v + (int)e;
    n = clampi(n, in->lo, in->hi);
    if (j == SL_X1 && ef == EF_REVERB) {         /* the types in their row's order (RV_ORDER: lush S first, the plate
                                                  * last), not their numbers' */
        int at = 0;
        while (at < NRV && RV_ORDER[at] != v)
            at++;
        n = at + d < 0 || at + d >= NRV ? v : RV_ORDER[at + d];
    }
    {   /* a reverb type with no memory there: passed, and said (the user could not find lush: the delays held the
         * memory, and the row stepped past it without a word) */
        int passed = -1, at = 0;
        while (j == SL_X1 && ef == EF_REVERB && at < NRV && RV_ORDER[at] != n)
            at++;
        while (j == SL_X1 && ef == EF_REVERB && n != v && !slot_fits(pg, EF_REVERB, n)) {
            if (passed < 0)
                passed = n;
            if ((at += d) < 0 || at >= NRV || (n = RV_ORDER[at]) < 0) {
                say_no("NO MEMORY", RV_NAME[passed]);   /* (nothing further fits: the first one passed) */
                return;
            }
        }
        if (passed >= 0)
            say_no("NO MEMORY", RV_NAME[passed]);
    }
    if (n == v)
        return;
    slot_put(pg, j, n);
    if (j == SL_K1 && ef == EF_DELAY && n > v)
        dl_cap_say(trk, q, n, par[TP_SLOT[q][SL_X1]]);
    if (j == SL_X1 && ef == EF_REVERB)
        rv_defaults(pg, n);
    else if (seq.rec && playing() && trk == sel_trk() && !is_aux(trk))   /* (recorded as it turns) */
        seq_rec_knob(&seq, trk, p, n);
}
static void setup_knob(int k, int32_t e)        /* SETUP: KNOB 3 STOP (all notes off), KNOB 4 the tempo */
{
    if (k == 2) {
        engine_panic();
        say("ALL NOTES OFF", 0);
    } else if (k == 3)
        set_tempo_x10((int)proj.tempo_x10 + e * 10);
}
static void debug_knob(int k, int32_t e)         /* Debug: KNOB 1 the cores */
{
    if (k)
        return;
    proj.one_core = (uint8_t)(e > 0);
    plat_cpu2_set(!proj.one_core);
    mark_dirty();
}
static void aux_knob(int trk, int k, int32_t e)
{
    const uint8_t *par = proj.trk[trk].par;
    int p = tp_page_param(ui.page, k, trk), hi = 127;
    if (p < 0)
        return;
    set_tp(trk, p, clampi(par[p] + e, 0, hi));
}
/* ---------------------------------------------------------- the MOD track --- */
static void mod_edited(void)                     /* a lane's values or kind, the pattern's length or scale changed */
{
    seq.mod_edit = 1;                            /* (the engine plans the lanes again from where they are) */
    mark_dirty();
}
static void mod_set_shape(int l, int sh)         /* lane l (a pool index): its shape (LS_*) */
{
    static const char *const SAY[NLS] = {"STEP", "LINEAR", "EASE IN", "EASE OUT", "SMOOTH"};
    char t[24];
    if (sh < 0 || sh >= NLS || lane_shape(&pats.lane[l]) == sh)
        return;
    pats.lane[l].pat = (uint8_t)((pats.lane[l].pat & ~(LANE_GLIDE | LANE_SHAPE)) | lane_shape_bits(sh));
    mod_tgt_name(lane_mod_tgt(&pats.lane[l]), pats.lane[l].param, t);
    say(SAY[sh], t);
    mod_edited();
}
/* a lane's target set by hand (KNOB 4 on its page): the knob's own value (its CC, its undo), the MOD lane letting go
 * until its next value (the engine's seq_mod_hand); REC held while playing: written on the step playing */
static void take_orig(int tg, int p);
static void take_set(int tg, int p, int v);
/* a VALUE knob turned by e on a lane's step (*val; own: the knob's value). Past the lowest it is taken off ("-",
 * the dot gone); up again from there puts the lowest back (an overshoot), up from a step never set starts at the
 * knob's own. 1: changed */
static int value_turn(uint8_t *val, int lane, int st, int own, int tg, int p, int e)
{
    const uint16_t key = (uint16_t)((lane + 1) << 8 | st);
    const int lo = mod_lo(tg, p), hi = mod_hi(tg, p);
    int mid;
    const int s = val_step(tg, p, &mid);
    if (*val == LOCK_NONE) {
        if (e < 0)
            return 0;
        *val = (uint8_t)(ui.val_gone == key ? lo : val_snap(own, e, s, mid, lo, hi));
    } else if (e < 0 && *val <= lo) {
        *val = LOCK_NONE;
        ui.val_gone = key;
        return 1;
    } else
        *val = (uint8_t)val_snap(*val, e, s, mid, lo, hi);
    ui.val_gone = 0;
    return 1;
}
static void lane_step(int e);
static void cursor_move(int d, int bars);
static void mod_knob(int k, int32_t e)
{
    const int l = mod_lane_now(), pt = mod_pat_now(), d = e > 0 ? 1 : -1;
    modpat_t *mp = &pats.mod[pt];
    if (ui.btn >> B_SEQ & 1u) {                  /* SEQ held: the MOD pattern edited (never the song), its length */
        ui.btn_used |= 1u << B_SEQ;
        if (k == 0) {
            const int m = clampi(pt + d, 0, NPATT - 1);
            if (m == pt)
                return;
            pats.song.mod = (uint8_t)(m + 1);
            ui.mod_lane = 0;
            ui.bar = ui.lane_col = 0;
        } else if (k == 1) {
            md_len_set(mp, len_turn(md_len(mp), e));
            seq.mod_edit = 1;
        } else
            return;
        mark_dirty();
        return;
    }
    if (k == 0 || k == 3)                        /* (KNOB 1 the lane, KNOB 4 the value) */
        k = 3 - k;
    if (k == 2) {                                /* the zoom: 1 bar, 2, all */
        ui.lane_zoom = (uint8_t)clampi(ui.lane_zoom + d, 0, 2);
        return;
    }
    if (k == 1)                                  /* (KNOB 2: none) */
        return;
    if (l < 0) {
        say_no("NO LANE", "hold SEQ, turn a knob");
        return;
    }
    if (k == 3) {
        lane_step(d);
        return;
    }
    {                                            /* the value at the cursor; REC while playing: the target's own knob,
                                                  * its moves written into the lane */
        const lane_t *L = &pats.lane[l];
        const int tg = lane_mod_tgt(L), p = L->param;
        int n, mid;
        if (!ui.take) {                          /* (setting a value, not playing the parameter) */
            if (ms_in()) {
                ms_value((int)e);
                return;
            }
            const int st = lane_at();
            if (e < 0 && mod_val_at(pats.lane, l, st) == LOCK_NONE)
                return;                          /* ("-" is the bottom) */
            undo_mod(l);
            const int j = mod_lane_pgw(pats.lane, l, st);
            if (j < 0) {
                say_no("NO LANE LEFT", "clear locks first");
                return;
            }
            if (!value_turn(&pats.lane[j].val[LV(st)], j, st, mod_val(tg, p), tg, p, (int)e))
                return;
            cursor_move(0, 0);                     /* (playing: the view stays with the cursor) */
            mod_edited();
            return;
        }
        take_orig(tg, p);                        /* (a take: the knob itself, written as it turns) */
        n = seq_mod_value(&seq, tg, p);          /* (from the value playing: the knob takes over from there) */
        const int s = val_step(tg, p, &mid);
        n = val_snap(n >= 0 ? n : mod_val(tg, p), (int)e, s, mid, mod_lo(tg, p), mod_hi(tg, p));
        if (tg == MODT_MST)
            master_to(p, n);
        else
            set_tp(tg, p, n);
        take_set(tg, p, mod_val(tg, p));
    }
}
static void cursor_move(int d, int bars)           /* ALGORITHM: the cursor a step (round), SEQ held: a bar (stopping) */
{
    const int len = mod_len_now(), at = lane_at();
    const int n = bars ? clampi(at + d * 16, 0, len - 1) : ((at + d) % len + len) % len;
    ui.bar = ui.bar_want = (uint8_t)(n / 16);
    ui.bar_cut = 0xFF;
    ui.lane_col = (uint8_t)(n % 16);
    ui.lane_free = 1;
}
static int lane_trk(void)                         /* the keys on Lanes: the lane's track (the master's, FX's: the last) */
{
    const int l = mod_lane_now(), tg = l >= 0 ? lane_mod_tgt(&pats.lane[l]) : -1;
    return tg >= 0 && tg < NTRK ? tg : inst_trk();
}
static void mod_select_lane(int l)               /* lane l (a pool index) the one picked */
{
    uint8_t ix[NMODL];
    const int n = mod_lanes_now(ix);
    for (int i = 0; i < n; i++)
        if (ix[i] == l)
            ui.mod_lane = (uint8_t)i;
}
/* a lane on the pattern edited for target (tg, p): SEQ held and a knob turned (seq_learn); 1 = added */
static int mod_add(int tg, int p)
{
    const int l = mod_lane_add(pats.lane, mod_pat_now(), tg, p, LS_SMOOTH);   /* (a new lane: smooth) */
    char t[24];
    if (l == -2) {
        say_no("EIGHT LANES", "the limit");
        return 0;
    }
    if (l < 0) {
        say_no("LANES FULL", "96 at most");
        return 0;
    }
    mod_select_lane(l);
    mod_tgt_name(tg, p, t);
    say("LANE ADDED", t);
    mark_dirty();
    return 1;
}
/* SEL held, a knob turned: that knob's automation (its motion and locks) cleared, from the pattern, or from the steps
 * held (the lock editor's knob) */
static void knob_clear(int k)
{
    int trk = sel_trk(), pt, p, ln, n = 0;
    if (!is_seqt(trk))
        return;
    pt = cur_pat(trk);
    p = ui.held && ui.lockpg ? tp_page_param(ui.lockpg - 1, k, trk) : tp_page_param(ui.page, k, trk);
    if (p < 0)
        return;
    ln = lane_find(pats.lane, trk, pt, p, step_shown(0));
    for (int q = 0; q < NQUART && ln < 0 && !ui.held; q++)
        ln = lane_find(pats.lane, trk, pt, p, q * PAGE_STEPS);   /* (none held: the lane on any page) */
    if (ln < 0) {
        say_no("NO AUTOMATION", tp_info_par(p, proj.trk[trk].par)->name);
        return;
    }
    undo_keep();
    if (ui.held) {
        for (int i = 0; i < 16; i++)
            if (ui.held >> i & 1u) {
                n += pats.lane[ln].val[LV(step_shown(i))] != LOCK_NONE;
                pats.lane[ln].val[LV(step_shown(i))] = LOCK_NONE;
            }
        ui.held_used = 1;
    } else {
        for (int q = 0; q < NQUART; q++)          /* (its lane on every page) */
            if ((ln = lane_find(pats.lane, trk, pt, p, q * PAGE_STEPS)) >= 0)
                lane_clear(pats.lane, ln);
        n = 1;
    }
    mark_dirty();
    say(n ? "CLEARED" : "NOTHING TO CLEAR", tp_info_par(p, proj.trk[trk].par)->name);
}
/* a track's parameter turned by e: its value then (the centre catch on a centred one) */
static int tp_turn(int trk, int p, int k, int32_t e)
{
    const int v = proj.trk[trk].par[p], nv = v + (int)e;
    return tp_centred(trk, p) ? centre_catch(k, v, nv, 64) : nv;
}
/* KNOB 4 on Steps: MOD off, then each knob the pattern has a lane for */
static void mm_resound(void)
{
    const int trk = sel_trk(), q = ui.mm_par - 1, snd = ui.dsound % NDRUM;
    const int same = tp_is_dkey(q) ? TP_DRUM(snd, (q - TP_DRUM0) % DP_N) : TP_DRUMX(snd, (q - TP_DRUMX0) % DPX_N);
    uint16_t pl[NPKN];
    const int n = pat_knobs(trk, cur_pat(trk), pl);
    char was[24], t[24];
    par_name(trk, q, was);
    ui.mm_par = MM_VEL;
    for (int i = 0; i < n; i++) {                /* (two knobs of one name, "decay": the one in the same place) */
        if (!tp_is_dkey(pl[i]) && !tp_is_dknob2(pl[i]))
            continue;
        par_name(trk, pl[i], t);
        if (s_eq(t, was) && (ui.mm_par == MM_VEL || pl[i] == same))
            ui.mm_par = (uint16_t)(pl[i] + 1);
    }
}
static void mm_turn(int d)
{
    const int trk = sel_trk(), pt = cur_pat(trk);
    uint16_t pl[NPKN];
    const int n = pat_knobs(trk, pt, pl);
    int i = -1;                                      /* (-1 off, 0 velocity, 1.. the knobs) */
    if (mm_on() && ui.mm_par == MM_VEL)
        i = 0;
    for (int j = 0; mm_on() && j < n; j++)
        if (pl[j] + 1 == ui.mm_par)
            i = j + 1;
    i = clampi(i + d, -1, n);
    ui.mm_par = (uint16_t)(i < 0 ? 0 : i == 0 ? MM_VEL : pl[i - 1] + 1);
    ui.mm_trk = (uint8_t)trk;
    ui.mm_pat = (uint8_t)pt;
}
/* mod mode: k 0 the value at the cursor, or the selection's with the cursor in it (KNOB 4), 1 the pattern's SHAPE
 * (KNOB 2) */
static void mm_knob(int k, int32_t e)
{
    const int trk = sel_trk(), pt = cur_pat(trk), p = ui.mm_par - 1, st = roll_at(trk);
    tpat_t *tp = tpat(trk);
    if (ui.mm_par == MM_VEL) {
        if (k != 0)
            return;
        if (ms_in()) {
            ms_value((int)e);
            return;
        }
        const int v = ms_get(st);
        if (v == LOCK_NONE)
            return;                              /* (no note here) */
        const int to = val_snap(v, (int)e, VEL_STEP, 0, 1, 127);
        if (to == v)
            return;
        undo_keep();
        ms_set(st, to);
        roll_move(0);
        mark_dirty();
        return;
    }
    int ln = lane_find(pats.lane, trk, pt, p, st);
    if (k == 0 && ms_in()) {
        ms_value((int)e);
        return;
    } else if (k == 0) {
        if (e < 0 && (ln < 0 || pats.lane[ln].val[LV(st)] == LOCK_NONE))
            return;                              /* ("-" is the bottom) */
        undo_keep();
        if (ln < 0)
            ln = lane_alloc(pats.lane, trk, pt, p, st);
        if (ln < 0) {
            say_no("NO LANE LEFT", "clear locks first");
            return;
        }
        value_turn(&pats.lane[ln].val[LV(st)], ln, st, proj.trk[trk].par[p], trk, p, (int)e);
    } else if (k == 1) {
        undo_keep();
        tp->shape = (uint8_t)clampi(tp->shape + e, 0, 100);
    } else
        return;
    roll_move(0);                                /* (playing: the view stays with the cursor) */
    mark_dirty();
}
/* SEND1 and SEND2: what goes into the effect (its high-pass, low-pass, FX1's feed into FX2) */
static void send_knob(int k, int32_t e)
{
    static const uint8_t Q[3] = {TP_FENV, TP_CUT, TP_SEND2};
    const int ft = page_trk(ui.page);
    if (k > 2 || (k == 2 && ft != AUX_FX1))
        return;
    set_tp(ft, Q[k], proj.trk[ft].par[Q[k]] + (int)e);
}
/* GLO held: a page's second knob (pages.c glo_knobs) */
static void glo_turn(int k, int32_t e)
{
    static const uint8_t M[4] = {MS_PUMP_BY, MS_PUMP_REL, MS_PUMP_ACC, MS_LEVEL};
    if (ui.page != P_MASTER3) {                  /* an effect's extra k */
        if (glo_extra(k) >= 0)
            slot_turn(ui.page, SL_X1 + k, e);
        return;
    }
    const int m = M[k], v = clampi(proj.master[m] + (m == MS_PUMP_REL || m == MS_LEVEL ? (int)e : e > 0 ? 1 : -1), 0,
                                   master_max(m));
    if (v == proj.master[m])
        return;
    undo_master();
    proj.master[m] = (uint8_t)v;
    engine_master(m, v);
    cc_out_master(m);
    mark_dirty();
}
static void knob_do(int k, int32_t e)
{
    int trk = sel_trk(), p;
    if (glo_held()) {                            /* GLO held: the page's second knobs */
        touch(k);
        glo_turn(k, accel(EN_K1 + k, e));
        return;
    }
    if (k >= 2 && ui.page == P_SONG && !lst.open && !ui.ask && !rec_settings() &&
        !(ui.btn & (1u << B_SEQ | 1u << B_SEL))) {   /* the song: BLOCKS (KNOB 3), FUNC (KNOB 4) */
        touch(k);
        if (k == 2)
            ui.sfn = (uint8_t)clampi(ui.sfn + (e > 0 ? 1 : -1), 0, NSF - 1);
        else if (!home_held())                   /* (HOME held: a drag has the blocks) */
            sfunc_turn((int)e);
        return;
    }
    if (k && roll_page() && ui.page == P_STEPS && !mm_on() && !lst.open && !ui.ask && !ui.lockpg && !ui.held &&
        !rec_settings() && !(ui.btn & (1u << B_SEQ | 1u << B_SEL))) {   /* the roll: NOTES (KNOB 3), FUNC (KNOB 4) */
        touch(k);
        if (k == 1)
            chance_turn((int)e);
        else if (k == 2)
            ui.fn = (uint8_t)clampi(ui.fn + (e > 0 ? 1 : -1), 0, NFN - 1);
        else if (k == 3 && !home_held() && !ui.roll_keys)   /* (HOME held: a drag has the notes) */
            func_turn((int)e);
        return;
    }
    const int32_t raw = e;                       /* (VALUE: a click a step, never faster) */
    e = accel(EN_K1 + k, e);
    touch(k);
    if (k == 3 && home_held() && !lst.open && !ui.ask && (ui.page == P_MOD || mm_on())) {   /* HOME + VALUE: gone */
        mm_delete();
        return;
    }
    if ((ui.btn >> B_SEL & 1u) && !lst.open && !ui.ask) {   /* SEL held: the knob's automation cleared (not Lanes or
                                                             * mod mode: there HOME + VALUE) */
        if (ui.page != P_MOD && !mm_on())
            knob_clear(k);
        return;
    }
    if (rec_settings()) {
        rec_knob(k, e);
        return;
    }
    if (ui.lockpg) {
        lock_knob(k, e);
        return;
    }
    if (steps_page(ui.page) && ui.held) {
        step_knob(k, e);
        return;
    }
    if ((ui.btn >> B_SEQ & 1u) && (steps_page(ui.page) || ui.page == P_SONG)) {   /* SEQ held: PATTERN, LENGTH (the
                                                                                  * song: BARS), START, LOOP */
        if (ui.page == P_SONG || (ui.page == P_STEPS && roll_page())) {
            ui.btn_used |= 1u << B_SEQ;          /* (letting go turns no page) */
            if (k == 2) {
                start_turn(ui.page == P_SONG, e > 0 ? 1 : -1);
                mark_dirty();
            } else if (k == 3)
                loop_turn(e > 0 ? 1 : -1);
            else if (ui.page == P_SONG)
                song_knob(k, e);
            else
                steps_knob(k, e);
        }
        return;
    }
    if (ui.page == P_STEPS && roll_page()) {     /* the piano roll (P_BAR: the SEL list's rows, below): 1 MOD, 2 MOVE;
                                                  * mod mode: 2 SHAPE, 4 the value */
        if (lst.open) {                          /* (a SEL list's row: PATTERN, LENGTH) */
            if (k < 2)
                steps_knob(k, e);
        } else if (k == 0)
            mm_turn(e > 0 ? 1 : -1);
        else if (mm_on()) {
            if (k != 2)
                mm_knob(k == 3 ? 0 : k, k == 3 ? raw : e);
        }
        return;
    }
    if (ui.page == P_MOD) {
        mod_knob(k, k == 3 ? raw : e);
        return;
    }
    if (sl_page()) {
        sl_knob(k, e);
        return;
    }
    if (slot_pg(ui.page) >= 0 || (ui.page == P_ENGINE && is_fx(trk))) {   /* a slot's knobs: its three, its mix */
        slot_turn(slot_pg(ui.page) >= 0 ? ui.page : fx_pg(trk), k == 3 ? SL_MIX : SL_K1 + k, e);
        return;
    }
    switch (ui.page) {
    case P_ARRANGE:
        return;
    case P_SONG:                                 /* 1 MOD (the cursor on MOD's row, or back); 3, 4: above */
        if (k == 0 && !song_busy())
            song_area(e > 0 ? 1 : -1);
        return;
    case P_STEPS: steps_knob(k, e); return;
    case P_BAR: bar_knob(k, e); return;
    case P_MASTER: case P_MFILT: case P_MASTER3: master_knob(k, e); return;
    case P_SETUP: setup_knob(k, e); return;
    case P_STATUS: debug_knob(k, e); return;
    case P_GLFO: glfo_knob(k, e); return;
    case P_SEND1: case P_SEND2: send_knob(k, e); return;
    default: break;
    }
    if (ui.page == P_SENDS) {
        trk = inst_trk();
        p = tp_page_param(P_SENDS, k, trk);
        if (p < 0)
            return;
        set_tp(trk, p, tp_turn(trk, p, k, e));
        if (seq.rec && playing() && trk == sel_trk())
            seq_rec_knob(&seq, trk, p, proj.trk[trk].par[p]);
        return;
    }
    if (is_aux(trk) && ui.page != P_MIX) {
        aux_knob(trk, k, e);
        return;
    }
    if (ui.page == P_PLAY2 && k == 0 && grp_knob(trk)) {   /* GROUP: drums or melodic (trk_drums) */
        const int d = e > 0;
        if (d != trk_drums(trk)) {
            proj.trk[trk].rsv[3] = (uint8_t)((proj.trk[trk].rsv[3] & ~(3u << GRP_SHIFT)) | (d ? 1u : 2u) << GRP_SHIFT);
            say("GROUP", d ? "drums" : "melodic");
            mark_dirty();
        }
        return;
    }
    if (ui.page == P_PLAYERS3 && k == 1 && pl_type(trk) == PL_ARP) {   /* the arp's KEYS: notes or chords */
        if ((e > 0) != arp_chords(trk)) {
            proj.trk[trk].rsv[3] ^= ARP_CHORDS;
            say("KEYS", e > 0 ? "chords" : "notes");
            mark_dirty();
        }
        return;
    }
    p = tp_page_param(ui.page, k, trk);
    if (p < 0)
        return;
    set_tp(trk, p, tp_turn(trk, p, k, e));
    if (seq.rec && playing() && !is_aux(trk))
        seq_rec_knob(&seq, trk, p, proj.trk[trk].par[p]);
}
#define LEARN_MSG "TURN KNOB TO LEARN"
/* what knob k on this page controls, as a lane's target: 1 it can have one (knob_reset's own lookup) */
static int learn_target(int k, int *tg, int *p)
{
    const int pg = ui.page;
    int trk = sel_trk();
    if (sl_page())
        return 0;
    if (slot_pg(pg) >= 0 || (pg == P_ENGINE && is_fx(trk))) {
        uint8_t mp[NTP];
        int st, q;
        const int sp = slot_pg(pg) >= 0 ? pg : fx_pg(trk), j = k == 3 ? SL_MIX : SL_K1 + k;
        const uint8_t *par = slot_vals(sp, mp, &st, &q);
        if (j != SL_MIX && tp_info_par(TP_SLOT[q][j], par)->name[0] == '-')
            return 0;
        *tg = st < 0 ? MODT_MST : st;
        *p = st < 0 ? MS_SLOT[j] : TP_SLOT[q][j];
    } else if (pg == P_MASTER || pg == P_MFILT || pg == P_MASTER3) {
        *tg = MODT_MST;
        *p = mst_m(pg, k);
    } else if (pg == P_SENDS || (pg >= P_ENGINE && pg <= P_MIX && (!is_aux(trk) || pg == P_MIX))) {
        if (pg == P_SENDS)
            trk = inst_trk();
        *tg = trk;
        *p = tp_page_param(pg, k, trk);
    } else
        return 0;
    return *p >= 0 && mod_target_ok(*tg, *p);
}
static int learn_page(void)                       /* a sound page with a knob a lane can take */
{
    int tg, p;
    if (lst.open || ui.ask || home_held() || ui.page == P_SONG || ui.page == P_ARRANGE || ui.page == P_MOD ||
        steps_page(ui.page))
        return 0;
    for (int k = 0; k < 4; k++)
        if (learn_target(k, &tg, &p))
            return 1;
    return 0;
}
/* SEQ held, a knob turned: a lane for it, its value left as it is. On the song's MOD row (or the master's and FX's
 * knobs): a MOD lane, in the pattern of the block at the song's cursor (none: the one Lanes edits); else a lane of the
 * track's pattern, for Steps' MOD */
static void seq_learn(int k)
{
    int tg, p, l = -1;
    char nm[28], where[24];
    ui.btn_used |= 1u << B_SEQ;
    if (!learn_target(k, &tg, &p)) {
        say_no("NOT THAT KNOB", "no lane for it");
        return;
    }
    mod_tgt_name(tg, p, nm);
    if (ui.song_mod || tg >= NTRK) {
        int from, to, pt = song_at(&pats.song, SONG_MOD, ui.song_bar, &from, &to);
        if (pt < 0)
            pt = mod_pat_now();
        if (pats.song.mod != pt + 1) {
            pats.song.mod = (uint8_t)(pt + 1);
            ui.mod_lane = 0;
        }
        l = mod_lane_find(pats.lane, pt, tg, p);
        if (l >= 0) {
            mod_select_lane(l);
            say_no("ALREADY A LANE", nm);
            return;
        }
        if (song_at(&pats.song, SONG_MOD, ui.song_bar, &from, &to) == pt)
            mod_grow(pt, to - from);
        l = mod_lane_add(pats.lane, pt, tg, p, LS_SMOOTH);
        if (l == -2)
            say_no("EIGHT LANES", "the limit");
        else if (l < 0)
            say_no("LANES FULL", "96 at most");
        else {
            mod_select_lane(l);
            num_s((uint32_t)pt + 1u, s_cat(where, "added to MD P"));
            say(nm, where);
            mark_dirty();
        }
        return;
    }
    {
        const int pt = cur_pat(tg);
        for (int q = 0; q < NQUART; q++)
            if (lane_find(pats.lane, tg, pt, p, q * PAGE_STEPS) >= 0) {
                say_no("ALREADY A LANE", nm);
                return;
            }
        undo_pat(tg, pt, UNDO_RUN_MS);
        if (lane_alloc(pats.lane, tg, pt, p, 0) < 0) {
            say_no("LANES FULL", "96 at most");
            return;
        }
        num_s((uint32_t)pt + 1u, s_cat(where, "added to P"));
        say(nm, where);
        mark_dirty();
    }
}
static void knob(int k, int32_t e)               /* a knob turned by hand: what it changes goes out as its CC */
{
    uint8_t was = cc_hand;
    int tg, p = seq.mod_own && !home_held() && !(ui.btn >> B_SEL & 1u) ? knob_target(k, &tg) : -1, v;
    int rg = -1, rp = ui.take && !home_held() && !(ui.btn >> B_SEL & 1u) ? knob_target(k, &rg) : -1;
    if (rp >= 0)
        take_orig(rg, rp);                       /* (a MOD take: before anything moves it) */
    if (p >= 0 && (v = seq_mod_value(&seq, tg, p)) >= 0) {   /* a MOD lane holds it: the knob takes over from the
                                                  * value playing (its own value, turned, what MOD gives back to) */
        if (tg == MODT_MST)
            proj.master[p % NMS] = (uint8_t)v;
        else
            proj.trk[tg % NALLTRK].par[p % NTP] = (uint8_t)v;
    }
    cc_hand = 1;
    knob_do(k, e);
    cc_hand = was;
    if (rp >= 0)
        take_set(rg, rp, mod_val(rg, rp));
}
static void kit_turn(int d);                      /* (below, with the kits) */
static void presets(int32_t e)
{
    int trk = sel_trk(), d = e > 0 ? 1 : -1;
    char t[24];
    if (lst.open) {
        list_sel();
        return;
    }
    if (sl_page()) {
        sl_step(d);
        return;
    }
    switch (ui.page) {
    case P_ARRANGE:
        break;
    case P_SONG:
        break;
    case P_STEPS: case P_BAR:
        if (roll_page() && is_drum(trk))             /* the piano roll: the track's sound (a kit track: another kit) */
            kit_turn(d);
        else if (roll_page())
            preset_step(trk, d);
        else if (is_drum(trk) && ui.held && kit_mask(pat_st(&pats, tpat(trk), step_shown(ui.held_first)))) {
            uint32_t m = kit_mask(pat_st(&pats, tpat(trk), step_shown(ui.held_first)));   /* a step held: its sounds in turn
                                                                                  * (the knobs reach the one shown) */
            int n = ui.dsound % NDRUM;
            do
                n = (n + d + NDRUM) % NDRUM;
            while (!(m >> n & 1u));
            ui.dsound = (uint8_t)n;
            ui.held_used = 1;
            say("SOUND", DL_SOUND_NAME[ui.dsound]);
        } else if (is_drum(trk)) {
            ui.dsound = (uint8_t)((ui.dsound + d + DL_NSOUND) % DL_NSOUND);
            say("SOUND", DL_SOUND_NAME[ui.dsound]);
        } else if (is_seqt(trk))
            pattern_pick(trk, cur_pat(trk) + d);
        break;
    case P_MIX:
        track_step(d);
        break;
    case P_SEND1: case P_SEND2:                  /* the effect on screen */
        slot_effect(fx_of_send(ui.page), 0, d);
        break;
    case P_FX1: case P_FX2: case P_MASTER2: case P_CHARACTER: case P_INSERT:   /* a slot's effect: the catalog in
                                                  * its groups, the next at its defaults */
        slot_effect(ui.page, 0, d);
        break;
    case P_FILTER: case P_KITF:                  /* the filter type (a kit: the key's; Kit filter: the bus on / off) */
        if (!is_aux(trk)) {
            const uint8_t *par = proj.trk[trk].par;
            int q = ftype_param(trk, ui.page), n = tp_info_par(q, par)->hi + 1;
            if (is_drum(trk) && q == TP_FTYPE) {
                set_tp(trk, TP_FTYPE, par[TP_FTYPE] == FT_DYNAMIC ? FT_LP24 : FT_DYNAMIC);
                say("KIT FILTER", par[TP_FTYPE] == FT_DYNAMIC ? "on" : "off");
                break;
            }
            set_tp(trk, q, (par[q] + d + n) % n);
            say("FILTER", tp_info_par(q, par)->names[par[q] % n]);
        }
        break;
    case P_MOD: {                                /* the lane picked: its next shape (round: step, linear, ease in,
                                                  * ease out, smooth) */
        const int l = mod_lane_now();
        if (l < 0)
            say_no("NO LANE", "hold SEQ, turn a knob");
        else
            mod_set_shape(l, (lane_shape(&pats.lane[l]) + (d < 0 ? NLS - 1 : 1)) % NLS);
        break;
    }
    default:
        if (is_fx(trk))
            slot_effect(fx_pg(trk), 0, d);
        else if (is_drum(trk) && (ui.page == P_ENGINE || ui.page == P_PLAY || ui.page == P_PLAY2 || ui.page == P_ENV ||
                                  ui.page == P_SENDS)) {
            ui.dsound = (uint8_t)((ui.dsound + d + DL_NSOUND) % DL_NSOUND);
            say("KEY", DL_SOUND_NAME[ui.dsound]);
        } else if (!is_aux(trk) && ui.page >= P_ENGINE && ui.page <= P_PLAYERS3)
            preset_step(trk, d);
        (void)t;
        break;
    }
}

/* ------------------------------------------------------------- lists --- */
static void ask(const char *q, void (*yes)(void))
{
    uint32_t i;
    for (i = 0; i < sizeof ui.ask_q - 1u && q[i]; i++)
        ui.ask_q[i] = q[i];
    ui.ask_q[i] = 0;
    ui.ask = 1;
    ui.slot_q = 0;
    ui.ask_yes = yes;
    ui.ask_no = 0;
    ui.msg_until = plat_ms();
}
static void ask_end(int yes)
{
    void (*f)(void) = ui.ask_yes, (*n)(void) = ui.ask_no;
    ui.ask = 0;
    ui.slot_q = 0;
    ui.ask_yes = 0;
    ui.ask_no = 0;
    if (yes) {
        lst.open = 0;
        if (f)
            f();
    } else if (n)
        n();
}
/* each button's list (GLO's Setup its own) opens on the row used last: the row itself, found again by what it is
 * (rows come and go: PASTE after a COPY), until the FM-1 is switched off */
static struct { const char *name; uint8_t kind, id, ok; } lst_mem[NPAGE_BTN + 1];
static const char *list_sec;                    /* the reader: the section it named last (said again on entering
                                                 * another) */
static int list_key(void)                         /* -1: not kept (a held step's list, a Bluetooth list) */
{
    if (lst.bt || (steps_page(ui.page) && ui.held && is_seqt(sel_trk())))
        return -1;
    return list_is_setup(ui.page) ? (int)NPAGE_BTN : page_group(ui.page);
}
static void list_mark(void)
{
    int k = list_key();
    if (k < 0 || !lst.n)
        return;
    lst_mem[k].name = lst.row[lst.sel].name;
    lst_mem[k].kind = lst.row[lst.sel].kind;
    lst_mem[k].id = lst.row[lst.sel].id;
    lst_mem[k].ok = 1;
}
static int list_pickable(int r) { return lst.row[r].kind != LK_NOTE && lst.row[r].kind != LK_HEAD; }
/* the engines in the picker's order, midi always last: an engine is saved by its number (a new one goes last in
 * synth.h's enum), its place in the picker is here (a new one before midi) */
static const uint8_t EG_ORDER[NENGINE] = {EG_KNIT, EG_RAYON, EG_JACQUARD, EG_BELLOWS, EG_TARTAN, EG_CANE,
                                          EG_LACE, EG_VOILE, EG_SAMPLE, EG_SLICE, EG_TULLE, EG_DRUMLINE, EG_ACID,
                                          EG_MIDI};
static int eg_step(int e, int d)
{
    int i = 0;
    while (i < NENGINE - 1 && EG_ORDER[i] != e)
        i++;
    return EG_ORDER[clampi(i + d, 0, NENGINE - 1)];
}
static void list_open(void)
{
    int a = -1, k;
    lst.open = 1;
    lst.bt = 0;
    lst.sel = lst.top = 0;
    list_sec = 0;
    ui.pick_engine = proj.trk[sel_trk()].par[TP_ENGINE] % NENGINE;
    list_build();
    if (!lst.n) {
        lst.open = 0;
        say_no("LIST", "nothing here");
        return;
    }
    k = list_key();
    if (k >= 0 && lst_mem[k].ok && lst_mem[k].id != A_EFFECT)   /* the row used last (a slot's effects: the one in use) */
        for (int r = 0; r < lst.n && a < 0; r++)
            if (lst.row[r].kind == lst_mem[k].kind && lst.row[r].id == lst_mem[k].id &&
                (lst.row[r].name == lst_mem[k].name || s_eq(lst.row[r].name, lst_mem[k].name)))
                a = r;
    for (int r = 0; r < lst.n && a < 0; r++)
        if (lst.row[r].id == A_EFFECT && lst.row[r].kind == LK_ACTION && lst.row[r].val[0] == 'i')
            a = r;
    for (int r = 0; r < lst.n && a < 0; r++)     /* or the first row (the actions first, the knobs after) */
        if (list_pickable(r))
            a = r;
    lst.sel = (uint8_t)(a < 0 ? 0 : a);
    list_scroll(1);
}
static void list_move(int d)
{
    int s = lst.sel, t, dir = d > 0 ? 1 : -1;
    list_build();
    if (!lst.n)
        return;
    t = clampi(s + d, 0, lst.n - 1);
    while (t > 0 && t < lst.n - 1 && !list_pickable(t))   /* (a section's name, a Bluetooth list's first line: never
                                                         * picked) */
        t += dir;
    if (!list_pickable(t))
        t = s < lst.n ? s : lst.n - 1;
    for (int r = 0; r < lst.n && !list_pickable(t); r++)
        if (list_pickable(r))
            t = r;
    lst.sel = (uint8_t)t;
    list_scroll(0);
    list_mark();
}
static void list_change_do(int32_t e)
{
    int d = e > 0 ? 1 : -1;
    list_build();
    if (!lst.n)
        return;
    switch (lst.row[lst.sel].kind) {
    case LK_KNOB: {
        uint8_t keep = ui.page;
        ui.page = (uint8_t)(lst.row[lst.sel].id >> 2);
        knob(lst.row[lst.sel].id & 3, e);
        ui.page = keep;
        ui.touched = -1;
        break;
    }
    case LK_PICK:
        switch (lst.row[lst.sel].id) {
        case A_ENGINE: ui.pick_engine = (uint8_t)eg_step(ui.pick_engine, d); break;
        case A_PASTE: ui.pick_paste = (uint8_t)(d > 0); break;
        case A_SL_START: ui.sl_start = (uint8_t)clampi(ui.sl_start + d, 0, 3); break;
        case A_MOD_KIND: {                       /* the lane picked: its shape, the next (right) or the one before
                                                  * (left), stopping at the ends */
            const int l = mod_lane_now();
            if (l >= 0)
                mod_set_shape(l, clampi(lane_shape(&pats.lane[l]) + (d > 0 ? 1 : -1), 0, NLS - 1));
            break;
        }
        case A_PRESET: ui.pick_preset = (uint16_t)((ui.pick_preset + d + NPRESETS) % (NPRESETS ? NPRESETS : 1)); break;
        case A_SAVE_PRESET: ui.pick_slot = (uint8_t)((ui.pick_slot + d + NUSER_PRESETS) % NUSER_PRESETS); break;
        case A_KIT: ui.pick_kit = (uint8_t)((ui.pick_kit + d + NKITS) % NKITS); break;
        case A_SAVE_KIT: ui.pick_kslot = (uint8_t)((ui.pick_kslot + d + NUSER_KITS) % NUSER_KITS); break;
        case A_USB_AUDIO: {                           /* follows knob, full, stereo */
            int v = (int)proj.usb_full + (d > 0 ? 1 : -1);
            v = v < 0 ? 0 : v > 2 ? 2 : v;
            if (proj.usb_full != (uint8_t)v) {
                proj.usb_full = (uint8_t)v;
                mark_dirty();
            }
            break;
        }
        case A_BT_AUDIO:
            if (bt.want != (uint8_t)(d > 0))
                bt_audio_set(d > 0);
            break;
        case A_BT_MIDI:
            if (bt.midi != (uint8_t)(d > 0))
                bt_midi_set(d > 0);
            break;
        case A_BT_FORGET: {
            int n = 0;
            while (n < 4 && BTA(known)(n, 0))
                n++;
            ui.pick_bt = (uint8_t)(n ? (ui.pick_bt + d + n) % n : 0);
            break;
        }
#if FM1B_USB_HOST
        case A_USB_HOST:                         /* (not saved: every start is the computer's, as the update needs) */
            plat_usb_host(d > 0);
            break;
#endif
        case A_AUTOSAVE:                         /* (saved at once when stopped: off, nothing would save it) */
            proj.rsv[2] = (uint8_t)(d > 0 ? proj.rsv[2] & ~AUTOSAVE_OFF : proj.rsv[2] | AUTOSAVE_OFF);
            mark_dirty();
            if (!playing() && proj_slot < NPROJ)
                save_project(proj_slot);
            break;
        case A_TEMPO:
            set_tempo_x10(((int)proj.tempo_x10 / 10 + d) * 10);   /* (whole BPM: HOME + KNOB 1 on HOME sets tenths) */
            break;
        case A_SCALE: {
            tpat_t *tp = tpat(sel_trk());
            if (ui.page == P_MOD) {          /* (Lanes: the MOD pattern's) */
                modpat_t *mp = &pats.mod[mod_pat_now()];
                mp->scale = (uint8_t)clampi(mp->scale + d, TS_1, NTS - 1);
                mod_edited();
                break;
            }
            undo_keep();
            tp->scale = (uint8_t)clampi(tp->scale + d, 0, NTS - 1);
            mark_dirty();
            break;
        }
        case A_GROOVE_TYPE: set_groove_type(proj.groove + d); break;
        case A_GROOVE_AMT: set_groove_amt(proj.groove_amt + (int)accel(EN_ALGO, e)); break;
        case A_AT_END:                       /* the song's end: round again, or stop */
            undo_arr();
            pats.song.flags = (uint8_t)(d > 0 ? pats.song.flags | SG_STOP : pats.song.flags & ~SG_STOP);
            mark_dirty();
            break;
        case A_THEME:
            theme_step(d);
            mark_dirty();
            break;
        case A_LIGHTS:
            proj.lights = (uint8_t)clampi(proj.lights + d, 0, 2);
            mark_dirty();
            break;
        case A_CLOCK:
            seq.clock = proj.clock = CLOCK_AT[clampi(CLOCK_POS[proj.clock % SEQ_NCLK] + d, 0, SEQ_NCLK - 1)];
            mark_dirty();
            break;
        case A_NOTES:
            seq.send_notes = proj.send_notes = (uint8_t)(d > 0);
            mark_dirty();
            break;
        case A_LARGE_TYPE:                       /* ("on (reinstall)" while L's data is missing: drawn from B) */
            large_type_set(d > 0);
            mark_dirty();
            break;
        case A_PLAYMODE: {
            int t = sel_trk(), q = TP_DRUM(ui.dsound % DL_NSOUND, DP_MODE);
            set_tp(t, q, clampi(proj.trk[t].par[q] + d, 0, NPM - 1));
            break;
        }
        case A_FTYPE: {                          /* (a kit: the key's, KEY FILTER) */
            int t = sel_trk(), q = is_drum(t) ? TP_DRUM(ui.dsound % DL_NSOUND, DP_FTYPE) : ftype_param(t, ui.page);
            set_tp(t, q, clampi(proj.trk[t].par[q] + d, 0, tp_info_par(q, proj.trk[t].par)->hi));
            break;
        }
        case A_KIT_FILTER:                       /* the kit's bus: on (dynamic) / off */
            set_tp(sel_trk(), TP_FTYPE, d > 0 ? FT_DYNAMIC : FT_LP24);
            break;
        case A_ME_TGT1: case A_ME_SUS1: case A_ME_LOOP1: case A_ME_TGT2: case A_ME_SUS2: case A_ME_LOOP2: {
            const int id = lst.row[lst.sel].id - A_ME_TGT1, t = sel_trk(), q = TP_ME(id / 3, ME_ROW[id % 3]);
            int v = proj.trk[t].par[q];
            if (id % 3 == 1)                     /* RELEASE: as a knob */
                v += (int)accel(EN_ALGO, e);
            else if (id % 3 == 2)                /* LOOP: on, off */
                v = d > 0;
            else                                 /* TARGET: the next the engine has (off at either end) */
                do
                    v = clampi(v + d, 0, menv_targets());
                while (v && v < menv_targets() && !menv_target_ok(proj.trk[t].par[TP_ENGINE], v - 1));
            if (id % 3 == 0 && v && !menv_target_ok(proj.trk[t].par[TP_ENGINE], v - 1))
                v = proj.trk[t].par[q];          /* (none further that way) */
            set_tp(t, q, v);
            break;
        }
        case A_SLOT_X1: case A_SLOT_X2: case A_SLOT_X3: case A_SLOT_X4:
            slot_turn(list_slot_pg(), SL_X1 + lst.row[lst.sel].id - A_SLOT_X1, accel(EN_ALGO, e));
            break;
        case A_K1LEVEL: {                        /* knit's osc 1 level (stored as how far down: TP_K1CUT) */
            const int t = sel_trk();
            set_tp(t, TP_K1CUT, clampi(proj.trk[t].par[TP_K1CUT] - (int)accel(EN_ALGO, e), 0, 127));
            break;
        }
        case A_KSWTO:                            /* knit's sweep: osc 2's pitch / osc 1's width */
            set_tp(sel_trk(), TP_KSWTO, d > 0);
            break;
        case A_MIDI_OUT:
            set_tp(sel_trk(), TP_CHAN, (proj.trk[sel_trk()].par[TP_CHAN] & ~1) | (d > 0));
            break;
        case A_MIDI_CH: {                        /* the track's channel, 1..16 (its own: stored as 0) */
            int t = sel_trk(), v = proj.trk[t].par[TP_CHAN], c = clampi(tp_midi_ch(proj.trk[t].par, t) + d, 0, 15);
            set_tp(t, TP_CHAN, (v & 1) | (c == t ? 0 : (c + 1) << 1));
            break;
        }
        case A_MIDI_CC: {                        /* a MIDI track's knob's CC, 0..119 ("KNOB 3 CC") */
            int k = lst.row[lst.sel].name[5] - '1', p = midi_cc_par(k & 7);
            set_tp(sel_trk(), p, clampi(proj.trk[sel_trk()].par[p] + (int)accel(EN_ALGO, e), 0, NMIDI_CC - 1));
            break;
        }
        case A_CC_OUT:
            proj.rsv[2] = (uint8_t)(d > 0 ? proj.rsv[2] & ~CC_OUT_OFF : proj.rsv[2] | CC_OUT_OFF);
            mark_dirty();
            break;
        case A_CC_IN:
            proj.rsv[3] = (uint8_t)(d > 0 ? proj.rsv[3] | CC_IN_ENDLESS : proj.rsv[3] & ~CC_IN_ENDLESS);
            mark_dirty();
            break;
        case A_MOD_VIEW:
            proj.rsv[3] = (uint8_t)(d > 0 ? proj.rsv[3] & ~MOD_VIEW_OFF : proj.rsv[3] | MOD_VIEW_OFF);
            mark_dirty();
            break;
        case A_CONTROL:                          /* (from the next turn on; the knob turned now is the one that set it) */
            if ((d > 0) != ctrl_xy()) {
                proj.rsv[3] = (uint8_t)(d > 0 ? proj.rsv[3] | CTRL_XY : proj.rsv[3] & ~CTRL_XY);
                mark_dirty();
                say(d > 0 ? "CONTROL X-Y" : "CONTROL Y-X", d > 0 ? "SELECT X, ALGO Y" : "SELECT Y, ALGO X");
            }
            break;
        case A_CPU:                              /* (saved at once when stopped: the next start reads it, project.c
                                                  * app_cpu_396) */
            if ((d > 0) != ((proj.rsv[3] & CPU_396) != 0)) {
                proj.rsv[3] = (uint8_t)(d > 0 ? proj.rsv[3] | CPU_396 : proj.rsv[3] & ~CPU_396);
                mark_dirty();
                if (!playing() && proj_slot < NPROJ)
                    save_project(proj_slot);
                say(d > 0 ? "CPU 396 MHz" : "CPU 360 MHz", (d > 0) == plat_cpu_396() ? "in use now" : "after a restart");
            }
            break;
        default: break;
        }
        break;
    default:
        break;
    }
}
static void list_change(int32_t e)               /* a SEL list row changed by hand: its CC (if any) goes out too */
{
    uint8_t was = cc_hand;
    cc_hand = 1;
    list_change_do(e);                            /* (calls knob() for LK_KNOB rows: its own wrapper leaves cc_hand be) */
    cc_hand = was;
}
/* a track's kind for PASTE: the synth tracks share one, a kit, each aux track its own (each reads a step's notes its way) */
static int pat_kind(int trk) { return is_drum(trk) ? NSEQT : trk < NTRK ? 0 : trk; }
/* PASTE: the pattern copied, its steps and its lanes (locks, motion, a kit's tunes) over this one's */
static void act_paste_pat(void)
{
    int trk = sel_trk(), pt = cur_pat(trk), full = 0;
    if (clip_trk == trk && clip_pat == pt) {
        say("PASTED", "pattern");
        return;
    }
    if (pat_kind(clip_trk) != pat_kind(trk)) {
        say_no("CAN'T PASTE", is_drum(clip_trk) ? "a kit's pattern" : is_drum(trk) ? "on a kit" : "on this track");
        return;
    }
    undo_keep();
    if (pat_copy(&pats, &pats.pat[trk][pt], &pats.pat[clip_trk][clip_pat]))
        pat_no_room = 1;
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && pats.lane[k].trk == trk && pats.lane[k].pat == pt)
            lane_clear(pats.lane, k);
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && pats.lane[k].trk == clip_trk && pats.lane[k].pat == clip_pat) {
            int d = lane_alloc(pats.lane, trk, pt, pats.lane[k].param, lane_page(&pats.lane[k]) * PAGE_STEPS);
            if (d >= 0)
                memcpy(pats.lane[d].val, pats.lane[k].val, PAGE_STEPS);
            else
                full = 1;
        }
    mark_dirty();
    if (full)
        say_no("PASTED, LOCKS FULL", "some left out");
    else
        say("PASTED", "pattern");
}
/* N steps of the copied pattern from FROM onto this pattern's AT, with their locks (a lane of this pattern the copy
 * has not: those steps unlocked); locks_only: the locks and motion alone (not a kit's tunes: they are notes).
 * Returns 0 when a lock found no lane free */
static int paste_steps(int trk, int pt, int at, int from, int n, int locks_only)
{
    tpat_t *dst = &pats.pat[trk][pt];
    const tpat_t *src = &pats.pat[clip_trk][clip_pat];
    int ok = 1;
    for (int k = 0; k < NLANE; k++) {
        lane_t *l = &pats.lane[k];
        if (l->used && l->trk == trk && l->pat == pt && !lane_is_pool(l->param) &&
            !(locks_only && lane_is_note(l->param)))
            for (int i = 0; i < n && at + i < NSTEP; i++)
                if (lane_on(l, at + i) && !(clip_trk == trk && clip_pat == pt && at + i >= from && at + i < from + n))
                    l->val[LV(at + i)] = LOCK_NONE;
    }
    for (int k = 0; k < NLANE; k++) {
        const lane_t *l = &pats.lane[k];
        int d;
        if (!l->used || l->trk != clip_trk || l->pat != clip_pat || lane_is_pool(l->param) ||
            (locks_only && lane_is_note(l->param)))
            continue;
        for (int i = 0; i < n && at + i < NSTEP && from + i < NSTEP; i++) {
            if (!lane_on(l, from + i))
                continue;
            d = lane_alloc(pats.lane, trk, pt, l->param, at + i);   /* (the lane of the step's page) */
            if (d < 0) {
                ok = 0;
                break;
            }
            pats.lane[d].val[LV(at + i)] = l->val[LV(from + i)];
        }
    }
    if (!locks_only)
        for (int i = 0; i < n && at + i < NSTEP && from + i < NSTEP; i++)
            *pat_stw(&pats, dst, at + i) = *pat_st(&pats, src, from + i);
    return ok;
}
/* PASTE STEP (onto each step held), PASTE LOCKS ONLY (what was copied, its locks alone: a pattern's all of them) */
static void act_paste(int locks_only)
{
    int trk = sel_trk(), pt = cur_pat(trk), ok = 1;
    ui.held_used = 1;                            /* (a step held: its release writes nothing) */
    if (pat_kind(clip_trk) != pat_kind(trk)) {
        say_no("CAN'T PASTE", is_drum(clip_trk) ? "a kit's steps" : is_drum(trk) ? "on a kit" : "on this track");
        return;
    }
    undo_keep();
    if (clip_kind == CK_STEP) {
        for (int i = 0; i < 16; i++)
            if (ui.held >> i & 1u)
                ok &= paste_steps(trk, pt, step_shown(i), clip_from, 1, locks_only);
        ui.held_used = 1;
    } else
        ok = paste_steps(trk, pt, 0, 0, NSTEP, 1);
    mark_dirty();
    if (!ok)
        say_no("PASTED, LOCKS FULL", "some left out");
    else
        say("PASTED", locks_only ? "locks" : "step");
}
/* COPY TO EMPTY: the pattern shown, with its locks, motion and loop, into the track's first empty pattern, which the
 * scene then plays (at the next bar while playing, as KNOB 1's pick): a variation to edit, the original kept. The
 * undo puts the scene back on the original */
static void act_copy_empty(void)
{
    int trk = sel_trk(), from = cur_pat(trk), to = pat_first_empty(trk), full = 0;
    char t[8];
    if (to < 0) {
        say_no("NO EMPTY PATTERN", "clear one");
        return;
    }
    undo_arr();
    if (pat_copy(&pats, &pats.pat[trk][to], &pats.pat[trk][from]))
        pat_no_room = 1;
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && pats.lane[k].trk == trk && pats.lane[k].pat == to)
            lane_clear(pats.lane, k);
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && pats.lane[k].trk == trk && pats.lane[k].pat == from) {
            int d = lane_alloc(pats.lane, trk, to, pats.lane[k].param, lane_page(&pats.lane[k]) * PAGE_STEPS);
            if (d >= 0)
                memcpy(pats.lane[d].val, pats.lane[k].val, PAGE_STEPS);
            else
                full = 1;
        }
    pattern_pick(trk, to);
    num_s((uint32_t)to + 1u, s_cat(t, "P"));
    if (full)
        say_no("COPIED, LOCKS FULL", "some left out");
    else
        say("COPIED TO", t);
}
/* CLEAR BAR: the bar shown, its notes and locks (the pattern keeps its length) */
static void act_clear_bar(void)
{
    int trk = sel_trk(), pt = cur_pat(trk), b = ui.bar % (NSTEP / 16);
    tpat_t *tp = tpat(trk);
    char t[8];
    undo_keep();
    for (int i = b * 16; i < b * 16 + 16 && pat_has(tp, i); i++) {
        memset(pat_stw(&pats, tp, i), 0, sizeof(step_t));
        pat_stw(&pats, tp, i)->vel = 100;
    }
    for (int k = 0; k < NLANE; k++)
        if (lane_on(&pats.lane[k], b * 16) && pats.lane[k].trk == trk && pats.lane[k].pat == pt &&
            !lane_is_pool(pats.lane[k].param))
            for (int i = b * 16; i < b * 16 + 16; i++)
                pats.lane[k].val[LV(i)] = LOCK_NONE;
    mark_dirty();
    num_s((uint32_t)b + 1u, s_cat(t, "bar "));
    say("CLEARED", t);
}
static void kit_pack(const uint8_t *par, const char *name, uint8_t *img);
static void kit_apply(int trk, const uint8_t *img, int dev);
/* PASTE SOUND: the track copied's sound onto this one, as a preset or a kit loads (the mix, players, MIDI OUT stay):
 * synth onto synth, kit onto kit, its slice points with it (none: this one's go). One undo for both */
static void act_paste_sound(void)
{
    int trk = sel_trk(), src = snd_clip - 1;
    cuts_t c;
    char t[8];
    if (src < 0 || src >= NTRK || src == trk || is_drum(src) != is_drum(trk))
        return;
    engine_cuts_get(src, &c);
    if (c.v[0] && !engine_cuts_room(trk)) {
        say_no("NO LANE LEFT", 0);
        return;
    }
    if (is_drum(trk)) {
        uint8_t img[KIT_LEN];
        kit_pack(proj.trk[src].par, proj.trk[src].name, img);
        kit_apply(trk, img, 0);
    } else {
        uint8_t *par = proj.trk[trk].par;
        undo_sound(trk);
        memcpy(par, proj.trk[src].par, NTP_SOUND);
        par[TP_O2FINE] = proj.trk[src].par[TP_O2FINE];
        par[TP_O2WAVE] = proj.trk[src].par[TP_O2WAVE];
        par[TP_O2SHAPE] = proj.trk[src].par[TP_O2SHAPE];
        for (int q = TP_KSYNC; q < NTP; q++)     /* (knit's Mod page, rayon's Ops page, knit's analog, slot 2, the
                                                    * low cut, the slots' knob 3, mix and extras) */
            par[q] = proj.trk[src].par[q];
        memcpy(proj.trk[trk].name, proj.trk[src].name, NAME_LEN);
        engine_set_all(trk);
        mark_dirty();
    }
    if (!(seq.rec || seq.rec_wait) && !undo.nl) { /* (the sound's stage: undo_sound's; a run's first points kept) */
        engine_cuts_get(trk, &undo.u.sc.cut);
        undo.nl = 1;
    }
    engine_cuts_set(trk, &c);
    num_s((uint32_t)src + 1u, s_cat(t, "T"));
    say("PASTED", t);
}
/* PASTE DRUM: a kit key's sound (its model, knobs, envelope, filter, sends) onto the key shown */
static void act_paste_key(void)
{
    int trk = sel_trk(), src = key_clip - 1, k = ui.dsound % DL_NSOUND, sk = key_clip_k % DL_NSOUND;
    uint8_t *par = proj.trk[trk].par;
    if (src < 0 || src >= NTRK || !is_drum(src) || !is_drum(trk) || (src == trk && sk == k))
        return;
    undo_sound(trk);
    memcpy(par + TP_DRUM(k, 0), proj.trk[src].par + TP_DRUM(sk, 0), DP_N);
    memcpy(par + TP_DRUMX(k, 0), proj.trk[src].par + TP_DRUMX(sk, 0), DPX_N);
    engine_set_all(trk);
    mark_dirty();
    say("PASTED", DL_SOUND_NAME[sk]);
}
/* DELETE BAR: the bar shown taken out, the steps after it (and their locks) moved up a bar, the pattern a bar shorter;
 * from its end, its middle or its start; the last bar left is cleared instead (the user, 2026-12-04) */
static void act_del_bar(void)
{
    int trk = sel_trk(), pt = cur_pat(trk), len, from, n, np = 0;
    tpat_t *tp = tpat(trk);
    uint16_t par[NLANE];                             /* (each parameter with a lane in the pattern, once) */
    char t[8];
    if (!is_seqt(trk))
        return;
    len = tp_len(tp);
    from = ui.bar * 16;
    if (len <= 16) {                                 /* (one bar: cleared, its notes and locks: the user wants it gone) */
        ui.bar = 0;
        act_clear_bar();
        return;
    }
    if (from >= len) {
        say_no("NO BAR HERE", "past the end");
        return;
    }
    n = len - from < 16 ? len - from : 16;          /* (a last bar shorter than 16 steps: what it has) */
    undo_keep();
    for (int i = from; i < len; i++)
        if (i + n < len)
            *pat_stw(&pats, tp, i) = *pat_st(&pats, tp, i + n);
        else if (pat_has(tp, i))
            memset(pat_stw(&pats, tp, i), 0, sizeof(step_t));
    for (int k = 0; k < NLANE; k++) {
        const lane_t *l = &pats.lane[k];
        int seen = 0;
        if (!l->used || l->trk != trk || l->pat != pt || lane_is_pool(l->param))
            continue;
        for (int j = 0; j < np && !seen; j++)
            seen = par[j] == l->param;
        if (!seen)
            par[np++] = l->param;
    }
    for (int j = 0; j < np; j++)                     /* each parameter's values moved up the same, across its pages */
        for (int i = from; i < len; i++) {
            int s = i + n < len ? lane_find(pats.lane, trk, pt, par[j], i + n) : -1, d;
            int v = s >= 0 ? pats.lane[s].val[LV(i + n)] : LOCK_NONE;
            d = v != LOCK_NONE ? lane_alloc(pats.lane, trk, pt, par[j], i) : lane_find(pats.lane, trk, pt, par[j], i);
            if (d >= 0)
                pats.lane[d].val[LV(i)] = (uint8_t)v;
        }
    tp_len_set(tp, len - n);
    if (ui.bar * 16 >= len - n)
        ui.bar = (uint8_t)((len - n - 1) / 16);
    mark_dirty();
    num_s((uint32_t)from / 16u + 1u, s_cat(t, "bar "));
    say("DELETED", t);
}
static void act_double(void)                     /* the pattern twice as long, played twice (its locks too) */
{
    int trk = sel_trk(), pt = cur_pat(trk);
    tpat_t *tp = tpat(trk);
    int n = tp_len(tp) < 1 ? 1 : tp_len(tp);
    if (n * 2 > NSTEP) {
        say_no("NO ROOM", "256 steps at most");
        return;
    }
    undo_keep();
    for (int i = 0; i < n; i++)
        *pat_stw(&pats, tp, n + i) = *pat_st(&pats, tp, i);
    for (int k = 0; k < NLANE; k++)
        if (pats.lane[k].used && pats.lane[k].trk == trk && pats.lane[k].pat == pt && !lane_is_pool(pats.lane[k].param))
            for (int i = 0; i < n; i++) {
                int d;
                if (lane_on(&pats.lane[k], i) && (d = lane_alloc(pats.lane, trk, pt, pats.lane[k].param, n + i)) >= 0)
                    pats.lane[d].val[LV(n + i)] = pats.lane[k].val[LV(i)];   /* (the lane of the copy's page) */
            }
    tp_len_set(tp, (n * 2));
    mark_dirty();
    {
        char t[16];
        s_cat(num_s((uint32_t)n * 2u, t), " steps");
        say("DOUBLED", t);
    }
}
static void act_scramble(void)                   /* a random sound: the engine stays (a drum key keeps its model) */
{
    int trk = sel_trk();
    uint8_t *par = proj.trk[trk].par;
    static const uint8_t P[] = {TP_E1, TP_E2, TP_E3, TP_E4, TP_CUT, TP_RES, TP_A, TP_D, TP_S, TP_R, TP_FENV, TP_LAMT};
    uint32_t r = plat_ms() * 2654435761u + ui.frame;
    int n = (int)sizeof P;
    undo_sound(trk);
    if (is_drum(trk)) {
        int key = ui.dsound % DL_NSOUND;
        for (int k = 0; k < dm_knobs(par[TP_DRUM(key, DP_MODEL)] % NDM); k++) {   /* (a model with eight: all of them) */
            int q = k < 4 ? TP_DRUM(key, DP_K1 + k) : TP_DRUMX(key, k - 4);
            const tp_info_t *in = tp_info_par(q, par);
            r = r * 1664525u + 1013904223u;
            par[q] = (uint8_t)(in->lo + (int)((r >> 8) % (uint32_t)(in->hi - in->lo + 1)));
        }
        engine_set_all(trk);
        mark_dirty();
        return;
    }
    if (is_midi(trk)) {                          /* a MIDI track: its eight knobs (not their CCs), each sent */
        for (int k = 0; k < 8; k++) {
            int q = k < 4 ? TP_E1 + k : TP_X1 + k - 4;
            r = r * 1664525u + 1013904223u;
            par[q] = (uint8_t)((r >> 8) % 128u);
            engine_set(trk, q, par[q]);
        }
        mark_dirty();
        return;
    }
    for (int i = 0; i < n; i++) {
        const tp_info_t *in = tp_info_par(P[i], par);
        int span = (in->hi > 127 ? 127 : in->hi) - in->lo, v;   /* (the envelopes' long times by hand only) */
        r = r * 1664525u + 1013904223u;
        v = in->lo + (int)((r >> 8) % (uint32_t)(span + 1));
        if (P[i] == TP_A || P[i] == TP_S)
            v = in->lo + (v - in->lo) / 2 + (P[i] == TP_S ? span / 3 : 0);
        par[P[i]] = (uint8_t)clampi(v, in->lo, in->hi);
    }
    memset(proj.trk[trk].name, 0, NAME_LEN);
    engine_set_all(trk);
    mark_dirty();
}
static void do_save_preset(void) { save_user_preset(ui.ask_arg); }
static void save_user_preset(int slot)
{
    int trk = sel_trk();
    char t[16];
    if (is_aux(trk))
        return;
    user_preset_t up;
    memset(&up, 0, sizeof up);
    up.engine = proj.trk[trk].par[TP_ENGINE];
    memcpy(up.par, proj.trk[trk].par, NTP_SOUND);
    for (int k = 0; k < PS_N - NTP_SOUND; k++)   /* (the sound past par[0..NTP_SOUND): PS_X's order) */
        (&up.o2fine)[k] = proj.trk[trk].par[PS_X[k]];
    memcpy(up.name, proj.trk[trk].name, NAME_LEN);
    if (!up.name[0])
        s_cat(up.name, EG_NAME[proj.trk[trk].par[TP_ENGINE] % NENGINE]);
    if (user_preset_set(slot, &up) != 0) {
        say_not_saved();
        return;
    }
    num_s((uint32_t)slot + 1u, s_cat(t, "U"));
    say("PRESET SAVED", t);
}
static void act_save_preset(int slot)
{
    ui.ask_arg = (uint8_t)slot;
    if (user_name[slot][0]) {
        char q[32];
        num_s((uint32_t)slot + 1u, s_cat(q, "REPLACE USER PRESET "));
        s_cat(q + s_len(q), "?");
        ask(q, do_save_preset);
    } else
        do_save_preset();
}
/* the kits: a kit is a name, the track's sound (par[0..NTP_SOUND)) and its keys (par[TP_DRUM0..TP_O2FINE)): app.h KIT_LEN.
 * Loading one keeps the track's mix, players and MIDI OUT */
static void slot_extras(uint8_t *par, int q)    /* slot q's extras at its effect's defaults */
{
    for (int j = SL_X1; j <= SL_X4; j++)
        par[TP_SLOT[q][j]] = tp_info_par(TP_SLOT[q][j], par)->def;
}
static const uint16_t KIT_SLOT[KIT_NSLOT] = {TP_ITYPE, TP_I1, TP_I2, TP_I3, TP_S1K3, TP_S2MIX};   /* (after its keys: the
                                                  * slots but par[0..NTP_SOUND)'s and the extras) */
static void kit_pack(const uint8_t *par, const char *name, uint8_t *img)
{
    memset(img, 0, NAME_LEN);
    for (int i = 0; i < NAME_LEN - 1 && name[i]; i++)
        img[i] = (uint8_t)name[i];
    memcpy(img + NAME_LEN, par, NTP_SOUND);
    memcpy(img + NAME_LEN + NTP_SOUND, par + TP_DRUM0, KIT_KEYS);
    for (int i = 0; i < KIT_NSLOT; i++)
        img[KIT_LEN16 + i] = par[KIT_SLOT[i]];
}
/* the factory kits, from the default kit (Loom): the others tools/gen_kits.py's (kits.h GKIT: each key's model, knobs 1..8,
 * volume, pan, play mode, the key's decay) */
static void kit_factory(int k, uint8_t *img)
{
    uint8_t par[NTP];
    sound_default(par, EG_DRUMLINE);
    if (k >= 1)
        for (int key = 0; key < DL_NSOUND; key++) {
            const uint8_t *g = GKIT[k - 1][key];
            par[TP_DRUM(key, DP_MODEL)] = g[0];
            for (int j = 0; j < 4; j++) {
                par[TP_DRUM(key, DP_K1 + j)] = g[1 + j];
                par[TP_DRUMX(key, j)] = g[5 + j];
            }
            par[TP_DRUM(key, DP_VOLUME)] = g[9];
            par[TP_DRUM(key, DP_PAN)] = g[10];
            par[TP_DRUM(key, DP_MODE)] = g[11];
            par[TP_DRUM(key, DP_DECAY)] = g[12];
        }
    kit_pack(par, kit_name(k), img);
}
static void kit_apply(int trk, const uint8_t *img, int dev)
{
    uint8_t *par = proj.trk[trk].par;
    undo_sound(trk);
    memcpy(par, img + NAME_LEN, NTP_SOUND);
    par[TP_ENGINE] = EG_DRUMLINE;
    memcpy(par + TP_DRUM0, img + NAME_LEN + NTP_SOUND, KIT_KEYS);
    for (int i = 0; i < KIT_NSLOT; i++)
        par[KIT_SLOT[i]] = img[KIT_LEN16 + i];
    slot_extras(par, 0);                         /* (not kept: their effects' own) */
    slot_extras(par, 1);
    keys_fix(par, dev);                          /* (dev: a user kit saved by a development build) */
    memcpy(proj.trk[trk].name, img, NAME_LEN);
    proj.trk[trk].name[NAME_LEN - 1] = 0;
    engine_set_all(trk);
    mark_dirty();
}
static void act_kit(int k)
{
    uint8_t img[KIT_LEN];
    char t[24];
    int trk = sel_trk();
    if (!is_drum(trk))
        return;
    int dev = 0;
    if (k < NFKITS)
        kit_factory(k, img);
    else if ((dev = kit_load(k - NFKITS, img)) < 0) {
        kit_label(k, t);
        say_no("NO KIT", t);
        return;
    }
    kit_apply(trk, img, dev);
    kit_label(k, t);
    say("KIT", t);
}
/* PRESETS on a kit's piano roll: the next kit of SEL's KIT row, round (the factory ones, then the user's saved: empty
 * slots passed over). Where it is: the kit picked last while the track still has its name, else the first of that name */
static void kit_turn(int d)
{
    const char *nm = proj.trk[sel_trk()].name;
    int k = ui.pick_kit % NKITS, i;
    for (i = -1; i < NKITS; i++) {
        int j = i < 0 ? k : i;
        if (j < NFKITS ? name_is(kit_name(j), nm) : user_kit_name[j - NFKITS][0] && name_is(user_kit_name[j - NFKITS], nm))
            break;
    }
    k = i < 0 ? k : i < NKITS ? i : d > 0 ? NKITS - 1 : 0;
    do
        k = (k + d + NKITS) % NKITS;
    while (k >= NFKITS && !user_kit_name[k - NFKITS][0]);
    ui.pick_kit = (uint8_t)k;
    act_kit(k);
}
static void do_save_kit(void)
{
    uint8_t img[KIT_LEN];
    char nm[NAME_LEN], t[24];
    int trk = sel_trk(), slot = ui.ask_arg % NUSER_KITS;
    memcpy(nm, proj.trk[trk].name, NAME_LEN);
    nm[NAME_LEN - 1] = 0;
    if (!nm[0])
        num_s((uint32_t)slot + 1u, s_cat(nm, "kit "));
    kit_pack(proj.trk[trk].par, nm, img);
    if (kit_save(slot, img) != 0) {
        say_not_saved();
        return;
    }
    num_s((uint32_t)slot + 1u, s_cat(t, "K"));
    say("KIT SAVED", t);
}
static void act_save_kit(int slot)
{
    if (!is_drum(sel_trk()))
        return;
    ui.ask_arg = (uint8_t)slot;
    if (user_kit_name[slot][0]) {
        char q[32];
        num_s((uint32_t)slot + 1u, s_cat(q, "REPLACE KIT K"));
        s_cat(q + s_len(q), "?");
        ask(q, do_save_kit);
    } else {
        lst.open = 0;
        do_save_kit();
    }
}
static int save_project(int slot)
{
    int rc;
    if (playing() && slot != proj_slot) {
        say_no("STOP FIRST", "to switch projects");
        return -1;
    }
    if (seq.rec || seq.rec_wait) {    /* a recording writes the patterns while they are packed: the copy would not match its CRC */
        say_no("STOP RECORDING", "to save");
        return -1;
    }
    rc = project_save(slot);
    if (rc != 0) {
        say_not_saved();
        return rc;
    }
    proj_slot = (uint8_t)slot;
    ui.dirty = 0;
    return 0;
}
static void do_save_slot(void)
{
    char t[16];
    if (save_project(ui.ask_arg) == 0) {
        num_s((uint32_t)ui.ask_arg + 1u, s_cat(t, "slot "));
        say("SAVED", t);
    }
}
static void act_save_slot(int slot)
{
    ui.ask_arg = (uint8_t)slot;
    if (project_exists(slot) && slot != proj_slot) {
        char q[32];
        num_s((uint32_t)slot + 1u, s_cat(q, "REPLACE PROJECT "));
        s_cat(q + s_len(q), "?");
        ask(q, do_save_slot);
    } else
        do_save_slot();
}
static void after_load(void)
{
    bt_keep(bt.want);                            /* (Bluetooth stays as it is, whichever project) */
    project_apply();
    engine_tempo(proj.tempo_x10);
    engine_groove();
    undo.valid = 0;
    for (int q = 0; q < NQUART; q++)
        pat_held[q] = 0;
    ui.held = 0;
    ui.lockpg = 0;
    ui.chordmode = 0;
    ui.bar = 0;
}
static void do_load_proj(void)
{
    int slot = ui.ask_arg % NPROJ;
    char t[16];
    engine_transport(0);
    engine_panic();
    project_device_get();                        /* (Setup's settings and the theme are the FM-1's, not the project's:
                                                  * they stay, and the touch below keeps them in the slot that opens
                                                  * at power-on) */
    if (project_load(slot) != 0) {
        project_device_put();
        say_no(proj_slot >= NPROJ ? "OLD FORMAT" : "EMPTY SLOT", "defaults loaded");
    } else {
        project_device_put();
        num_s((uint32_t)slot + 1u, s_cat(t, "slot "));
        say("LOADED", t);
        project_touch(slot);                     /* (the slot loaded last opens at power-on) */
    }
    if (proj_slot < NPROJ)                       /* (an older format's project: project_load left no slot) */
        proj_slot = (uint8_t)slot;
    after_load();
    ui.dirty = 0;
}
static uint32_t proj_seed = 1;
static void do_random_sounds(void)               /* HOME's RANDOMIZE PRESETS: T2-T8 a new band, the patterns kept */
{
    undo_sounds(1, NTRK - 1);
    project_random_sounds(plat_ms() * 2654435761u ^ proj_seed++);
    for (int t = 1; t < NTRK; t++)
        engine_set_all(t);
    mark_dirty();
    say("RANDOMIZED", "T2 to T8");
}
static void new_proj(int slot)                   /* SETUP's NEW: the slot wiped to the plain sounds, saved, open */
{
    char t[16];
    engine_transport(0);
    engine_panic();
    project_defaults();                          /* (the FM-1's own settings stay) */
    after_load();
    proj_slot = (uint8_t)slot;
    if (project_save(slot) != 0) {               /* (at once: the slot's old project is gone, autosave or not) */
        ui.dirty = 1;
        say_not_saved();
        return;
    }
    ui.dirty = 0;
    num_s((uint32_t)slot + 1u, s_cat(t, "slot "));
    say("NEW PROJECT", t);
}
static void do_new_proj_here(void) { new_proj(ui.ask_arg % NPROJ); }
static void setup_ask(const char *q, void (*yes)(void), int kind)
{
    ask(q, yes);                                 /* (drawn in the row: pages.c setup_slot) */
    ui.slot_q = (uint8_t)kind;
}
static void setup_act(void)                      /* SETUP, HOME: the picked action on the picked project */
{
    const int slot = slot_row(), used = slot == proj_slot || project_exists(slot), lose = ui.dirty && slot != proj_slot;
    char q[32];
    ui.ask_arg = (uint8_t)slot;
    switch (ui.slot_act % NSA) {
    case SA_OPEN:
        if (slot == proj_slot)
            say("ALREADY OPEN", 0);
        else if (!used)
            say_no("EMPTY SLOT", "use NEW");
        else if (ui.dirty)
            setup_ask("LOSE UNSAVED CHANGES?", do_load_proj, SQ_LOSE);
        else
            do_load_proj();
        break;
    case SA_SAVE:
        act_save_slot(slot);                     /* (asks if it holds another project) */
        if (ui.ask)
            ui.slot_q = SQ_REPLACE;
        break;
    default:
        num_s((uint32_t)slot + 1u, s_cat(q, "WIPE PROJECT "));
        s_cat(q + s_len(q), "?");
        if (used)
            setup_ask(q, do_new_proj_here, SQ_WIPE);
        else if (lose)
            setup_ask("LOSE UNSAVED CHANGES?", do_new_proj_here, SQ_LOSE);
        else
            new_proj(slot);
        break;
    }
}
static void act_remove_note(int row)             /* a step held: the row's note off the step */
{
    int trk = sel_trk();
    step_t *st = pat_stw(&pats, tpat(trk), step_shown(ui.held_first));
    if (is_drum(trk)) {                          /* the row-th sound on the step */
        int snd = 0;
        for (int i = 1, r = 0; i <= NDRUM && !snd; i++)
            if (kit_has(st, i) && r++ == row)
                snd = i;
        if (!snd)
            return;
        undo_keep();
        kit_toggle(st, snd);
        hit_sound_off(trk, cur_pat(trk), step_shown(ui.held_first), snd - 1);
        step_fresh_if_empty(st);
        ui.held_used = 1;
        mark_dirty();
        say("REMOVED", DL_SOUND_NAME[snd - 1]);
        return;
    }
    if (row < 0 || row >= SN || !st->note[row])
        return;
    undo_keep();
    step_toggle_note(st, st->note[row]);
    step_fresh_if_empty(st);
    ui.held_used = 1;
    mark_dirty();
    say("REMOVED", 0);
}
/* ---- Bluetooth (bt.c): audio on or off, the lists' rows, and every frame what changed */
static void bt_audio_set(int on)                 /* GLO's BT AUDIO: on connects the last device */
{
    bt_keep(on);
    mark_dirty();
    BTA(on)(on);
    if (on && BTA(known)(0, 0) && !bt_linking(BTA(state)()) && BTA(state)() != PLAT_BTA_STREAMING) {
        bt.cur = 0;
        BTA(reconnect)(0);
    }
}
static void bt_midi_set(int on)                  /* GLO's BT MIDI: off ends its links and stops advertising (the audio
                                                  * goes on: the radio stays up for it) */
{
    bt.midi = (uint8_t)(on != 0);
    bt_keep(bt.want);
    mark_dirty();
    if (!on && lst.bt == 2)
        lst.open = 0;
    plat_ble_enable(on);
}
static void bt_list(int which)                   /* GLO's AUDIO DEVICE or MIDI DEVICE, SEL: its list */
{
    if (which == 2 && plat_ble_linked() && !btdev_busy()) {   /* (one Bluetooth MIDI link at a time) */
        say_no("NO DEVICE", "computer connected");
        return;
    }
    lst.bt = (uint8_t)which;
    lst.sel = lst.top = 0;
    ui.pick_bt = 0;
    bt.t0 = plat_ms();
    list_build();                                /* (on the first row past the note) */
}
static void do_bt_forget(void)
{
    int i = ui.ask_arg;
    char nm[17];
    if (!BTA(known)(i, nm))
        return;
    if (i == bt.cur && BTA(state)() != PLAT_BTA_OFF)
        BTA(hangup)();                           /* (the device forgotten plays no more) */
    BTA(forget)(i);
    bt.cur = (uint8_t)(i < bt.cur ? bt.cur - 1 : i == bt.cur ? 0 : bt.cur);
    say("FORGOTTEN", nm);
}
static void bt_row(void)                         /* a device's row, SEL (or SAVE): connect it */
{
    const char *nm = lst.row[lst.sel].name;
    int j = (int)((nm - bt_nm[0]) / (int)sizeof bt_nm[0]);
    if (j < 0 || j >= BT_ROWS)
        return;
    if (lst.bt == 2) {
        btdev_choose(j);
        if (btdev_save() == BTDEV_CONNECTING)
            say("CONNECTING", btdev_name());
        else
            say_no("NO DEVICE", "search again");
        return;
    }
    bt_keep(1);
    mark_dirty();
    BTA(on)(1);
    if (bt_ix[j] & 0x80) {
        bt.cur = (uint8_t)(bt_ix[j] & 0x7F);
        BTA(reconnect)(bt.cur);
    } else {
        bt.cur = 0;                              /* (a new one becomes the last one) */
        BTA(pick)(bt_ix[j]);
    }
    say("CONNECTING", bt_nm[j]);
}
static void bt_poll(void)
{
    int st, pk, up, ev;
    if (!lst.open)
        lst.bt = 0;
    up = lst.open ? lst.bt : 0;
    if (bt.boot && plat_ble_state() == BLE_READY) {   /* power-on: the last device again, if audio was on */
        bt.boot = 0;
        if (bt.want) {
            BTA(on)(1);
            if (BTA(known)(0, 0)) {
                bt.cur = 0;
                BTA(reconnect)(0);
            }
        }
        if (!bt.midi)                            /* Bluetooth MIDI was off: off again (fm1-base starts it at every
                                                  * power-on; the radio stays up for the audio) */
            plat_ble_enable(0);
    }
    if (up == 1 && bt.list != 1) {               /* the audio list opened: look (not while a device is linked) */
        BTA(on)(1);
        st = BTA(state)();
        if (!bt_linking(st) && st != PLAT_BTA_STREAMING)
            BTA(scan)(1);
    } else if (up != 1 && bt.list == 1) {        /* and closed: stop looking; off again if it was off */
        if (BTA(state)() == PLAT_BTA_SCANNING)
            BTA(scan)(0);
        if (!bt.want)
            BTA(on)(0);
    }
    bt.list = (uint8_t)up;
    st = BTA(state)();
    if (st != bt.was) {
        char nm[17];
        if (!BTA(known)(bt.cur, nm))
            nm[0] = 0;
        if (st == PLAT_BTA_STREAMING)
            say("BT AUDIO", nm);
        else if (st == PLAT_BTA_REFUSED)
            say_no("BT AUDIO", "refused");
        else if (st == PLAT_BTA_FAILED && (bt_linking(bt.was) || bt.was == PLAT_BTA_STREAMING))
            say_no("BT AUDIO", bt.was == PLAT_BTA_STREAMING ? "connection lost" : "no answer");
        bt.was = (uint8_t)st;
    }
    btdev_page(up == 2);                         /* the MIDI devices: looked for while their list is up */
    while ((ev = btdev_event()) != BTDEV_NONE)
        if (ev == BTDEV_CONNECTED)
            say("CONNECTED", btdev_name());
        else if (ev == BTDEV_NO_ANSWER || ev == BTDEV_LOST)
            say_no(btdev_word(ev), btdev_name());
    if (up == 2 && plat_ble_linked() && !btdev_busy()) {   /* a computer connected meanwhile: no devices */
        lst.open = 0;
        say_no("NO DEVICE", "computer connected");
    }
    pk = BT_PASSKEY();
    if (pk != bt.pin) {                          /* the pairing code, said digit by digit (the header shows it) */
        bt.pin = pk;
        if (pk >= 0) {
            char t[12];
            for (int i = 5, v = pk; i >= 0; i--, v /= 10)
                t[2 * i] = (char)('0' + v % 10), t[2 * i + 1] = ' ';
            t[11] = 0;
            sp_msg("PIN", t, ANN_NOW);
        }
    }
}

static void action_run(int a)
{
    switch (a) {
    case A_MOD_REMOVE: case A_MOD_CLEAR: {       /* the lane picked: gone, or its values */
        const int l = mod_lane_now();
        char t[24];
        if (l < 0)
            break;
        mod_tgt_name(lane_mod_tgt(&pats.lane[l]), pats.lane[l].param, t);
        mod_lane_drop(pats.lane, l, a == A_MOD_CLEAR);   /* (every page's lane of it) */
        if (a == A_MOD_REMOVE && ui.mod_lane)
            ui.mod_lane--;
        mod_edited();
        say(a == A_MOD_REMOVE ? "REMOVED" : "CLEARED", t);
        break;
    }
    case A_GO_FX1: case A_GO_FX2:                /* Sends: FX I's or FX II's page, GLO's */
        lst.open = 0;
        ui.page = (uint8_t)(a == A_GO_FX1 ? P_FX1 : P_FX2);
        ui.touched = -1;
        break;
    case A_COPY_PAT: case A_COPY_STEP:
        clip_trk = (uint8_t)sel_trk();
        clip_pat = (uint8_t)cur_pat(sel_trk());
        clip_kind = a == A_COPY_PAT ? CK_PAT : CK_STEP;
        clip_from = (uint8_t)(a == A_COPY_STEP ? step_shown(ui.held_first) : 0);
        clip_ok = 1;
        ui.held_used = 1;
        say("COPIED", a == A_COPY_PAT ? "pattern" : "step");
        break;
    case A_PASTE_PAT: act_paste_pat(); break;
    case A_SL_ADD: case A_SL_REMOVE: sl_edit(a == A_SL_ADD ? CE_ADD : CE_REMOVE, 0); break;
    case A_SL_START: case A_SL_SAMPLE: sl_edit(a == A_SL_START ? CE_START : CE_CLEAR, 4 << ui.sl_start); break;
    case A_CLEAR_STEP_LOCKS: step_clear_locks_held(); break;
    case A_PASTE_STEP: case A_PASTE_LOCKS: act_paste(a == A_PASTE_LOCKS); break;
    case A_PASTE:
        if (ui.pick_paste & 1u)
            act_paste(1);
        else
            act_paste_pat();
        break;
    case A_COPY_EMPTY: act_copy_empty(); break;
    case A_COPY_SOUND: snd_clip = (uint8_t)(sel_trk() + 1); say("COPIED", "sound"); break;
    case A_PASTE_SOUND: act_paste_sound(); break;
    case A_COPY_KEY:
        key_clip = (uint8_t)(sel_trk() + 1);
        key_clip_k = (uint8_t)(ui.dsound % DL_NSOUND);
        say("COPIED", DL_SOUND_NAME[key_clip_k]);
        break;
    case A_PASTE_KEY: act_paste_key(); break;
    case A_DEL_BAR: act_del_bar(); break;
    case A_DOUBLE: act_double(); break;
    case A_ENGINE: {                             /* another engine: its first sound */
        int f = preset_first(ui.pick_engine);
        set_tp(sel_trk(), TP_ENGINE, ui.pick_engine);
        if (f >= 0) {
            preset_apply(sel_trk(), f);
            ui.preset_i = (uint16_t)f;
        }
        say("ENGINE", EG_NAME[ui.pick_engine % NENGINE]);
        break;
    }
    case A_EFFECT: {                             /* a slot list's effect: its row's (no memory there: refused) */
        int ef = 0;
        while (ef < NEF - 1 && lst.row[lst.sel].name != EFX[ef].name)
            ef++;
        if (lst.row[lst.sel].val[0] == 'n') {
            say_no("NO MEMORY", EFX[ef].name);
            return;
        }
        slot_effect(list_slot_pg(), ef, 0);
        break;
    }
    case A_PRESET:
        if (NPRESETS) {
            load_preset(sel_trk(), &PRESETS[ui.pick_preset % NPRESETS]);
            ui.preset_i = ui.pick_preset;
            say("PRESET", PRESETS[ui.pick_preset % NPRESETS].name);
        }
        break;
    case A_SCRAMBLE: act_scramble(); say("SCRAMBLED", 0); break;
    case A_SAVE_PRESET: act_save_preset(ui.pick_slot % NUSER_PRESETS); return;
    case A_KIT: act_kit(ui.pick_kit % NKITS); break;
    case A_SAVE_KIT: act_save_kit(ui.pick_kslot % NUSER_KITS); return;
    case A_INIT:
        undo_sound(sel_trk());
        sound_reset(proj.trk[sel_trk()].par, proj.trk[sel_trk()].par[TP_ENGINE]);
        memset(proj.trk[sel_trk()].name, 0, NAME_LEN);
        engine_set_all(sel_trk());
        mark_dirty();
        say("RESET", EG_NAME[proj.trk[sel_trk()].par[TP_ENGINE] % NENGINE]);
        break;
    case A_USB_AUDIO: case A_THEME: case A_LARGE_TYPE: case A_PLAYMODE: case A_FTYPE: case A_FX_HP: case A_FX_LP:
    case A_FX_SEND: case A_PUMP_BY: case A_PUMP_REL: case A_PUMP_ACC: case A_LEVEL: case A_AT_END: case A_GROOVE_TYPE:
    case A_SCALE: case A_AUTOSAVE:
    case A_MIDI_OUT: case A_MIDI_CH: case A_CC_OUT: case A_MIDI_CC: case A_USB_HOST:
    case A_KIT_FILTER:
    case A_CC_IN: case A_MOD_VIEW: case A_CPU: case A_SLOT_X1: case A_SLOT_X2: case A_SLOT_X3: case A_SLOT_X4:
    case A_K1LEVEL: case A_KSWTO: case A_TEMPO: case A_GROOVE_AMT: case A_CONTROL:
    case A_LIGHTS: case A_CLOCK: case A_NOTES:
    case A_ME_TGT1: case A_ME_SUS1: case A_ME_LOOP1: case A_ME_TGT2: case A_ME_SUS2: case A_ME_LOOP2:
        return;   /* (ALGORITHM sets them; SEL
                                                                                    * leaves the list) */
    case A_REMOVE_NOTE: act_remove_note(lst.sel); break;
    case A_RANDOM_SOUNDS: ask("NEW SOUNDS ON T2 TO T8?", do_random_sounds); return;
    case A_PANIC: engine_panic(); say("ALL NOTES OFF", 0); break;
    case A_BT_AUDIO:                             /* (ALGORITHM or SEL: on or off) */
        bt_audio_set(!bt.want);
        say("BT AUDIO", bt.want ? "on" : "off");
        return;
    case A_BT_ADEV: bt_list(1); return;
    case A_BT_MIDI:                              /* (ALGORITHM or SEL: on or off) */
        bt_midi_set(!bt.midi);
        say("BT MIDI", bt.midi ? "on" : "off");
        return;
    case A_BT_DEVICE:
        if (!bt.midi) {
            say_no("BT MIDI OFF", "turn it on first");
            return;
        }
        bt_list(2);
        return;
    case A_BT_DEV: bt_row(); break;
    case A_BT_LOOK:
        if (bt_linking(BTA(state)()) || BTA(state)() == PLAT_BTA_STREAMING)
            BTA(hangup)();                       /* (looking ends the link: the radio does one or the other) */
        BTA(on)(1);
        BTA(scan)(1);
        say("LOOKING", "for headphones");
        return;
    case A_BT_FORGET: {
        char q[32], nm[17];
        if (!BTA(known)(ui.pick_bt, nm))
            return;
        ui.ask_arg = ui.pick_bt;
        s_cat(s_cat(s_cat(q, "FORGET "), nm), "?");
        ask(q, do_bt_forget);
        return;
    }
    case A_BT_DISCONNECT:
        if (btdev_save() == BTDEV_LET_GO)
            say("DISCONNECTED", btdev_name());
        break;
    default: break;
    }
    lst.open = 0;
}
static void list_sel(void)
{
    list_build();
    if (!lst.n)
        return;
    if (lst.row[lst.sel].kind == LK_KNOB || (lst.row[lst.sel].kind == LK_PICK && pick_sets(lst.row[lst.sel].id))) {
        lst.open = 0;                                /* (a setting or a knob: ALGORITHM changed it; SEL is back) */
        return;
    }
    if (lst.row[lst.sel].kind == LK_ACTION || lst.row[lst.sel].kind == LK_PICK)
        action_run(lst.row[lst.sel].id);
}

/* ------------------------------------------------------------- input --- */
static void save_key(int k)
{
    int w = ui.knote[k];
    if (w > 15)
        return;
    if (ui.page >= P_ENGINE && ui.page <= P_PLAYERS3 && !is_aux(sel_trk())) {
        act_save_preset(w);
        return;
    }
    if (w >= NPROJ) {
        say_no("THREE PROJECTS", "white keys 1-3");
        return;
    }
    act_save_slot(w);
}
/* the lock editor (a step held, then EDIT, ENV, FX or LFO): its module's pages, the track's own, d on (round). The same
 * button tapped again: the next (what SELECT did before 2026-12-07) */
static void lock_page_turn(int d)
{
    int g = page_group(ui.lockpg - 1), f = PAGE_BTN[g].first, n = group_n(g), pg = ui.lockpg - 1 - f;
    if (PAGE_BTN[g].btn == B_FX) {               /* the track's own: Character, Insert and Sends */
        f = P_CHARACTER;
        n = 3;
        pg = ui.lockpg - 1 - f;
    }
    if (PAGE_BTN[g].btn == B_EDIT) {             /* EDIT's in the track's own order (knit: Osc 2 second) */
        pg = grp_index(ui.lockpg - 1);
        pg = ((pg < 0 ? 0 : pg + d) % n + n) % n;
        ui.lockpg = (uint8_t)(grp_page(g, pg) + 1);
    } else {
        pg = ((pg + d) % n + n) % n;
        ui.lockpg = (uint8_t)(f + pg + 1);
    }
}
static uint8_t lock_pend;    /* that button down again (1 + it): its next page when let go, unless PRESETS was turned */
/* a page button held down (the first of them), -1: none */
static int held_page_btn(void)
{
    static const uint8_t PB[8] = {B_HOME, B_SEQ, B_EDIT, B_ENV, B_FX, B_LFO, B_ARP, B_GLO};
    for (int i = 0; i < 8; i++)
        if (ui.btn >> PB[i] & 1u)
            return PB[i];
    return -1;
}
/* a page button held and PRESETS turned (2026-12-07, on every page): d pages on through that button's, round both
 * ways. From another button's page: to its group first (as a tap would), then on. A step held: the lock editor's pages
 * only. The button's release then does nothing (btn_used) */
static void held_page_turn(int b, int d)
{
    lock_pend = 0;
    if (ui.held && steps_page(ui.page)) {
        if (ui.lockpg && PAGE_BTN[page_group(ui.lockpg - 1)].btn == b)
            lock_page_turn(d);
        return;
    }
    lst.open = 0;
    for (uint32_t i = 0; i < NPAGE_BTN; i++)
        if (PAGE_BTN[i].btn == b) {
            if (page_group(ui.page) != (int)i)
                page_button(b);
            break;
        }
    if (group_n(page_group(ui.page)) > 1)
        page_turn(d);
    ui.held = 0;
    ui.lockpg = 0;
    ui.chordmode = 0;
}
#define LEARN_REST_MS 400u
static void input(void)
{
    uint32_t btn = plat_buttons(), keys = tk_keys, ch, i;   /* (the keys as the tick saw them: app_tick) */
    int32_t e, ev[NE];
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        int hold = i != B_PLAY;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.any_btn = 1;
            ui.btn_used |= btn & ~m;
            ui.btn_used &= ~m;
            ui.btn_t[i] = plat_ms();
            if (i == B_HOME && ui.ask) {
                ask_end(0);
                ui.btn_used |= m;
                continue;
            }
            if ((i == B_REC || i == B_PLAY) && (ui.btn >> B_SEL & 1u) && !ui.ask) {
                do_undo(i == B_PLAY);
                ui.btn_used |= m | 1u << B_SEL;
                continue;
            }

            if (ui.held && steps_page(ui.page) && (i == B_EDIT || i == B_ENV || i == B_FX || i == B_LFO) &&
                !is_aux(sel_trk())) {
                if (ui.lockpg && PAGE_BTN[page_group(ui.lockpg - 1)].btn == (int)i)
                    lock_pend = (uint8_t)(i + 1u);   /* (its module already open: its next page, on the release) */
                else
                    ui.lockpg = (uint8_t)(1 + (i == B_EDIT ? P_ENGINE : i == B_ENV ? P_ENV
                                           : i == B_FX ? (is_drum(sel_trk()) ? P_SENDS : P_CHARACTER) : P_LFO));
                if (is_drum(sel_trk())) {           /* a kit's locks reach the key the step plays: the one shown
                                                     * if the step has it, else the step's first */
                    const step_t *st = pat_st(&pats, tpat(sel_trk()), step_shown(ui.held_first));
                    if (!kit_has(st, ui.dsound + 1) && kit_first(st))
                        ui.dsound = (uint8_t)(kit_first(st) - 1);
                }
                ui.held_used = 1;
                ui.touched = -1;
                ui.btn_used |= m;
                continue;
            }
            if (ui.page == P_STEPS && i == B_SEQ && is_seqt(sel_trk()) && !is_drum(sel_trk()) &&
                (ui.held || ui.chordmode)) {   /* a tap toggles chord mode; on, it writes past the step's own
                                               * release too, until a tap turns it off again */
                if (!ui.chordmode) {
                    ui.chord_held = ui.held;
                    ui.chord_bar = ui.bar;
                    ui.chord_pat = (uint8_t)cur_pat(sel_trk());
                    ui.chord_pool = (uint8_t)(pl_type(sel_trk()) == PL_RAND);
                }
                ui.chordmode = (uint8_t)!ui.chordmode;
                if (!ui.chordmode)
                    ui.chord_pool = 0;
                ui.chord_down = 0;
                say(ui.chord_pool ? "POOL" : "CHORD", ui.chordmode ? "on" : "off");
                ui.held_used = 1;
                ui.touched = -1;
                ui.btn_used |= m;
                continue;
            }
            if ((i == B_OCTDN || i == B_OCTUP) && sl_oct(i == B_OCTUP ? 1 : -1)) {
                ui.btn_used |= m;
                continue;
            }
            if (i == B_REC && playing() && !ui.ask) {
                rec_down();
                continue;
            }
            if (!hold)
                button_down((int)i);
        } else {
            if (i == B_REC && ui.rec_held) {
                rec_up();
                continue;
            }
            if (lock_pend == i + 1u) {
                lock_pend = 0;
                if (ui.lockpg)
                    lock_page_turn(1);
            }
            if (hold && !(ui.btn_used & m))
                button_up((int)i);
        }
    }
    if ((btn & (1u << B_OCTDN | 1u << B_OCTUP)) == (1u << B_OCTDN | 1u << B_OCTUP))
        ui.btn_used |= 1u << B_OCTDN | 1u << B_OCTUP;
    holds();
    ch = keys ^ ui.keys;
    ui.keys = keys;
    for (i = 0; i < NKEYS; i++)
        if (ch >> i & 1u) {
            if (keys >> i & 1u) {
                ui.btn_used |= btn;
                key_down((int)i);
                tk_settle((int)i);
            } else {
                if (ui.kmode[i] == KM_SAVE) {
                    ui.kmode[i] = KM_NONE;
                    save_key((int)i);
                } else
                    key_up((int)i);
            }
        }
    for (i = 0; i < NE; i++)
        if ((ev[i] = plat_enc((int)i)) != 0) {
            ui.btn_used |= btn;
            ui.tap_n = 0;                        /* (HOME's taps in a row: nothing between them) */
        }
    if (keys || (btn & ~(1u << B_HOME)))
        ui.tap_n = 0;
    if (ctrl_xy()) {                             /* CONTROL X-Y (Setup): the two knobs trade jobs, every one (the lists,
                                                  * tempo, a page button held ...); a knob keeps its own speed (accel) */
        const int32_t sw = ev[EN_SELECT];
        ev[EN_SELECT] = ev[EN_ALGO];
        ev[EN_ALGO] = sw;
    }
    if (btn || keys || ch)
        ui.act_t = plat_ms();
    if (!home_held())
        ui.box_mode = ui.ms_mode = 0;
    if (ui.fn_live || ui.fn_mute) {              /* any other control: FUNC's run over */
        int other = btn != 0 || ch != 0;
        for (i = 0; i < NE; i++)
            other |= (int)i != EN_K1 + 3 && ev[i] != 0;
        if (other)
            ui.fn_live = ui.fn_mute = 0;
    }
    if (ui.box_on && !ui.box_mode && ui.fn_live != FL_ROT)
        box_hug();                               /* (a tapped note's: gone by a key, undo, a list: its box too) */
    if (ui.box_on && ui.box_trk != SONGBOX && (ui.box_trk != sel_trk() || ui.box_pat != cur_pat(sel_trk())))
        ui.box_on = 0;                           /* (another track or pattern: gone) */
    if (ui.box_on && ui.box_trk != SONGBOX && ui.box_end >= tp_len(tpat(sel_trk()))) {   /* (the pattern cut shorter: the box with it) */
        const int last = tp_len(tpat(sel_trk())) - 1;
        ui.box_on = ui.box_c0 <= last;
        ui.box_end = (uint8_t)last;
        ui.box_c1 = (uint8_t)(ui.box_c1 > last ? last : ui.box_c1);
    }
    if (ui.ask)
        return;
    if ((ev[EN_SELECT] || ev[EN_ALGO]) && home_held() && roll_page() && ui.page == P_STEPS && !mm_on() && !lst.open &&
        !ui.roll_keys && !ui.lockpg && !ui.held && !(btn & (1u << B_SEQ | 1u << B_SEL))) {
        box_turn((int)ev[EN_SELECT], (int)ev[EN_ALGO]);
        ev[EN_SELECT] = ev[EN_ALGO] = 0;
    }
    if ((ev[EN_SELECT] || ev[EN_ALGO]) && home_held() && ui.page == P_SONG && !lst.open && !(btn & (1u << B_SEL))) {
        sbox_turn((int)ev[EN_SELECT], (int)ev[EN_ALGO] * (btn >> B_SEQ & 1u ? 4 : 1));
        ev[EN_SELECT] = ev[EN_ALGO] = 0;
    }
    if (ev[EN_ALGO] && home_held() && mm_on() && !lst.open && !ui.roll_keys && !(btn & (1u << B_SEQ | 1u << B_SEL))) {
        ms_turn((int)ev[EN_ALGO]);               /* (the MOD strip's: steps only) */
        ev[EN_ALGO] = 0;
    }
    if (ev[EN_ALGO] && home_held() && ui.page == P_MOD && !lst.open && !(btn & (1u << B_SEL))) {
        if (btn >> B_SEQ & 1u)                   /* (Lanes': SEQ held, a bar a click, as the cursor) */
            ui.btn_used |= 1u << B_SEQ;
        ms_turn((int)ev[EN_ALGO] * (btn >> B_SEQ & 1u ? 16 : 1));
        ev[EN_ALGO] = 0;
    }
    if ((e = ev[EN_SELECT]) != 0) {              /* SELECT steps the tracks (the pages: their buttons), on every page
                                                  * but the piano roll: there its rows (a turn right: down, as down a
                                                  * list), SEQ held: the tracks */
        if (btn >> B_SEL & 1u)
            set_tempo_x10((int)proj.tempo_x10 + accel(EN_SELECT, e) * 10);
        else if (lst.open)
            list_move(e);
        else if (roll_page()) {                  /* the piano roll: its rows, SEQ held: the tracks */
            if (ui.btn >> B_SEQ & 1u)
                editor_track((int)e);
            else
                roll_row((int)e);
        }
        else if (ui.page == P_SETUP)             /* SETUP: the projects, a row a click */
            ui.slot_row = (uint8_t)(clampi(slot_row() + (e > 0 ? 1 : -1), 0, NPROJ - 1) + 1);
        else if (ui.page == P_MOD && mod_sel())  /* Lanes: the tracks (SEQ held too: a held turn from the roll to
                                                  * MD comes back) */
            editor_track((int)e);
        else if (ui.page == P_SONG) {
            if (!song_busy()) {
                if (!(ui.btn >> B_SEQ & 1u))     /* (MOD's row: KNOB 1) */
                    song_row((int)e);
            }
        }
        else
            track_step((int)e);
    }
    if (ev[EN_ALGO])
        ui.val_gone = 0;                         /* (the cursor moved: an overshoot is that step's no more) */
    if ((e = ev[EN_ALGO]) != 0) {                /* ALGORITHM, by context. The song: the cursor a bar (SEQ held: four);
                                                  * SEQ held on the piano roll: the playhead a bar; another page button
                                                  * held: nothing (a hand on it never changes an engine or a value) */
        const int hb = held_page_btn();
        if (ui.page == P_SONG && !lst.open && (hb < 0 || hb == B_SEQ)) {
            if (!song_busy())
                song_cursor((int)e * (hb == B_SEQ ? 4 : 1));
        }
        else if (hb == B_SEQ && roll_page() && !lst.open && !ui.roll_keys)
            roll_jump((int)e);
        else if (hb == B_SEQ && ui.page == P_MOD && mod_sel() && !lst.open)
            cursor_move((int)e, 1);
        else if (hb == B_SEQ && ui.page == P_MIX && !lst.open && learn_page())
            seq_learn(3);                        /* (the level's lane: the knob is ALGORITHM here) */
        else if (hb >= 0 && !(hb == B_SEQ && ui.roll_keys))
            ;
        else if (lst.open)
            list_change(e);
        else if (ui.page == P_SETUP)             /* SETUP: along OPEN, SAVE, NEW */
            ui.slot_act = (uint8_t)clampi(ui.slot_act + (e > 0 ? 1 : -1), 0, NSA - 1);
        else if (ui.page == P_MOD && mod_sel())
            cursor_move((int)e, 0);
        else if (ui.page == P_MIX)               /* the selected track's level (KNOB 4's before, 2026-12-14) */
            knob(3, e);
        else if (glo_tab_n(ui.page)) {           /* GLO's FX and Master: their tabs, round */
            const int n = glo_tab_n(ui.page), i = (glo_tab(ui.page) + (e > 0 ? 1 : n - 1)) % n;
            ui.page = GLO_TAB_PAGE[glo_tab_at(ui.page) + i];
            ui.touched = -1;
        }
        else if (ui.page == P_ENGINE && !is_aux(sel_trk())) {   /* (no EDIT hold: the Engine page's own knob) */
            ui.pick_engine = (uint8_t)eg_step(proj.trk[sel_trk()].par[TP_ENGINE], e > 0 ? 1 : -1);
            if (ui.pick_engine != proj.trk[sel_trk()].par[TP_ENGINE])
                action_run(A_ENGINE);
        } else if (roll_page()) {
            if (ui.roll_keys)                        /* (a note's key held: its length) */
                roll_length((int)e);
            else
                roll_move((int)e);
        }
    }
    if ((e = ev[EN_PRESET]) != 0) {              /* PRESETS: a page button held: its pages; else the page's preset */
        const int hb = held_page_btn();
        if (hb == B_HOME)
            ;
        else if (hb >= 0)
            held_page_turn(hb, (int)e);
        else
            presets(e);
    }
    for (i = 0; i < 4; i++)
        if ((e = ev[EN_K1 + i]) != 0) {
            if (lst.open || (i == 3 && ui.page == P_MIX))   /* (Mix: KNOB 4 empty) */
                continue;
            if (ui.knob_mute == i + 1u) {        /* LEARN's knob, still turning: the Lanes page it went to has its own
                                                  * knob there (PATTERN, LENGTH ...) */
                if (plat_ms() - ui.knob_mute_t < LEARN_REST_MS) {
                    ui.knob_mute_t = plat_ms();
                    continue;
                }
                ui.knob_mute = 0;
            }
            if ((ui.btn >> B_SEQ & 1u) && learn_page()) {   /* SEQ held on a sound page: a lane for this knob */
                seq_learn((int)i);
                ui.knob_mute = (uint8_t)(i + 1u);
                ui.knob_mute_t = plat_ms();
                continue;
            }
            knob((int)i, e);
        }
}

/* ------------------------------------------------------------- lights --- */
#ifdef PLAT_HOST
static uint32_t lit_full, lit_mid, lit_dim;      /* (the keys' lights, for the scripts: bit n note key n) */
#endif
static void leds(void)
{
    uint32_t b = 0, k = 0, dim = 0, mid = 0, i;
    int trk = sel_trk(), rec = recording();
    if (playing())
        b |= 1u << B_PLAY;
    if (rec)
        b |= 1u << B_REC;
    if (ui.dirty)
        b |= 1u << B_SAVE;
    b |= 1u << PAGE_BTN[page_group(ui.page)].btn;
    if (proj.lights) {
        if (ui.page == P_SONG && seq_alt()) {    /* SEQ held on the song, the mix keys: the cursor's track full, the
                                                  * others on mid, the muted dim */
            for (i = 0; i < NTRK; i++)
                if (eng_amix[i] == AMIX_MUTE)
                    dim |= 1u << WHITE_K[i];
                else if ((int)i == song_cur_row())
                    k |= 1u << WHITE_K[i];
                else
                    mid |= 1u << WHITE_K[i];
        } else if (roll_page()) {                /* the piano roll: the keys of what sounds at the playhead; a kit's
                                                  * picked sound's key full */
            const tpat_t *tp = tpat(trk);
            const int at = playing() ? roll_head(trk) : roll_at(trk), len = tp_len(tp), drum = is_drum(trk);
            for (int back = 0; back < len; back++) {   /* (one pass: the steps whose notes reach the playhead) */
                const step_t *st = pat_st(&pats, tp, (at - back + len) % len);
                if (step_empty(st) || (back && !(st->len && step_len_q(st->len) > back * 4)))
                    continue;
                for (i = 0; i < NKEYS; i++) {
                    const int v = drum ? key_sound((int)i) : key_note((int)i);
                    if (drum ? ordinal(BLACK_K, 11, (int)i) >= 0 && kit_has(st, v)
                             : v == st->note[0] || v == st->note[1] || v == st->note[2] || v == st->note[3])
                        mid |= 1u << i;
                }
            }
            if (is_drum(trk))
                k |= 1u << BLACK_K[ui.dsound % 11];
            k |= ui.keys;
        } else if ((steps_page(ui.page) || kit_edit_steps()) && is_seqt(trk)) {   /* (a kit's EDIT pages: its steps too) */
            const tpat_t *tp = tpat(trk);
            int ph = eng_step[trk];
            for (i = 0; i < 16; i++) {
                int s = ui.bar * 16 + (int)i;
                if ((steps_page(ui.page) ? step_on(pat_st(&pats, tp, s), trk) : kit_has(pat_st(&pats, tp, s), ui.dsound + 1)) && s < tp_len(tp))
                    mid |= 1u << WHITE_K[i];         /* (the steps with notes: the mid level, brighter than the glow; a
                                                      * kit's EDIT pages: the steps of the key shown) */
                if (playing() && s == ph)
                    k |= 1u << WHITE_K[i];
            }
            if (is_drum(trk))
                k |= 1u << BLACK_K[ui.dsound % 11];
            k |= ui.keys;
        } else if (ui.page == P_GLFO) {          /* the shared LFO: the tracks it moves, the kit sound (12: all) */
            int ks = proj.trk[AUX_GLFO].par[TP_P1];
            for (i = 0; i < NTRK; i++)
                if (glfo_route() >> i & 1u)
                    k |= 1u << BLACK_K[i];
            k |= 1u << WHITE_K[ks >= 1 && ks <= NDRUM ? ks - 1 : NDRUM];
            k |= ui.keys;
        } else if (ui.page == P_MIX) {           /* Mix's keys: the white ones T1-T8, as the song's mix keys; a kit
                                                  * selected, its sounds on the black ones: the last picked full, the
                                                  * others on mid, the muted (or out of a solo) dim */
            for (i = 0; i < NTRK; i++)
                if (eng_amix[i] == AMIX_MUTE)
                    dim |= 1u << WHITE_K[i];
                else if ((int)i == trk)
                    k |= 1u << WHITE_K[i];
                else
                    mid |= 1u << WHITE_K[i];
            if (trk < NTRK && is_drum(trk)) {
                const uint32_t out = ui.ksolo[trk] ? ~(uint32_t)ui.ksolo[trk] : (uint32_t)mix_keys(trk);
                for (i = 0; i < NDRUM; i++)
                    if (out >> i & 1u)
                        dim |= 1u << BLACK_K[i];
                    else if (i == ui.dsound)
                        k |= 1u << BLACK_K[i];
                    else
                        mid |= 1u << BLACK_K[i];
            }
        } else if (pool_page()) {                /* ARP, random: the pool's notes */
            const uint16_t pool = lane_pool_get(pats.lane, trk, cur_pat(trk));
            for (i = 0; i < NKEYS; i++)
                if (pool >> (key_note((int)i) % 12) & 1u)
                    mid |= 1u << i;
            k |= ui.keys;
        } else {
            k |= ui.keys;
        }
    }
    loom_lights(b, k, proj.lights == 1, (dim | mid) & ~k, rec);
    plat_lights_mid(0, mid & ~k);
#ifdef PLAT_HOST
    lit_full = k;
    lit_mid = mid & ~k;
    lit_dim = dim & ~k & ~mid;
#endif
}

void ui_init(void)
{
    memset(&ui, 0, sizeof ui);
    ui.bar_cut = 0xFF;
    memset(&lst, 0, sizeof lst);
    ui.touched = -1;
    ui.solo_tap_trk = 0xFF;
    bt.want = (uint8_t)((proj.rsv[2] & BT_AUDIO_ON) != 0);   /* (Bluetooth audio as it was: on, the last device) */
    bt.midi = (uint8_t)((proj.rsv[2] & BT_MIDI_OFF) == 0);   /* (Bluetooth MIDI as it was: on unless switched off) */
    bt.boot = 1;
    bt.pin = -1;
#if !FM1B_BT_AUDIO
    sb.on = 0;                                   /* (the stand-in's radio starts off, as the FM-1's at power-on) */
    sb.st = PLAT_BTA_OFF;
#endif
    ui.page = P_STEPS;
    ui.last_roll = 1;
    ui.roll_note = 66;                           /* (F#4: the rows C4 to C5) */
    ui.rem[0] = 60;
    ui.nrem = 1;
    ui.act_t = plat_ms();
    ui.last_inst = (uint8_t)(is_aux(sel_trk()) ? 0 : sel_trk());
    engine_tempo(proj.tempo_x10);
    engine_groove();
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    if (getenv("LOOM_THEME"))                        /* the host's screenshots in another theme */
        proj.rsv[1] = (uint8_t)(THEME_SET | (uint32_t)atoi(getenv("LOOM_THEME")) % NTHEMES);
    theme = THEME_OF_PROJ();
#endif
    lcd_fill(0, 0, 240, 240, K_BG);
}

/* autosave: a change is saved AUTOSAVE_MS after the last touch, when stopped and silent (a flash write cuts the
 * audio: no voice sounding, the output under -60 dB for about half a second, tails and echoes gone), not recording,
 * nothing asked or typed, and the project has a slot; quietly ("unsaved" goes) */
#define AUTOSAVE_MS 3000u
#define AUTOSAVE_QUIET 90u                       /* blocks of quiet (256 samples: about 0.5 s) */
static void autosave(void)
{
    if (!ui.dirty || (proj.rsv[2] & AUTOSAVE_OFF) || proj_slot >= NPROJ || playing() || seq.rec || seq.rec_wait || ui.ask || lst.open ||
        ui.btn || ui.keys || plat_ms() - ui.act_t < AUTOSAVE_MS || eng_voices || eng_quiet < AUTOSAVE_QUIET)
        return;
    if (project_save(proj_slot) == 0)
        ui.dirty = 0;
    else
        ui.act_t = plat_ms();                    /* (a failed or held write: try again later) */
}
void ui_frame(void)
{
    input();
    sl_tick();
    tk_predict();
    bt_poll();
    if (ui.chordmode && (ui.page != P_STEPS || !is_seqt(sel_trk()) || is_drum(sel_trk()) ||
                         (pl_type(sel_trk()) == PL_RAND) != ui.chord_pool)) {
        ui.chordmode = 0;                        /* (chord mode lives on a melodic track's Steps page only: any way off
                                                  * it, SELECT to Bar, an engine turned kit, ends it) */
        ui.chord_pool = 0;
    }
    if (playing() != ui.playing) {
        ui.playing = (uint8_t)playing();
        if (!ui.playing) {
            rec_off();
            if (!ui.roll_free)                   /* (the piano roll's view as it was before PLAY, unless the cursor */
                ui.roll_first = ui.roll_kept;    /* was moved meanwhile) */
            ui.roll_free = 0;
            ui.lane_free = 0;
            ui.song_first = ui.song_kept;
        } else {
            ui.roll_kept = ui.roll_first;
            ui.roll_free = 0;
            ui.lane_free = 0;
            ui.song_kept = ui.song_first;
        }
    }
    take_tick();
    if (mod_sel() && steps_page(ui.page)) {      /* (no pattern editor on MOD: a project saved on its row) */
        ui.page = P_SONG;
        ui.song_mod = 1;
    }
    cc_out_mutes();
    mix_send();
    kits_check();
    if (ui.page == P_SONG || mod_sel())
        ui.rec_armed = 0;                        /* (REC there records a block at once: nothing waits armed) */
    if (steps_page(ui.page) && !ui.last_roll && !playing())
        roll_from_song();                        /* (just here from the song) */
    else if (roll_page() && ui.roll_trk != sel_trk() && !playing())
        roll_track_in();
    if (roll_page())
        ui.roll_trk = (uint8_t)sel_trk();
    {                                            /* (each button's page: page_button_go) */
        int g = page_group(ui.page);
        if (ui.page == P_MOD)
            g = 1;                               /* (Lanes: SEQ's) */
        if (g < 8)
            ui.last_pg[g] = ui.page;
        if (glo_tab_n(ui.page))                  /* (GLO's FX and Master: each its tab) */
            ui.glo_tab[glo_sec(ui.page) - GLS_FX] = ui.page;
    }
    if (ui.page != P_SETUP)                      /* (SETUP's projects: back on the open one, OPEN) */
        ui.slot_row = ui.slot_act = 0;
    if (ui.page == P_SONG || steps_page(ui.page))
        ui.last_roll = ui.page != P_SONG;
    eng_midi_trk = (uint8_t)inst_trk();          /* channels 12-16's track, for midi_track() in the interrupt */
    cc_in_drain();                               /* MIDI in: the CC map (midicc.c) */
    sl_tick();                                   /* (a Program Change may have taken the Slices page away) */
    if (seq.rec && playing() && steps_page(ui.page) && !roll_page() && is_seqt(sel_trk()) && !ui.held &&
        eng_step[sel_trk()] / 16 != ui.bar) {    /* live recording: the bar shown follows the playhead (the user,
                                                  * 2026-12-04: a take that grows the pattern shows its new bars) */
        ui.bar = ui.bar_want = (uint8_t)(eng_step[sel_trk()] / 16);
        ui.bar_cut = 0xFF;
    }
    for (int t = 0; t < NTRK; t++)               /* each synth track's group for the sequencer and the engine */
        seq.t[t].perc = (uint8_t)(proj.trk[t].rsv[3] >> GRP_SHIFT & 3u);
    for (int t = 0; t < NTRK; t++)               /* (and its arp's KEYS) */
        seq.player[t].arp_chords = (uint8_t)arp_chords(t);
    if (pat_no_room) {                           /* a step written with no page free (pattern.c pat_stw): it went nowhere */
        pat_no_room = 0;
        say_no("NO ROOM", "the patterns are full");
    }
    if (seq.crop_dirty) {                        /* a queued loop reached its bar line */
        seq.crop_dirty = 0;
        mark_dirty();
    }
    seq.rec_target = (uint8_t)inst_trk();   /* where live recording writes */
    seq.rec_auto = (uint8_t)(rec_mode() == 0);
    seq.rec_replace = (uint8_t)(rec_mode() == 2);
    seq.rec_extend = (uint8_t)(rec_mode() == 3);
    if (roll_page())
        roll_follow();                           /* (the grid after the playhead) */
    if (ui.mm_par && ui.mm_par != MM_VEL && ui.mm_trk == sel_trk() && ui.mm_pat == cur_pat(sel_trk()) &&
        !knob_of_sound(sel_trk(), ui.mm_par - 1))
        mm_resound();
    {                                            /* (another sound: the selection's velocities are its own) */
        static uint8_t ms_snd;
        if (ms_snd != ui.dsound) {
            ms_snd = ui.dsound;
            ms_par = 0;
        }
    }
    if (ui.mm_par && !mm_on())                   /* (another page, track or pattern, the lane gone: MOD off) */
        ui.mm_par = 0;
    if (ui.ms_on && ui.ms_own != dots_on())      /* (MOD off, another page or MOD pattern, no lane: its selection) */
        ui.ms_on = 0;
    if (ui.ms_on && ui.ms_c1 >= dots_len()) {    /* (the pattern cut shorter) */
        const int last = dots_len() - 1;
        ui.ms_on = ui.ms_c0 <= last;
        ui.ms_c1 = (uint8_t)last;
        ms_par = 0;
    }
    if (ui.page == P_MOD)                        /* (Lanes' view after its cursor, playing after the playhead) */
        ui.lane_first = (uint8_t)view_follow(ui.lane_first, playing() && !ui.lane_free && seq.mod_pat == mod_pat_now()
                                             ? seq.mod_pos : lane_at(), lane_vis(), mod_len_now());
    if ((ui.btn >> B_SEQ & 1u) && learn_page() && plat_ms() - ui.btn_t[B_SEQ] >= HOLD_MS) {
        ui.btn_used |= 1u << B_SEQ;              /* (held: letting go turns no page) */
        if (!ui.learn_said || plat_ms() >= ui.msg_until) {   /* (at once, over an older message; again after
                                                              * a lane's own) */
            say(LEARN_MSG, 0);
            ui.learn_said = 1;
        }
    } else if (!(ui.btn >> B_SEQ & 1u)) {
        ui.learn_said = 0;
        if (ui.msg_until > plat_ms() && s_eq(ui.msg[0], LEARN_MSG))
            ui.msg_until = 0;
    }
    if (ui.page == P_SONG)
        ui.song_first = (uint8_t)view_follow(ui.song_first, playing() && (song_len(&pats.song) || seq.block_sub) ? seq.bar :
                                             ui.song_bar, SG_BARS, NBARS);
    if (ui.page == P_SONG && !mod_sel() && sel_trk() < NTRK)   /* the rows scroll only as the cursor would leave them */
        ui.song_top = (uint8_t)clampi(ui.song_top, sel_trk() - SG_ROWS + 1 > 0 ? sel_trk() - SG_ROWS + 1 : 0,
                                      sel_trk() < NTRK - SG_ROWS ? sel_trk() : NTRK - SG_ROWS);
    if (glo_held())
        ui.btn_used |= 1u << B_GLO;              /* (its second knobs seen: no next section) */
    if (arp_alt())
        ui.btn_used |= 1u << B_ARP;              /* (arp+'s seeds seen: no next page) */
    for (int t = 0; t < NTRK; t++)               /* arp+: a key outside the pool was pressed (it plays nothing) */
        if (seq.player[t].ax_out) {
            seq.player[t].ax_out = 0;
            say_no("NOTE NOT IN POOL", "ignored");
        }
    if (seq_alt())
        ui.btn_used |= 1u << B_SEQ;              /* (the other knobs seen: letting go turns no page) */
    ink_follow();
    autosave();
    mod_take();                                  /* (MOD VIEW: the engine's values for this frame's pictures) */
    draw_header();
    draw_page();
    draw_rec_strip();
    draw_foot_blank();
    if (!lst.open) {
        draw_tag();
        draw_knobs();
    }
    leds();
    ui.frame++;
}

void ui_input_only(void)
{
    input();
    sl_tick();
    tk_predict();                                /* (what each key plays next: the tick's) */
}
void ui_redraw(void)                             /* every band drawn again at the next frame (their signatures forgotten) */
{
    for (uint32_t i = 0; i < sizeof ui.sig / sizeof ui.sig[0]; i++)
        ui.sig[i] = 0;
}
