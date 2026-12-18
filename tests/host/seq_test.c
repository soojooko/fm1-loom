/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8 sequencer tests: a recording sink logs every event with its sample time; each test builds a
 * pattern, runs the sequencer the way the engine does (seq_until_event / seq_advance) and checks the
 * log. Prints "ok name" per test; exits 1 on the first failure. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "seq.h"
#include "fx.h"                      /* (MS_DFILT: a MOD lane on the master's drums filter) */

enum { E_ON, E_OFF, E_DRUM, E_LOCK, E_BEND, E_MIDI, E_STEP, E_METRO, E_PAN, E_DOFF };
typedef struct {
    int kind;
    uint32_t t;
    int trk, a, b, c;
    uint32_t tag;
} ev_t;
#define NEV 20000
static ev_t ev[NEV];
static int nev;
static uint32_t now;
uint32_t pat_lock(void) { return 0; }   /* (pattern.c's page lock: no interrupt here) */
void pat_unlock(uint32_t f) { (void)f; }
static patterns_t P;
static uint8_t par[NALLTRK][NTP];
static seq_t S;
static const char *cur = "";

static void log_ev(int kind, int trk, int a, int b, int c, uint32_t tag)
{
    if (nev < NEV) {
        ev_t *e = &ev[nev++];
        e->kind = kind;
        e->t = now;
        e->trk = trk;
        e->a = a;
        e->b = b;
        e->c = c;
        e->tag = tag;
    }
}
static void s_on(void *x, int trk, int note, int vel, int glide, uint32_t tag) { (void)x; log_ev(E_ON, trk, note, vel, glide, tag); }
static void s_off(void *x, int trk, uint32_t tag) { (void)x; log_ev(E_OFF, trk, 0, 0, 0, tag); }
static void s_drum(void *x, int trk, int sound, int vel, int pitch, int sh, int lg)
{
    (void)x;
    log_ev(E_DRUM, trk, sound, vel, pitch, (uint32_t)(sh | lg << 1));
}
static void s_lock(void *x, int trk, int param, int val) { (void)x; log_ev(E_LOCK, trk, param, val, 0, 0); }
static void s_bend(void *x, int trk, int cents) { (void)x; log_ev(E_BEND, trk, cents, 0, 0, 0); }
static void s_midi(void *x, uint8_t st, uint8_t d1, uint8_t d2) { (void)x; log_ev(E_MIDI, -1, st, d1, d2, 0); }
static void s_step(void *x, int trk, int step) { (void)x; log_ev(E_STEP, trk, step, 0, 0, 0); }
static void s_metro(void *x, int acc) { (void)x; log_ev(E_METRO, -1, acc, 0, 0, 0); }
static void s_pan(void *x, int trk, int pan) { (void)x; log_ev(E_PAN, trk, pan, 0, 0, 0); }
static void s_drum_off(void *x, int trk, int sound) { (void)x; log_ev(E_DOFF, trk, sound, 0, 0, 0); }
static const seq_sink_t sink = {s_on, s_off, s_drum, s_lock, s_bend, s_midi, s_step,
                                s_metro, s_pan, s_drum_off, 0};

static void fail(const char *what)
{
    int i;
    printf("FAIL %s: %s\n", cur, what);
    for (i = 0; i < nev && i < 400; i++)
        if (ev[i].kind != E_STEP)
        printf("  %6u kind %d trk %d a %d b %d c %d tag %x\n", ev[i].t, ev[i].kind, ev[i].trk, ev[i].a, ev[i].b, ev[i].c,
               ev[i].tag);
    exit(1);
}
#define CHECK(c) do { if (!(c)) fail(#c); } while (0)

static uint8_t sc_mod[4];             /* the MOD tests' choices of MOD pattern (once each a scene's) */
static void reset(void)
{
    int t;
    patterns_init(&P);
    memset(sc_mod, 0, sizeof sc_mod);
    memset(par, 0, sizeof par);
    for (t = 0; t < NTRK; t++)
        par[t][TP_ENGINE] = EG_KNIT;
    seq_init(&S, &P, par);
    S.clock = SEQ_CLK_INTERNAL;
    nev = 0;
    now = 0;
}

static void run(uint32_t n)
{
    while (n) {
        uint32_t k = seq_until_event(&S, n);
        now += k;
        seq_advance(&S, k, &sink);
        n -= k;
    }
}
static void run_to(uint32_t t) { run(t > now ? t - now : 0); }
static void mrun(uint32_t n);
static void run_blocks(uint32_t n)    /* as engine_render: a block (256) at a time, each split at its events */
{
    while (n) {
        uint32_t b = n < 256u ? n : 256u;
        run(b);
        n -= b;
    }
}
static void start(void)
{
    now = 0;
    seq_start(&S, 1);
    seq_advance(&S, 0, &sink);
}
static void stop(void)
{
    seq_stop(&S);
    seq_advance(&S, 0, &sink);
}
#define L16 5512u                     /* a sixteenth at 120 BPM: 5512.5 samples */
static int near(uint32_t t, uint32_t want, uint32_t tol) { return t + tol >= want && t <= want + tol; }
static step_t *st(int trk, int step) { return pat_stw(&P, &P.pat[trk][0], step); }
static void note(int trk, int step, int n, int vel)   /* (a kit track's: sound n added to the step's) */
{
    if (trk < NTRK && par[trk][TP_ENGINE] == EG_DRUMLINE)
        kit_add(st(trk, step), n);
    else
        st(trk, step)->note[0] = (uint8_t)n;
    st(trk, step)->vel = (uint8_t)vel;
}
static int count(int kind, int trk)
{
    int i, n = 0;
    for (i = 0; i < nev; i++)
        n += ev[i].kind == kind && (trk < 0 || ev[i].trk == trk);
    return n;
}
static ev_t *nth(int kind, int trk, int k)
{
    int i;
    for (i = 0; i < nev; i++)
        if (ev[i].kind == kind && (trk < 0 || ev[i].trk == trk) && k-- == 0)
            return &ev[i];
    return 0;
}
static ev_t *on_n(int k) { return nth(E_ON, 0, k); }
static int midi_n(int status)         /* the MIDI messages with this status byte (0x90 | ch, 0x80 | ch) */
{
    int i, n = 0;
    for (i = 0; i < nev; i++)
        n += ev[i].kind == E_MIDI && ev[i].a == status;
    return n;
}
static ev_t *off_of(const ev_t *on)   /* the off of this note on (the first off with its tag after it) */
{
    int i;
    for (i = (int)(on - ev) + 1; i < nev; i++)
        if (ev[i].kind == E_OFF && ev[i].trk == on->trk && ev[i].tag == on->tag)
            return &ev[i];
    return 0;
}

/* ------------------------------------------------------------- the tests --- */
static void t_timing(void)
{
    cur = "timing";
    reset();
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    start();
    run(3 * L16);
    CHECK(on_n(0) && on_n(0)->t == 0 && on_n(0)->a == 60);
    CHECK(on_n(1) && near(on_n(1)->t, L16, 1) && on_n(1)->a == 62);
    CHECK(nth(E_STEP, 0, 0)->t == 0 && nth(E_STEP, 0, 1)->a == 1);
    /* the next pass: step 1 again at 16 sixteenths, exact to the sample (Q8 carries) */
    run(14 * L16 + 40);
    CHECK(on_n(2) && near(on_n(2)->t, 16 * 5512 + 8, 1));
    printf("ok %s\n", cur);
}

static void t_scale(void)
{
    cur = "scale";
    reset();
    P.pat[0][0].scale = TS_2;
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    start();
    run(3 * L16);
    CHECK(on_n(1) && near(on_n(1)->t, 2 * L16 + 1, 1));
    reset();
    P.pat[0][0].scale = TS_HALF;
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    start();
    run(L16);
    CHECK(on_n(1) && near(on_n(1)->t, L16 / 2, 1));
    printf("ok %s\n", cur);
}

/* grooves: the project's type and signed amount */
static void t_groove(void)
{
    int i, ons;
    cur = "groove";
    reset();
    S.groove_type = GR_SWING;
    S.groove_amt = 99;          /* the upbeats half a sixteenth late */
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    note(0, 2, 64, 100);
    start();
    run(3 * L16);
    CHECK(near(on_n(1)->t, L16 + L16 / 2, 2));
    CHECK(near(on_n(2)->t, 2 * L16 + 1, 1));
    /* +50: a quarter sixteenth, the old swing 75 % */
    reset();
    S.groove_type = GR_SWING;
    S.groove_amt = 50;
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    start();
    run(3 * L16);
    CHECK(near(on_n(1)->t, L16 + L16 / 4, 24) && on_n(1)->b == 100);   /* swing leaves the velocity */
    /* -50: the same, early */
    reset();
    S.groove_type = GR_SWING;
    S.groove_amt = -50;
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    start();
    run(3 * L16);
    CHECK(near(on_n(1)->t, L16 - L16 / 4, 24));
    /* stretch at the full amount: beat 2 two ticks early, beat 4 four ticks late, both 10 louder; -99 mirrors
     * the timing, the velocity stays */
    reset();
    S.groove_type = GR_STRETCH;
    S.groove_amt = 99;
    note(0, 4, 60, 100);
    note(0, 8, 62, 100);
    note(0, 12, 64, 100);
    start();
    run(13 * L16);
    CHECK(near(on_n(0)->t, 4 * L16 + 2 - 2 * (L16 / 24), 3) && on_n(0)->b == 110);
    CHECK(near(on_n(1)->t, 8 * L16 + 4, 3) && on_n(1)->b == 100);
    CHECK(near(on_n(2)->t, 12 * L16 + 6 + 4 * (L16 / 24), 3) && on_n(2)->b == 110);
    reset();
    S.groove_type = GR_STRETCH;
    S.groove_amt = -99;
    note(0, 4, 60, 100);
    note(0, 12, 64, 100);
    start();
    run(13 * L16);
    CHECK(near(on_n(0)->t, 4 * L16 + 2 + 2 * (L16 / 24), 3) && on_n(0)->b == 110);
    CHECK(near(on_n(1)->t, 12 * L16 + 6 - 4 * (L16 / 24), 3) && on_n(1)->b == 110);
    /* weave, not random: the "and" of 1 and 3 eight ticks late and 6 louder, of 2 and 4 four ticks early and 6
     * softer, the rest on the grid; -99 swaps early and late, the velocity stays; two runs agree */
    for (i = 0; i < 2; i++) {
        int k, amt = i ? -99 : 99;
        static const int ST[6] = {0, 2, 4, 6, 10, 14}, TK[6] = {0, 8, 0, -4, 8, -4}, VE[6] = {100, 106, 100, 94, 106, 94};
        int pass;
        for (pass = 0; pass < 2; pass++) {
            reset();
            S.groove_type = GR_WEAVE;
            S.groove_amt = (int8_t)amt;
            for (k = 0; k < 6; k++)
                note(0, ST[k], 60 + k, 100);
            start();
            run(16 * L16);
            CHECK(count(E_ON, 0) == 6);
            for (k = 0; k < 6; k++) {
                int tk = amt > 0 ? TK[k] : -TK[k];
                CHECK(near(on_n(k)->t, (uint32_t)((int32_t)(ST[k] * L16) + ST[k] / 2 + tk * (int32_t)L16 / 24), 3));
                CHECK(on_n(k)->b == VE[k]);
            }
        }
    }
    /* accent: the velocity table scaled by the amount */
    reset();
    S.groove_type = GR_ACCENT;
    S.groove_amt = 50;
    note(0, 0, 60, 100);
    note(0, 1, 60, 100);
    start();
    run(2 * L16);
    CHECK(on_n(0)->b == 110 && on_n(1)->b == 97);
    /* a random type rolls per hit within its range: drunk at 99 lands within +-6 ticks and +-20 velocity */
    reset();
    S.groove_type = GR_DRUNK;
    S.groove_amt = 99;
    tp_len_set(&P.pat[0][0], 1);
    note(0, 0, 60, 100);
    start();
    run(40 * L16);
    ons = count(E_ON, 0);
    CHECK(ons >= 39 && ons <= 41);
    for (i = 1; i < ons; i++) {
        uint32_t want = (uint32_t)i * L16 + (uint32_t)i / 2u;
        CHECK(near(on_n(i)->t, want, 6 * (L16 / 24) + 3));
        CHECK(on_n(i)->b >= 80 && on_n(i)->b <= 120);
    }
    /* no amount: straight, whatever the type */
    reset();
    S.groove_type = GR_DRUNK;
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    start();
    run(2 * L16);
    CHECK(near(on_n(1)->t, L16, 1) && on_n(1)->b == 100);
    /* a nudge: +12 ticks = half a step late */
    reset();
    note(0, 1, 60, 100);
    st(0, 1)->nudge = 12;
    start();
    run(2 * L16);
    CHECK(near(on_n(0)->t, L16 + L16 / 2, 2));
    printf("ok %s\n", cur);
}

static void t_length(void)
{
    cur = "length";
    reset();
    note(0, 0, 60, 100);
    note(0, 4, 62, 100);
    st(0, 4)->len = 2;
    note(0, 8, 64, 100);
    st(0, 8)->len = 8;
    start();
    run(12 * L16);
    CHECK(nth(E_OFF, 0, 0) && near(nth(E_OFF, 0, 0)->t, L16 / 2, 1));              /* the pattern's: 50 % of a step */
    CHECK(near(nth(E_OFF, 0, 1)->t, 4 * L16 + L16 / 2, 2));                        /* half a step */
    CHECK(near(nth(E_OFF, 0, 2)->t, 10 * L16 + 5, 2) && nth(E_OFF, 0, 2)->tag == on_n(2)->tag);   /* two steps */
    /* the pattern's note length as a percentage: 100 = a whole step, 25 = a quarter */
    P.pat[0][0].nlen = 100;
    stop();
    nev = 0;
    start();
    run(2 * L16);
    CHECK(near(nth(E_OFF, 0, 0)->t, L16, 1));
    P.pat[0][0].nlen = 25;
    stop();
    nev = 0;
    start();
    run(2 * L16);
    CHECK(near(nth(E_OFF, 0, 0)->t, L16 / 4, 1));
    printf("ok %s\n", cur);
}

/* patterns past 64 steps (format 37): their steps on pages from the pool, a page for each quarter with steps; locks on
 * pages too (a lane each), handed on at a page's end; a full pool, and a page past a pattern's length taken back */
static void t_pages(void)
{
    ev_t *on, *lk;
    tpat_t *tp = &P.pat[0][0];
    int k, i, n20 = 0, n90 = 0, nfree = 0;
    cur = "pages";
    reset();
    tp_len_set(tp, 256);
    CHECK(tp_len(tp) == 256 && tp->nst == 0);
    note(0, 0, 60, 100);
    note(0, 10, 61, 100);
    note(0, 100, 62, 100);
    note(0, 200, 63, 100);
    note(0, 255, 64, 100);
    CHECK(pat_pages_free(&P) == NPAGE - 3 && pat_has(tp, 0) && pat_has(tp, 64) && !pat_has(tp, 128) && pat_has(tp, 192));
    k = lane_alloc(P.lane, 0, 0, TP_CUT, 10);    /* a lock on step 11 (page 1) and one on step 201 (page 4) */
    P.lane[k].val[LV(10)] = 20;
    k = lane_alloc(P.lane, 0, 0, TP_CUT, 200);
    P.lane[k].val[LV(200)] = 90;
    CHECK(lane_count(P.lane) == 2 && step_has_lock(P.lane, 0, 0, 200) && !step_has_lock(P.lane, 0, 0, 72) &&
          lane_find(P.lane, 0, 0, TP_CUT, 200) == k && lane_find(P.lane, 0, 0, TP_CUT, 130) < 0);
    start();
    run(257 * L16);
    CHECK(count(E_ON, 0) == 6);
    on = on_n(2);
    CHECK(on && on->a == 62 && near(on->t, 100 * L16 + 50, 4));
    on = on_n(4);
    CHECK(on && on->a == 64 && near(on->t, 255 * L16 + 127, 4));
    on = on_n(5);                                /* round to step 1 */
    CHECK(on && on->a == 60 && near(on->t, 256 * L16 + 128, 4));
    for (i = 0; i < nev; i++) {
        lk = &ev[i];
        if (lk->kind != E_LOCK || lk->a != TP_CUT)
            continue;
        n20 += lk->b == 20 && near(lk->t, 10 * L16 + 5, 2);
        n90 += lk->b == 90 && near(lk->t, 200 * L16 + 100, 2);
        nfree += lk->b == LOCK_NONE;             /* (steps 101 and 256 play unlocked: the knob's value back) */
    }
    CHECK(n20 == 1 && n90 == 1 && nfree == 2);
    stop();
    /* a copy: its own pages; freeing the first leaves it whole */
    reset();
    tp_len_set(&P.pat[1][0], 192);
    pat_stw(&P, &P.pat[1][0], 150)->note[0] = 70;
    CHECK(pat_copy(&P, &P.pat[1][1], &P.pat[1][0]) == 0 && tp_len(&P.pat[1][1]) == 192 &&
          pat_st(&P, &P.pat[1][1], 150)->note[0] == 70 && P.pat[1][1].pg[2] && P.pat[1][1].pg[2] != P.pat[1][0].pg[2]);
    pat_free(&P.pat[1][0]);
    CHECK(pat_st(&P, &P.pat[1][1], 150)->note[0] == 70 && step_empty(pat_st(&P, &P.pat[1][0], 150)) &&
          pat_pages_free(&P) == NPAGE - 1);
    /* the pool full: a write goes nowhere (pat_no_room) till a page past some pattern's length can be taken back */
    reset();
    for (k = 0; k < NSEQT * NPATT - 1; k++)
        pat_stw(&P, &P.pat[k / NPATT][k % NPATT], 0)->note[0] = 60;
    tp_len_set(&P.pat[7][7], 128);
    pat_stw(&P, &P.pat[7][7], 70)->note[0] = 61;
    CHECK(pat_pages_free(&P) == 0 && !pat_no_room);
    pat_stw(&P, tp, 64)->note[0] = 62;
    CHECK(pat_no_room && !pat_has(tp, 64) && step_empty(pat_st(&P, tp, 64)));
    pat_no_room = 0;
    tp_len_set(&P.pat[7][7], 64);                /* its second page past its length: kept, till needed */
    CHECK(pat_has(&P.pat[7][7], 70));
    pat_stw(&P, tp, 64)->note[0] = 62;
    CHECK(!pat_no_room && pat_has(tp, 64) && !pat_has(&P.pat[7][7], 70) && pat_st(&P, tp, 64)->note[0] == 62 &&
          step_empty(pat_st(&P, tp, 70)));
    printf("ok %s\n", cur);
}

static void t_long_page(void)          /* a note held past its page: step 16 to 20 of a 32-step pattern */
{
    ev_t *on;
    cur = "long_page";
    reset();
    tp_len_set(&P.pat[0][0], 32);
    note(0, 15, 60, 100);
    st(0, 15)->len = 20;              /* five steps */
    start();
    run(24 * L16);
    on = on_n(0);
    CHECK(on && near(on->t, 15 * L16 + 7, 4));
    CHECK(off_of(on) && near(off_of(on)->t, 20 * L16 + 10, 6));
    /* longer than sixteen steps (whole steps past them), and round from the pattern's end to its start */
    CHECK(step_len_q(step_len_code(20 * 4)) == 80 && step_len_code(64 * 4) == 112 && step_len_q(112) == 256);
    /* past 64 steps, whole beats up to 256 (format 37): 65 steps round up to 68, 256 is the longest */
    CHECK(step_len_q(step_len_code(65 * 4)) == 68 * 4 && step_len_code(256 * 4) == LEN_MAX && step_len_q(LEN_MAX) == 1024);
    CHECK(step_len_code(2000 * 4) == LEN_MAX && step_len_q(step_len_code(200 * 4)) == 200 * 4);
    stop();
    reset();
    tp_len_set(&P.pat[0][0], 32);
    note(0, 0, 60, 100);
    st(0, 0)->len = (uint8_t)step_len_code(20 * 4);
    note(0, 28, 62, 100);
    st(0, 28)->len = (uint8_t)step_len_code(8 * 4);
    start();
    run(40 * L16);
    on = on_n(0);
    CHECK(on && on->a == 60 && off_of(on) && near(off_of(on)->t, 20 * L16 + 10, 8));
    on = on_n(1);
    CHECK(on && on->a == 62 && off_of(on) && near(off_of(on)->t, 36 * L16 + 18, 10));
    printf("ok %s\n", cur);
}

static void t_chord(void)
{
    cur = "chord";
    reset();
    st(0, 0)->note[0] = 60;
    st(0, 0)->note[1] = 64;
    st(0, 0)->note[2] = 67;
    st(0, 0)->note[3] = 71;
    st(0, 0)->vel = 90;
    start();
    run(2 * L16);
    CHECK(count(E_ON, 0) == 4 && count(E_OFF, 0) == 4);
    CHECK(on_n(3)->a == 71 && on_n(3)->b == 90 && on_n(0)->tag != on_n(3)->tag);
    printf("ok %s\n", cur);
}

/* a pattern's saved loop: it starts at the loop's first step and wraps at its end, the rest of the pattern kept */
static void t_loop(void)
{
    int i;
    cur = "loop";
    reset();
    tp_len_set(&P.pat[0][0], 64);
    for (i = 0; i < 64; i++)
        note(0, i, 30 + i, 100);
    P.pat[0][0].lstart = 48;                         /* bar 4 */
    P.pat[0][0].lend = 0;
    start();
    run(20 * L16);
    CHECK(on_n(0)->a == 30 + 48 && on_n(1)->a == 30 + 49);
    CHECK(on_n(15)->a == 30 + 63 && on_n(16)->a == 30 + 48);
    P.pat[0][0].lstart = 8;                          /* steps 9 to 12 */
    P.pat[0][0].lend = 12;
    stop();
    nev = 0;
    start();
    run(10 * L16);
    CHECK(on_n(0)->a == 30 + 8 && on_n(3)->a == 30 + 11 && on_n(4)->a == 30 + 8 && on_n(9)->a == 30 + 9);
    /* a bar jump queued while playing: at the next bar line (every 16 steps) it jumps and sets the loop */
    reset();
    tp_len_set(&P.pat[0][0], 64);
    for (i = 0; i < 64; i++)
        note(0, i, 30 + i, 100);
    start();
    run(2 * L16);
    seq_bar_go(&S, 0, 48, 48, 0);
    run(16 * L16);
    CHECK(on_n(14)->a == 30 + 14 && on_n(15)->a == 30 + 15 && on_n(16)->a == 30 + 48);
    CHECK(P.pat[0][0].lstart == 48 && S.crop_dirty);
    /* one bar key: jump to that bar at the bar line and play on through the pattern, the loop cleared */
    reset();
    tp_len_set(&P.pat[0][0], 64);
    for (i = 0; i < 64; i++)
        note(0, i, 30 + i, 100);
    P.pat[0][0].lstart = 16;
    P.pat[0][0].lend = 32;
    start();
    run(2 * L16);
    seq_bar_go(&S, 0, 48, 0, 0);
    run(36 * L16);
    CHECK(on_n(14)->a == 30 + 30 && on_n(15)->a == 30 + 31 && on_n(16)->a == 30 + 48 && on_n(31)->a == 30 + 63);
    CHECK(on_n(32)->a == 30 && on_n(33)->a == 30 + 1);
    CHECK(P.pat[0][0].lstart == 0 && P.pat[0][0].lend == 0);
    printf("ok %s\n", cur);
}

/* a step's chance and its pass tricks decide whether the step happens, its jump included; a jump back (or stay)
 * starts a new pass, so the pass tricks keep counting inside a jump loop */
static void t_cond(void)
{
    cur = "cond";
    reset();
    tp_len_set(&P.pat[0][0], 1);
    note(0, 0, 60, 100);
    st(0, 0)->cond = 0;
    start();
    run(100 * L16);
    CHECK(count(E_ON, 0) == 100);
    st(0, 0)->cond = 1;
    stop();
    nev = 0;
    start();
    run(200 * L16);
    CHECK(count(E_ON, 0) <= 12);
    st(0, 0)->cond = 99;
    stop();
    nev = 0;
    start();
    run(200 * L16);
    CHECK(count(E_ON, 0) >= 188);
    st(0, 0)->cond = 50;
    stop();
    nev = 0;
    start();
    run(400 * L16);
    CHECK(count(E_ON, 0) > 150 && count(E_ON, 0) < 250);
    st(0, 0)->cond = COND_AB + 0;     /* 1:2 */
    stop();
    nev = 0;
    start();
    run(6 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 3 && on_n(1)->t > 2 * L16 - 2);
    st(0, 0)->cond = COND_AB + 1;     /* 2:2 */
    stop();
    nev = 0;
    start();
    run(6 * L16);
    CHECK(count(E_ON, 0) == 3 && near(on_n(0)->t, L16, 1));
    printf("ok %s\n", cur);
}

static void t_locks(void)
{
    int k, i, prev, seen = 0;
    cur = "locks";
    reset();
    note(0, 0, 60, 100);
    note(0, 2, 62, 100);
    k = lane_alloc(P.lane, 0, 0, TP_CUT, 0);
    CHECK(k >= 0 && lane_find(P.lane, 0, 0, TP_CUT, 0) == k && lane_count(P.lane) == 1);
    P.lane[k].val[0] = 10;
    P.lane[k].val[2] = 50;
    CHECK(step_has_lock(P.lane, 0, 0, 2) && !step_has_lock(P.lane, 0, 0, 1));
    start();
    run(4 * L16);
    CHECK(count(E_LOCK, 0) == 2);
    CHECK(nth(E_LOCK, 0, 0)->t == 0 && nth(E_LOCK, 0, 0)->a == TP_CUT && nth(E_LOCK, 0, 0)->b == 10);
    CHECK(nth(E_LOCK, 0, 0) < on_n(0));                                 /* the lock before the note */
    CHECK(near(nth(E_LOCK, 0, 1)->t, 2 * L16 + 1, 1) && nth(E_LOCK, 0, 1)->b == 50);
    /* the pattern wraps: 50 holds to the end (nothing restores the knob), then step 1's 10 again */
    run(14 * L16);
    CHECK(count(E_LOCK, 0) == 3 && nth(E_LOCK, 0, 2)->b == 10 && near(nth(E_LOCK, 0, 2)->t, 16 * L16 + 8, 1));
    stop();
    CHECK(nth(E_LOCK, 0, 3) && nth(E_LOCK, 0, 3)->b == LOCK_NONE);     /* stop: the knob again */
    /* a step that plays without a lock gets the knob back; the empty steps before it kept the lock */
    note(0, 5, 64, 100);
    nev = 0;
    start();
    run(6 * L16);
    CHECK(count(E_LOCK, 0) == 3 && nth(E_LOCK, 0, 1)->b == 50 && nth(E_LOCK, 0, 2)->b == LOCK_NONE &&
          near(nth(E_LOCK, 0, 2)->t, 5 * L16 + 1, 1));
    stop();
    memset(pat_stw(&P, &P.pat[0][0], 5), 0, sizeof *pat_stw(&P, &P.pat[0][0], 5));
    /* shape: the value walks from 10 to 50 across the two steps (once a block, at its start: as the engine calls) */
    P.pat[0][0].shape = 100;
    nev = 0;
    start();
    mrun(2 * L16);
    prev = 10;
    for (i = 0; i < nev; i++)
        if (ev[i].kind == E_LOCK) {
            CHECK(ev[i].b >= prev && ev[i].b <= 50);
            prev = ev[i].b;
            seen++;
        }
    CHECK(seen > 10 && prev == 50);
    printf("ok %s\n", cur);
}

static void t_song(void)           /* the song's blocks bar by bar, round at its end */
{
    cur = "song";
    reset();
    note(0, 0, 60, 100);
    pat_stw(&P, &P.pat[0][1], 0)->note[0] = 72;
    pat_stw(&P, &P.pat[0][1], 0)->vel = 100;
    CHECK(song_place(&P.song, 0, 0, 2, 0) == 2 && song_place(&P.song, 0, 2, 1, 1) == 1 && song_len(&P.song) == 3);
    start();
    run(49 * L16);
    CHECK(on_n(0)->a == 60 && on_n(1)->a == 60 && on_n(2)->a == 72 && on_n(3)->a == 60);
    CHECK(near(on_n(2)->t, 32 * L16 + 16, 1));
    printf("ok %s\n", cur);
}

/* a bar is 16 sixteenths whatever a pattern's length: a block cuts a 64-step pattern at its own end, a block going on
 * carries its pattern on; a track with no block rests; the end back to the start starts the blocks again */
static void t_song_bars(void)
{
    cur = "song-bars";
    reset();
    tp_len_set(&P.pat[0][0], 64);
    note(0, 0, 60, 100);
    note(0, 32, 61, 100);             /* bar 3 of track 1's pattern: never reached */
    tp_len_set(&P.pat[1][0], 64);
    note(1, 0, 40, 100);
    note(1, 16, 41, 100);
    note(1, 32, 42, 100);
    note(2, 0, 50, 100);              /* track 3: a pattern with notes and no block: silent */
    pat_stw(&P, &P.pat[0][1], 0)->note[0] = 72;
    pat_stw(&P, &P.pat[0][1], 0)->vel = 100;
    song_place(&P.song, 0, 0, 2, 0);
    song_place(&P.song, 0, 2, 1, 1);
    song_place(&P.song, 1, 0, 3, 0);
    start();
    run(49 * L16);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 60 && on_n(1)->a == 72 && on_n(2)->a == 60);
    CHECK(near(on_n(1)->t, 32 * L16 + 16, 1) && near(on_n(2)->t, 48 * L16 + 24, 1));
    CHECK(count(E_ON, 1) == 4 && nth(E_ON, 1, 2)->a == 42 && near(nth(E_ON, 1, 2)->t, 32 * L16 + 16, 1) &&
          nth(E_ON, 1, 3)->a == 40);
    CHECK(count(E_ON, 2) == 0);
    printf("ok %s\n", cur);
}

/* a block of the editor's: those bars again and again, its track playing its chosen pattern, the others as the song */
static void t_song_block(void)
{
    cur = "song-block";
    reset();
    note(0, 0, 60, 100);
    note(1, 0, 40, 100);
    pat_stw(&P, &P.pat[0][1], 0)->note[0] = 72;
    pat_stw(&P, &P.pat[0][1], 0)->vel = 100;
    song_place(&P.song, 0, 0, 1, 0);
    song_place(&P.song, 0, 1, 1, 1);
    song_place(&P.song, 1, 1, 1, 0);
    P.song.cur[0] = 1;
    seq_start_block(&S, 0, 1, 0);
    run(40 * L16);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 72 && nth(E_ON, 0, 2)->a == 72 && count(E_ON, 1) == 3);
    CHECK(S.bar == 1);
    stop();
    printf("ok %s\n", cur);
}

/* a song with its loop off ends at its last bar line: the next bar's downbeat doesn't sound, and the clock out
 * stops there (a bar's 96 ticks, no 97th at the line, then the stop) */
static void t_song_end(void)
{
    int i, clocks = 0;
    cur = "song-end";
    reset();
    S.clock = SEQ_CLK_SEND;
    note(0, 0, 60, 100);
    note(0, 8, 62, 100);
    P.song.flags = SG_STOP;
    song_place(&P.song, 0, 0, 1, 0);
    start();
    run_blocks(3 * 16 * L16);         /* (as engine_render: the clock goes at a stretch's end) */
    CHECK(!S.playing && count(E_ON, 0) == 2 && on_n(0)->a == 60 && on_n(1)->a == 62);
    for (i = 0; i < nev; i++)
        clocks += ev[i].kind == E_MIDI && ev[i].a == 0xF8;
    CHECK(clocks == 96 && midi_n(0xFC) == 1);
    /* (the stop after the start and the 96, at the bar line) */
    CHECK(nth(E_MIDI, -1, 97)->a == 0xFC && near(nth(E_MIDI, -1, 97)->t, 16 * L16 + 8, 1));
    printf("ok %s\n", cur);
}

static void t_arp(void)
{
    cur = "arp";
    reset();
    par[0][TP_PLAYER] = PL_ARP;
    par[0][TP_AP1] = 32;                             /* (gate 25 %) */
    par[0][TP_P1] = 7;                /* 1/16 */
    par[0][TP_P2] = 0;                /* up */
    par[0][TP_P3] = 1;
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 67 && on_n(3)->a == 60);
    CHECK(near(on_n(1)->t, L16 + 1, 2) && near(on_n(2)->t, 2 * L16 + 1, 2));
    CHECK(nth(E_OFF, 0, 0) && near(nth(E_OFF, 0, 0)->t, L16 * 32 / 127 + 1, 2));   /* gate 32: a quarter period */
    seq_key(&S, 0, 60, 0, 0);
    seq_key(&S, 0, 64, 0, 0);
    seq_key(&S, 0, 67, 0, 0);
    run(2 * L16);
    CHECK(count(E_ON, 0) == 4 && count(E_OFF, 0) == 4);
    /* down, two octaves, 1/8 */
    nev = 0;
    par[0][TP_P1] = 4;
    par[0][TP_P2] = 1;
    par[0][TP_P3] = 2;
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    run(8 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 76 && on_n(1)->a == 72 && on_n(2)->a == 64 && on_n(3)->a == 60);
    CHECK(near(on_n(1)->t - on_n(0)->t, 2 * L16 + 1, 2));
    /* hold: the keys may go */
    par[0][TP_P4] = 1;
    seq_key(&S, 0, 60, 0, 0);
    seq_key(&S, 0, 64, 0, 0);
    run(4 * L16);
    CHECK(count(E_ON, 0) == 6);
    /* up-down 1: the ends once */
    nev = 0;
    par[0][TP_P4] = 0;
    par[0][TP_P2] = 2;
    par[0][TP_P3] = 1;
    par[0][TP_P1] = 7;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
    run(6 * L16);
    CHECK(on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 67 && on_n(3)->a == 64 && on_n(4)->a == 60 &&
          on_n(5)->a == 64);
    /* up-down 2: the ends repeated */
    nev = 0;
    par[0][TP_P2] = 3;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
    run(8 * L16);
    CHECK(on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 67 && on_n(3)->a == 67 && on_n(4)->a == 64 &&
          on_n(5)->a == 60 && on_n(6)->a == 60 && on_n(7)->a == 64);
    /* 1/64: four notes a sixteenth, the key's velocity */
    nev = 0;
    par[0][TP_P1] = 11;
    par[0][TP_P2] = 0;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 77);
    run(L16 + 10);
    CHECK(count(E_ON, 0) == 5 && near(on_n(1)->t - on_n(0)->t, L16 / 4, 2) && on_n(0)->b == 77);
    /* 1/4T: three notes a quarter */
    nev = 0;
    par[0][TP_P1] = 3;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    run(8 * L16 + 10);
    CHECK(count(E_ON, 0) == 4 && near(on_n(1)->t - on_n(0)->t, 8 * L16 / 3, 3));
    /* 1/8D: a note every three sixteenths */
    nev = 0;
    par[0][TP_P1] = 2;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    run(9 * L16 + 10);
    CHECK(count(E_ON, 0) == 4 && near(on_n(1)->t - on_n(0)->t, 3 * L16, 2) && near(on_n(3)->t - on_n(0)->t, 9 * L16, 6));   /* (L16 rounded down) */
    /* 1/4D, the slowest: a note every six sixteenths */
    nev = 0;
    par[0][TP_P1] = 0;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    run(18 * L16 + 10);
    CHECK(count(E_ON, 0) == 4 && near(on_n(1)->t - on_n(0)->t, 6 * L16, 4) && near(on_n(3)->t - on_n(0)->t, 18 * L16, 12));   /* (L16 rounded down) */
    /* the styles over an up arp of 60 64 67 71: A 1 2 1 3 1 4, B 1 3 2 4 3 1, C 1 1 2 2, D 1 3 2 4, E 2 1 4 3 */
    nev = 0;
    par[0][TP_P1] = 7;
    par[0][TP_AP2] = 1;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
    seq_key(&S, 0, 71, 1, 100);
    run(6 * L16 + 10);
    CHECK(on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 60 && on_n(3)->a == 67 && on_n(4)->a == 60 &&
          on_n(5)->a == 71);
    nev = 0;
    par[0][TP_AP2] = 2;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
    seq_key(&S, 0, 71, 1, 100);
    run(6 * L16 + 10);
    CHECK(on_n(0)->a == 60 && on_n(1)->a == 67 && on_n(2)->a == 64 && on_n(3)->a == 71 && on_n(4)->a == 67 &&
          on_n(5)->a == 60);
    nev = 0;
    par[0][TP_AP2] = 3;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    run(4 * L16 + 10);
    CHECK(on_n(0)->a == 60 && on_n(1)->a == 60 && on_n(2)->a == 64 && on_n(3)->a == 64);
    nev = 0;
    par[0][TP_AP2] = 4;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
    seq_key(&S, 0, 71, 1, 100);
    run(4 * L16 + 10);
    CHECK(on_n(0)->a == 60 && on_n(1)->a == 67 && on_n(2)->a == 64 && on_n(3)->a == 71);
    nev = 0;
    par[0][TP_AP2] = 5;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
    seq_key(&S, 0, 71, 1, 100);
    run(4 * L16 + 10);
    CHECK(on_n(0)->a == 64 && on_n(1)->a == 60 && on_n(2)->a == 71 && on_n(3)->a == 67);
    /* page 2: gate 114 = 90 % of the period, glide high = 120 ms, stereo wide = +-60 alternating */
    nev = 0;
    par[0][TP_AP2] = 0;
    par[0][TP_AP1] = 114;
    par[0][TP_AP3] = 2;
    par[0][TP_AP4] = 2;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    run(2 * L16 + 10);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->c == 120 && off_of(on_n(0)) && near(off_of(on_n(0))->t - on_n(0)->t, L16 * 114 / 127, 3));
    CHECK(count(E_PAN, 0) >= 2 && nth(E_PAN, 0, 0)->a == 60 && nth(E_PAN, 0, 1)->a == -60);
    par[0][TP_AP1] = 32;                             /* (25 %) */
    nev = 0;
    run(2 * L16);
    CHECK(off_of(on_n(0)) && near(off_of(on_n(0))->t - on_n(0)->t, L16 * 32 / 127, 3));
    par[0][TP_AP1] = 0;                              /* (below the shortest: 1/127, never no note) */
    nev = 0;
    run(2 * L16);
    CHECK(off_of(on_n(0)) && near(off_of(on_n(0))->t - on_n(0)->t, L16 * ARP_GATE_LO / 127, 3) &&
          off_of(on_n(0))->t - on_n(0)->t < L16 / 50);   /* (shorter than 2 %) */
    par[0][TP_AP1] = 32;
    par[0][TP_AP3] = par[0][TP_AP4] = 0;
    /* KEYS chords (#50): one key gives the arp the strum's chord on it, in the key (C major: D is D minor); two keys
     * their chords' notes, each once; off again, the key's one note */
    reset();
    par[0][TP_PLAYER] = PL_ARP;
    par[0][TP_AP1] = 32;
    par[0][TP_P1] = 7;
    par[0][TP_P3] = 1;
    S.player[0].arp_chords = 1;
    seq_key(&S, 0, 62, 1, 100);
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 62 && on_n(1)->a == 65 && on_n(2)->a == 69 && on_n(3)->a == 62);
    seq_key(&S, 0, 62, 0, 0);
    run(2 * L16);
    nev = 0;
    seq_key(&S, 0, 60, 1, 100);       /* C E G and E G B: C E G B */
    seq_key(&S, 0, 64, 1, 100);
    run(5 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 5 && on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 67 && on_n(3)->a == 71 &&
          on_n(4)->a == 60);
    seq_key_all_off(&S, 0);
    run(2 * L16);
    nev = 0;
    S.player[0].arp_chords = 0;
    seq_key(&S, 0, 62, 1, 100);
    run(2 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 2 && on_n(0)->a == 62 && on_n(1)->a == 62);
    seq_key(&S, 0, 62, 0, 0);
    /* while playing, the first note waits for the grid */
    reset();
    par[0][TP_PLAYER] = PL_ARP;
    par[0][TP_P1] = 7;
    par[0][TP_P3] = 1;
    start();
    run(L16 / 2);
    seq_key(&S, 0, 60, 1, 100);
    run(2 * L16);
    CHECK(on_n(0) && near(on_n(0)->t, L16, 2));
    printf("ok %s\n", cur);
}

static void t_maestro(void)
{
    static const uint8_t chord[3] = {60, 64, 67};
    cur = "maestro";
    reset();
    par[0][TP_PLAYER] = PL_STRUM;
    seq_key(&S, 0, 62, 1, 90);            /* a fresh strum: its triad (C E G) on the key, in the scale: D minor */
    run(10);
    CHECK(count(E_ON, 0) == 3 && on_n(1)->a == 65 && on_n(2)->a == 69);
    seq_key(&S, 0, 62, 0, 0);
    run(10);
    nev = 0;
    /* keys held together: the chord (as held: the first key's strum stops), then one key plays it from there */
    seq_key(&S, 0, 57, 1, 90);
    seq_key(&S, 0, 60, 1, 90);
    seq_key(&S, 0, 64, 1, 90);
    run(10);
    CHECK(S.player[0].nchord == 3 && S.player[0].chord[0] == 57 && S.player[0].chord[2] == 64);
    seq_key(&S, 0, 57, 0, 0);
    seq_key(&S, 0, 60, 0, 0);
    seq_key(&S, 0, 64, 0, 0);
    run(10);
    nev = 0;
    seq_key(&S, 0, 62, 1, 90);            /* a minor triad from D */
    run(10);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 62 && on_n(1)->a == 65 && on_n(2)->a == 69);
    seq_key(&S, 0, 62, 0, 0);
    run(10);
    nev = 0;
    seq_maestro_record(&S, 0, chord, 3);
    seq_key(&S, 0, 62, 1, 90);
    run(10);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 62 && on_n(1)->a == 65 && on_n(2)->a == 69 && on_n(0)->b == 90);
    seq_key(&S, 0, 62, 0, 0);
    run(10);
    CHECK(count(E_OFF, 0) == 3);
    {                                             /* the harmonic field of C major from C E G: F major, B diminished;
                                                   * a key outside the scale, the chord in parallel (C#: C# F G#) */
        static const struct { int key, n1, n2; } HF[3] = {{65, 69, 72}, {71, 74, 77}, {61, 65, 68}};
        for (int k = 0; k < 3; k++) {
            nev = 0;
            seq_key(&S, 0, HF[k].key, 1, 90);
            run(10);
            CHECK(count(E_ON, 0) == 3 && on_n(0)->a == HF[k].key && on_n(1)->a == HF[k].n1 && on_n(2)->a == HF[k].n2);
            seq_key(&S, 0, HF[k].key, 0, 0);
            run(10);
        }
        nev = 0;                                  /* a learned C7 (C E G Bb): G gives G7 (G B D F), the Bb's flat kept */
        {
            static const uint8_t C7[4] = {60, 64, 67, 70};
            seq_maestro_record(&S, 0, C7, 4);
        }
        seq_key(&S, 0, 67, 1, 90);
        run(10);
        CHECK(count(E_ON, 0) == 4 && on_n(1)->a == 71 && on_n(2)->a == 74 && on_n(3)->a == 77);
        seq_key(&S, 0, 67, 0, 0);
        run(10);
        seq_maestro_record(&S, 0, chord, 3);
    }
    /* roll 63: a note per sequencer step of the track (a sixteenth at scale 1), 21 = a third of that */
    nev = 0;
    par[0][TP_P1] = 63;
    seq_key(&S, 0, 60, 1, 90);
    run(3 * L16);
    CHECK(count(E_ON, 0) == 3 && near(on_n(1)->t - on_n(0)->t, L16, 2) && near(on_n(2)->t - on_n(1)->t, L16, 2));
    seq_key(&S, 0, 60, 0, 0);
    nev = 0;
    par[0][TP_P1] = 21;
    P.pat[0][0].scale = TS_2;
    seq_key(&S, 0, 60, 1, 90);
    run(3 * L16);
    CHECK(count(E_ON, 0) == 3 && near(on_n(1)->t - on_n(0)->t, 2 * L16 / 3, 3));
    P.pat[0][0].scale = TS_1;
    seq_key(&S, 0, 60, 0, 0);
    /* down, and up-down alternating per strum */
    nev = 0;
    par[0][TP_P2] = 1;
    seq_key(&S, 0, 60, 1, 90);
    run(3 * L16);
    CHECK(on_n(0)->a == 67 && on_n(1)->a == 64 && on_n(2)->a == 60);
    seq_key(&S, 0, 60, 0, 0);
    nev = 0;
    par[0][TP_P2] = 2;
    seq_key(&S, 0, 60, 1, 90);
    run(3 * L16);
    seq_key(&S, 0, 60, 0, 0);
    seq_key(&S, 0, 60, 1, 90);
    run(3 * L16);
    CHECK(on_n(0)->a == 60 && on_n(2)->a == 67 && on_n(3)->a == 67 && on_n(5)->a == 60);
    seq_key(&S, 0, 60, 0, 0);
    /* eight notes in the buffer */
    nev = 0;
    par[0][TP_P1] = 0;
    par[0][TP_P2] = 0;
    {
        static const uint8_t eight[8] = {48, 52, 55, 59, 60, 64, 67, 71};
        seq_maestro_record(&S, 0, eight, 8);
    }
    seq_key(&S, 0, 48, 1, 90);
    run(10);
    CHECK(count(E_ON, 0) == 8 && on_n(7)->a == 71);
    seq_key(&S, 0, 48, 0, 0);
    run(10);
    seq_maestro_record(&S, 0, chord, 3);
    nev = 0;
    par[0][TP_P1] = 63;
    seq_key(&S, 0, 60, 1, 90);
    run(3 * L16);
    /* hold: the chord stays after the key */
    par[0][TP_P4] = 1;
    seq_key(&S, 0, 60, 0, 0);
    run(10);
    CHECK(count(E_OFF, 0) == 0);
    seq_key(&S, 0, 65, 1, 90);
    run(10);
    CHECK(count(E_OFF, 0) == 3);
    printf("ok %s\n", cur);
}

static void t_player_switch(void)     /* the player changed while its notes sound: they go */
{
    cur = "player_switch";
    reset();
    par[0][TP_PLAYER] = PL_STRUM;
    seq_key(&S, 0, 60, 1, 90);
    run(10);
    CHECK(count(E_ON, 0) == 3 && count(E_OFF, 0) == 0);
    par[0][TP_PLAYER] = PL_OFF;
    run(10);
    CHECK(count(E_OFF, 0) == 3);
    seq_key(&S, 0, 60, 0, 0);
    run(10);
    /* direct keys, then an arp: the key's note goes */
    nev = 0;
    seq_key(&S, 0, 62, 1, 90);
    run(10);
    CHECK(count(E_ON, 0) == 1);
    par[0][TP_PLAYER] = PL_ARP;
    run(10);
    CHECK(count(E_OFF, 0) == 1);
    seq_key(&S, 0, 62, 0, 0);
    run(10);
    /* a latched arp, latch turned off with no key down: it stops */
    nev = 0;
    par[0][TP_P1] = 7;
    par[0][TP_P4] = 1;
    seq_key(&S, 0, 64, 1, 90);
    seq_key(&S, 0, 64, 0, 0);
    run(3 * L16);
    CHECK(count(E_ON, 0) >= 2);
    par[0][TP_P4] = 0;
    run(10);
    nev = 0;
    run(3 * L16);
    CHECK(count(E_ON, 0) == 0);
    printf("ok %s\n", cur);
}

/* arp+ (PL_ARPX): notes a bar spread over the sixteen steps, pushed by seed, repeating after their bars */
#define AT(i) (on_n(i)->t - T0)
static uint32_t T0;                  /* when the keys went down */
static void ax_keys(void)
{
    T0 = now;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    seq_key(&S, 0, 67, 1, 100);
}
static void ax_set(int notes, int push, int vel, int gate, int order)
{
    par[0][TP_PLAYER] = PL_ARPX;
    par[0][TP_P1] = (uint8_t)notes;
    par[0][TP_P2] = 127;                             /* gate: all the spacing */
    par[0][TP_P3] = 0;
    par[0][TP_P4] = 0;
    par[0][TP_AP1] = (uint8_t)push;
    par[0][TP_AP2] = (uint8_t)vel;
    par[0][TP_AP3] = (uint8_t)gate;
    par[0][TP_AP4] = (uint8_t)order;
    for (int k = 0; k < 4; k++) {
        par[0][TP_AXSEED(k)] = 0;
        par[0][TP_AXBARS(k)] = 1;
    }
}
static void pool_pick(int n, const int *pcs)       /* track 1's pattern 1 pool, picked one note at a time in this order */
{
    unsigned m = 0;
    int i;
    lane_pool_free(P.lane, 0);
    for (i = 0; i < n; i++) {
        m |= 1u << pcs[i];
        lane_pool_set(P.lane, 0, 0, (uint16_t)m);
    }
}
static void t_arpx(void)
{
    int i, k, sixteenths[40], n;
    cur = "arpx";
    reset();
    /* 16 notes: every sixteenth, in turn through the keys */
    ax_set(16, 0, 0, 0, 0);
    ax_keys();
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 67 && on_n(3)->a == 60);
    CHECK(near(AT(1), L16, 3) && near(AT(2), 2 * L16, 3) && near(AT(3), 3 * L16, 4));
    /* the keys play in the order pressed, not low to high */
    nev = 0;
    ax_set(16, 0, 0, 0, 0);
    T0 = now;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 67, 1, 100);
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 64, 1, 100);
    run(3 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 67 && on_n(1)->a == 60 && on_n(2)->a == 64);
    /* 4 notes: every fourth sixteenth */
    nev = 0;
    ax_set(4, 0, 0, 0, 0);
    ax_keys();
    run(13 * L16);
    CHECK(count(E_ON, 0) == 4);
    CHECK(near(AT(1) - AT(0), 4 * L16, 4) && near(AT(3) - AT(0), 12 * L16, 8));
    /* 9 notes: spread as evenly as the sixteen places allow: 1 2 4 6 8 9 11 13 15, then the next bar's 1 */
    nev = 0;
    par[0][TP_P1] = 9;
    ax_keys();
    run(17 * L16);
    {
        static const int want[10] = {0, 1, 3, 5, 7, 8, 10, 12, 14, 16};
        CHECK(count(E_ON, 0) == 10);
        for (i = 0; i < 10; i++)
            CHECK(near(AT(i) - AT(0), (uint32_t)want[i] * L16, 10));
    }
    /* push: the same seed, the same bar; bars 1 repeats every bar; another seed another bar */
    nev = 0;
    ax_set(8, 127, 0, 0, 0);
    par[0][TP_AXSEED(AX_PUSH)] = 5;
    ax_keys();
    run(48 * L16 - L16 / 2);
    n = count(E_ON, 0);
    CHECK(n >= 12 && n <= 24);                       /* (a note lost to another, never a note more) */
    for (i = 0, k = 0; i < n; i++)
        if (AT(i) >= 16 * L16 && AT(i) < 32 * L16) {
            int j, found = 0;
            for (j = 0; j < n; j++)
                found |= near(AT(j) + 16 * L16, AT(i), 12);
            CHECK(found);                            /* (bar 2's every note is bar 1's) */
            k++;
        }
    {
        int bar1 = 0;
        for (i = 0; i < n; i++)
            bar1 += AT(i) < 16 * L16;
        CHECK(k == bar1);
    }
    sixteenths[0] = 0;
    for (i = 0, k = 0; i < n && k < 40; i++)
        if (AT(i) < 16 * L16)
            sixteenths[k++] = (int)((AT(i) + L16 / 2) / L16);
    nev = 0;                                         /* seed 6: not the same bar */
    par[0][TP_AXSEED(AX_PUSH)] = 6;
    ax_keys();
    run(16 * L16 - L16 / 2);
    {
        int same = count(E_ON, 0) == k;
        for (i = 0; same && i < k; i++)
            same = (int)((AT(i) + L16 / 2) / L16) == sixteenths[i];
        CHECK(!same);
    }
    nev = 0;                                         /* and back to seed 5: the first bar again */
    par[0][TP_AXSEED(AX_PUSH)] = 5;
    ax_keys();
    run(16 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == k);
    for (i = 0; i < k; i++)
        CHECK((int)((AT(i) + L16 / 2) / L16) == sixteenths[i]);
    /* bars 2: the second bar is its own, the third the first again */
    nev = 0;
    for (k = 0; k < 4; k++)
        par[0][TP_AXBARS(k)] = 2;
    ax_keys();
    run(48 * L16 - L16 / 2);
    {
        int a = 0, b = 0, c = 0, same13 = 1, same12 = 1;
        for (i = 0; i < count(E_ON, 0); i++) {
            const uint32_t t = AT(i);
            a += t < 16 * L16;
            b += t >= 16 * L16 && t < 32 * L16;
            c += t >= 32 * L16;
        }
        same13 = a == c;
        same12 = a == b;
        for (i = 0; same13 && i < a; i++)
            same13 = near(AT(i) + 32 * L16, AT(a + b + i), 40);
        for (i = 0; same12 && i < a && a == b; i++)
            same12 = near(AT(i) + 16 * L16, AT(a + i), 40);
        CHECK(same13);
        CHECK(!same12);
    }
    /* velocity: down from the key's by the amount, the same each repeat */
    nev = 0;
    ax_set(16, 0, 127, 0, 0);
    par[0][TP_AXSEED(AX_VEL)] = 3;
    ax_keys();
    run(32 * L16 - L16 / 2);
    {
        int low = 0;
        for (i = 0; i < 16; i++) {
            CHECK(on_n(i)->b >= 1 && on_n(i)->b <= 100);
            CHECK(on_n(i)->b == on_n(16 + i)->b);
            low |= on_n(i)->b < 90;
        }
        CHECK(low);
    }
    /* gate: about the knob, the same each repeat */
    nev = 0;
    ax_set(16, 0, 0, 127, 0);
    par[0][TP_P2] = 64;
    par[0][TP_AXSEED(AX_GATE)] = 9;
    ax_keys();
    run(18 * L16);
    {
        int diff = 0;
        for (i = 0; i < 16; i++) {
            const ev_t *a = on_n(i), *b = off_of(a), *a2 = on_n(16 + i), *b2 = a2 ? off_of(a2) : 0;
            CHECK(a && b);
            CHECK(!a2 || !b2 || near(b->t - a->t, b2->t - a2->t, 4));
            diff |= !near(b->t - a->t, L16 * 64 / 127, 200);
        }
        CHECK(diff);
    }
    /* order: in turn, or a random pitch; the same each repeat */
    nev = 0;
    ax_set(16, 0, 0, 0, 127);
    par[0][TP_AXSEED(AX_ORDER)] = 2;
    ax_keys();
    run(32 * L16 - L16 / 2);
    {
        int off = 0;
        for (i = 0; i < 16; i++) {
            CHECK(on_n(i)->a == on_n(16 + i)->a);
            off |= on_n(i)->a != (i % 3 == 0 ? 60 : i % 3 == 1 ? 64 : 67);
        }
        CHECK(off);
    }
    /* chord keys: the pool is the scale and a key starts it on its own note, up through the octave above that note: pool C E G,
     * key E plays E G C */
    nev = 0;
    ax_set(16, 0, 0, 0, 0);
    par[0][TP_P3] = 1;
    lane_pool_set(P.lane, 0, 0, 1u << 0 | 1u << 4 | 1u << 7);
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 64, 1, 100);
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 64 && on_n(1)->a == 67 && on_n(2)->a == 72 && on_n(3)->a == 64);
    /* a key outside the pool (D) plays nothing and is flagged for the toast; held with one in the pool it is ignored */
    nev = 0;
    S.player[0].ax_out = 0;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 62, 1, 100);
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 0 && S.player[0].ax_out == 1);
    S.player[0].ax_out = 0;
    seq_key(&S, 0, 60, 1, 100);
    CHECK(S.player[0].ax_out == 0);
    run(3 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 67);
    /* pool A A#: key A is A A#, key A# is A# then the A above it */
    {
        const int aa[] = {9, 10};
        pool_pick(2, aa);
    }
    nev = 0;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 57, 1, 100);
    run(3 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 57 && on_n(1)->a == 58 && on_n(2)->a == 57);
    nev = 0;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 58, 1, 100);
    run(3 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 58 && on_n(1)->a == 69 && on_n(2)->a == 58);
    /* the pool plays in the order picked: A, A#, C# and D, key A: A A# C# D; key C# starts mid way: C# D A A# */
    {
        const int p4[] = {9, 10, 1, 2};
        uint8_t o[12];
        pool_pick(4, p4);
        CHECK(lane_pool_order(P.lane, 0, 0, o) == 4 && o[0] == 9 && o[1] == 10 && o[2] == 1 && o[3] == 2);
    }
    nev = 0;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 57, 1, 100);
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 57 && on_n(1)->a == 58 && on_n(2)->a == 61 && on_n(3)->a == 62);
    nev = 0;
    seq_key_all_off(&S, 0);
    seq_key(&S, 0, 61, 1, 100);
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 61 && on_n(1)->a == 62 && on_n(2)->a == 69 && on_n(3)->a == 70);
    {
        /* A A# C# D E, hold C#: C# D E A A# */
        const int p5[] = {9, 10, 1, 2, 4};
        pool_pick(5, p5);
        nev = 0;
        seq_key_all_off(&S, 0);
        seq_key(&S, 0, 61, 1, 100);
        run(6 * L16 - L16 / 2);
        CHECK(count(E_ON, 0) == 6 && on_n(0)->a == 61 && on_n(1)->a == 62 && on_n(2)->a == 64 && on_n(3)->a == 69 &&
              on_n(4)->a == 70 && on_n(5)->a == 61);
        /* two keys in different octaves: each plays the pool from its note, the first pressed first (A3, then A4) */
        nev = 0;
        seq_key_all_off(&S, 0);
        seq_key(&S, 0, 57, 1, 100);
        seq_key(&S, 0, 69, 1, 100);
        run(10 * L16 - L16 / 2);
        CHECK(count(E_ON, 0) == 10 && on_n(0)->a == 57 && on_n(4)->a == 64 && on_n(5)->a == 69 && on_n(6)->a == 70 &&
              on_n(7)->a == 73 && on_n(8)->a == 74 && on_n(9)->a == 76);
        /* A2 then C#3: the C#3 run's notes already in the list play once, at their first place */
        nev = 0;
        seq_key_all_off(&S, 0);
        seq_key(&S, 0, 45, 1, 100);
        seq_key(&S, 0, 49, 1, 100);
        run(8 * L16 - L16 / 2);
        CHECK(count(E_ON, 0) == 8 && on_n(0)->a == 45 && on_n(1)->a == 46 && on_n(2)->a == 49 && on_n(3)->a == 50 &&
              on_n(4)->a == 52 && on_n(5)->a == 57 && on_n(6)->a == 58 && on_n(7)->a == 45);
    }
    {
        /* picked A C# G A# E D, hold G: G A# E D A C#, up and down but all within the octave above the G */
        const int p6[] = {9, 1, 7, 10, 4, 2};
        pool_pick(6, p6);
        nev = 0;
        seq_key_all_off(&S, 0);
        seq_key(&S, 0, 55, 1, 100);
        run(6 * L16 - L16 / 2);
        CHECK(count(E_ON, 0) == 6 && on_n(0)->a == 55 && on_n(1)->a == 58 && on_n(2)->a == 64 && on_n(3)->a == 62 &&
              on_n(4)->a == 57 && on_n(5)->a == 61);
    }
    lane_pool_free(P.lane, 0);
    {
        const int p4[] = {9, 10, 1, 2};
        pool_pick(4, p4);
    }
    /* a note taken out closes the order up, and put back it goes last; the root taken out: the next one picked is it */
    {
        uint8_t o[12];
        lane_pool_set(P.lane, 0, 0, 1u << 10 | 1u << 1 | 1u << 2);
        CHECK(lane_pool_root(P.lane, 0, 0) == 10);
        lane_pool_set(P.lane, 0, 0, 1u << 10 | 1u << 1 | 1u << 2 | 1u << 9);
        CHECK(lane_pool_order(P.lane, 0, 0, o) == 4 && o[0] == 10 && o[1] == 1 && o[2] == 2 && o[3] == 9);
        /* picked high to low: D, C#, A: key D (62) plays D C# A (the C# a semitone under the root comes round above) */
        lane_pool_free(P.lane, 0);
        lane_pool_set(P.lane, 0, 0, 1u << 2);
        lane_pool_set(P.lane, 0, 0, 1u << 2 | 1u << 1);
        lane_pool_set(P.lane, 0, 0, 1u << 2 | 1u << 1 | 1u << 9);
        nev = 0;
        seq_key_all_off(&S, 0);
        seq_key(&S, 0, 62, 1, 100);
        run(4 * L16 - L16 / 2);
        CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 62 && on_n(1)->a == 73 && on_n(2)->a == 69 && on_n(3)->a == 62);
        /* two keys: the first pressed plays its whole pool first, even the higher one */
        nev = 0;
        lane_pool_free(P.lane, 0);
        lane_pool_set(P.lane, 0, 0, 1u << 0);
        lane_pool_set(P.lane, 0, 0, 1u << 0 | 1u << 7);
        seq_key_all_off(&S, 0);
        seq_key(&S, 0, 72, 1, 100);
        seq_key(&S, 0, 60, 1, 100);
        run(4 * L16 - L16 / 2);
        CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 72 && on_n(1)->a == 79 && on_n(2)->a == 60 && on_n(3)->a == 67);
        /* an old pool (no order stored, a root nibble): up from the root as before */
        lane_pool_free(P.lane, 0);
        lane_pool_set(P.lane, 0, 0, 1u << 0);
        {
            const int ln = lane_find(P.lane, 0, 0, LANE_POOL, 0);
            P.lane[ln].val[0] = 0x91;                /* C E G */
            P.lane[ln].val[1] = 0x50;                /* root E (1 + 4) */
            for (int q = 2; q < 8; q++)
                P.lane[ln].val[q] = LOCK_NONE;
            CHECK(lane_pool_order(P.lane, 0, 0, o) == 3 && o[0] == 4 && o[1] == 7 && o[2] == 0);
        }
    }
    /* the transport playing: the first note comes on the grid, at the first place of the bar from there */
    reset();
    T0 = 0;
    ax_set(4, 0, 0, 0, 0);
    start();
    run(5 * L16 + L16 / 2);
    seq_key(&S, 0, 60, 1, 100);
    run(10 * L16);
    CHECK(count(E_ON, 0) >= 2 && near(AT(0), 8 * L16, 8) && near(AT(1), 12 * L16, 8));
    printf("ok %s\n", cur);
}

static void t_step_players(void)      /* the arp and the strum play the steps' notes too */
{
    ev_t *a, *b, *c;
    cur = "step_players";
    reset();
    par[0][TP_PLAYER] = PL_ARP;
    par[0][TP_P1] = 7;                /* 1/16 */
    par[0][TP_P3] = 1;
    st(0, 0)->note[0] = 60;
    st(0, 0)->note[1] = 64;
    st(0, 0)->note[2] = 67;
    st(0, 0)->vel = 100;
    st(0, 0)->len = 16;               /* four steps */
    start();
    run(8 * L16);
    CHECK(count(E_ON, 0) == 4 && on_n(0)->a == 60 && on_n(1)->a == 64 && on_n(2)->a == 67 && on_n(3)->a == 60);
    CHECK(near(on_n(0)->t, 0, 2) && near(on_n(3)->t, 3 * L16 + 2, 4));
    CHECK(count(E_OFF, 0) == 4);
    stop();
    /* a key held joins the step's notes */
    nev = 0;
    start();
    seq_key(&S, 0, 72, 1, 100);
    run(4 * L16 - L16 / 2);
    CHECK(count(E_ON, 0) == 4 && on_n(3)->a == 72);
    seq_key(&S, 0, 72, 0, 0);
    stop();
    /* strum: a step's chord rolled, all ending together; one note: the strum's chord from it */
    reset();
    par[0][TP_PLAYER] = PL_STRUM;
    par[0][TP_P1] = 21;               /* a third of a step between the notes */
    st(0, 0)->note[0] = 67;
    st(0, 0)->note[1] = 60;
    st(0, 0)->note[2] = 64;
    st(0, 0)->vel = 100;
    st(0, 0)->len = 8;                /* two steps */
    st(0, 4)->note[0] = 62;
    st(0, 4)->vel = 100;
    start();
    run(3 * L16);
    CHECK(count(E_ON, 0) == 3);
    a = on_n(0), b = on_n(1), c = on_n(2);
    CHECK(a->a == 60 && b->a == 64 && c->a == 67);
    CHECK(near(b->t - a->t, L16 / 3u, 4) && near(c->t - b->t, L16 / 3u, 4));
    CHECK(off_of(a) && off_of(c) && near(off_of(a)->t, 2 * L16 + 2, 6) && near(off_of(c)->t, 2 * L16 + 2, 6));
    nev = 0;
    run(3 * L16);                                 /* (step 5's D: the chord on it, in the scale: D minor) */
    CHECK(count(E_ON, 0) == 3 && on_n(0)->a == 62 && on_n(1)->a == 65 && on_n(2)->a == 69);
    printf("ok %s\n", cur);
}

static void t_random_player(void)     /* the random player: the grid's active slots, the pool, the phrase knobs */
{
    cur = "random-player";
    reset();
    par[0][TP_PLAYER] = PL_RAND;
    par[0][TP_P1] = 127;                          /* every step sounds */
    par[0][TP_P2] = par[0][TP_P3] = 0;            /* the phrase locked */
    par[0][TP_P4] = 0;              /* the step's own octave */
    par[0][TP_AP2] = 8;
    tp_len_set(&P.pat[0][0], 8);
    lane_pool_set(P.lane, 0, 0, 1u << 0);         /* C only */
    start();
    run(7 * L16 + 100);
    CHECK(count(E_ON, 0) == 8);                   /* no slot set: every step of the grid plays */
    for (int i = 0; i < count(E_ON, 0); i++)
        CHECK(on_n(i)->a == 60);
    stop();
    /* active slots: only the steps set play (a step's note only marks it on) */
    reset();
    par[0][TP_PLAYER] = PL_RAND;
    par[0][TP_P4] = 0;
    par[0][TP_P1] = 127;
    par[0][TP_AP2] = 8;
    tp_len_set(&P.pat[0][0], 8);
    lane_pool_set(P.lane, 0, 0, 1u << 0);
    st(0, 1)->note[0] = 60;
    st(0, 1)->vel = 100;
    st(0, 4)->note[0] = 60;
    st(0, 4)->vel = 100;
    start();
    run(7 * L16 + 100);
    CHECK(count(E_ON, 0) == 2);
    stop();
    /* the phrase is the same in the next cycle: pitch and rhythm locked */
    reset();
    par[0][TP_PLAYER] = PL_RAND;
    par[0][TP_P4] = 0;
    par[0][TP_P1] = 127;
    par[0][TP_AP2] = 8;
    tp_len_set(&P.pat[0][0], 8);
    lane_pool_set(P.lane, 0, 0, 0x0FFFu);
    start();
    run(15 * L16 + 100);
    CHECK(count(E_ON, 0) == 16);
    for (int i = 0; i < 8; i++) {
        CHECK(on_n(i)->a == on_n(i + 8)->a);
        CHECK(on_n(i)->b == on_n(i + 8)->b);
    }
    stop();
    /* pitch 100 %: the next cycle's pitches move on */
    reset();
    par[0][TP_PLAYER] = PL_RAND;
    par[0][TP_P4] = 0;
    par[0][TP_P1] = 127;
    par[0][TP_P2] = 127;
    par[0][TP_AP2] = 8;
    tp_len_set(&P.pat[0][0], 8);
    lane_pool_set(P.lane, 0, 0, 0x0FFFu);
    start();
    run(15 * L16 + 100);
    {
        int moved = 0;
        CHECK(count(E_ON, 0) == 16);
        for (int i = 0; i < 8; i++)
            moved |= on_n(i)->a != on_n(i + 8)->a;
        CHECK(moved);
    }
    stop();
    /* note % 0: silence; octave range +1: two registers only */
    reset();
    par[0][TP_PLAYER] = PL_RAND;
    par[0][TP_P4] = 0;
    par[0][TP_P1] = 0;
    start();
    run(7 * L16 + 100);
    CHECK(count(E_ON, 0) == 0);
    stop();
    reset();
    par[0][TP_PLAYER] = PL_RAND;
    par[0][TP_P1] = 127;
    par[0][TP_P4] = 0;                            /* 0/+1: two registers */
    par[0][TP_RUP] = 1;
    lane_pool_set(P.lane, 0, 0, 1u << 0);
    start();
    run(15 * L16 + 100);
    CHECK(count(E_ON, 0) == 16);
    for (int i = 0; i < count(E_ON, 0); i++)
        CHECK(on_n(i)->a == 60 || on_n(i)->a == 72);
    stop();
    /* octave range, by the two knobs (down, up): 0/0 keeps the step's own; -1/+1 is three registers, both outer ones
     * heard; -1/0 only below; 0/+3 up to three above */
    for (int r = 0; r < 4; r++) {
        static const uint8_t DN[4] = {0, 1, 1, 0}, UP[4] = {0, 1, 0, 3};
        static const int LO[4] = {60, 48, 48, 60}, HI[4] = {60, 72, 60, 96};
        int seen_lo = 0, seen_hi = 0;
        reset();
        par[0][TP_PLAYER] = PL_RAND;
        par[0][TP_P1] = 127;
        par[0][TP_P4] = DN[r];
        par[0][TP_RUP] = UP[r];
        par[0][TP_AP2] = 16;                      /* a 16-step phrase: each step draws its own octave */
        lane_pool_set(P.lane, 0, 0, 1u << 0);
        start();
        run(15 * L16 + 100);
        CHECK(count(E_ON, 0) == 16);
        for (int i = 0; i < count(E_ON, 0); i++) {
            CHECK(on_n(i)->a >= LO[r] && on_n(i)->a <= HI[r] && on_n(i)->a % 12 == 0);
            seen_lo |= on_n(i)->a == LO[r];
            seen_hi |= on_n(i)->a == HI[r];
        }
        CHECK(seen_lo || r == 3);                 /* (0/+3: four registers, 16 draws: not every one need sound) */
        CHECK(seen_hi || r == 3);
        stop();
    }
    /* velocity and gate: scaled when their knobs ask, within their bands */
    reset();
    par[0][TP_PLAYER] = PL_RAND;
    par[0][TP_P4] = 0;
    par[0][TP_P1] = 127;
    par[0][TP_AP2] = 16;
    par[0][TP_AP3] = 127;
    par[0][TP_AP4] = 127;
    lane_pool_set(P.lane, 0, 0, 1u << 0);
    start();
    run(15 * L16 + 100);
    {
        int varied = 0;
        CHECK(count(E_ON, 0) == 16);
        for (int i = 0; i < count(E_ON, 0); i++) {
            CHECK(on_n(i)->b >= 50 && on_n(i)->b <= 127);
            varied |= on_n(i)->b != 100;
        }
        CHECK(varied);
    }
    stop();
    printf("ok %s\n", cur);
}

static void t_hold_player(void)
{
    cur = "hold-player";
    reset();
    par[0][TP_PLAYER] = PL_HOLD;
    seq_key(&S, 0, 60, 1, 100);
    seq_key(&S, 0, 60, 0, 0);
    run(10);
    CHECK(count(E_ON, 0) == 1 && count(E_OFF, 0) == 0);
    seq_key(&S, 0, 62, 1, 100);
    run(10);
    CHECK(count(E_ON, 0) == 2 && count(E_OFF, 0) == 1 && nth(E_OFF, 0, 0)->tag == on_n(0)->tag);
    stop();                           /* the transport stops: everything held goes */
    CHECK(count(E_OFF, 0) == 2);
    printf("ok %s\n", cur);
}

static void t_drum_off(void)
{
    cur = "drum-off";
    reset();
    par[0][TP_ENGINE] = EG_DRUMLINE;
    note(0, 0, 3, 100);               /* the pattern's 50 %: half a step */
    note(0, 4, 1, 100);
    st(0, 4)->len = 8;                /* two steps */
    start();
    run(10 * L16);
    CHECK(count(E_DOFF, 0) == 2);
    CHECK(nth(E_DOFF, 0, 0)->a == 2 && near(nth(E_DOFF, 0, 0)->t, L16 / 2, 1));
    CHECK(nth(E_DOFF, 0, 1)->a == 0 && near(nth(E_DOFF, 0, 1)->t, 6 * L16 + 3, 2));
    /* a key holds its sound until released; stop lets go of what is down */
    nev = 0;
    seq_key(&S, 0, 5, 1, 100);
    run(3 * L16);
    CHECK(count(E_DRUM, 0) == 1 && count(E_DOFF, 0) == 0);
    seq_key(&S, 0, 5, 0, 0);
    run(10);
    CHECK(count(E_DOFF, 0) == 1 && nth(E_DOFF, 0, 0)->a == 4);
    seq_key(&S, 0, 7, 1, 100);
    seq_key(&S, 0, 8, 1, 100);
    run(10);
    nev = 0;
    stop();
    CHECK(count(E_DOFF, 0) == 2 && nth(E_DOFF, 0, 0)->a == 6 && nth(E_DOFF, 0, 1)->a == 7);
    printf("ok %s\n", cur);
}

static void t_kit11(void)            /* a kit step holds all eleven sounds, and plays them in key order */
{
    cur = "kit11";
    reset();
    par[0][TP_ENGINE] = EG_DRUMLINE;
    for (int k = 1; k <= NDRUM; k++)
        note(0, 0, k, 100);
    CHECK(kit_mask(st(0, 0)) == KIT_ALL && !step_empty(st(0, 0)) && kit_first(st(0, 0)) == 1);
    start();
    run(10);
    CHECK(count(E_DRUM, 0) == NDRUM && nth(E_DRUM, 0, 0)->a == 0 && nth(E_DRUM, 0, NDRUM - 1)->a == NDRUM - 1);
    stop();
    kit_toggle(st(0, 0), 11);
    CHECK(!kit_has(st(0, 0), 11) && kit_has(st(0, 0), 10) && st(0, 0)->note[2] == 0 && st(0, 0)->note[3] == 0);
    {                                             /* a sound's own velocity (LANE_VEL0 + k): the snare at 50, the rest
                                                   * the step's 100 */
        int ln = lane_alloc(P.lane, 0, 0, (int)(LANE_VEL0 + 1u), 0);
        P.lane[ln].val[0] = 50;
        nev = 0;
        start();
        run(10);
        CHECK(count(E_DRUM, 0) == NDRUM - 1 && nth(E_DRUM, 0, 0)->a == 0 && nth(E_DRUM, 0, 0)->b == 100);
        CHECK(nth(E_DRUM, 0, 1)->a == 1 && nth(E_DRUM, 0, 1)->b == 50 && nth(E_DRUM, 0, 2)->a == 2);
        stop();
    }
    {                                             /* a sound's own pitch (LANE_TUNE0 + k): the snare 5 down, the rest
                                                   * the step's 3 up (fm1-loom#43) */
        int ln = lane_alloc(P.lane, 0, 0, (int)LANE_TUNE, 0), lo = lane_alloc(P.lane, 0, 0, (int)(LANE_TUNE0 + 1u), 0);
        P.lane[ln].val[0] = TUNE_0 + 3;
        P.lane[lo].val[0] = TUNE_0 - 5;
        nev = 0;
        start();
        run(10);
        CHECK(nth(E_DRUM, 0, 0)->a == 0 && nth(E_DRUM, 0, 0)->c == 3);
        CHECK(nth(E_DRUM, 0, 1)->a == 1 && nth(E_DRUM, 0, 1)->c == -5);
        CHECK(nth(E_DRUM, 0, 2)->a == 2 && nth(E_DRUM, 0, 2)->c == 3);
        stop();
    }
    printf("ok %s\n", cur);
}

static void t_record(void)
{
    cur = "record";
    reset();
    S.rec = 1;
    start();
    run(L16 * 6 / 10);                /* 60 % into step 1: nearer step 2 */
    seq_key(&S, 0, 60, 1, 99);   /* (the FM-1's own keys record 100, whatever they sound at) */
    CHECK(seq_rec_pos(&S, 0) == 1);
    run(L16 * 5 / 10);                /* held for half a step: QUANT 100 makes it a whole one (len 0) */
    seq_key(&S, 0, 60, 0, 0);
    run(10);
    CHECK(st(0, 1)->note[0] == 60 && st(0, 1)->vel == 100 && st(0, 1)->nudge == 0 && st(0, 1)->len == 0);
    /* overdub: a second note on the same step, the next pass (60 % into step 1 again) */
    run_to(16 * L16 + L16 * 6 / 10);
    seq_key(&S, 0, 64, 1, 80);
    run(10);
    seq_key(&S, 0, 64, 0, 0);
    run(10);
    CHECK(st(0, 1)->note[0] == 60 && st(0, 1)->note[1] == 64);
    /* quant 0 keeps the timing as a nudge */
    P.pat[0][0].quant = 0;
    run_to(32 * L16 + L16 + L16 * 3 / 10);   /* 30 % into step 2 (index 1) */
    seq_key(&S, 0, 67, 1, 80);
    run(10);
    CHECK(st(0, 1)->note[2] == 67);
    run_to(32 * L16 + 2 * L16 + L16 * 3 / 10);
    seq_key(&S, 0, 62, 1, 80);        /* 30 % into step 3: a fresh step, nudged +7 ticks */
    run(10);
    CHECK(st(0, 2)->note[0] == 62 && st(0, 2)->nudge == 7);
    /* a knob while recording: a lock on the playing step */
    seq_rec_knob(&S, 0, TP_RES, 77);
    CHECK(lane_find(P.lane, 0, 0, TP_RES, 0) >= 0 && P.lane[lane_find(P.lane, 0, 0, TP_RES, 0)].val[2] == 77);
    /* step record */
    stop();
    CHECK(seq_step_rec(&S, 0, 5, 72, 100) == 1 && st(0, 5)->note[0] == 72);
    CHECK(seq_step_rec(&S, 0, 5, 72, 100) == 0 && seq_step_rec(&S, 0, 5, 76, 100) == 1 && st(0, 5)->note[1] == 76);
    /* a step held + keys: the notes toggled */
    {
        static const uint8_t add[2] = {72, 79};
        CHECK(seq_step_add_notes(&S, 0, 5, add, 2, 90) == 2 && st(0, 5)->note[0] == 76 && st(0, 5)->note[1] == 79 &&
              st(0, 5)->vel == 90);
        CHECK(seq_step_add_notes(&S, 0, 9, add, 2, 0) == 2 && st(0, 9)->note[0] == 72 && st(0, 9)->vel == 100);
    }
    /* momentary: rec goes off while a key is held: its length is still written */
    reset();
    start();
    run(L16 * 2);
    seq_rec(&S, 1);
    seq_key(&S, 0, 60, 1, 100);
    run(L16 / 2);
    seq_rec(&S, 0);
    run(L16 / 2);
    seq_key(&S, 0, 60, 0, 0);
    run(10);
    seq_key(&S, 0, 64, 1, 100);       /* rec is off: not recorded */
    run(10);
    seq_key(&S, 0, 64, 0, 0);
    run(10);
    CHECK(st(0, 2)->note[0] == 60 && st(0, 2)->len == 0 && st(0, 2)->note[1] == 0 && st(0, 3)->note[0] == 0);   /* (one step) */
    printf("ok %s\n", cur);
}

/* live recording the OP-XY way: the transport waits for the first key, which lands on step 1 */
static void t_rec_wait(void)
{
    cur = "rec-wait";
    reset();
    note(1, 0, 67, 100);
    seq_rec(&S, 2);
    start();
    run(3 * L16);
    CHECK(S.playing && S.rec_wait && count(E_ON, -1) == 0 && count(E_STEP, -1) == 0);
    seq_key(&S, 0, 60, 1, 100);
    run(L16 / 2);
    CHECK(S.rec_wait == 0 && count(E_ON, 0) == 1 && on_n(0)->tag == (0x100u | 60u));   /* the key itself, once */
    CHECK(count(E_ON, 1) == 1 && near(nth(E_ON, 1, 0)->t, 3 * L16 + 1, 2));            /* the others start now */
    CHECK(st(0, 0)->note[0] == 60 && st(0, 0)->vel == 100 && st(0, 0)->nudge == 0);
    seq_key(&S, 0, 60, 0, 0);
    run(10);
    CHECK(st(0, 0)->len == 0);        /* (half a step held: a whole one at QUANT 100) */
    run_to(3 * L16 + 1 + 16 * L16);  /* the next pass plays the recorded note */
    run(10);
    CHECK(count(E_ON, 0) == 2 && on_n(1)->a == 60 && (on_n(1)->tag & 0x10000u));
    /* a drum key the same way, with the metronome silent while waiting */
    reset();
    par[0][TP_ENGINE] = EG_DRUMLINE;
    S.metronome = 2;
    seq_rec(&S, 2);
    start();
    run(2 * L16);
    CHECK(count(E_METRO, -1) == 0);
    seq_key(&S, 0, 3, 1, 100);
    run(10);
    CHECK(count(E_DRUM, 0) == 1 && count(E_METRO, -1) == 1 && kit_mask(st(0, 0)) == 1u << 2);   /* the hat (sound 3) */
    /* seq_rec(2) while playing is a plain rec */
    stop();
    seq_rec(&S, 0);
    start();
    seq_rec(&S, 2);
    run(L16);
    CHECK(S.rec == 1 && S.rec_wait == 0 && count(E_STEP, 0) >= 1);
    printf("ok %s\n", cur);
}

/* a note played just before a step lands on that step: heard once (the key), not again when the step comes */
static void t_rec_early(void)
{
    cur = "rec-early";
    reset();
    S.rec = 1;
    start();
    run(L16 * 6 / 10);                /* 60 % into step 1: nearer step 2 */
    seq_key(&S, 0, 60, 1, 99);
    run(L16 * 5 / 10);
    seq_key(&S, 0, 60, 0, 0);
    run(L16 * 2);
    CHECK(st(0, 1)->note[0] == 60);
    CHECK(count(E_ON, 0) == 1);       /* the key's own sound only */
    /* a chord of two early keys, and a kit's two sounds */
    reset();
    S.rec = 1;
    start();
    run(L16 * 6 / 10);
    seq_key(&S, 0, 60, 1, 99);
    seq_key(&S, 0, 64, 1, 99);
    run(L16);
    seq_key(&S, 0, 60, 0, 0);
    seq_key(&S, 0, 64, 0, 0);
    run(L16 * 2);
    CHECK(st(0, 1)->note[0] == 60 && st(0, 1)->note[1] == 64 && count(E_ON, 0) == 2);
    reset();
    par[0][TP_ENGINE] = EG_DRUMLINE;
    S.rec = 1;
    start();
    run(L16 * 6 / 10);
    seq_key(&S, 0, 1, 1, 99);
    seq_key(&S, 0, 3, 1, 99);
    run(L16 * 3);
    CHECK(kit_mask(st(0, 1)) == 5u && count(E_DRUM, 0) == 2);
    /* the recorded step does sound on the next pass, and a note on the current step still records late */
    reset();
    S.rec = 1;
    start();
    run(L16 * 6 / 10);
    seq_key(&S, 0, 60, 1, 99);
    seq_key(&S, 0, 60, 0, 0);
    run_to(16 * L16 + 2 * L16);
    CHECK(count(E_ON, 0) == 2);
    printf("ok %s\n", cur);
}

static void t_ext_clock(void)
{
    int i;
    cur = "ext-clock";
    reset();
    seq_ext_clock(&S);                /* internal (and send): a clock in is not followed */
    seq_advance(&S, 64, &sink);
    CHECK(S.ext == 0 && S.ext_pending == 0);
    reset();
    S.clock = SEQ_CLK_RECEIVE;
    note(0, 0, 60, 100);
    note(0, 1, 62, 100);
    seq_ext_clock(&S);
    start();
    CHECK(S.ext == 1 && count(E_ON, 0) == 1 && on_n(0)->t == 0);
    for (i = 0; i < 12; i++) {        /* 24 ppqn at 100 BPM: a tick every 1102.5 samples */
        run(1102);
        seq_ext_clock(&S);
        seq_advance(&S, 0, &sink);
    }
    CHECK(count(E_ON, 0) == 2 && on_n(1)->a == 62 && near(on_n(1)->t, 6 * 1102, 1));
    CHECK(seq_tempo(&S) > 95.0f && seq_tempo(&S) < 105.0f);
    run(SEQ_FS);                      /* the clock stops: internal again after half a second */
    CHECK(S.ext == 0 && count(E_STEP, 0) >= 3 && nth(E_STEP, 0, 2)->a == 2);
    seq_ext_clock(&S);                /* following, then set to send: its own tempo at once */
    seq_advance(&S, 64, &sink);
    CHECK(S.ext == 1);
    S.clock = SEQ_CLK_SEND;
    seq_advance(&S, 64, &sink);
    CHECK(S.ext == 0);
    printf("ok %s\n", cur);
}

/* the clock in's tempo, ticks seen at the start of 256-sample blocks (as the FM-1 sees them): steady at 89 BPM (it
 * swung 88-90, and the delay bent with it), then 120 followed */
static void t_ext_tempo(void)
{
    double at = 0.0, now = 0.0;
    float lo = 999.0f, hi = 0.0f;
    int b;
    cur = "ext-tempo";
    reset();
    S.clock = SEQ_CLK_RECEIVE;
    start();
    for (b = 0; b < 40 * 44100 / 256; b++) {          /* 40 s */
        double tick = 44100.0 * 60.0 / ((now < 30 * 44100.0 ? 89.0 : 120.0) * 24.0);
        now += 256.0;
        while (at <= now) {
            seq_ext_clock(&S);
            at += tick;
        }
        seq_advance(&S, 256, &sink);
        if (now > 5 * 44100.0 && now < 30 * 44100.0) {
            float t = seq_tempo(&S);
            lo = t < lo ? t : lo;
            hi = t > hi ? t : hi;
        }
    }
    CHECK(S.ext == 1 && lo == hi && lo > 88.7f && lo < 89.3f);
    CHECK(seq_tempo(&S) > 119.6f && seq_tempo(&S) < 120.4f);
    printf("ok %s\n", cur);
}

/* A host loop seek can deliver Stop, SPP and Continue before one audio update.
 * A later Continue/Start must survive Stop cleanup; a final Stop must win. */
static void t_transport_batch(void)
{
    cur = "transport-batch";
    reset();
    S.clock = SEQ_CLK_RECEIVE;
    note(0, 0, 60, 100);
    start();
    CHECK(S.playing);
    seq_stop(&S); seq_continue(&S);
    seq_advance(&S, 0, &sink);
    CHECK(S.playing);
    seq_continue(&S); seq_stop(&S);
    seq_advance(&S, 0, &sink);
    CHECK(!S.playing);
    seq_stop(&S); seq_start(&S, 1);
    seq_advance(&S, 0, &sink);
    CHECK(S.playing);
    seq_start(&S, 1); seq_stop(&S);
    seq_advance(&S, 0, &sink);
    CHECK(!S.playing);
    seq_continue(&S); seq_stop(&S); seq_continue(&S);
    seq_advance(&S, 0, &sink);
    CHECK(S.playing);
    stop();
    CHECK(!S.playing);
    seq_continue(&S); seq_advance(&S, 0, &sink);
    CHECK(S.playing);
    printf("ok %s\n", cur);
}

static void t_midi_out(void)
{
    int i, clocks = 0, starts = 0, ons = 0;
    cur = "midi-out";
    reset();
    S.clock = SEQ_CLK_SEND;
    S.send_notes = 1;
    par[2][TP_CHAN] = 1;              /* MIDI OUT on; the note goes out on the track's own channel (2 for T3) */
    note(2, 0, 60, 100);
    start();
    run_blocks(4 * L16 + 1);          /* (the clock waits for a stretch's end: at most a block late, never early) */
    for (i = 0; i < nev; i++)
        if (ev[i].kind == E_MIDI) {
            clocks += ev[i].a == 0xF8;
            starts += ev[i].a == 0xFA;
            ons += ev[i].a == 0x92 && ev[i].b == 60;
        }
    CHECK(clocks >= 24 && clocks <= 25 && starts == 1 && ons == 1);
    CHECK(nth(E_MIDI, -1, 3)->t >= 918 && nth(E_MIDI, -1, 3)->t < 918 + 256);   /* start, note on, clock, clock at
                                                                                * 1/24 of a quarter (by a block) */
    stop();
    CHECK(ev[nev - 1].kind == E_MIDI && ev[nev - 1].a == 0xFC);
    {                                             /* a kit's hit: its GM note, the off at its step's end (not at once) */
        uint32_t on_t = 0, off_t = 0;
        reset();
        S.send_notes = 1;
        par[3][TP_ENGINE] = EG_DRUMLINE;
        par[3][TP_CHAN] = 1;                      /* MIDI OUT on; the note goes out on T4's own channel (3) */
        note(3, 0, 1, 100);                       /* the kick */
        start();
        run(L16 + 10u);
        for (i = 0; i < nev; i++)
            if (ev[i].kind == E_MIDI && ev[i].b == 36) {
                if (ev[i].a == 0x93 && !on_t)
                    on_t = ev[i].t + 1u;
                if (ev[i].a == 0x83 && !off_t)
                    off_t = ev[i].t + 1u;
            }
        CHECK(on_t && off_t && off_t > on_t + L16 / 4u);
    }
    {                                             /* a note still on when the same note comes again: off, then on (never
                                                   * two ons, the first's off ending the second) */
        int last = 0, twice = 0, offs = 0;
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        note(0, 0, 60, 100);
        st(0, 0)->len = 8;                        /* two steps long */
        note(0, 1, 60, 100);
        start();
        run(4u * L16);
        for (i = 0; i < nev; i++)
            if (ev[i].kind == E_MIDI && ev[i].b == 60 && (ev[i].a & 0xF0) != 0xF0) {
                int on = (ev[i].a & 0xF0) == 0x90;
                twice |= on && last == 1;
                offs += !on;
                last = on ? 1 : 2;
            }
        CHECK(!twice && offs >= 2);
    }
    {                                             /* MIDI OUT off (TP_CHAN 0): no note out at all */
        int any = 0;
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 0;
        note(0, 0, 60, 100);
        start();
        run(2u * L16);
        for (i = 0; i < nev; i++)
            any |= ev[i].kind == E_MIDI && (ev[i].a & 0xF0) == 0x90;
        CHECK(!any);
    }
    {                                             /* a key from MIDI in plays (and records) but nothing of it goes back
                                                   * out: its note, or what its arp makes of it; the FM-1's own key
                                                   * does, and the arp it drives */
        int ons = 0, offs = 0;
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        seq_key_midi(&S, 0, 60, 1, 100);
        run(100);
        seq_key_midi(&S, 0, 60, 0, 0);
        run(100);
        CHECK(count(E_ON, 0) == 1 && count(E_OFF, 0) == 1 && count(E_MIDI, -1) == 0);
        seq_key(&S, 0, 62, 1, 100);
        run(100);
        seq_key(&S, 0, 62, 0, 0);
        run(100);
        for (i = 0; i < nev; i++)
            if (ev[i].kind == E_MIDI && ev[i].b == 62) {
                ons += ev[i].a == 0x90;
                offs += ev[i].a == 0x80;
            }
        CHECK(ons == 1 && offs == 1);
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        par[0][TP_PLAYER] = PL_ARP;
        par[0][TP_P1] = 5;
        par[0][TP_P3] = 1;
        seq_key_midi(&S, 0, 60, 1, 100);
        seq_key_midi(&S, 0, 64, 1, 100);
        run(4 * L16);
        CHECK(count(E_ON, 0) >= 3 && count(E_MIDI, -1) == 0);
        seq_key(&S, 0, 67, 1, 100);   /* the FM-1's own key joins: the arp is its playing now, out it goes */
        run(4 * L16);
        ons = 0;
        for (i = 0; i < nev; i++)
            ons += ev[i].kind == E_MIDI && ev[i].a == 0x90;
        CHECK(ons >= 3);
        seq_key(&S, 0, 60, 0, 0);
        seq_key(&S, 0, 64, 0, 0);
        seq_key(&S, 0, 67, 0, 0);
        run(2 * L16);
        CHECK(midi_n(0x90) == midi_n(0x80));
    }
    {                                             /* hold, and the strum rolled (roll > 0), from MIDI in: quiet; the
                                                   * FM-1's own key turns them back on, every on with its off */
        static const uint8_t chord[3] = {60, 64, 67};
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        par[0][TP_PLAYER] = PL_HOLD;
        seq_key_midi(&S, 0, 60, 1, 100);
        seq_key_midi(&S, 0, 60, 0, 0);
        run(100);
        CHECK(count(E_ON, 0) == 1 && count(E_MIDI, -1) == 0);
        seq_key(&S, 0, 62, 1, 100);
        seq_key(&S, 0, 62, 0, 0);
        run(100);
        CHECK(midi_n(0x90) == 1);
        seq_key_all_off(&S, 0);
        run(100);
        CHECK(midi_n(0x80) == 1);
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        par[0][TP_PLAYER] = PL_STRUM;
        par[0][TP_P1] = 20;                       /* rolled */
        seq_maestro_record(&S, 0, chord, 3);
        seq_key_midi(&S, 0, 62, 1, 100);
        run(2 * L16);
        seq_key_midi(&S, 0, 62, 0, 0);
        run(100);
        CHECK(count(E_ON, 0) == 3 && count(E_MIDI, -1) == 0);
        seq_key(&S, 0, 64, 1, 100);
        run(2 * L16);
        seq_key(&S, 0, 64, 0, 0);
        run(100);
        CHECK(midi_n(0x90) == 3 && midi_n(0x80) == 3);
    }
    for (int order = 0; order < 2; order++) {     /* MIDI in and the FM-1's key on one note, either way round: the one
                                                   * on out has its one off */
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        if (order)
            seq_key_midi(&S, 0, 60, 1, 100);
        seq_key(&S, 0, 60, 1, 100);
        if (!order)
            seq_key_midi(&S, 0, 60, 1, 100);
        run(100);
        if (order)
            seq_key(&S, 0, 60, 0, 0);
        seq_key_midi(&S, 0, 60, 0, 0);
        if (!order)
            seq_key(&S, 0, 60, 0, 0);
        run(100);
        CHECK(midi_n(0x90) == 1 && midi_n(0x80) == 1);
    }
    {                                             /* a key held while a step plays its note: two ons out, two offs (an
                                                   * off before the second on, so the receiver hears both) */
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        note(0, 0, 60, 100);
        seq_key(&S, 0, 60, 1, 100);
        run(100);
        start();
        run(L16 / 2);
        seq_key(&S, 0, 60, 0, 0);
        run(2u * L16);
        stop();
        CHECK(midi_n(0x90) == 2 && midi_n(0x80) == 2);
    }
    {                                             /* a kit key held when the keys let go (another track selected): its
                                                   * GM note's off goes out with it */
        reset();
        S.send_notes = 1;
        par[0][TP_ENGINE] = EG_DRUMLINE;
        par[0][TP_CHAN] = 1;
        seq_key(&S, 0, 1, 1, 100);                /* the kick: GM 36 */
        run(100);
        seq_key_all_off(&S, 0);
        run(100);
        seq_key(&S, 0, 1, 0, 0);
        run(100);
        CHECK(midi_n(0x90) == 1 && midi_n(0x80) == 1);
    }
    {                                             /* ALL NOTES OFF: every note still on out there gets its off, even one
                                                   * nothing else remembers (hold keeps sixteen: the seventeenth) */
        reset();
        S.send_notes = 1;
        par[0][TP_CHAN] = 1;
        par[0][TP_PLAYER] = PL_HOLD;
        for (i = 0; i < 17; i++)
            seq_key(&S, 0, 40 + i, 1, 100);
        run(100);
        for (i = 0; i < 17; i++)
            seq_key(&S, 0, 40 + i, 0, 0);
        run(100);
        CHECK(midi_n(0x90) == 17 && midi_n(0x80) == 0);
        seq_key_all_off(&S, 0);
        seq_midi_notes_off(&S);
        run(100);
        CHECK(midi_n(0x80) == 17);
        seq_midi_notes_off(&S);                   /* (once only) */
        run(100);
        CHECK(midi_n(0x80) == 17);
    }
    printf("ok %s\n", cur);
}

static void t_count_in(void)
{
    cur = "count-in";
    reset();
    note(0, 0, 60, 100);
    S.rec = 1;
    S.metronome = 1;
    S.count_in = 1;
    start();
    run(17 * L16);
    CHECK(count(E_METRO, -1) >= 5 && nth(E_METRO, -1, 0)->t == 0 && nth(E_METRO, -1, 0)->a == 1 &&
          near(nth(E_METRO, -1, 1)->t, 4 * L16 + 2, 2) && nth(E_METRO, -1, 1)->a == 0);
    CHECK(count(E_ON, 0) == 1 && near(on_n(0)->t, 16 * L16 + 8, 1) && S.count_in == 0 && S.rec == 1);
    /* keys in the count-in: the last half step before the downbeat lands on step 1, sounding once; earlier ones
     * are only heard */
    reset();
    S.rec = 1;
    S.count_in = 1;
    start();
    run_to(16 * L16 - L16 * 3 / 10);
    seq_key(&S, 0, 60, 1, 99);
    run(10);
    seq_key(&S, 0, 60, 0, 0);
    run_to(16 * L16 + L16);
    CHECK(S.count_in == 0 && st(0, 0)->note[0] == 60 && st(0, 0)->vel == 100);
    CHECK(count(E_ON, 0) == 1);
    reset();
    S.rec = 1;
    S.count_in = 1;
    start();
    run_to(16 * L16 - L16 * 7 / 10);
    seq_key(&S, 0, 60, 1, 99);
    seq_key(&S, 0, 60, 0, 0);
    run_to(16 * L16 + L16);
    CHECK(st(0, 0)->note[0] == 0 && count(E_ON, 0) == 1);
    reset();
    S.rec = 1;
    S.count_in = 2;
    start();
    run_to(16 * L16 - L16 * 3 / 10);
    seq_key(&S, 0, 60, 1, 99);
    seq_key(&S, 0, 60, 0, 0);
    run_to(32 * L16 + L16);
    CHECK(st(0, 0)->note[0] == 0);
    /* a kit key, and the second pass plays it */
    reset();
    par[0][TP_ENGINE] = EG_DRUMLINE;
    S.rec = 1;
    S.count_in = 1;
    start();
    run_to(16 * L16 - L16 * 2 / 10);
    seq_key(&S, 0, 3, 1, 99);
    run_to(16 * L16 + L16);
    CHECK(kit_mask(st(0, 0)) == 1u << 2 && count(E_DRUM, 0) == 1);
    run_to(32 * L16 + L16);
    CHECK(count(E_DRUM, 0) == 2);
    /* the metronome off while playing without rec */
    reset();
    S.metronome = 1;
    start();
    run(16 * L16);
    CHECK(count(E_METRO, -1) == 0);
    printf("ok %s\n", cur);
}

static void t_aux_tracks(void)
{
    cur = "aux-tracks";
    reset();
    note(0, 0, 60, 100);
    note(0, 1, 60, 100);
    start();
    run(3 * L16);
    CHECK(count(E_ON, 0) == 2);       /* both steps play: the throws are gone */
    /* eight sequenced tracks, then the two FX tracks: no tape */
    CHECK(NSEQT == 8 && AUX_GLFO == NSEQT && AUX_FX1 == NSEQT + 1 && AUX_FX2 == NSEQT + 2 && NALLTRK == 11);
    printf("ok %s\n", cur);
}

static void t_pattern_helpers(void)
{
    step_t s;
    int a, b;
    cur = "pattern-helpers";
    reset();
    memset(&s, 0, sizeof s);
    CHECK(step_empty(&s));
    step_toggle_note(&s, 60);
    step_toggle_note(&s, 64);
    CHECK(!step_empty(&s) && s.note[0] == 60 && s.note[1] == 64 && s.vel == 100);
    step_toggle_note(&s, 60);
    CHECK(s.note[0] == 64 && s.note[1] == 0);
    cond_ab(0, &a, &b);
    CHECK(a == 1 && b == 2);
    cond_ab(2, &a, &b);
    CHECK(a == 1 && b == 3);
    cond_ab(COND_NAB - 1, &a, &b);
    CHECK(a == 8 && b == 8);
    CHECK(tp_len(&P.pat[0][0]) == 16);
    printf("ok %s\n", cur);
}

/* phase: a track's position comes from the time since its step 1, so a scale or length change while it plays
 * lands where it would be had it always run so; PLAY after STOP starts every track from step 1 */
static ev_t *step_after(int trk, uint32_t t0)
{
    for (int i = 0; i < nev; i++)
        if (ev[i].kind == E_STEP && ev[i].trk == trk && ev[i].t >= t0)
            return &ev[i];
    return 0;
}
#define T16(n) ((uint32_t)(n) * 11025u / 2u)   /* n sixteenths at 120 BPM, exactly */
static void t_phase(void)
{
    ev_t *e;
    uint32_t t0;
    cur = "phase";
    reset();
    for (int i = 0; i < 16; i++)
        note(0, i, 60, 100), note(1, i, 62, 100);
    start();
    run_to(5 * L16 + 100);                       /* step 6 (index 5) is playing */
    P.pat[0][0].scale = TS_2;                    /* two sixteenths a step from now */
    t0 = now;
    run(4 * L16);
    e = step_after(0, t0);                       /* on its new grid: at 6 sixteenths, index 3 */
    CHECK(e && near(e->t, T16(6), 3) && e->a == 3);
    P.pat[0][0].scale = TS_4;                    /* a beat a step, set between two of its steps (at ~9.x) */
    run_to(9 * L16 + 2000);
    t0 = now;
    run(6 * L16);
    e = step_after(0, t0);
    CHECK(e && near(e->t, T16(12), 3) && e->a == 3);
    P.pat[0][0].scale = TS_1;                    /* back to a sixteenth a step, at ~15.4: the next sixteenth */
    t0 = now;
    run(2 * L16);
    e = step_after(0, t0);
    CHECK(e && near(e->t, T16(16), 3) && e->a == 0);
    e = step_after(1, t0);                       /* the other track never moved: with it */
    CHECK(e && near(e->t, T16(16), 3) && e->a == 0);
    run_to(T16(17) + 2500);
    tp_len_set(&P.pat[0][0], 12);                        /* a shorter pattern at ~17.5: at 18, where 12 steps would be */
    t0 = now;
    run(2 * L16);
    e = step_after(0, t0);
    CHECK(e && near(e->t, T16(18), 3) && e->a == 18 % 12);
    /* stop, start: from step 1 */
    stop();
    nev = 0;
    start();
    run(L16 / 2);
    e = step_after(0, 0);
    CHECK(e && e->a == 0);
    e = step_after(1, 0);
    CHECK(e && e->a == 0);
    printf("ok %s\n", cur);
}

/* a pattern cued on a track switches at the next bar line (16 sixteenths), even when track 1's pattern is
 * longer (its span is the "bar" for scenes and the song) */
static void t_cue_bar(void)
{
    ev_t *e;
    cur = "cue-bar";
    reset();
    tp_len_set(&P.pat[0][0], 64);                        /* track 1: four bars */
    for (int i = 0; i < 16; i++)
        note(1, i, 60, 100);
    pat_stw(&P, &P.pat[1][1], 0)->note[0] = 72, pat_stw(&P, &P.pat[1][1], 0)->vel = 100;   /* track 2, pattern 2: one note on step 1 */
    start();
    run_to(T16(5) + 100);
    seq_cue_pattern(&S, 1, 1);
    run_to(T16(15) + 100);
    CHECK(S.ppat[1] == 0 && S.pcue[1] == 1);     /* still waiting */
    run_to(T16(16) + 100);
    CHECK(S.ppat[1] == 1 && S.pcue[1] == 0xFF);  /* switched at the bar line, from its step 1 */
    e = step_after(1, T16(16) - 10);
    CHECK(e && near(e->t, T16(16), 3) && e->a == 0);
    printf("ok %s\n", cur);
}

/* ---------------------------------------------------------------- a kit's hits: each sound its own chance and
 * tricks (LANE_HIT0 lanes into P.hit[]); the sounds without their own play by the step's, together */
static int nhit_used;
static void hit_set(int trk, int step, int sound, int cond, int comp, int cval, int comp2, int cval2)
{
    int ln = lane_alloc(P.lane, trk, 0, (int)(LANE_HIT0 + (unsigned)(sound - 1)), 0);
    hit_t *h = &P.hit[nhit_used];
    (void)comp, (void)cval, (void)comp2, (void)cval2;   /* (the tricks are gone: the arguments stay for the calls) */
    h->cond = (uint8_t)cond;
    P.lane[ln].val[step] = (uint8_t)nhit_used++;
}
static int hits_of(int sound, uint32_t from, uint32_t to)   /* track 1's drum hits of sound (1..) in [from, to) */
{
    int i, n = 0;
    for (i = 0; i < nev; i++)
        n += ev[i].kind == E_DRUM && ev[i].trk == 0 && ev[i].a == sound - 1 && ev[i].t >= from && ev[i].t < to;
    return n;
}
static ev_t *hit_n(int sound, int k)
{
    int i;
    for (i = 0; i < nev; i++)
        if (ev[i].kind == E_DRUM && ev[i].trk == 0 && ev[i].a == sound - 1 && k-- == 0)
            return &ev[i];
    return 0;
}
static void kit_reset(void)
{
    reset();
    nhit_used = 0;
    par[0][TP_ENGINE] = EG_DRUMLINE;
}

/* FILL, LAST, NOT FILL: the bar before a scene change (the song's, a cue), the pattern's last pass before it */
static int ons_in(int trk, int note, uint32_t a, uint32_t b)   /* track trk's notes (0: any) in sixteenths [a, b) */
{
    int i, n = 0;
    for (i = 0; i < nev; i++)
        n += ev[i].kind == E_ON && ev[i].trk == trk && (!note || ev[i].a == note) &&
             ev[i].t + L16 / 2 >= T16(a) && ev[i].t + L16 / 2 < T16(b);
    return n;
}
static void t_fill(void)
{
    int n, i;
    cur = "fill";
    /* a block of three bars, then one of an empty pattern. NOT FILL plays bars 1 and 2, FILL bar 3 alone; track 2's
     * 2-bar pattern plays LAST on its second pass (bar 3, cut short) */
    reset();
    note(0, 0, 60, 100);
    st(0, 0)->cond = COND_NFILL;
    note(0, 12, 62, 100);
    st(0, 12)->cond = COND_FILL;
    tp_len_set(&P.pat[1][0], 32);
    note(1, 0, 50, 100);
    st(1, 0)->cond = COND_LAST;
    note(1, 16, 51, 100);
    st(1, 16)->cond = COND_LAST;
    song_place(&P.song, 0, 0, 3, 0);
    song_place(&P.song, 0, 3, 1, 1);
    song_place(&P.song, 1, 0, 3, 0);
    song_place(&P.song, 1, 3, 1, 1);
    start();
    run_to(T16(48) - L16 / 2);
    CHECK(ons_in(0, 60, 0, 48) == 2 && ons_in(0, 60, 32, 48) == 0);
    CHECK(ons_in(0, 62, 0, 48) == 1 && ons_in(0, 62, 44, 45) == 1);
    CHECK(ons_in(1, 0, 0, 48) == 1 && ons_in(1, 50, 32, 33) == 1);
    /* round again: bar 5 is the block's first again */
    run_to(T16(80) - L16 / 2);
    CHECK(ons_in(0, 60, 64, 80) == 1);
    stop();
    /* the song empty (no block to end): FILL and LAST never, NOT FILL always */
    reset();
    note(0, 0, 60, 100);
    st(0, 0)->cond = COND_FILL;
    note(0, 4, 61, 100);
    st(0, 4)->cond = COND_LAST;
    note(0, 8, 62, 100);
    st(0, 8)->cond = COND_NFILL;
    start();
    run_to(T16(64) - L16 / 2);
    CHECK(ons_in(0, 60, 0, 64) == 0 && ons_in(0, 61, 0, 64) == 0 && ons_in(0, 62, 0, 64) == 4);
    stop();
    /* FILL 50 %: a block's last bar every bar, about half of them */
    reset();
    note(0, 0, 60, 100);
    st(0, 0)->cond = COND_FILL + 2;
    song_place(&P.song, 0, 0, 1, 0);
    song_place(&P.song, 0, 1, 1, 0);
    start();
    for (n = 0, i = 0; i < 300; i++) {           /* (a bar at a time: the log would fill) */
        run_to(T16(16 * i + 16) - L16 / 2);
        n += ons_in(0, 60, 16 * (uint32_t)i, 16 * (uint32_t)i + 16);
        nev = 0;
    }
    CHECK(n > 110 && n < 190);
    stop();
    printf("ok %s\n", cur);
}
/* a kit sound's own FILL: the hat only in the bar before the change, the kick every bar */
static void t_hit_fill(void)
{
    cur = "hit fill";
    kit_reset();
    note(0, 12, 1, 100);
    note(0, 12, 3, 100);
    hit_set(0, 12, 3, COND_FILL, 0, 0, 0, 0);
    song_place(&P.song, 0, 0, 2, 0);
    song_place(&P.song, 0, 2, 2, 0);
    start();
    run_to(T16(64) - L16 / 2);
    CHECK(hits_of(1, 0, ~0u) == 4 && hits_of(3, 0, ~0u) == 2);
    CHECK(hits_of(3, T16(28) - L16 / 2, T16(29)) == 1 && hits_of(3, T16(60) - L16 / 2, T16(61)) == 1);
    printf("ok %s\n", cur);
}

static void t_hit_cond(void)
{
    int i, together = 1;
    cur = "hit cond";
    kit_reset();
    tp_len_set(&P.pat[0][0], 1);
    note(0, 0, 1, 100);                           /* the kick on 1:2, the hat always */
    note(0, 0, 3, 100);
    hit_set(0, 0, 1, COND_AB + 0, 0, 0, 0, 0);
    start();
    run(8 * L16 - L16 / 2);
    CHECK(hits_of(1, 0, ~0u) == 4 && hits_of(3, 0, ~0u) == 8);
    CHECK(near(hit_n(1, 1)->t, 2 * L16, 2));
    /* a chance on the hat alone, the kick plain: the kick every pass, the hat about half */
    stop();
    kit_reset();
    tp_len_set(&P.pat[0][0], 1);
    note(0, 0, 1, 100);
    note(0, 0, 3, 100);
    hit_set(0, 0, 3, 50, 0, 0, 0, 0);
    start();
    run(400 * L16);
    CHECK(hits_of(1, 0, ~0u) >= 399 && hits_of(3, 0, ~0u) > 150 && hits_of(3, 0, ~0u) < 250);
    /* the step's own chance (no hit of its own): its sounds together, as before */
    stop();
    kit_reset();
    tp_len_set(&P.pat[0][0], 1);
    note(0, 0, 1, 100);
    note(0, 0, 3, 100);
    st(0, 0)->cond = 50;
    start();
    run(400 * L16);
    CHECK(hits_of(1, 0, ~0u) > 150 && hits_of(1, 0, ~0u) < 250);
    for (i = 0; i < 400; i++)
        together &= hits_of(1, (uint32_t)i * L16 + L16 / 2, (uint32_t)(i + 1) * L16 + L16 / 2) ==
                    hits_of(3, (uint32_t)i * L16 + L16 / 2, (uint32_t)(i + 1) * L16 + L16 / 2);
    CHECK(together);
    /* a sound with its own beside the step's chance: the step's leaves it alone */
    stop();
    kit_reset();
    tp_len_set(&P.pat[0][0], 1);
    note(0, 0, 1, 100);
    note(0, 0, 3, 100);
    st(0, 0)->cond = COND_AB + 1;                 /* 2:2: the hat on the second of two */
    hit_set(0, 0, 1, COND_AB + 0, 0, 0, 0, 0);    /* the kick on the first */
    start();
    run(8 * L16 - L16 / 2);
    CHECK(hits_of(1, 0, ~0u) == 4 && hits_of(3, 0, ~0u) == 4 && hit_n(1, 0)->t < 4 && near(hit_n(3, 0)->t, L16, 2));
    printf("ok %s\n", cur);
}

static void t_hit_rec(void)                       /* a sound recorded back onto a step: none of its old settings there */
{
    int lh, lv;
    cur = "hit rec";
    kit_reset();
    tp_len_set(&P.pat[0][0], 4);
    note(0, 0, 3, 100);                           /* the hat on step 1; the kick taken off it, its flam and velocity left */
    hit_set(0, 0, 1, 50, 0, 0, 0, 0);
    lh = lane_find(P.lane, 0, 0, (int)LANE_HIT0, 0);
    lv = lane_alloc(P.lane, 0, 0, (int)LANE_VEL0, 0);
    P.lane[lv].val[0] = 30;
    hit_set(0, 0, 2, 50, 0, 0, 0, 0);        /* the snare's (not on the step either), left alone */
    S.rec = 1;
    start();
    run(4 * L16 + 50);                            /* step 1 again, just past */
    seq_key(&S, 0, 1, 1, 90);
    run(10);
    seq_key(&S, 0, 1, 0, 0);
    run(10);
    CHECK(kit_has(st(0, 0), 1) && P.lane[lh].val[0] == LOCK_NONE && P.lane[lv].val[0] == LOCK_NONE);
    CHECK(step_hit(&P, 0, 0, 0, 1) != 0);
    /* a sound already on the step keeps its own */
    hit_set(0, 0, 3, COND_AB, 0, 0, 0, 0);
    run(4 * L16 - 70);
    seq_key(&S, 0, 3, 1, 90);
    run(10);
    seq_key(&S, 0, 3, 0, 0);
    run(10);
    CHECK(step_hit(&P, 0, 0, 0, 2) && step_hit(&P, 0, 0, 0, 2)->cond == COND_AB);
    printf("ok %s\n", cur);
}


/* ------------------------------------------------------- the MOD track --- */
#define BAR (16u * L16)
static int lock_val(int trk, int param, uint32_t t)   /* the last lock sent to (trk, param) by time t, -1 none */
{
    int v = -1;
    for (int i = 0; i < nev && ev[i].t <= t; i++)
        if (ev[i].kind == E_LOCK && ev[i].trk == trk && ev[i].a == param)
            v = ev[i].b;
    return v;
}
static int locks_in(int trk, int param, uint32_t from, uint32_t to)   /* locks sent to (trk, param) in [from, to) */
{
    int n = 0;
    for (int i = 0; i < nev; i++)
        n += ev[i].kind == E_LOCK && ev[i].trk == trk && ev[i].a == param && ev[i].t >= from && ev[i].t < to;
    return n;
}
/* as engine_render: each block's first call (k 0: the MOD glides' values are sent there), then its stretches */
static void mrun(uint32_t n)
{
    while (n) {
        uint32_t b = n < 256u ? n : 256u;
        seq_advance(&S, 0, &sink);
        run(b);
        n -= b;
    }
}
static void mrun_to(uint32_t t) { mrun(t > now ? t - now : 0); }
/* MOD's row: bars from .. hold pattern pat (0..7); T1's pattern 1 across the song, so there is one */
static void mod_block(int from, int bars, int pat)
{
    song_remove(&P.song, SONG_MOD, from);
    song_place(&P.song, SONG_MOD, from, bars, pat);
    song_place(&P.song, 0, 0, 64, 0);
}
/* MOD pattern pat: len steps of scale; sc 0: its block across the song */
static int mod_lane(int pat, int len, int scale, int sc, int tgt, int param, int glide)
{
    int k;
    md_len_set(&P.mod[pat], len);
    P.mod[pat].scale = (uint8_t)scale;
    if (!sc)
        mod_block(0, 64, pat);
    k = mod_lane_add(P.lane, pat, tgt, param, glide);
    if (k < 0)
        fail("mod_lane_add");
    return k;
}
/* a MOD pattern past 64 steps (format 37): its values past step 64 in its later pages' lanes; a glide across a page */
static void t_mod_pages(void)
{
    int k, j;
    cur = "mod pages";
    reset();
    par[0][TP_CUT] = 64;
    k = mod_lane(0, 256, TS_1, 0, 0, TP_CUT, 1);     /* 256 sixteenths: 20 on step 1, 100 on step 129, 40 on 201 */
    P.lane[k].val[0] = 20;
    j = mod_lane_pgw(P.lane, k, 128);
    CHECK(j >= 0 && j != k && lane_page(&P.lane[j]) == 2 && mod_lane_pgw(P.lane, k, 150) == j);
    P.lane[j].val[LV(128)] = 100;
    P.lane[mod_lane_pgw(P.lane, k, 200)].val[LV(200)] = 40;
    {
        uint8_t ix[NMODL];
        CHECK(mod_lanes(P.lane, 0, ix) == 1 && ix[0] == k && mod_val_at(P.lane, k, 128) == 100 &&
              mod_val_at(P.lane, k, 64) == LOCK_NONE && lane_count(P.lane) == 3);
    }
    start();
    mrun(257 * L16 + 100);
    CHECK(lock_val(0, TP_CUT, 0) == 20);
    CHECK(abs(lock_val(0, TP_CUT, 64 * L16 + 32) - 60) <= 1);   /* half way to step 129 (across the second page) */
    CHECK(lock_val(0, TP_CUT, 128 * L16 + 100) == 100);
    CHECK(lock_val(0, TP_CUT, 200 * L16 + 150) == 40);
    CHECK(lock_val(0, TP_CUT, 256 * L16 + 200) == 20);          /* the next pass */
    stop();
    mod_lane_drop(P.lane, k, 0);                                /* removed: every page's lane */
    CHECK(lane_count(P.lane) == 0);
    printf("ok %s\n", cur);
}
/* a track's group (Play 2's GROUP, seq_trk_t perc): a kit drums; a slice track drums by its engine; set, either way */
static void t_groups(void)
{
    cur = "groups";
    reset();
    par[1][TP_ENGINE] = EG_SLICE;
    par[2][TP_ENGINE] = EG_DRUMLINE;
    CHECK(!seq_is_perc(&S, 0) && seq_is_perc(&S, 1) && seq_is_perc(&S, 2));
    S.t[1].perc = 2;                                 /* the slice track melodic, a knit drums */
    S.t[0].perc = 1;
    CHECK(seq_is_perc(&S, 0) && !seq_is_perc(&S, 1));
    S.t[2].perc = 2;                                 /* (a kit stays drums) */
    CHECK(seq_is_perc(&S, 2));
    printf("ok %s\n", cur);
}
static void t_mod_glide(void)
{
    int k;
    cur = "mod glide";
    reset();
    par[0][TP_CUT] = 64;
    /* four steps of a bar each: 20 on the first, 100 on the third, a glide */
    k = mod_lane(0, 4, TS_16, 0, 0, TP_CUT, 1);
    P.lane[k].val[0] = 20;
    P.lane[k].val[2] = 100;
    start();
    mrun(5 * BAR + 100);
    CHECK(lock_val(0, TP_CUT, 0) == 20);
    CHECK(abs(lock_val(0, TP_CUT, BAR / 2) - 40) <= 1);   /* a quarter of the way: 20 + 80 / 4 */
    CHECK(abs(lock_val(0, TP_CUT, BAR) - 60) <= 1);       /* the bar between: half way */
    CHECK(abs(lock_val(0, TP_CUT, 3 * BAR / 2) - 80) <= 1);
    CHECK(lock_val(0, TP_CUT, 2 * BAR + 100) == 100);
    CHECK(locks_in(0, TP_CUT, 2 * BAR + 100, 4 * BAR) == 0);   /* past the last value: it holds */
    CHECK(lock_val(0, TP_CUT, 4 * BAR + 100) == 20);       /* the next pass */
    /* every value of the ramp on the way, one at a time (a glide, not a jump) */
    {
        int last = 20, ok = 1;
        for (int i = 0; i < nev && ev[i].t < 2 * BAR + 10; i++)
            if (ev[i].kind == E_LOCK && ev[i].trk == 0 && ev[i].a == TP_CUT) {
                ok &= ev[i].b >= last && ev[i].b <= last + 1;
                last = ev[i].b;
            }
        CHECK(ok && last == 100);
    }
    printf("ok %s\n", cur);
}
/* a slice track's slices: custom only from the knob or a step's own lock. Lanes left from another engine's KNOB 2:
 * a MOD lane on or gliding past its value (4) and a shaped pattern's ramp past it send 32's (3); a lock of custom, and
 * a ramp from or to one, and any other engine, send 4 */
static int locks_of(int trk, int param, int v)
{
    int n = 0;
    for (int i = 0; i < nev; i++)
        n += ev[i].kind == E_LOCK && ev[i].trk == trk && ev[i].a == param && ev[i].b == v;
    return n;
}
static void t_slice_custom_lanes(void)
{
    int k, e, at4 = 0;
    cur = "slice custom lanes";
    for (e = 1; e >= 0; e--) {                   /* 1 knit, then 0 slice */
        reset();
        par[0][TP_ENGINE] = e ? EG_KNIT : EG_SLICE;
        k = mod_lane(0, 4, TS_16, 0, 0, TP_E2, 1);
        P.lane[k].val[0] = 0;
        P.lane[k].val[1] = 20;
        P.lane[k].val[2] = SL_CUSTOM;
        start();
        mrun(3 * BAR);
        CHECK(locks_of(0, TP_E2, 5) >= 1 && (locks_of(0, TP_E2, SL_CUSTOM) > 0) == e);
        stop();
        reset();                                 /* a pattern's lanes: a ramp 0 to 20 and back */
        par[0][TP_ENGINE] = e ? EG_KNIT : EG_SLICE;
        P.pat[0][0].shape = 100;
        k = lane_alloc(P.lane, 0, 0, TP_E2, 0);
        P.lane[k].val[0] = 0;
        P.lane[k].val[8] = 20;
        start();
        mrun(2 * BAR);
        CHECK(locks_of(0, TP_E2, 5) >= 1 && (locks_of(0, TP_E2, SL_CUSTOM) > 0) == e);
        at4 = 0;                                 /* (each engine's own moment: the first lock at custom's number or past it;
                                                  * the sequencer sends the ramp as it is, the synth clamps it) */
        for (k = 0; k < nev && !at4; k++)
            if (ev[k].kind == E_LOCK && ev[k].trk == 0 && ev[k].a == TP_E2 && ev[k].b >= SL_CUSTOM)
                at4 = (int)ev[k].t;
        CHECK(at4 > 0 && lock_val(0, TP_E2, (uint32_t)at4 - 1u) == SL_CUSTOM - 1 &&   /* (3 until then) */
              lock_val(0, TP_E2, (uint32_t)at4) >= SL_CUSTOM && (e ? lock_val(0, TP_E2, (uint32_t)at4) == SL_CUSTOM : 1));
        stop();
        reset();                                 /* custom's own lock, shaped: as it was */
        par[0][TP_ENGINE] = e ? EG_KNIT : EG_SLICE;
        P.pat[0][0].shape = 100;
        k = lane_alloc(P.lane, 0, 0, TP_E2, 0);
        P.lane[k].val[0] = SL_CUSTOM;
        P.lane[k].val[8] = 0;
        start();
        mrun(BAR / 2);
        CHECK(lock_val(0, TP_E2, 0) == SL_CUSTOM && lock_val(0, TP_E2, BAR / 16) == SL_CUSTOM);
        mrun_to(BAR + 100);
        CHECK(lock_val(0, TP_E2, BAR + 100) == SL_CUSTOM);
        stop();
    }
    printf("ok %s\n", cur);
}
/* a track's slice points (pattern.h LANE_CUTS) are in the pool and nothing here plays or edits them: every lane helper
 * over every track, pattern, step and MOD pattern; the sequencer with them beside locks and a MOD lane; a slot going
 * from a lock to points and back, with another generation and (a project loaded) with the same one */
static int cuts_lane(int trk, uint8_t v)
{
    int k = lane_alloc(P.lane, (int)LANE_CUTS + trk, 0, LANE_CUT, 0);
    for (int i = 0; i < PAGE_STEPS; i++)
        P.lane[k].val[i] = (uint8_t)(v + i);
    return k;
}
static int far_locks(void)                       /* locks sent to no parameter of no track */
{
    int n = 0;
    for (int i = 0; i < nev; i++)
        n += ev[i].kind == E_LOCK && (ev[i].trk > MODT_MST || ev[i].a >= NTP);
    return n;
}
static void t_cuts_lanes(void)
{
    static lane_t was[NLANE];
    uint8_t ix[NMODL];
    int k, n;
    cur = "slice points' lanes";
    reset();
    for (k = 0; k < NTRK; k++)
        CHECK(cuts_lane(k, (uint8_t)k) == k && lane_is_cuts(&P.lane[k]) && !lane_is_mod(&P.lane[k]));
    CHECK(lane_count(P.lane) == NTRK && lane_alloc(P.lane, (int)LANE_CUTS + 3, 0, LANE_CUT, 0) == 3);
    P.lane[NTRK].trk = LANE_CUTS + NTRK;         /* past the tracks, another pattern, another parameter: none */
    P.lane[NTRK].param = LANE_CUT;
    CHECK(!lane_is_cuts(&P.lane[NTRK]));
    P.lane[NTRK].trk = LANE_CUTS, P.lane[NTRK].pat = 1;
    CHECK(!lane_is_cuts(&P.lane[NTRK]));
    P.lane[NTRK].pat = 0, P.lane[NTRK].param = LANE_POOL;
    CHECK(!lane_is_cuts(&P.lane[NTRK]));
    for (k = 0; k < NLANE; k++)
        was[k] = P.lane[k];
    for (int t = 0; t < NALLTRK + 2; t++)
        for (int pt = 0; pt < NPATT; pt++) {
            for (int s = 0; s < NSTEP; s++) {
                CHECK(!step_has_lock(P.lane, t, pt, s) && !step_tune(P.lane, t, pt, s));
                for (int snd = 0; snd < NDRUM; snd++)
                    CHECK(step_tune_own(P.lane, t, pt, s, snd) == LOCK_NONE && !step_vel(P.lane, t, pt, s, snd) &&
                          !step_hit(&P, t, pt, s, snd));
                step_clear_locks(P.lane, t, pt, s);
            }
            CHECK(!lane_pool_get(P.lane, t, pt) && lane_find(P.lane, t, pt, LANE_CUT, 0) < 0);
            pattern_clear_locks(P.lane, t, pt);
            lane_pool_set(P.lane, t, pt, 0);
            lane_pool_free(P.lane, t);
            CHECK(!mod_lanes(P.lane, pt, ix));
            for (int p = 0; p < NTP; p++)
                CHECK(mod_lane_find(P.lane, pt, t, p) < 0);
            CHECK(mod_lane_find(P.lane, pt, t, LANE_CUT) < 0);
        }
    CHECK(!memcmp(was, P.lane, sizeof was));
    for (k = 8; k < NLANE; k++)
        lane_alloc(P.lane, 0, k & 7, k, 0);
    CHECK(lane_count(P.lane) == NLANE && lane_alloc(P.lane, 1, 0, TP_CUT, 0) < 0);
    patterns_init(&P);
    CHECK(!lane_count(P.lane));

    reset();                                     /* playing: points on every track, a lock and a MOD lane */
    for (k = 0; k < NTRK; k++) {
        cuts_lane(k, (uint8_t)(k + 1));
        st(k, 0)->note[0] = 60;
        st(k, 0)->vel = 100;
    }
    P.pat[0][0].shape = 100;
    k = lane_alloc(P.lane, 0, 0, TP_CUT, 0);
    P.lane[k].val[0] = 30;
    P.lane[k].val[8] = 90;
    k = mod_lane(0, 4, TS_16, 1, 1, TP_RES, 1);
    P.lane[k].val[0] = 10;
    P.lane[k].val[2] = 90;
    for (k = 0; k < NLANE; k++)
        was[k] = P.lane[k];
    start();
    mrun(2 * BAR);
    seq_mod_hand(&S, 1, TP_RES);
    mrun(BAR);
    stop();
    mrun(BAR / 16);
    for (k = n = 0; k < nev; k++)
        n += ev[k].kind == E_LOCK;
    CHECK(n > 8 && !far_locks() && !memcmp(was, P.lane, sizeof was));
    for (k = 0; k < NTRK; k++)
        CHECK(S.lrt[k].applied == LOCK_NONE && !S.lrt[k].ramp);

    for (int same = 0; same < 2; same++)         /* a lock's slot becomes points: 0 cleared and allocated between two
                                                  * blocks, 1 replaced with the same generation (a project loaded) */
        for (int how = 0; how < 2; how++) {      /* 0 found while playing, 1 at the stop */
            reset();
            k = lane_alloc(P.lane, 2, 0, TP_CUT, 0);
            P.lane[k].val[0] = 30;
            st(2, 0)->note[0] = 60;
            st(2, 0)->vel = 100;
            start();
            mrun(BAR / 4);
            CHECK(lock_val(2, TP_CUT, now) == 30);
            n = P.lane[k].gen;
            lane_clear(P.lane, k);
            CHECK(cuts_lane(2, 1) == k && P.lane[k].gen != (uint8_t)n);
            if (same)
                P.lane[k].gen = (uint8_t)n;
            if (how)
                stop();
            mrun(BAR / 4);
            CHECK(lock_val(2, TP_CUT, now) == LOCK_NONE && !far_locks() && S.lrt[k].applied == LOCK_NONE);
            if (!how) {                          /* and back: the slot's new lock plays */
                n = P.lane[k].gen;
                lane_clear(P.lane, k);
                CHECK(lane_alloc(P.lane, 2, 0, TP_RES, 0) == k && P.lane[k].gen != (uint8_t)n);
                P.lane[k].val[0] = 44;
                mrun(BAR);
                CHECK(lock_val(2, TP_RES, now) == 44 && !far_locks());
                stop();
            }
        }
    printf("ok %s\n", cur);
}
static void t_mod_step(void)
{
    int k;
    cur = "mod step";
    reset();
    k = mod_lane(0, 4, TS_4, 0, 0, TP_RES, 0);
    P.lane[k].val[1] = 90;
    P.lane[k].val[3] = 30;
    start();
    mrun(16 * L16 + 100);
    CHECK(locks_in(0, TP_RES, 0, 4 * L16) == 0);          /* before the first value: nothing */
    CHECK(lock_val(0, TP_RES, 4 * L16 + 100) == 90);
    CHECK(locks_in(0, TP_RES, 4 * L16 + 100, 12 * L16) == 0);   /* a step lane jumps, then holds */
    CHECK(lock_val(0, TP_RES, 12 * L16 + 100) == 30);
    CHECK(locks_in(0, TP_RES, 12 * L16 + 100, 16 * L16 + 100) == 0);   /* the next pass: held till step 2 */
    printf("ok %s\n", cur);
}
static void t_mod_before_first(void)
{
    int k;
    cur = "mod before first";
    reset();
    par[0][TP_CUT] = 40;
    k = mod_lane(0, 4, TS_16, 0, 0, TP_CUT, 1);           /* a glide whose first value is on step 3: from the knob */
    P.lane[k].val[2] = 100;
    start();
    mrun(3 * BAR);
    CHECK(lock_val(0, TP_CUT, 10) == 40);
    CHECK(abs(lock_val(0, TP_CUT, BAR) - 70) <= 1);
    CHECK(lock_val(0, TP_CUT, 2 * BAR + 100) == 100);
    printf("ok %s\n", cur);
}
static void t_mod_hand(void)
{
    int k;
    cur = "mod hand";
    reset();
    k = mod_lane(0, 4, TS_16, 0, 0, TP_CUT, 1);
    P.lane[k].val[0] = 20;
    P.lane[k].val[2] = 100;
    start();
    mrun(BAR / 2);
    seq_mod_hand(&S, 0, TP_CUT);                          /* the knob turned: the knob's value, at once */
    mrun(10);
    CHECK(lock_val(0, TP_CUT, BAR / 2 + 100) == LOCK_NONE);
    CHECK(locks_in(0, TP_CUT, BAR / 2 + 100, 2 * BAR) == 0);   /* the hand has it until the next value */
    mrun(2 * BAR);
    CHECK(lock_val(0, TP_CUT, 2 * BAR + 100) == 100);
    printf("ok %s\n", cur);
}
static void t_mod_over_lock(void)
{
    int k, l;
    cur = "mod over lock";
    reset();
    for (int i = 0; i < 16; i++)
        note(0, i, 60, 100);
    l = lane_alloc(P.lane, 0, 0, TP_CUT, 0);                  /* the pattern's own lock on every step: 10 */
    for (int i = 0; i < 16; i++)
        P.lane[l].val[i] = 10;
    k = mod_lane(0, 4, TS_4, 0, 0, TP_CUT, 0);
    P.lane[k].val[0] = 70;
    start();
    mrun(8 * L16);
    CHECK(lock_val(0, TP_CUT, 8 * L16) == 70);            /* the MOD lane wins over the lock */
    CHECK(locks_in(0, TP_CUT, 10, 8 * L16) == 0);
    song_remove(&P.song, SONG_MOD, 0);                     /* no MOD block: the pattern's lock plays again */
    mrun(10 * L16);
    CHECK(lock_val(0, TP_CUT, 18 * L16) == 10);
    CHECK(P.lane[l].val[3] == 10);                         /* (the pattern's lane is as it was) */
    printf("ok %s\n", cur);
}
static void t_mod_scene(void)
{
    int k, k2;
    cur = "mod switch";
    /* the next block's pattern, a lane on the same target: it carries on from the value */
    reset();
    k = mod_lane(0, 8, TS_16, 0, 0, TP_CUT, 1);           /* P1: 0 .. 80 over 8 bars */
    P.lane[k].val[0] = 0;
    P.lane[k].val[7] = 70;
    k2 = mod_lane(1, 4, TS_16, 1, 0, TP_CUT, 1);          /* P2 on the same target: its first value on step 3 */
    P.lane[k2].val[2] = 120;
    song_resize(&P.song, SONG_MOD, 0, 5);                 /* P1 in bars 1-5, P2 from bar 6 */
    song_place(&P.song, SONG_MOD, 5, 4, 1);
    start();
    mrun_to(4 * BAR + 100);
    CHECK(abs(lock_val(0, TP_CUT, 4 * BAR + 100) - 40) <= 1);   /* P1 as it was (4 bars of 7) */
    mrun_to(5 * BAR + 300);
    CHECK(abs(lock_val(0, TP_CUT, 5 * BAR + 300) - 50) <= 2);   /* P2: from P1's value (50), no jump */
    CHECK(locks_in(0, TP_CUT, 5 * BAR - 300, 5 * BAR + 300) <= 2);
    mrun_to(7 * BAR + 100);
    CHECK(lock_val(0, TP_CUT, 7 * BAR + 100) == 120);      /* to P2's first value */
    printf("ok %s\n", cur);
}
static void t_mod_mute_none(void)
{
    int k, v;
    cur = "mod none";
    reset();
    par[0][TP_CUT] = 50;
    k = mod_lane(0, 4, TS_16, 0, 0, TP_CUT, 1);
    P.lane[k].val[0] = 20;
    P.lane[k].val[2] = 100;
    start();
    mrun(BAR);
    v = seq_mod_value(&S, 0, TP_CUT);                      /* (the value playing: the UI's) */
    CHECK(v >= 58 && v <= 62 && v == lock_val(0, TP_CUT, now));
    /* past the block: nothing moves, the knob's value again */
    reset();
    k = mod_lane(0, 4, TS_16, 0, 0, TP_CUT, 0);
    P.lane[k].val[0] = 33;
    song_resize(&P.song, SONG_MOD, 0, 2);
    start();
    mrun(BAR);
    CHECK(lock_val(0, TP_CUT, BAR) == 33);
    mrun(3 * BAR);
    CHECK(lock_val(0, TP_CUT, 2 * BAR + 300) == LOCK_NONE);
    CHECK(locks_in(0, TP_CUT, 2 * BAR + 300, 4 * BAR) == 0);
    stop();
    /* a lane removed while it plays: the knob's value again */
    reset();
    k = mod_lane(0, 4, TS_16, 0, 0, TP_CUT, 0);
    P.lane[k].val[0] = 33;
    start();
    mrun(BAR);
    lane_clear(P.lane, k);
    mrun(300);
    CHECK(lock_val(0, TP_CUT, now) == LOCK_NONE);
    stop();                                                /* stopped: the knob's own again */
    CHECK(lock_val(0, TP_CUT, now) == LOCK_NONE);
    printf("ok %s\n", cur);
}
/* an edit while it plays: the glide planned again at once, from the value now to the new next value; a glide never
 * cuts the blocks (its value once a block, at the block's start) */
static void t_mod_edit(void)
{
    int k, v;
    uint32_t cuts = 0;
    cur = "mod edit";
    reset();
    k = mod_lane(0, 4, TS_16, 0, 0, TP_CUT, 1);
    P.lane[k].val[0] = 20;
    P.lane[k].val[2] = 100;
    start();
    while (now < BAR / 2) {                                /* (no notes: a block is one stretch but at a sixteenth) */
        uint32_t k2 = seq_until_event(&S, 256u);
        cuts += k2 < 256u && S.six_to_next >> 8 > k2 + 2u;
        mrun(256);
    }
    CHECK(cuts == 0);
    v = lock_val(0, TP_CUT, now);
    CHECK(abs(v - 40) <= 1);
    P.lane[k].val[2] = 30;                                 /* the next value now 30 */
    S.mod_edit = 1;
    mrun(300);
    CHECK(abs(lock_val(0, TP_CUT, now) - v) <= 1);         /* from where it was */
    mrun_to(BAR + BAR / 4);
    CHECK(abs(lock_val(0, TP_CUT, now) - (v + (30 - v) / 2)) <= 2);   /* half way to 30 */
    mrun_to(2 * BAR + 300);
    CHECK(lock_val(0, TP_CUT, now) == 30);
    P.lane[k].val[3] = 90;                                 /* a value added past it, on a step lane now */
    P.lane[k].pat &= (uint8_t)~LANE_GLIDE;
    S.mod_edit = 1;
    mrun(300);
    CHECK(lock_val(0, TP_CUT, now) == 30);
    mrun_to(3 * BAR + 300);
    CHECK(lock_val(0, TP_CUT, now) == 90);
    P.lane[k].val[0] = P.lane[k].val[2] = P.lane[k].val[3] = LOCK_NONE;   /* every value off: the knob's */
    S.mod_edit = 1;
    mrun(300);
    CHECK(lock_val(0, TP_CUT, now) == LOCK_NONE);
    printf("ok %s\n", cur);
}
/* a scene whose MOD pattern has no lane on a target, or none ("-"): the target back to its knob, and it stays there
 * (the user heard the drums' filter move in a scene whose pattern does not move it) */
static void t_mod_leave(void)
{
    int k, k2;
    cur = "mod leave";
    reset();
    k = mod_lane(0, 4, TS_16, 0, MODT_MST, MS_DFILT, 1);  /* scene 1: the drums' filter 61 -> 20 over 2 bars */
    P.lane[k].val[0] = 61;
    P.lane[k].val[2] = 20;
    k2 = mod_lane(1, 4, TS_16, 1, 0, TP_CUT, 1);           /* another pattern, on T1's cutoff only */
    P.lane[k2].val[0] = 30;
    P.lane[k2].val[3] = 90;
    song_resize(&P.song, SONG_MOD, 0, 2);                 /* P1 bars 1-2, P2 3-7, P1 again on 8, then none */
    song_place(&P.song, SONG_MOD, 2, 5, 1);
    song_place(&P.song, SONG_MOD, 7, 1, 0);
    start();
    mrun(BAR);
    CHECK(abs(lock_val(MODT_MST, MS_DFILT, now) - 40) <= 2);
    mrun_to(2 * BAR + 300);
    CHECK(lock_val(MODT_MST, MS_DFILT, now) == LOCK_NONE);   /* the knob's at the switch */
    mrun_to(6 * BAR);
    CHECK(locks_in(MODT_MST, MS_DFILT, 2 * BAR + 300, 6 * BAR) == 0);   /* and it stays */
    CHECK(lock_val(0, TP_CUT, 6 * BAR) >= 30);
    mrun_to(6 * BAR + 300);
                                                          /* P1 again at bar 8: its glide from its step 1 */
    mrun_to(7 * BAR + 300);
    CHECK(lock_val(MODT_MST, MS_DFILT, now) == 61 && lock_val(0, TP_CUT, now) == LOCK_NONE);
                                                          /* no block at bar 9: both the knobs' */
    mrun_to(8 * BAR + 300);
    CHECK(lock_val(MODT_MST, MS_DFILT, now) == LOCK_NONE);
    mrun_to(12 * BAR);
    CHECK(locks_in(MODT_MST, MS_DFILT, 8 * BAR + 300, 12 * BAR) == 0 && locks_in(0, TP_CUT, 8 * BAR + 300, 12 * BAR) == 0);
    printf("ok %s\n", cur);
}
static void t_mod_master(void)
{
    int k;
    cur = "mod master";
    reset();
    k = mod_lane(0, 4, TS_1, 0, MODT_MST, 5, 0);
    P.lane[k].val[1] = 99;
    start();
    mrun(3 * L16);
    CHECK(lock_val(MODT_MST, 5, 2 * L16) == 99);
    CHECK(mod_lane_add(P.lane, 0, MODT_MST, 5, 1) == k);   /* the same target again: the same lane */
    for (int i = 0; i < NMODL - 1; i++)
        CHECK(mod_lane_add(P.lane, 0, 1, TP_CUT + i, 0) >= 0);
    CHECK(mod_lane_add(P.lane, 0, 2, TP_CUT, 0) == -2);   /* eight a pattern */
    printf("ok %s\n", cur);
}

int main(void)
{
    t_mod_glide();
    t_groups();
    t_mod_pages();
    t_slice_custom_lanes();
    t_cuts_lanes();
    t_mod_step();
    t_mod_before_first();
    t_mod_hand();
    t_mod_over_lock();
    t_mod_scene();
    t_mod_mute_none();
    t_mod_edit();
    t_mod_leave();
    t_mod_master();
    t_pattern_helpers();
    t_phase();
    t_cue_bar();
    t_timing();
    t_scale();
    t_groove();
    t_length();
    t_long_page();
    t_pages();
    t_chord();
    t_loop();
    t_cond();
    t_fill();
    t_locks();
    t_kit11();
    t_hit_cond();
    t_hit_fill();
    t_hit_rec();
    t_song();
    t_song_bars();
    t_song_block();
    t_song_end();
    t_arp();
    t_arpx();
    t_maestro();
    t_player_switch();
    t_step_players();
    t_hold_player();
    t_random_player();
    t_drum_off();
    t_record();
    t_rec_wait();
    t_rec_early();
    t_ext_clock();
    t_ext_tempo();
    t_transport_batch();
    t_midi_out();
    t_count_in();
    t_aux_tracks();
    printf("all sequencer tests passed\n");
    return 0;
}
