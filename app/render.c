/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8's render for the WAV export page (app/web/export; the browser build only, app/web.c exports it): a slot
 * opened as GLO's list opens it, then its song played once from the top to its end. The audio is fm1-base's
 * web_render. */

int loom_render_open(int slot)                   /* slot 0..2 loaded: its song's bars, or -1 (empty slot) */
{
    if (slot < 0 || slot >= NPROJ || !project_exists(slot))
        return -1;
    ui.ask_arg = (uint8_t)slot;
    do_load_proj();
    return song_len(&pats.song);
}
uint32_t loom_render_scenes(void) { return 0; }  /* (scenes are gone: the page offers the song alone) */
static int render_song(int scene, int loops)     /* the song once (scene, loops: from before). Its bars */
{
    (void)scene;
    (void)loops;
    pats.song.flags = SG_STOP;                   /* (once: its end stops the transport; the wasm is thrown away) */
    return song_len(&pats.song);
}
int loom_render_start(int scene, int loops)      /* plays it: its bars */
{
    const int bars = render_song(scene, loops);
    ui.rec_armed = 0;                            /* (no count-in, no recording) */
    if (bars)
        seq_start_song(&seq, 0);
    return bars;
}
/* the song still going (or about to start): its end stops the transport at its last bar line (seq.c six_tick);
 * the tail is rendered after */
int loom_render_playing(void) { return seq.playing || seq.req_start; }

/* ---- the notes as written, for a MIDI file: the patterns' own, in the song's order, nothing played. Every step
 * plays, whatever its chance, condition or tricks; no groove, conductor, players or weave. Times in RM_SIX a sixteenth
 * (384 a quarter: a step's nudge, 1/24 of it, is whole at every scale, the half's too, where it moves half as far) */
#define RM_SIX 96u
typedef struct { uint32_t at, len; uint8_t note, vel, rsv[2]; } rm_ev_t;   /* (12 bytes: render.js reads them) */
static rm_ev_t rm_ev[32 * NDRUM * 2];            /* a bar of a track: half-sixteenth steps of every sound */
/* track t's notes in bar k of the song: how many, in rm_ev. As the sequencer: a block starts its pattern's loop at
 * its first bar */
static int render_midi(int t, int k)
{
    static const uint8_t HALVES[NTS] = {1, 2, 4, 6, 8, 10, 12, 16, 32};
    static const uint8_t GM[NDRUM] = {36, 38, 42, 46, 39, 45, 50, 63, 70, 67, 75};   /* (seq.c GM_DRUM) */
    const int kit = t >= 0 && t < NTRK && proj.trk[t].par[TP_ENGINE] == EG_DRUMLINE;
    uint32_t from, at, to, step, len;
    int n = 0, pat, f, e, a, b;
    const tpat_t *p;
    if (t < 0 || t >= NTRK || (pat = song_at(&pats.song, t, k, &a, &b)) < 0)
        return 0;
    from = (uint32_t)a * 16u * RM_SIX;
    at = (uint32_t)k * 16u * RM_SIX;
    to = at + 16u * RM_SIX;
    p = &pats.pat[t][pat];
    step = RM_SIX / 2u * HALVES[p->scale < NTS ? p->scale : TS_1];
    pat_loop(p, &f, &e);
    for (uint32_t j = (at - from) / step; from + j * step < to + step; j++) {   /* (a nudge: half a step at most. A step
                                                  * is the slot's it sounds in, as one early before a new pattern) */
        const int q = f + (int)(j % (uint32_t)(e - f));
        const step_t *st = pat_st(&pats, p, q);
        const int32_t nd = (int32_t)(step / 24u) * st->nudge / (step == RM_SIX / 2u ? 2 : 1);
        const uint32_t on = from + j * step + (uint32_t)(j || nd > 0 ? nd : 0);   /* (the first can't start early) */
        if (step_empty(st) || on < at || on >= to)
            continue;
        len = st->len ? (uint32_t)step_len_q(st->len) * step / 4u : step * (p->nlen > 100 ? 100u : p->nlen) / 100u;
        for (int i = 0; i < (kit ? NDRUM : SN); i++) {
            int note = kit ? (kit_has(st, i + 1) ? GM[i] : 0) : st->note[i], v = st->vel ? st->vel : 100;
            if (!note || note > 127 || n >= (int)(sizeof rm_ev / sizeof rm_ev[0]))
                continue;
            if (kit) {                               /* a sound's own velocity */
                const int l = lane_find(pats.lane, t, pat, LANE_VEL0 + i, q);
                if (l >= 0 && pats.lane[l].val[LV(q)] != LOCK_NONE)
                    v = pats.lane[l].val[LV(q)];
            }
            rm_ev[n].at = on;
            rm_ev[n].len = len ? len : 1u;
            rm_ev[n].note = (uint8_t)note;
            rm_ev[n++].vel = (uint8_t)(v < 1 ? 1 : v > 127 ? 127 : v);
        }
    }
    return n;
}
