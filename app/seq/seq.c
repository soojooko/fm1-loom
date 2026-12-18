/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8 sequencer; see seq.h for the model.
 *
 * Time. Every timer is a count of samples left in Q8 (a 24.8 fixed point: the fraction keeps the
 * tempo exact across steps, X0X's trick), counted down by seq_advance and due when under SEQ_DUE. NEVER
 * means no event. The sixteenth timer is the master: it drives the metronome, the count-in, the bar
 * (the song's blocks, cued patterns) and the punch fills; the tracks run their own step timers from the same
 * tempo, so they stay in phase with it. A track's step fires on its grid plus an offset (the groove
 * and the step's nudge); the offset is folded into the time to the next step, as X0X folds swing,
 * so no event needs a look-ahead.
 *
 * Keys. The main loop's keys (seq_key and friends, the punch keys too) go into a small ring and are
 * played inside the interrupt at the next seq_advance, so the players, the brain, the punch state
 * and the recording all run in one context and the sink is only ever called from the interrupt.
 *
 * Components. A step's two components both run; the three skips gate the trigger, the step's locks or
 * the step's other component by the pass count. The step's condition (a chance, A:B) and its skip trigger
 * decide whether the step happens at all, its jump included; a jump back or stay starts a new pass. The components in force on a step are resolved once
 * when the step is reached (tr->act) and reused by its pulse repeats and ratchets.
 *
 * Locks. A lane's value at a step is sent before the step's notes; it lasts until the next step that plays
 * without a lock of its own on the lane, which gets the knob back (LOCK_NONE): a lock is its step's (and the
 * empty steps' after it). With shape > 0 the lane is a line instead: the value holds until the lane's next
 * locked step and moves toward it across the gap, flat for (100 - shape) % of the gap, then a straight line
 * (a pattern start does not restore the knob then). The knob gets its lane back too when the track leaves the
 * pattern, and when the transport stops.
 *
 * Grooves. The project's type (seq.groove_type) picks a timing table (ticks a sixteenth) and a
 * velocity table over the bar's sixteenths; the project's signed amount (seq.groove_amt) scales them (a negative amount
 * mirrors the timing: early instead of late, narrow instead of wide). The random types roll each hit
 * within their table's range.
 *
 * Throws (punch-in FX) that change the sequence run here (mute, stutter, repeat, echo, the fills, octave,
 * chop and ring); the engine gets the union of held and sequenced FX through the sink (and seq_punch_mask per
 * track) and does the rest (wobble, pan). */
#include "seq.h"

#define NEVER 0xFFFFFFFFu
/* due: an event fires when its timer is under SEQ_DUE, so the events of the next few samples fire together at the
 * first one's sample, up to SEQ_NEAR samples early (a timer's successor still counts from its exact time: the carry is
 * the whole remainder). One stretch for them all, not one each (the steps, the sixteenth and a note's off often fall a
 * sample or two apart: each stretch costs the render ~6 % of a block on the FM-1) */
#ifndef SEQ_NEAR
#define SEQ_NEAR 8u
#endif
#define SEQ_DUE (SEQ_NEAR << 8)
#define TAG_KEY 0x100u                /* live keys: TAG_KEY | note */
#define TAG_ARP 0x200u
#define TAG_PLAYER 0x300u             /* maestro / hold: TAG_PLAYER | note */
#define TAG_STEP (1u << 16)            /* steps: TAG_STEP | step * 16 + note index + ratchet * 1024 */
#define RAMP_MAX 8                    /* lock lanes ramping at once, per track */

/* a track scale in half sixteenths: TS_HALF .. TS_16 */
static const uint8_t TS_HALVES[NTS] = {1, 2, 4, 6, 8, 10, 12, 16, 32};
static const uint8_t GM_DRUM[NDRUM] = {36, 38, 42, 46, 39, 45, 50, 63, 70, 67, 75};
/* grooves: for each type a timing offset in ticks (PPS = 24 a sixteenth, late when positive) and a velocity
 * offset for each sixteenth of the bar (0-based: 0 = beat 1, 2 = its "and", 4 = beat 2 ...), at the full amount
 * (99). For the types in GROOVE_RND_T / GROOVE_RND_V the table entry is a range: the hit rolls a value in -x..x.
 * Swing at +50 puts the upbeats a quarter sixteenth late (the old swing 75 %); at +99 half a sixteenth. */
static const int8_t GROOVE_T[NGROOVE][16] = {
    {0, 12, 0, 12, 0, 12, 0, 12, 0, 12, 0, 12, 0, 12, 0, 12},     /* swing: every upbeat */
    {0, 6, 0, 4, 0, 6, 0, 4, 0, 6, 0, 4, 0, 6, 0, 4},             /* lilt: lighter */
    {0, 0, 8, 0, 0, 0, -4, 0, 0, 0, 8, 0, 0, 0, -4, 0},           /* weave: the "and" of 1 and 3 late, of 2 and 4 early */
    {0, 0, 0, 0, -2, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0},            /* stretch: 2 a touch early, 4 later: an uneven lean */
    {4, 6, 4, 6, 4, 6, 4, 6, 4, 6, 4, 6, 4, 6, 4, 6},             /* drunk: random, every beat */
    {2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3},             /* jitter: a subtle random wobble */
    {0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1},             /* accent: subtle off grid */
    {0, 1, 0, 1, 2, 1, 0, 1, 0, 1, 0, 1, 2, 1, 0, 1},             /* lazy: 2 and 4 laid back */
    {0, -2, 5, -2, 0, -2, 5, -2, 0, -2, 5, -2, 0, -2, 5, -2},     /* push pull: the "e" pushed, the "and" pulled */
    {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5},             /* sway: random push and pull */
    {0, 4, 0, 4, 0, 4, 0, 4, 0, 4, 0, 4, 0, 4, 0, 4},             /* swell: a subtle swing */
};
static const int8_t GROOVE_V[NGROOVE][16] = {
    {0},                                                          /* swing: velocity unchanged */
    {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4},             /* lilt: variable */
    {0, 0, 6, 0, 0, 0, -6, 0, 0, 0, 6, 0, 0, 0, -6, 0},           /* weave: the late ones over, the early ones under */
    {0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0},           /* stretch: 2 and 4 louder */
    {20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20},   /* drunk: aggressive random */
    {24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24},   /* jitter: a wide random range */
    {20, -6, -6, -6, 10, -6, -6, -6, 20, -6, -6, -6, 10, -6, -6, -6},   /* accent: the key beats */
    {-10, -16, -10, -16, -10, -16, -10, -16, -10, -16, -10, -16, -10, -16, -10, -16},   /* lazy: low */
    {16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16},   /* push pull: high random variation */
    {8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8},             /* sway: some random variation */
    {-20, -7, 7, 20, -20, -7, 7, 20, -20, -7, 7, 20, -20, -7, 7, 20},   /* swell: ramps across the beat */
};
#define GROOVE_RND_T ((1u << GR_DRUNK) | (1u << GR_JITTER) | (1u << GR_SWAY))
#define GROOVE_RND_V ((1u << GR_LILT) | (1u << GR_DRUNK) | (1u << GR_JITTER) | (1u << GR_PUSHPULL) | (1u << GR_SWAY))
/* the arp's speeds: the period in sixteenths as NUM / DEN */
static const uint8_t ARP_NUM[NARPSPD] = {6, 4, 3, 8, 2, 3, 4, 1, 2, 1, 1, 1},
                     ARP_DEN[NARPSPD] = {1, 1, 1, 3, 1, 2, 3, 1, 3, 2, 3, 4};

/* ------------------------------------------------------------- scales --- */
#define MAJOR_MASK 0x0AB5u            /* C major: the maestro's harmonic field (the conductor is gone) */
static int mask_len(uint16_t m)
{
    int n = 0;
    while (m) {
        n += m & 1u;
        m >>= 1;
    }
    return n;
}

static int floor_div(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
/* a division by 12 out of line (the scales', every few notes): a compiler that makes it a 64-bit multiply (the open
 * pi32v2 LLVM does; JieLi's divides) must not inline that among 16-bit loads (the scale masks): felucca-bsp
 * docs/CPU.md, a register now and then a bit off */
static __attribute__((noinline)) int mod12(int x) { return (x % 12 + 12) % 12; }
static __attribute__((noinline)) int fdiv12(int x) { return floor_div(x, 12); }

/* the note's degree (octave * scale length + index) from the key's tonic, snapping a note outside the
 * scale to the nearest scale note (ties go down) */
static int note_to_deg(int note, int key, uint16_t mask)
{
    int pc = mod12(note - key), d, idx = 0, i, oct;
    if (!(mask >> pc & 1u)) {
        for (d = 1; d < 12; d++) {
            if (mask >> mod12(pc - d) & 1u) {
                note -= d;
                break;
            }
            if (mask >> mod12(pc + d) & 1u) {
                note += d;
                break;
            }
        }
        pc = mod12(note - key);
    }
    for (i = 0; i < pc; i++)
        idx += mask >> i & 1u;
    oct = fdiv12(note - key);
    return oct * mask_len(mask) + idx;
}

static int deg_to_note(int deg, int key, uint16_t mask)
{
    int len = mask_len(mask), oct = floor_div(deg, len), idx = deg - oct * len, pc = 0, i;
    for (i = 0; i < 12; i++)
        if (mask >> i & 1u) {
            if (idx == 0) {
                pc = i;
                break;
            }
            idx--;
        }
    return key + oct * 12 + pc;
}

static int clamp_note(int n) { return n < 0 ? 0 : n > 127 ? 127 : n; }
static int in_scale(int note, int key, uint16_t mask) { return mask >> mod12(note - key) & 1u; }



/* ------------------------------------------------------------ helpers --- */
static uint32_t rng_next(uint32_t *r)
{
    uint32_t x = *r ? *r : 1;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *r = x;
}

static void midi(const seq_sink_t *o, uint8_t st, uint8_t d1, uint8_t d2)
{
    if (o->midi)
        o->midi(o->ctx, st, d1, d2);
}

static tpat_t *tpat(const seq_t *s, int t) { return &s->P->pat[t][s->ppat[t] < NPATT ? s->ppat[t] : 0]; }
static int pat_len(const tpat_t *p) { return tp_len(p) < 1 ? 1 : tp_len(p) > NSTEP ? NSTEP : tp_len(p); }
/* the pattern's loop (a crop of it: pat_loop): its steps, and the one after p (wrapping at the loop's end) */
static int loop_len(const tpat_t *p)
{
    int f, e;
    pat_loop(p, &f, &e);
    return e - f;
}
static int loop_after(const tpat_t *p, int pos, int *wrapped)
{
    int f, e, n = pos + 1;
    pat_loop(p, &f, &e);
    if (n >= e || n < f) {
        n = f;
        if (wrapped)
            *wrapped = 1;
    }
    return n;
}
static int loop_before(const tpat_t *p, int pos)   /* the step before pos in the loop (wrapping at its start) */
{
    int f, e;
    pat_loop(p, &f, &e);
    return pos <= f || pos >= e ? e - 1 : pos - 1;
}
static int loop_from(const tpat_t *p)
{
    int f, e;
    pat_loop(p, &f, &e);
    return f;
}
static int is_drum(const seq_t *s, int t) { return t < NTRK && s->par[t][TP_ENGINE] == EG_DRUMLINE; }
static int is_slice(const seq_t *s, int t) { return t < NTRK && s->par[t][TP_ENGINE] == EG_SLICE; }
/* a percussive track for the throws: the kit, or a synth track in the drums group (Play 2's GROUP; a slice track's
 * default: a break's parts). It plays notes (a slice track's pick slices) but takes the drums' throws: their octave
 * (the engine raises its pitch: a note moved would pick another slice), the drum fills (a slice track's on its own
 * slices: fill_slices) */
static int is_perc(const seq_t *s, int t)
{
    return is_drum(s, t) || (t < NTRK && (s->t[t].perc == 1 || (s->t[t].perc != 2 && is_slice(s, t))));
}
int seq_is_perc(const seq_t *s, int trk) { return is_perc(s, trk); }
static int ts_halves(const tpat_t *p) { return TS_HALVES[p->scale < NTS ? p->scale : TS_1]; }

float seq_tempo(const seq_t *s) { return s->ext ? s->ext_bpm : s->bpm; }

/* samples per sixteenth, Q8 */
static uint32_t six_q8(const seq_t *s)
{
    float bpm = seq_tempo(s), q;
    if (bpm < 20.0f)
        bpm = 20.0f;
    if (bpm > 300.0f)
        bpm = 300.0f;
    q = (float)SEQ_FS * 60.0f / bpm / 4.0f;
    return (uint32_t)(q * 256.0f);
}

uint32_t seq_step_q8(const seq_t *s, int trk)
{
    int sc = trk >= 0 && trk < NSEQT ? tpat(s, trk)->scale : TS_1;
    if (sc >= NTS)
        sc = TS_1;
    return six_q8(s) / 2u * TS_HALVES[sc];
}

int seq_bar_step(const seq_t *s) { return s->bar16 & 15; }

/* the sixteenth of the bar a step of track t falls on (its scale), or -1 between sixteenths */
static int step_six(const tpat_t *p, int step)
{
    int h = ts_halves(p) * step;
    return (h & 1) ? -1 : (h >> 1) & 15;
}

/* ------------------------------------------------------------- grooves --- */
static int groove_amount(const seq_t *s)
{
    int a = s->groove_amt;
    return a < -99 ? -99 : a > 99 ? 99 : a;
}

static int groove_roll(seq_t *s, int t, int range)   /* -range .. range */
{
    if (range <= 0)
        return 0;
    return (int)(rng_next(&s->t[t].rng) % (uint32_t)(2 * range + 1)) - range;
}

/* the step's timing offset, Q8: the groove's ticks on its sixteenth scaled by the project's amount, plus its nudge */
static int32_t step_off(seq_t *s, int t, int p, uint32_t L)
{
    const tpat_t *tp = tpat(s, t);
    const step_t *st = pat_st(s->P, tp, p);
    int32_t off = (int32_t)(L / PPS) * st->nudge;
    int six, amt, g = s->groove_type < NGROOVE ? s->groove_type : 0, tk;
    if (ts_halves(tp) == 1)
        off /= 2;                     /* a half-sixteenth step: a full nudge would swallow it */
    six = step_six(tp, p);
    amt = groove_amount(s);
    if (six < 0 || !amt)
        return off;
    tk = GROOVE_T[g][six];
    if (GROOVE_RND_T >> g & 1u)
        tk = groove_roll(s, t, tk);
    off += (int32_t)(six_q8(s) / PPS) * tk * amt / 99;
    return off;
}

static int groove_vel(seq_t *s, int t, int p, int vel)
{
    const tpat_t *tp = tpat(s, t);
    int six = step_six(tp, p), amt = groove_amount(s), g = s->groove_type < NGROOVE ? s->groove_type : 0, v;
    if (six >= 0 && amt) {
        v = GROOVE_V[g][six];
        if (GROOVE_RND_V >> g & 1u)
            v = groove_roll(s, t, v);
        vel += v * (amt < 0 ? -amt : amt) / 99;
    }
    return vel < 1 ? 1 : vel > 127 ? 127 : vel;
}

/* ------------------------------------------------------------ MIDI notes --- */
/* a note on out on the track's channel, with MIDI OUT on (NOTES and the track's; a MIDI track's always: its notes
 * sound nowhere else), unless a key from MIDI in (or its player) is playing it: s->quiet */
static void midi_off(seq_t *s, int t, int note, const seq_sink_t *o);
static void midi_on(seq_t *s, int t, int note, int vel, const seq_sink_t *o)
{
    uint32_t *w, b = 1u << (note & 31);
    int ch;
    if (t >= NTRK || s->quiet ||
        (s->par[t][TP_ENGINE] != EG_MIDI && (!s->send_notes || !(s->par[t][TP_CHAN] & 1u))))
        return;
    ch = tp_midi_ch(s->par[t], t);
    if (ch != s->player[t].sent_ch) {            /* another channel now: what is still on ends on the old one */
        for (int i = 0; i < 128; i++)
            midi_off(s, t, i, o);
        s->player[t].sent_ch = (uint8_t)ch;
    }
    for (int i = 0; i < SEQ_PENDING; i++) {      /* the same note's off pending: it no longer ends the new one */
        seq_off_t *e = &s->t[t].off[i];
        if (e->used && e->kind == OFF_NOTE && e->note == note)
            e->note = 0;                         /* (its off still ends the voice; no MIDI off from it) */
    }
    w = &s->player[t].sent[note >> 5 & 3];
    if (*w & b)                                  /* still on out there (a key, a step, a ratchet): off first, so a
                                                  * receiver hears two notes and each on has its off */
        midi(o, (uint8_t)(0x80 | ch), (uint8_t)note, 0);
    *w |= b;
    midi(o, (uint8_t)(0x90 | ch), (uint8_t)note, (uint8_t)vel);
}

/* its off: if its on went out (whatever MIDI OUT says now: a receiver never keeps a note hanging) */
static void midi_off(seq_t *s, int t, int note, const seq_sink_t *o)
{
    uint32_t *w, b = 1u << (note & 31);
    if (t >= NTRK)
        return;
    w = &s->player[t].sent[note >> 5 & 3];
    if (*w & b) {
        *w &= ~b;
        midi(o, (uint8_t)(0x80 | s->player[t].sent_ch), (uint8_t)note, 0);
    }
}

/* --------------------------------------------------------- note offs --- */
static void fire_off(seq_t *s, int t, seq_off_t *e, const seq_sink_t *o)
{
    e->used = 0;
    s->t[t].off_mask &= (uint16_t)~(1u << (e - s->t[t].off));
    switch (e->kind) {
    case OFF_DRUM:
        if (o->drum_off)
            o->drum_off(o->ctx, t, (int)e->note - 1);
        if (e->note >= 1 && e->note <= NDRUM)   /* its MIDI note ends with it (midi_off: if it went out) */
            midi_off(s, t, GM_DRUM[e->note - 1], o);
        break;
    default:
        if (o->note_off)
            o->note_off(o->ctx, t, e->tag);
        if (e->note)
            midi_off(s, t, e->note, o);
        break;
    }
}

static void add_off(seq_t *s, int t, uint32_t tag, int kind, int note, uint32_t at_q8, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    seq_off_t *e = 0, *soon = 0;
    uint32_t m;
    for (m = tr->off_mask; m; m &= m - 1u) {   /* the pending ones (off_mask: their used flags) */
        seq_off_t *c = &tr->off[__builtin_ctz(m)];
        if (c->tag == tag && c->kind == kind) {   /* the same note again: its off moves */
            e = c;
            break;
        }
        if (!soon || c->off_at < soon->off_at)
            soon = c;
    }
    if (!e && (~(uint32_t)tr->off_mask & ((1u << SEQ_PENDING) - 1u)))   /* else the first free one */
        e = &tr->off[__builtin_ctz(~(uint32_t)tr->off_mask)];
    if (!e) {                         /* full: the soonest goes now */
        fire_off(s, t, soon, o);
        e = soon;
    }
    e->off_at = at_q8 < SEQ_DUE ? SEQ_DUE : at_q8;
    e->tag = tag;
    e->kind = (uint8_t)kind;
    e->note = (uint8_t)note;
    e->used = 1;
    tr->off_mask |= (uint16_t)(1u << (e - tr->off));
}

static void cancel_offs(seq_t *s, int t, const seq_sink_t *o)   /* everything pending goes off now */
{
    uint32_t m;
    while ((m = s->t[t].off_mask) != 0u)      /* (lowest first, as they were scanned) */
        fire_off(s, t, &s->t[t].off[__builtin_ctz(m)], o);
}

/* ------------------------------------------------------------- emitting --- */
/* ALL NOTES OFF: every note still on out there ends (a key let go on a track that turned into a kit, an off the key
 * ring dropped: nothing else would end them) */
static void midi_flush(seq_t *s, const seq_sink_t *o)
{
    for (int t = 0; t < NTRK; t++)
        for (int w = 0; w < 4; w++)
            for (int i = 0; s->player[t].sent[w] && i < 32; i++)
                if (s->player[t].sent[w] >> i & 1u)
                    midi_off(s, t, w * 32 + i, o);
}

/* a note of a synth track with a scheduled off */
static void emit_note(seq_t *s, int t, int note, int vel, int glide_ms, uint32_t tag, uint32_t len_q8,
                      const seq_sink_t *o)
{
    if (o->note_on)
        o->note_on(o->ctx, t, note, vel, glide_ms, tag);
    midi_on(s, t, note, vel, o);
    add_off(s, t, tag, OFF_NOTE, note, len_q8, o);
}

/* ---------------------------------------------------------------- random --- */
/* a track whose player is PL_RAND (its steps generate notes; seq.c rand_notes) */
static int rand_track(const seq_t *s, int t) { return t >= 0 && t < NTRK && !is_drum(s, t) && s->par[t][TP_PLAYER] % NPL == PL_RAND; }
/* streams of a step's draws: independent numbers from the same seed and step */
enum { ST_NOTE, ST_PITCH, ST_OCT, ST_TIME, ST_TIME2, ST_VEL, ST_VEL2, ST_GATE, ST_GATE2 };
static uint32_t st_hash(uint32_t x)              /* a 32-bit avalanche (splitmix's) */
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
/* the phrase is a function of the seed and the generator step only: a frozen seed repeats exactly */
static uint32_t st_rand(uint32_t seed, uint8_t step, int stream)
{
    return st_hash(seed ^ st_hash((uint32_t)step * 0x9E3779B9u + (uint32_t)stream * 0x85EBCA6Bu));
}
/* a 0..100 chance (the knobs are 0..127: the same reading as PK_PCT's display) */
static int st_pct(int v) { return (v * 100 + 63) / 127; }
/* the pool a random track's pattern picks its pitches from (pattern.h LANE_POOL), cached by lane_epoch */
static uint16_t rand_pool(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    int pat = s->ppat[t] < NPATT ? s->ppat[t] : 0;
    if (tr->st_pool_lane != 0xFF && tr->st_pool_epoch == lane_epoch) {
        const lane_t *l = &s->P->lane[tr->st_pool_lane];
        if (l->used && l->param == LANE_POOL && l->trk == t && l->pat == pat)
            return (uint16_t)(l->val[0] | (uint16_t)(l->val[1] & 0x0Fu) << 8);
    }
    {
        int k = lane_find(s->P->lane, t, pat, LANE_POOL, 0);
        tr->st_pool_lane = (uint8_t)(k < 0 ? 0xFF : k);
        tr->st_pool_epoch = lane_epoch;
        return k < 0 ? 0u : lane_pool_get(s->P->lane, t, pat);
    }
}
/* a generator cycle ends: the phrase seeds move on, each at its knob's chance; 0 % keeps them, so it repeats */
static void rand_wrap(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    tr->st_cyc = 0;
    tr->st_cycle++;
    if (st_hash(tr->st_seed_pit + tr->st_cycle * 0x9E3779B9u) % 100u < (uint32_t)st_pct(s->par[t][TP_P2]))
        tr->st_seed_pit = st_hash(tr->st_seed_pit ^ 0xA5A5A5A5u ^ tr->st_cycle);
    if (st_hash(tr->st_seed_rh + tr->st_cycle * 0x85EBCA6Bu) % 100u < (uint32_t)st_pct(s->par[t][TP_P3]))
        tr->st_seed_rh = st_hash(tr->st_seed_rh ^ 0x5A5A5A5Au ^ tr->st_cycle);
}
/* the generator's step: begin is before the step fires, end after it (rests and mutes move it too) */
static void rand_begin(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    int len = s->par[t][TP_AP2];
    if (len < 1) len = 1;
    if (len > NSTEP) len = NSTEP;
    if (tr->st_cyc >= len)                    /* (the length may have been turned down while it played) */
        rand_wrap(s, t);
    tr->st_step = tr->st_cyc;
}
static void rand_end(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    int len = s->par[t][TP_AP2];
    if (len < 1) len = 1;
    if (len > NSTEP) len = NSTEP;
    if (++tr->st_cyc >= len)
        rand_wrap(s, t);
}
/* a random step's note: one pitch class from the pool, an octave in the range, the knobs' velocity and gate */
/* a step's note as it plays (a written note and a random step's the same way) */
static int step_note(seq_t *s, int t, int note)
{
    (void)s;
    (void)t;
    return clamp_note(note);
}
static void rand_notes(seq_t *s, int t, const step_t *st, int p, int vel, uint32_t len_q8, int glide, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const uint8_t *par = s->par[t];
    int src = st->note[0] ? st->note[0] : 60, pc = -1, lo, oct, note;
    uint32_t tag;
    {
        uint16_t pool = rand_pool(s, t);
        if (st_hash(tr->st_seed_rh + (uint32_t)tr->st_step * 0x9E3779B9u) % 100u >= (uint32_t)st_pct(par[TP_P1])) {
            return;
        }
        if (!pool)
            pool = 0x0FFFu;                   /* no pool picked: every pitch class */
        {
            int n = __builtin_popcount(pool & 0x0FFFu);
            uint32_t idx = st_rand(tr->st_seed_pit, tr->st_step, ST_PITCH) % (uint32_t)(n ? n : 1);
            for (int b = 0; b < 12; b++)
                if (pool >> b & 1u) {
                    if (!idx--) {
                        pc = b;
                        break;
                    }
                }
        }
        if (pc < 0)
            pc = src % 12;
        lo = rand_oct_lo(par[TP_P4]);
        oct = (int)(st_rand(tr->st_seed_pit, tr->st_step, ST_OCT) % (uint32_t)(lo + rand_oct_hi(par[TP_RUP]) + 1)) - lo;
        note = clamp_note((src / 12 + oct) * 12 + pc);   /* the slot's note sets the register (C4 for an implicit one) */
        note = step_note(s, t, note);         /* as a written note's */
        if (vel < 1)
            vel = 100;
        if (!len_q8)
            len_q8 = tr->step_q8 / 2u;
        if (st_rand(tr->st_seed_rh, tr->st_step, ST_VEL) % 100u < (uint32_t)st_pct(par[TP_AP3])) {
            vel = vel * (int)(50u + st_rand(tr->st_seed_rh, tr->st_step, ST_VEL2) % 101u) / 100;
            vel = vel < 1 ? 1 : vel > 127 ? 127 : vel;
        }
        if (st_rand(tr->st_seed_rh, tr->st_step, ST_GATE) % 100u < (uint32_t)st_pct(par[TP_AP4])) {
            len_q8 = len_q8 / 100u * (10u + st_rand(tr->st_seed_rh, tr->st_step, ST_GATE2) % 191u);
            if (!len_q8)
                len_q8 = 1;
        }
        if (!len_q8)
            len_q8 = 1;
    }
    tag = TAG_STEP | (uint32_t)(p * 16);
    emit_note(s, t, note, vel, glide, tag, len_q8, o);
    tr->last_note[0] = (uint8_t)note;
    tr->last_step = (uint8_t)p;
    tr->last_vel = (uint8_t)vel;
    tr->last_glide = (uint8_t)(glide > 255 ? 255 : glide);
}

/* a drum hit semi semitones from its key's pitch (a step's note); len_q8 > 0 schedules its drum_off (the gated and
 * loop play modes end with it; a hit of the same sound under the same tag moves the off), 0 = the key holds it */
static void emit_drum(seq_t *s, int t, int sound, int vel, int semi, uint32_t tag, uint32_t len_q8, const seq_sink_t *o)
{
    if (sound < 0 || sound >= NDRUM)
        return;
    if (o->drum)
        o->drum(o->ctx, t, sound, vel, semi, 0, 0);
    midi_on(s, t, GM_DRUM[sound], vel, o);   /* the MIDI note: off with the hit's (fire_off), or with its key */
    if (!len_q8 && tag != TAG_KEY)
        midi_off(s, t, GM_DRUM[sound], o);
    if (len_q8)
        add_off(s, t, tag | (uint32_t)sound, OFF_DRUM, sound + 1, len_q8, o);
}

/* live recording put a note on a step that has not played yet (a key just before it): the key sounded it, so that
 * step skips it once */
static void skip_clear(seq_trk_t *tr)
{
    for (int i = 0; i < SN; i++)
        tr->skip_note[i] = 0;
    tr->skip_kit = 0;
    tr->skip_pos = 0xFFFF;
}
static int skip_has(const seq_trk_t *tr, int p, int note)
{
    if (tr->skip_pos != p)
        return 0;
    for (int i = 0; i < SN; i++)
        if (tr->skip_note[i] == note)
            return 1;
    return 0;
}
static void skip_add(seq_trk_t *tr, int pos, int note, int kit)
{
    if (tr->skip_pos != pos)
        skip_clear(tr);
    tr->skip_pos = (uint16_t)pos;
    if (kit) {
        tr->skip_kit |= (uint16_t)(1u << (note - 1));
        return;
    }
    for (int i = 0; i < SN; i++)
        if (!tr->skip_note[i] || tr->skip_note[i] == note) {
            tr->skip_note[i] = (uint8_t)note;
            return;
        }
}

/* ------------------------------------------------------------ the step --- */
static uint32_t len_of(uint32_t L, int len)   /* a step's len in samples Q8 (stopping short of overflowing) */
{
    uint32_t q = (uint32_t)step_len_q(len), l4 = L / 4u;
    return l4 && q > 0xF0000000u / l4 ? 0xF0000000u : l4 * q;
}
static void step_arp(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8);
static void step_strum(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8, uint32_t tag,
                       const seq_sink_t *o);
/* each track's lanes (bit k: lane k used, on that track), made once a seq_advance call (lane_masks_make) instead of
 * every firing track scanning all NLANE (8 tracks firing at once were ~800 lanes looked at, the sequencer's dearest
 * part at a busy step); the lanes change only between calls (the main loop's edits) */
#define LANE_W ((NLANE + 31) / 32)
static uint32_t lane_mask[NSEQT][LANE_W];
static uint8_t lane_masks_ok, lane_in_call;
static void lane_masks_make(const seq_t *s)
{
    lane_masks_ok = lane_in_call;             /* (kept to the call's end; outside a call made at every use) */
    int k, t;
    for (t = 0; t < NSEQT; t++)
        for (k = 0; k < LANE_W; k++)
            lane_mask[t][k] = 0;
    for (k = 0; k < NLANE; k++) {
        const lane_t *l = &s->P->lane[k];
        if (l->used && l->trk < NSEQT)
            lane_mask[l->trk][k >> 5] |= 1u << (k & 31);
    }
}
/* the next lane of track t from k on (-1 none) */
static inline int lane_next(int t, int k)
{
    while (k < NLANE) {
        uint32_t m = lane_mask[t][k >> 5] >> (k & 31);
        if (m) {
            k += __builtin_ctz(m);
            return k < NLANE ? k : -1;
        }
        k = (k | 31) + 1;
    }
    return -1;
}
/* the step's notes (synth): the track's player plays them or the step does */
static void fire_notes(seq_t *s, int t, const step_t *st, int p, uint32_t L, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    int vel = groove_vel(s, t, p, st->vel ? st->vel : 100), i, n = 0, pl;
    uint32_t len_q8;
    if (st->len)
        len_q8 = len_of(L, st->len);
    else
        len_q8 = L / 100u * (tp->nlen > 100 ? 100u : tp->nlen);
    if (rand_track(s, t)) {          /* the random player generates the step's note */
        if (!skip_has(tr, p, st->note[0] ? st->note[0] : 60))   /* (a slot just recorded live: played already) */
            rand_notes(s, t, st, p, vel, len_q8, 0, o);
        return;
    }
    for (i = 0; i < SN; i++) {
        int note = st->note[i];
        uint32_t tag;
        if (!note || skip_has(tr, p, note))
            continue;
        note = step_note(s, t, note);
        tag = TAG_STEP | (uint32_t)(p * 16 + i);
        pl = s->par[t][TP_PLAYER];
        if (pl != PL_ARP && pl != PL_ARPX && pl != PL_STRUM)   /* (the arps and the strum play the step's notes: below) */
            emit_note(s, t, note, vel, 0, tag, len_q8, o);
        tr->last_note[n++] = (uint8_t)note;
    }
    pl = s->par[t][TP_PLAYER];
    if (n && (pl == PL_ARP || pl == PL_ARPX))
        step_arp(s, t, tr->last_note, n, vel, len_q8);
    else if (n && pl == PL_STRUM)
        step_strum(s, t, tr->last_note, n, vel, len_q8, TAG_STEP | (uint32_t)(p * 16), o);
    tr->nlast = (uint8_t)n;
    tr->last_step = (uint8_t)p;
    tr->last_vel = (uint8_t)vel;
    tr->last_glide = 0;
}


/* sixteenths to the end of track t's block (the song's or the loop's end for COND), the one starting now
 * counted; 0: none known (the song empty) */
static uint32_t to_change(const seq_t *s, int t)
{
    return s->bar_left[t] ? (s->bar_left[t] - 1u) * 16u + 16u - s->six_in_bar : 0u;
}

/* a step's (or a kit hit's) condition c: does it play on this pass? FILL: the change is within 16 sixteenths;
 * LAST: it comes before the track's pass ends (the steps left in its loop, on its scale) */
static int cond_plays(seq_t *s, int t, int c)
{
    seq_trk_t *tr = &s->t[t];
    uint32_t left = to_change(s, t);
    if (c > 0 && c < COND_AB) {
        if (rng_next(&tr->rng) % 100u >= (uint32_t)c)
            return 0;
    } else if (c >= COND_AB && c < COND_AB + COND_NAB) {
        int a, b;
        cond_ab(c - COND_AB, &a, &b);
        if ((int)(tr->pass % (uint32_t)b) != a - 1)
            return 0;
    } else if (c == COND_NFILL) {
        return !left || left > 16u;
    } else if (c >= COND_FILL && c < COND_NFILL) {
        uint32_t span = 16u;
        if (c >= COND_LAST) {
            int f, e;
            pat_loop(tpat(s, t), &f, &e);
            span = ((uint32_t)(tr->pos < e ? e - tr->pos : 1) * tr->grid_h + 1u) / 2u;
        }
        if (!left || left > span)
            return 0;
        if ((c - COND_FILL) & 3)
            return rng_next(&tr->rng) % 100u < 100u - 25u * (uint32_t)((c - COND_FILL) & 3);
    }
    return 1;
}




/* ------------------------------------------------------------ the locks --- */
/* the MOD lane holding target (trk, param) now, -1 none (a pattern's lock on it waits) */
static int mod_owner(const seq_t *s, int trk, int param)
{
    uint16_t key = (uint16_t)(trk << 9 | param);
    for (int i = 0; i < s->mod_n; i++)
        if ((s->mod_own >> i & 1u) && s->mod_tgt[i] == key)
            return i;
    return -1;
}
#define RT_MOD 0x80u                  /* lane_rt_t trk: a MOD lane's runtime (the rest its target's track) */
static void lock_put(seq_t *s, int t, const lane_t *l, lane_rt_t *r, int v, const seq_sink_t *o)
{
    if (v == SL_CUSTOM && l->param == TP_E2 && is_slice(s, l->trk & (LANE_MOD - 1u)) &&
        (l->trk >= LANE_MOD || (r->ramp && r->from != v && r->to != v)))
        v = SL_CUSTOM - 1;            /* (slices: custom only from a step's own lock. A lane left from another engine's
                                       * knob, a MOD lane or a ramp passing custom's value: 32, as it was) */
    if (r->applied == v)
        return;
    r->applied = (uint8_t)v;
    if (l->trk >= LANE_MOD)           /* a MOD lane: its target's */
        t = l->trk - (int)LANE_MOD;
    else if (s->mod_own && mod_owner(s, t, l->param) >= 0)
        return;                       /* (a MOD lane holds it: the value waits in applied till it lets go) */
    if (o->lock)
        o->lock(o->ctx, t, l->param, v);
}

/* a lane that is gone (cleared, or its slot reused) still had a value on the engine: send it back to the knob */
static void lane_forget(seq_t *s, lane_rt_t *r, const seq_sink_t *o)
{
    int t = r->trk & ~RT_MOD;
    r->ramp = 0;
    if (r->applied != LOCK_NONE) {
        r->applied = LOCK_NONE;
        if (o->lock && ((r->trk & RT_MOD) || !s->mod_own || mod_owner(s, t, r->param) < 0))
            o->lock(o->ctx, t, r->param, LOCK_NONE);
    }
}

/* r's lane is gone: cleared, its slot reused, or a track's slice points (with the old lane's generation when another
 * project was loaded) */
static int lane_gone(const lane_t *l, const lane_rt_t *r) { return !l->used || r->gen != l->gen || lane_is_cuts(l); }

/* l's lane for step q's page (the same track, pattern and parameter; l itself on its own page): its index, -1 none */
static int lane_sib(const seq_t *s, int t, const lane_t *l, int q)
{
    for (int k = lane_next(t, 0); k >= 0; k = lane_next(t, k + 1)) {
        const lane_t *o = &s->P->lane[k];
        if (lane_on(o, q) && o->trk == l->trk && o->pat == l->pat && o->param == l->param)
            return k;
    }
    return -1;
}
static void apply_locks(seq_t *s, int t, int p, uint32_t L, const seq_sink_t *o)
{
    const tpat_t *tp = tpat(s, t);
    int k, len = pat_len(tp), nramp = 0;
    if (!lane_masks_ok)
        lane_masks_make(s);
    for (k = lane_next(t, 0); k >= 0; k = lane_next(t, k + 1)) {   /* a new page: what another page's lane holds (a lock,
                                                      * a ramp) goes to this page's lane of the same parameter, first */
        const lane_t *l = &s->P->lane[k];
        lane_rt_t *r = &s->lrt[k], *n;
        int j;
        if (!l->used || l->trk != t || l->pat != s->ppat[t] || lane_on(l, p) || r->gen != l->gen ||
            (r->applied == LOCK_NONE && !r->ramp) || lane_is_note(l->param) || (j = lane_sib(s, t, l, p)) < 0)
            continue;
        n = &s->lrt[j];
        if (n->gen != s->P->lane[j].gen) {   /* (as the loop below would: a fresh runtime) */
            lane_forget(s, n, o);
            n->gen = s->P->lane[j].gen;
            n->trk = l->trk;
            n->param = l->param;
        }
        n->applied = r->applied, n->ramp = r->ramp, n->from = r->from, n->to = r->to;
        n->len = r->len, n->hold = r->hold, n->age = r->age;
        r->applied = LOCK_NONE, r->ramp = 0;
    }
    for (k = lane_next(t, 0); k >= 0; k = lane_next(t, k + 1)) {   /* (the track's lanes: lane_mask) */
        const lane_t *l = &s->P->lane[k];
        lane_rt_t *r = &s->lrt[k];
        int v, q, d;
        if (!l->used || l->trk != t)
            continue;
        if (r->gen != l->gen) {
            lane_forget(s, r, o);     /* the slot was reused: the old lane's value goes back to the knob */
            r->gen = l->gen;
            r->trk = l->trk;
            r->param = l->param;
        }
        if (lane_is_note(l->param))
            continue;                 /* (a drum step's note and its sounds' velocities: fire_notes reads them) */
        if (l->pat != s->ppat[t]) {   /* another pattern's lane: the knob has it */
            lock_put(s, t, l, r, LOCK_NONE, o);
            r->ramp = 0;
            continue;
        }
        v = lane_on(l, p) ? l->val[LV(p)] : LOCK_NONE;   /* (another page's lane: none here, as an unlocked step) */
        if (v == LOCK_NONE) {
            if (!tp->shape && !step_empty(pat_st(s->P, tp, p)))
                lock_put(s, t, l, r, LOCK_NONE, o);   /* a step that plays, unlocked: the knob's value */
            continue;                 /* (shape: holds, or keeps ramping toward the next lock) */
        }
        r->ramp = 0;
        lock_put(s, t, l, r, v, o);
        if (!tp->shape || nramp >= RAMP_MAX)
            continue;
        {
            int sib[NQUART], w = LOCK_NONE;          /* (the lanes of the pattern's pages, found once) */
            for (int g = 0; g < NQUART; g++)
                sib[g] = g == lane_page(l) ? k : g * PAGE_STEPS < len ? lane_sib(s, t, l, g * PAGE_STEPS) : -1;
            for (d = 1; d < len; d++) {   /* the next locked step */
                q = (p + d) % len;
                if (sib[q / PAGE_STEPS] >= 0 && (w = s->P->lane[sib[q / PAGE_STEPS]].val[LV(q)]) != LOCK_NONE)
                    break;
            }
            if (d >= len || w == v)
                continue;
            q = w;                    /* (its value) */
        }
        r->from = (uint8_t)v;
        r->to = (uint8_t)q;
        r->len = (L >> 8) * (uint32_t)d;
        r->hold = r->len / 100u * (100u - (tp->shape > 100 ? 100u : tp->shape));
        r->age = 0;
        r->ramp = 1;
        nramp++;
    }
}

/* the lock ramps, a pattern's (shape) and a MOD lane's glide (RT_MOD): once a block, at its start (k 0: engine.c's
 * first call), never cutting the block. Their targets glide between: a synth's cutoff, resonance, engine knobs and
 * gains (~10 ms), the effects' knobs, the master's values and filters. (A pattern's ramps cut the stretches at
 * SY_CHUNK until 2026-11-26, four a block: rendered both ways, a ramp on a knit's cutoff, resonance, volume, level,
 * pan, a send, its wave, a kit's dynamic filter (low cut, compressor, drive, high cut), level and pan: the worst 2 ms
 * of the 8 kHz high-passed sound within 0.6 dB of the chunks', the two within -40 dB on a synth) */
static void locks_tick(seq_t *s, uint32_t k, const seq_sink_t *o)
{
    int i;
    for (i = 0; i < NLANE; i++) {
        lane_rt_t *r = &s->lrt[i];
        const lane_t *l;
        if (!r->ramp && r->applied == LOCK_NONE)
            continue;                 /* (at rest: forgetting it, or a ramp, would do nothing) */
        l = &s->P->lane[i];
        if (lane_gone(l, r)) {
            lane_forget(s, r, o);
            continue;
        }
        if (!r->ramp)
            continue;
        r->age += k;
        if (k)
            continue;
        if (r->age >= r->len) {
            lock_put(s, l->trk, l, r, r->to, o);
            r->ramp = 0;
        } else if (r->age > r->hold && r->len > r->hold) {
            int num = (int)((r->age - r->hold) >> 4), den = (int)((r->len - r->hold) >> 4);   /* samples >> 4: the product stays in an int */
            const int sh = lane_is_mod(l) ? lane_shape(l) : LS_LINEAR;
            int v;
            if (den < 1)
                den = 1;
            if (sh <= LS_LINEAR)
                v = (int)r->from + ((int)r->to - (int)r->from) * num / den;
            else                          /* a MOD lane's curve over the time left (lane_curve) */
                v = (int)r->from + (int)((float)((int)r->to - (int)r->from) * lane_curve(sh, (float)num / (float)den));
            lock_put(s, l->trk, l, r, v, o);
        }
    }
}

static void locks_release(seq_t *s, const seq_sink_t *o)
{
    int i;
    for (i = 0; i < NLANE; i++) {
        lane_rt_t *r = &s->lrt[i];
        const lane_t *l = &s->P->lane[i];
        if (!lane_gone(l, r)) {
            r->ramp = 0;
            lock_put(s, l->trk, l, r, LOCK_NONE, o);
        } else
            lane_forget(s, r, o);
    }
}

/* ------------------------------------------------------- the MOD track --- */
static uint32_t adv_k;                /* seq_advance's stretch (samples): a glide starting at its end counts from there */
/* (seq.h seq_mod_hand, pattern.h AUX_MOD) its lanes are pool lanes on the MOD pattern the scene picks; mod_tick steps
 * them on the sixteenths, mod_step applies a step, locks_tick runs their glides with the locks' ramps */
static int mod_active(const seq_t *s, int k)       /* lane k's place among the lanes playing, -1 none */
{
    for (int i = 0; i < s->mod_n; i++)
        if (s->mod_lane[i] == k)
            return i;
    return -1;
}
/* what the pattern's own lanes hold on target (trk, param) now (a lock in force, waiting while a MOD lane holds it),
 * LOCK_NONE: the knob's */
static int mod_under(const seq_t *s, int trk, int param)
{
    if (trk >= NSEQT)
        return LOCK_NONE;
    for (int k = 0; k < NLANE; k++) {
        const lane_t *l = &s->P->lane[k];
        if (l->used && l->trk == trk && l->param == param && s->lrt[k].gen == l->gen && s->lrt[k].applied != LOCK_NONE)
            return s->lrt[k].applied;
    }
    return LOCK_NONE;
}
/* lane i lets go of its target (a hand on its knob, a mute, "-", a pattern without it, the lane gone): the pattern's
 * lock in force, or the knob's value, back (the target glides there: its own slew) */
static void mod_let_go(seq_t *s, int i, const seq_sink_t *o)
{
    lane_rt_t *r = &s->lrt[s->mod_lane[i]];
    int trk = s->mod_tgt[i] >> 9, param = s->mod_tgt[i] & 511, u;
    s->mod_own &= (uint8_t)~(1u << i);
    r->ramp = 0;
    u = mod_under(s, trk, param);
    if (r->applied != LOCK_NONE || u != LOCK_NONE) {
        r->applied = LOCK_NONE;
        if (o->lock)
            o->lock(o->ctx, trk, param, u);
    }
}
/* the value lane i's target has now: the lane's own, the pattern's lock in force, the knob's */
static int mod_now(const seq_t *s, int i)
{
    const lane_rt_t *r = &s->lrt[s->mod_lane[i]];
    int trk = s->mod_tgt[i] >> 9, param = s->mod_tgt[i] & 511, u;
    if (r->applied != LOCK_NONE)
        return r->applied;
    if ((u = mod_under(s, trk, param)) != LOCK_NONE)
        return u;
    if (trk == MODT_MST)
        return s->mst && param < 32 ? s->mst[param] : 64;
    return trk < NALLTRK && param < NTP ? s->par[trk][param] : 0;
}
int seq_mod_value(const seq_t *s, int trk, int param)
{
    int i = mod_owner(s, trk, param);
    return i < 0 || s->lrt[s->mod_lane[i]].applied == LOCK_NONE ? -1 : s->lrt[s->mod_lane[i]].applied;
}
/* the lanes of MOD pattern np (-1 none) read: the ones staying keep their state; the others let go, unless a lane of
 * the new pattern has the same target: that one carries on from the value (it holds it till its own values) */
static void mod_read(seq_t *s, int np, const seq_sink_t *o)
{
    uint8_t ix[NMODL], own = 0, held = 0;
    uint16_t tg[NMODL];
    int n = np >= 0 && np < NPATT ? mod_lanes(s->P->lane, np, ix) : 0, i, j, k;
    for (j = 0; j < n; j++)
        tg[j] = (uint16_t)(lane_mod_tgt(&s->P->lane[ix[j]]) << 9 | s->P->lane[ix[j]].param);
    for (i = 0; i < s->mod_n; i++) {
        for (j = 0; j < n && ix[j] != s->mod_lane[i]; j++)
            ;
        if (j < n) {
            own |= (uint8_t)((s->mod_own >> i & 1u) << j);
            held |= (uint8_t)((s->mod_held >> i & 1u) << j);
            continue;
        }
        for (j = 0; j < n && tg[j] != s->mod_tgt[i]; j++)
            ;
        if (j == n && (s->mod_own >> i & 1u))
            mod_let_go(s, i, o);
    }
    for (j = 0; j < n; j++) {
        const lane_t *l = &s->P->lane[ix[j]];
        lane_rt_t *r = &s->lrt[ix[j]];
        if (r->gen != l->gen || r->trk != (RT_MOD | (uint8_t)lane_mod_tgt(l)) || r->param != l->param) {
            lane_forget(s, r, o);     /* (the slot's last use let go) */
            r->gen = l->gen;
            r->trk = (uint8_t)(RT_MOD | lane_mod_tgt(l));
            r->param = l->param;
        }
        for (k = 0; k < NLANE; k++) {  /* another MOD lane's value on the target: this one's now (it carries on) */
            lane_rt_t *q = &s->lrt[k];
            if (k != ix[j] && (q->trk & RT_MOD) && q->applied != LOCK_NONE &&
                ((q->trk & ~RT_MOD) << 9 | q->param) == tg[j]) {
                if (r->applied == LOCK_NONE)
                    r->applied = q->applied;
                q->applied = LOCK_NONE;
                q->ramp = 0;
                own |= (uint8_t)(1u << j);
            }
        }
    }
    for (j = 0; j < n; j++) {
        s->mod_lane[j] = ix[j];
        s->mod_tgt[j] = tg[j];
    }
    s->mod_n = (uint8_t)n;
    s->mod_own = own;
    s->mod_held = held;
    s->mod_pat = (uint8_t)(np >= 0 && np < NPATT ? np : 0xFF);
    s->mod_epoch = lane_epoch;
}
/* lane i from where the pattern is (its step mod_pos, el samples into it): its last value at or before the step (pv)
 * and its next (q). A glide with a next value ramps from the value now (at a value's own step, from it) to the next
 * over the time left; a step lane, or a glide past its last value, sets the last; before the first a glide ramps from
 * where the target is, a step lane lets go (none: the knob's). Its ramp's value is sent once a block (locks_tick) */
static void mod_plan(seq_t *s, int i, uint32_t el, const seq_sink_t *o)
{
    const modpat_t *mp = &s->P->mod[s->mod_pat % NPATT];
    const int p = s->mod_pos, len = md_len(mp) < 1 ? 1 : md_len(mp) > MOD_STEPS ? MOD_STEPS : md_len(mp), k = s->mod_lane[i];
    const lane_t *l = &s->P->lane[k];
    lane_rt_t *r = &s->lrt[k];
    uint32_t L = (six_q8(s) >> 8) * (uint32_t)mod_scale_six(mp->scale), left;   /* a step, samples */
    int pv, q, gl, v, sib[NQUART];
    if (!l->used || r->gen != l->gen || p >= len)
        return;
    for (int g = 0; g < NQUART; g++)                /* (its pages' lanes: the first is l) */
        sib[g] = g * PAGE_STEPS < len ? mod_lane_pg(s->P->lane, k, g * PAGE_STEPS) : -1;
#define MV(x) (sib[(x) / PAGE_STEPS] < 0 ? (int)LOCK_NONE : (int)s->P->lane[sib[(x) / PAGE_STEPS]].val[LV(x)])
    for (pv = p; pv >= 0 && MV(pv) == LOCK_NONE; pv--)
        ;
    for (q = p + 1; q < len && MV(q) == LOCK_NONE; q++)   /* its next value in this pass */
        ;
    gl = lane_glide(l) && q < len;
    if (pv < 0 && !gl) {              /* (a step lane before its first value) */
        if (s->mod_own >> i & 1u)
            mod_let_go(s, i, o);
        return;
    }
    v = gl && (pv < p || el) ? mod_now(s, i) : MV(pv);
    if (!(s->mod_own >> i & 1u)) {
        s->mod_own |= (uint8_t)(1u << i);   /* (it holds it from here: sent, whatever was there) */
        r->applied = LOCK_NONE;
    }
    r->ramp = 0;
    lock_put(s, l->trk, l, r, v, o);
    left = L * (uint32_t)(q - p);
    left = left > el + 1u ? left - el : 1u;
    if (!gl || MV(q) == v)
        return;
    r->from = (uint8_t)v;
    r->to = (uint8_t)MV(q);
#undef MV
    r->len = left;
    r->hold = 0;
    r->age = 0u - adv_k;              /* (locks_tick adds this call's stretch, which ended here: from 0) */
    r->ramp = 1;
}
/* the step mod_pos begins: each lane with a value there (it takes its target back from a hand), and at step 1 a glide
 * to its first value from where the target is */
static void mod_step(seq_t *s, const seq_sink_t *o)
{
    for (int i = 0; i < s->mod_n; i++) {
        const lane_t *l = &s->P->lane[s->mod_lane[i]];
        if (mod_val_at(s->P->lane, s->mod_lane[i], s->mod_pos) != LOCK_NONE)
            s->mod_held &= (uint8_t)~(1u << i);
        else if (s->mod_pos || !lane_glide(l) || (s->mod_held >> i & 1u))
            continue;
        mod_plan(s, i, 0, o);
    }
}
static int mod_cur(const seq_t *s) { return s->mod_pat < NPATT ? s->mod_pat : -1; }
/* the MOD pattern at the bar playing, -1 none, *from the bar it began at: the MOD row's block, or (the block loop of
 * the Lanes page: edit_trk MOD) the pattern edited, whatever the row holds. With no block on T1-T8 there is no song */
static int mod_want(const seq_t *s, int *from)
{
    const song_t *sg = &s->P->song;
    int a, b, p;
    if (s->block_on && s->edit_trk == SONG_MOD) {
        *from = s->block_from;
        return sg->mod ? (sg->mod - 1) % NPATT : 0;
    }
    if (!song_len(sg) || (p = song_at(sg, SONG_MOD, s->bar, &a, &b)) < 0)
        return -1;
    *from = a;
    return p;
}
/* a sixteenth (six_tick; line: a bar line): at a bar line the block there; its pattern's step is where the song is
 * from that block's start (going round inside it). The next step in turn plays; a jump (a start part-way in, the
 * range's end) plans the lanes from where the pattern now is (mod_update) */
static void mod_tick(seq_t *s, int line, const seq_sink_t *o)
{
    int restart = 0, len, sc, at, step, next;
    if (s->mod_new || line) {
        int from = s->mod_from, want = mod_want(s, &from);
        if (s->mod_new || want != mod_cur(s)) {
            s->mod_new = 0;
            mod_read(s, want, o);
            restart = 1;
        }
        s->mod_from = (uint8_t)from;
    }
    if (s->mod_pat >= NPATT)
        return;
    len = md_len(&s->P->mod[s->mod_pat]);
    len = len < 1 ? 1 : len > MOD_STEPS ? MOD_STEPS : len;
    sc = mod_scale_six(s->P->mod[s->mod_pat].scale);
    at = (s->bar > s->mod_from ? s->bar - s->mod_from : 0) * 16 + s->six_in_bar;
    step = at / sc % len;
    s->mod_six = (uint8_t)(at % sc);
    if (!restart && s->mod_six && step == s->mod_pos)
        return;
    next = !s->mod_six && (restart ? !step : step == (s->mod_pos + 1) % len);
    s->mod_pos = (uint8_t)step;
    if (next)
        mod_step(s, o);
    else
        s->mod_edit = 1;
}
/* each call (seq_advance, after the steps): lanes added or removed read again; the mute lets go (reverting), its end
 * and an edit (seq.h mod_edit) plan the lanes again from where the pattern is */
static void mod_update(seq_t *s, const seq_sink_t *o)
{
    int i;
    if (s->mod_pat < NPATT && s->mod_epoch != lane_epoch) {   /* (lanes added or removed) */
        mod_read(s, s->mod_pat, o);
        s->mod_edit = 1;
    }
    if (s->mod_edit && s->playing && !s->mod_new && s->mod_pat < NPATT) {
        uint32_t six = six_q8(s) >> 8, to = s->six_to_next >> 8,
                 el = (uint32_t)s->mod_six * six + (to < six ? six - to : 0);
        for (i = 0; i < s->mod_n; i++)
            if (!(s->mod_held >> i & 1u))
                mod_plan(s, i, el, o);
    }
    s->mod_edit = 0;
}
/* the knobs turned by hand (seq_mod_hand): a lane playing lets go until its next value; a lane not playing lets go */
static void mod_hands(seq_t *s, const seq_sink_t *o)
{
    for (int h = 0; h < s->mod_hn; h++)
        for (int k = 0; k < NLANE; k++) {
            lane_rt_t *r = &s->lrt[k];
            int i, trk = r->trk & ~RT_MOD;
            if (!(r->trk & RT_MOD) || (trk << 9 | r->param) != s->mod_hq[h])
                continue;
            if ((i = mod_active(s, k)) >= 0) {
                s->mod_held |= (uint8_t)(1u << i);
                mod_let_go(s, i, o);
            } else if (r->applied != LOCK_NONE) {
                r->applied = LOCK_NONE;
                r->ramp = 0;
                if (o->lock)
                    o->lock(o->ctx, trk, r->param, mod_under(s, trk, r->param));
            }
        }
    s->mod_hn = 0;
}
void seq_mod_hand(seq_t *s, int trk, int param)
{
    uint16_t key = (uint16_t)(trk << 9 | param);
    for (int i = 0; i < s->mod_hn; i++)
        if (s->mod_hq[i] == key)
            return;
    if (s->mod_hn < 4)
        s->mod_hq[s->mod_hn++] = key;
}

/* ------------------------------------------------------------- the bend --- */

/* ------------------------------------------------------------ the song --- */
/* The song (pattern.h song_t): patterns placed on T1-T8, bar by bar. s->bar is the bar playing; a track with no block
 * there rests. COND and THROW have no row: they play their chosen pattern, as every track does while the song is
 * empty, and as the block loop's own track does (edit_trk: SEQ's pattern, whatever the song holds there) */
static int trk_free(const seq_t *s, int t, int len) { return !len || t >= NTRK || t == s->edit_trk; }
/* the bars being played, *from .. *to - 1 (len: the song's); 1: the end goes back to from, 0: it stops there */
static int song_range(const seq_t *s, int len, int *from, int *to)
{
    const song_t *sg = &s->P->song;
    if (s->block_on) {                /* the pattern being edited: its block */
        *from = s->block_from;
        *to = s->block_to;
        return 1;
    }
    if ((sg->flags & SG_LOOP) && sg->loop_to > sg->loop_from) {
        *from = sg->loop_from;
        *to = sg->loop_to;
        return 1;
    }
    *from = 0;
    *to = len;
    return !(sg->flags & SG_STOP);
}
/* the tracks put on the bar playing: their patterns, which rest, the bars left of their blocks. Returns the tracks that
 * start there anew (bit t) */
static uint32_t arr_apply(seq_t *s)
{
    const song_t *sg = &s->P->song;
    int len = song_len(sg), from, to, t;
    const int act = len || (s->block_on && s->block_sub);   /* (bars count) */
    uint32_t ch = 0;
    uint8_t rest = 0;
    song_range(s, len, &from, &to);
    for (t = 0; t < NSEQT; t++) {
        int left = act && to > s->bar ? to - s->bar : 0;
        if (!trk_free(s, t, len)) {
            int a, b, p = song_at(sg, t, s->bar, &a, &b);
            if (p < 0) {
                rest |= (uint8_t)(1u << t);
                left = 0;
            } else {
                if (b - s->bar < left || !left)
                    left = b - s->bar;
                if (p != s->ppat[t] || a == s->bar || (s->rest >> t & 1u))
                    ch |= 1u << t;
                s->ppat[t] = (uint8_t)p;
            }
        }
        s->bar_left[t] = (uint8_t)left;
    }
    s->rest = rest;
    return ch;
}
/* half sixteenths since track t's pattern began, at the bar playing plus six sixteenths: its block's start (the loop's
 * for the track edited), COND and THROW from the song's */
static int32_t into_block(const seq_t *s, int t, int six)
{
    int a = 0, b;
    if (t < NTRK) {
        if (s->block_on && t == s->edit_trk)
            a = s->block_from - s->block_ofs;
        else if (song_at(&s->P->song, t, s->bar, &a, &b) < 0)
            return 0;
    }
    return ((s->bar - a) * 16 + six) * 2;
}

static void bar_len_update(seq_t *s);
static void track_reset(seq_t *s, int t);
/* track t, just reset: its first step the one it would be on h half sixteenths into its pattern */
static void seek(seq_t *s, int t, int32_t h)
{
    const tpat_t *tp = tpat(s, t);
    int f, e, p = (int)(h / ts_halves(tp)) % pat_len(tp);
    pat_loop(tp, &f, &e);
    if (p < f || p >= e)
        p = f + (p - f + (e - f) * NSTEP) % (e - f);
    s->t[t].start_at = (uint16_t)(p + 1);
}
/* the range's end: T1-T8 back to its start (their notes held end, the effects' tails ring on; the passes count on, so
 * the conditions keep moving, except for a track whose block begins there on a song's loop: a new block counts from its
 * first pass, as at any other bar line. A loop of the block being edited counts on, or a ratio would never be heard) */
static void song_wrap(seq_t *s, int from, const seq_sink_t *o)
{
    uint32_t fresh;
    s->bar = (uint8_t)from;
    fresh = arr_apply(s);
    if (s->block_on)
        fresh = 0;
    for (int t = 0; t < NTRK; t++) {
        seq_trk_t *tr = &s->t[t];
        uint16_t pass = tr->pass;
        cancel_offs(s, t, o);
        track_reset(s, t);
        tr->pass = (uint16_t)(fresh >> t & 1u ? 0u : pass + 1u);
        tr->to_next = s->ext ? NEVER : 0;
        seek(s, t, into_block(s, t, 0));
    }
    bar_len_update(s);
    s->bar_six = 0;
    s->bar_fresh = 1;
}

static void bar_len_update(seq_t *s)
{
    const tpat_t *p = tpat(s, 0);
    uint32_t span = (uint32_t)loop_len(p) * (uint32_t)ts_halves(p) / 2u;
    s->bar_len = span < 16u ? 16u : span;
}

static int ext_tps(const seq_t *s, int t)   /* external clock ticks a step of track t */
{
    return 3 * ts_halves(tpat(s, t));
}

static void ext_arm(seq_t *s, int t) { s->t[t].ext_ticks = (uint8_t)(ext_tps(s, t) - 1); }   /* the next tick fires */

/* now, in half-sixteenths since the start, Q8: the clock every track's phase is counted on */
static uint32_t now_h8(const seq_t *s)
{
    uint32_t six = six_q8(s) >> 9, frac = 0;            /* (six: samples a 1/512 of a sixteenth, Q8) */
    if (s->six_to_next != NEVER && six)
        frac = s->six_to_next / six;
    if (frac > 512u)
        frac = 512u;
    return (s->step_tick << 9) - frac;
}
/* half-sixteenths (Q8) to samples (Q8), without overflowing */
static uint32_t h8_to_q8(const seq_t *s, uint32_t h8)
{
    uint32_t six = six_q8(s), hi = six >> 9, lo = six & 511u;
    return h8 * hi + (h8 * lo >> 9);
}
static void origins_zero(seq_t *s)                       /* the transport (re)starts: every track's step 1 is now */
{
    for (int t = 0; t < NSEQT; t++)
        s->t[t].origin_h8 = 0;
}

/* the scale or the length changed under a running track: put it where it would be had it always run so since
 * its step 1. On that grid now: that step plays now; between two of its steps: the next one, on time. */
static void resync(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    uint32_t h = (uint32_t)ts_halves(tp), len = (uint32_t)loop_len(tp), d = h << 8, e, g, rem, k;
    if (!tr->started || !tr->grid_h || (tr->grid_h == h && tr->grid_len == len - 1u))
        return;
    tr->grid_h = (uint8_t)h;
    tr->grid_len = (uint8_t)(len - 1u);
    if (s->ext || tr->to_next == NEVER)
        return;
    e = now_h8(s) - tr->origin_h8;
    g = e / d;
    rem = e - g * d;
    k = rem < 16u ? g : g + 1u;              /* (just past one of its steps, by a block or so: that step, now) */
    tr->off_q8 = 0;
    tr->jump_to = (uint16_t)(loop_from(tp) + k % len);
    {   /* timed from the next sixteenth, whose time is exact (a track's step 1 is always on a sixteenth) */
        uint32_t target = tr->origin_h8 + k * d, b6 = s->step_tick << 9, half = six_q8(s) >> 1;
        if (target >= b6)
            tr->to_next = s->six_to_next + h8_to_q8(s, target - b6);
        else
            tr->to_next = s->six_to_next > half ? s->six_to_next - half : 0u;   /* the half before it */
        if (rem < 16u)
            tr->to_next = 0;
    }
}

static void track_reset(seq_t *s, int t)
{
    seq_trk_t *tr = &s->t[t];
    tr->started = 0;
    tr->start_at = 0;
    tr->pos = 0;
    tr->grid_h = tr->grid_len = 0;
    tr->origin_h8 = now_h8(s);
    tr->pass = 0;
    tr->st_seed_pit = st_hash(0x1234567u ^ (uint32_t)(t + 1) * 0x9E3779B9u);
    tr->st_seed_rh = st_hash(0x89ABCDEFu ^ (uint32_t)(t + 1) * 0x85EBCA6Bu);
    tr->st_cycle = 0;
    tr->st_cyc = 0;
    tr->st_step = 0;
    tr->st_pool_epoch = 0;
    tr->st_pool_lane = 0xFF;
    tr->jump_to = 0xFFFF;
    tr->bq_go = 0xFF;
    skip_clear(tr);
    ext_arm(s, t);                    /* the first clock is the downbeat */
    tr->off_q8 = 0;
    tr->age = 0;
}

static void restart(seq_t *s, uint32_t tracks)   /* tracks whose pattern switched: from step 1 */
{
    int t;
    for (t = 0; t < NSEQT; t++) {
        if (!(tracks >> t & 1u))
            continue;
        track_reset(s, t);
        s->t[t].to_next = s->ext ? NEVER : 0;
    }
    if (tracks & 1u) {
        bar_len_update(s);
        s->bar_six = 0;
        s->bar_fresh = 1;
    }
}

/* ------------------------------------------------------------- a step --- */
/* the next step: a jump, the punch loop's span, or the next one; wrapped = a new pass begins (the
 * pattern's end, the loop going back to its start, or a jump back or stay: a jump loop counts its passes, so
 * the conditions, skips and ramps keep moving inside it) */
static int next_pos(seq_t *s, int t, int *wrapped, int commit)
{
    seq_trk_t *tr = &s->t[t];
    int len = pat_len(tpat(s, t)), p = tr->pos, n;
    *wrapped = 0;
    if (tr->bq_go != 0xFF) {                          /* a bar jump or loop waits for the bar line (every 16 steps, the loop's or the pattern's end) */
        int f, e;
        pat_loop(tpat(s, t), &f, &e);
        if ((p + 1) % 16 == 0 || p + 1 >= e) {
            tpat_t *tp = tpat(s, t);
            n = tr->bq_go % len;
            *wrapped = n <= p;
            if (!commit)
                return n;
            if (tp->lstart != tr->bq_f || tp->lend != tr->bq_e)
                s->crop_dirty = 1;
            tp->lstart = tr->bq_f;
            tp->lend = tr->bq_e;
            tr->grid_len = (uint8_t)(loop_len(tp) - 1);
            tr->bq_go = 0xFF;
            tr->jump_to = 0xFFFF;
            return n;
        }
    }
    if (tr->jump_to != 0xFFFF) {
        n = tr->jump_to % len;
        tr->jump_to = 0xFFFF;
        *wrapped = n <= p;
        return n;
    }
    if ((s->rec_extend || s->ext_ok) && s->ext_noted && s->rec && !s->rec_mod && s->playing && !s->count_in && !s->rec_wait &&
        t == s->rec_target) {                         /* extend: at the pattern's end (not a crop of it) a bar more */
        tpat_t *tp = tpat(s, t);
        int f, e;
        pat_loop(tp, &f, &e);
        if (f == 0 && e == len && p + 1 == len && len < NSTEP) {
            if (commit) {
                if (!s->ext_len0) {
                    s->ext_len0 = (uint8_t)len;
                    s->ext_trk = (uint8_t)t;
                    s->ext_pat = s->ppat[t];
                }
                tp_len_set(tp, (len / 16 * 16 + 16 > NSTEP ? NSTEP : len / 16 * 16 + 16));
            }
            return p + 1;
        }
    }
    return loop_after(tpat(s, t), p, wrapped);
}


/* a sound recorded onto a kit step it was not on: none of the settings it had there before it was taken off (its own
 * hit settings, velocity and pitch: it plays as played, by the step's). A byte a lane, written whole */
static void kit_rec_fresh(seq_t *s, int t, int p, int sound)
{
    for (int k = 0; k < NLANE; k++) {
        lane_t *l = &s->P->lane[k];
        if (lane_on(l, p) && l->trk == t && l->pat == s->ppat[t] &&
            (l->param == LANE_HIT0 + (unsigned)(sound - 1) || l->param == LANE_VEL0 + (unsigned)(sound - 1) ||
             l->param == LANE_TUNE0 + (unsigned)(sound - 1)))
            l->val[LV(p)] = LOCK_NONE;
    }
}

/* ------------------------------------------------------------ a kit's hits --- */
/* Each sound of a kit plays by its own condition when it has hit settings of its own (a LANE_HIT0 lane); the step's
 * sounds without them play by the step's, rolled once for them all (as one hit: together) */
/* the track's kit lanes on its pattern: each sound's own velocity and pitch lanes (vl, tl: -1 none) and hit settings
 * at step p (hs, 0 none), found in one pass (lane_mask) */
static void kit_lanes(seq_t *s, int t, int p, int8_t *vl, int8_t *tl, const hit_t **hs)
{
    int i;
    for (i = 0; i < NDRUM; i++) {
        vl[i] = -1;
        if (tl)
            tl[i] = -1;
        if (hs)
            hs[i] = 0;
    }
    if (!lane_masks_ok)
        lane_masks_make(s);
    for (i = lane_next(t, 0); i >= 0; i = lane_next(t, i + 1)) {
        const lane_t *l = &s->P->lane[i];
        if (!lane_on(l, p) || l->trk != t || l->pat != s->ppat[t])
            continue;
        if (l->param >= LANE_VEL0 && l->param < LANE_VEL0 + NDRUM)
            vl[l->param - LANE_VEL0] = (int8_t)i;
        else if (tl && l->param >= LANE_TUNE0 && l->param < LANE_TUNE0 + NDRUM)
            tl[l->param - LANE_TUNE0] = (int8_t)i;
        else if (hs && lane_is_hit(l->param) && l->val[LV(p)] < NHIT && !hit_plain(&s->P->hit[l->val[LV(p)]]))
            hs[l->param - LANE_HIT0] = &s->P->hit[l->val[LV(p)]];
    }
}
/* the hits of the sounds in m on step p */
static void kit_emit(seq_t *s, int t, const step_t *st, int p, uint32_t L, uint32_t m, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp = tpat(s, t);
    int base = st->vel ? st->vel : 100, g = groove_vel(s, t, p, base), semi = step_tune(s->P->lane, t, s->ppat[t], p);
    int8_t vl[NDRUM], tl[NDRUM];
    uint32_t len_q8 = st->len ? len_of(L, st->len) : L / 100u * (tp->nlen > 100 ? 100u : tp->nlen);
    kit_lanes(s, t, p, vl, tl, 0);
    for (; m; m &= m - 1u) {
        int v = g, own, i = __builtin_ctz(m);
        if (tr->skip_pos == p && (tr->skip_kit >> i & 1u))
            continue;                 /* (live recording just sounded it) */
        own = vl[i] >= 0 ? s->P->lane[vl[i]].val[LV(p)] : LOCK_NONE;
        if (own != LOCK_NONE)         /* its own velocity: the step's groove scales it alike */
            v = v * own / base;
        v = v < 1 ? 1 : v > 127 ? 127 : v;
        own = tl[i] >= 0 ? s->P->lane[tl[i]].val[LV(p)] : LOCK_NONE;   /* its own pitch, else the step's */
        emit_drum(s, t, i, v, own != LOCK_NONE ? own - TUNE_0 : semi, TAG_STEP, len_q8, o);
    }
    tr->last_vel = (uint8_t)g;
}
/* a kit track's step: the sounds without hit settings of their own play by the step's condition, the others by
 * their own */
static void kit_step(seq_t *s, int t, const step_t *st, int p, uint32_t L, const seq_sink_t *o)
{
    const hit_t *hs[NDRUM];
    int8_t vl[NDRUM];
    uint32_t mask = kit_mask(st), mine = 0, b;
    int i, happens;
    kit_lanes(s, t, p, vl, 0, hs);
    for (b = mask; b; b &= b - 1u)
        if (hs[__builtin_ctz(b)])
            mine |= 1u << __builtin_ctz(b);
    apply_locks(s, t, p, L, o);
    if (o->step)
        o->step(o->ctx, t, p);
    happens = cond_plays(s, t, st->cond);
    if (happens && (mask & ~mine))
        kit_emit(s, t, st, p, L, mask & ~mine, o);
    for (b = mine; b; b &= b - 1u) {
        i = __builtin_ctz(b);
        if (cond_plays(s, t, hs[i]->cond))
            kit_emit(s, t, st, p, L, 1u << i, o);
    }
}

uint32_t (*seq_clock)(void);
volatile uint32_t *seq_prof;                 /* the profiler (engine.c: eng_prof PR_SIX..): [0] six_tick, [1] fire_step, [2] fire_sub */
#define SQ_T(v) uint32_t v = seq_prof ? seq_clock() : 0
#define SQ_ADD(k, v) do { if (seq_prof) seq_prof[k] += seq_clock() - (v); } while (0)
static void fire_step(seq_t *s, int t, const seq_sink_t *o)
{
    seq_trk_t *tr = &s->t[t];
    const tpat_t *tp;
    const step_t *st;
    uint32_t L, carry = tr->to_next < SEQ_DUE ? tr->to_next : 0, nL;
    int p, wrapped = 0, happens = 0, plays, np, dummy, drum = t < NTRK && is_drum(s, t), rnd = rand_track(s, t);
    int32_t off, noff;
    if (!tr->started) {
        tr->started = 1;
        p = tr->start_at ? tr->start_at - 1 : loop_from(tpat(s, t));
        tr->start_at = 0;
    } else {
        p = next_pos(s, t, &wrapped, 1);
        if (wrapped)
            tr->pass++;
    }
    tp = tpat(s, t);
    if (s->rec && !s->rec_mod && s->playing && !s->count_in && s->rec_replace && t == s->rec_target && !(s->rest >> t & 1u) &&
        !(s->rec_written[t][p >> 5 & 7] >> (p & 31) & 1u) && pat_has(&s->P->pat[t][s->ppat[t] % NPATT], p)) {
        step_t *cl = pat_stw(s->P, &s->P->pat[t][s->ppat[t] % NPATT], p);   /* replace: what the playhead passes goes, but
                                                      * not what was just played (no page: nothing there to clear) */
        for (int j = 0; j < SN; j++)
            cl->note[j] = 0;
    }
    s->rec_written[t][p >> 5 & 7] &= ~(1u << (p & 31));
    st = pat_st(s->P, tp, p);
    if (tr->skip_pos != p)
        skip_clear(tr);
    tr->pos = (uint8_t)p;
    tr->grid_h = (uint8_t)ts_halves(tp);
    tr->grid_len = (uint8_t)(loop_len(tp) - 1);
    tr->age = 0;
    L = seq_step_q8(s, t);
    tr->step_q8 = L;
    if (s->rest >> t & 1u)            /* no block here in the song: nothing */
        goto next;
    if (drum) {
        SQ_T(qc);
        kit_step(s, t, st, p, L, o);
        SQ_ADD(5, qc);
        goto next;
    }
    {
        SQ_T(qb);
        apply_locks(s, t, p, L, o);
        SQ_ADD(4, qb);
    }
    if (o->step)
        o->step(o->ctx, t, p);
    happens = cond_plays(s, t, st->cond);   /* the step happens when its chance (or A:B) says so */
    plays = happens && (rnd ? step_slot_on(s->P, tp, p) : !step_empty(st));
    if (rnd)
        rand_begin(s, t);               /* the generator's step */
    if (plays) {
        SQ_T(qc);
        fire_notes(s, t, st, p, L, o);
        SQ_ADD(5, qc);
    }
next:
    if (rnd)
        rand_end(s, t);              /* the generator moves on even through a rest or a mute */
    skip_clear(tr);
    /* the next step: its grid plus its offset, less this step's */
    off = tr->off_q8;
    {
        uint16_t save_j = tr->jump_to;
        np = next_pos(s, t, &dummy, 0);  /* a peek: undo what it may have changed */
        tr->jump_to = save_j;
    }
    noff = step_off(s, t, np, L);
    if (rnd && st_rand(tr->st_seed_rh, tr->st_step, ST_TIME) % 100u < (uint32_t)st_pct(s->par[t][TP_AP1]))
        noff += (int32_t)(L / 100u) * (int32_t)(st_rand(tr->st_seed_rh, tr->st_step, ST_TIME2) % 51u);
    tr->off_q8 = noff;
    if (s->ext) {
        tr->to_next = NEVER;          /* the clock arms the next one */
        return;
    }
    nL = L;
    if ((int32_t)nL + noff - off < (int32_t)SEQ_DUE)
        nL = SEQ_DUE;
    else
        nL = (uint32_t)((int32_t)nL + noff - off);
    tr->to_next = carry + nL;
}


/* ---------------------------------------------------------- the players --- */
static void player_note_on(seq_t *s, int t, int note, int vel, int glide_ms, uint32_t tag, const seq_sink_t *o)
{
    if (o->note_on)
        o->note_on(o->ctx, t, note, vel, glide_ms, tag);
    midi_on(s, t, note, vel, o);
}

static void player_note_off(seq_t *s, int t, int note, uint32_t tag, const seq_sink_t *o)
{
    if (o->note_off)
        o->note_off(o->ctx, t, tag);
    midi_off(s, t, note, o);
}

static void sounding_add(player_t *pl, int note)
{
    if (pl->nsounding < 16)
        pl->sounding[pl->nsounding++] = (uint8_t)note;
}

static void sounding_off(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int i;
    for (i = 0; i < pl->nsounding; i++)
        player_note_off(s, t, pl->sounding[i], TAG_PLAYER | pl->sounding[i], o);
    pl->nsounding = 0;
    pl->roll_to_next = NEVER;
    pl->nroll = 0;
    pl->maestro_root = 0;
}

static void arp_pan(seq_t *s, int t, int pan, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    if (pan == pl->pan_sent)
        return;
    pl->pan_sent = (int8_t)pan;
    if (o->pan)
        o->pan(o->ctx, t, pan);
}

/* a countdown a live key sets (seq_keys_live), from the sound's now: the sequencer's is live_lead later (one due
 * sooner than that: at once, the next time it looks) */
static uint32_t live_less(const seq_t *s, uint32_t v)
{
    if (v == NEVER || !s->live_lead)
        return v;
    return v > s->live_lead ? v - s->live_lead : 0;
}

static void arp_off(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    if (pl->arp_note) {
        player_note_off(s, t, pl->arp_note, TAG_ARP | pl->arp_note, o);
        pl->arp_note = 0;
    }
    pl->arp_to_off = NEVER;
}

static void arp_stop(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    arp_off(s, t, o);
    pl->arp_to_next = NEVER;
    pl->arp_i = 0;
    pl->arp_oct = 0;
    pl->arp_dir = 0;
    pl->arp_side = 0;
    pl->nheld = 0;
    pl->latched = 0;
    pl->nsq = 0;
    pl->sq_to_off = NEVER;
    arp_pan(s, t, 0, o);
}

static void held_add(player_t *pl, int note)
{
    int i;
    for (i = 0; i < pl->nheld; i++)
        if (pl->held[i] == note)
            return;
    if (pl->nheld < 16)
        pl->held[pl->nheld++] = (uint8_t)note;
}

static void held_remove(player_t *pl, int note)
{
    int i, j;
    for (i = 0; i < pl->nheld; i++)
        if (pl->held[i] == note) {
            for (j = i; j < pl->nheld - 1; j++)
                pl->held[j] = pl->held[j + 1];
            pl->nheld--;
            return;
        }
}

/* the arp's period in samples Q8 from P1 */
static uint32_t arp_period(const seq_t *s, int t)
{
    int sp = s->par[t][TP_P1];
    if (s->par[t][TP_PLAYER] == PL_ARPX)   /* (arp+ keeps to the sixteenths: its notes a bar are places among them) */
        return six_q8(s);
    if (sp > NARPSPD - 1)
        sp = NARPSPD - 1;
    return six_q8(s) / ARP_DEN[sp] * ARP_NUM[sp];
}

/* samples to the next grid line of the arp's period while playing (0 when stopped) */
static uint32_t arp_align(const seq_t *s, int t)
{
    uint32_t P = arp_period(s, t), six = six_q8(s), T, into, next;
    if (!s->playing || !P)
        return 0;
    into = six > s->six_to_next ? six - s->six_to_next : 0;
    T = (s->step_tick & 63u) * six + into;
    next = (T / P + 1u) * P;
    if (next - T < P / 8u)
        return 0;
    return next - T;
}

/* the arp's base cycle: position k of the pattern's order over `total` notes (up, down, the two up-downs, as
 * played) */
static int arp_base(int pat, int k, int total)
{
    switch (pat) {
    case 1: return total - 1 - k;                                  /* down */
    case 2: return k < total ? k : 2 * total - 2 - k;              /* up-down 1: the ends once */
    case 3: return k < total ? k : 2 * total - 1 - k;              /* up-down 2: the ends repeated */
    default: return k;                                             /* up, as played */
    }
}

static int arp_cycle(int pat, int total)
{
    if (pat == 2)
        return total <= 1 ? 1 : 2 * total - 2;
    if (pat == 3)
        return 2 * total;
    return total;
}

/* the styles (TP_AP2, "a pattern within a pattern"): where in the base cycle the j-th note comes from.
 *   A: 1 2 1 3 1 4 ..  (the first note between every other)
 *   B: 1 3 2 4 3 5 ..  (pairs a third apart, climbing)
 *   C: 1 1 2 2 3 3 ..  (each note twice)
 *   D: 1 3 5 .. 2 4 6  (every other, then the ones skipped)
 *   E: 2 1 4 3 6 5 ..  (pairs reversed) */
static int arp_style_pos(int style, uint32_t j, int cyc)
{
    int k = (int)(j % (uint32_t)cyc), h;
    if (cyc <= 1)
        return 0;
    switch (style) {
    case 1: return (j & 1u) ? 1 + (int)((j >> 1) % (uint32_t)(cyc - 1)) : 0;
    case 2: return (int)(((j >> 1) + (j & 1u) * 2u) % (uint32_t)cyc);
    case 3: return (int)((j >> 1) % (uint32_t)cyc);
    case 4:
        h = (cyc + 1) / 2;
        return k < h ? 2 * k : 2 * (k - h) + 1;
    case 5: return (k ^ 1) < cyc ? k ^ 1 : k;
    default: return k;
    }
}

/* ------------------------------------------------------------------ arp+ --- */
/* Notes a bar (TP_P1) are spread evenly over the bar's sixteen steps, then each may be pushed a step or two (TP_AP1; a
 * pushed note takes the place it lands on). Each draw is st_hash of the parameter's seed and the note's place in its
 * repeat (its bars: TP_AXBARS, 0 = never repeats), so the same seed and bars always give the same bar */
static int ax_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static uint32_t ax_rand(const uint8_t *par, int which, uint32_t idx, uint32_t salt)
{
    const uint32_t seed = st_hash(0xA11CE000u + (uint32_t)par[TP_AXSEED(which)] * 0x9E3779B9u +
                                  (uint32_t)which * 0x85EBCA6Bu);
    return st_hash(seed ^ st_hash(idx * 0x9E3779B9u + salt * 0x85EBCA6Bu));
}
/* the bar parameter `which` is in at sixteenth pos, counted from its repeat's start */
static uint32_t ax_bar(const uint8_t *par, int which, uint32_t pos)
{
    const uint32_t n = par[TP_AXBARS(which)], b = pos >> 4;
    return n ? b % n : b;
}
static int ax_notes(const uint8_t *par) { return par[TP_P1] < 1 ? 1 : par[TP_P1] > 16 ? 16 : par[TP_P1]; }
/* the bar's sixteen places: the note (0..n-1) sounding at each, -1 none */
static void ax_slots(const uint8_t *par, uint32_t bar, int8_t *occ)
{
    const int n = ax_notes(par), f = par[TP_AP1];
    const uint32_t bb = ax_bar(par, AX_PUSH, bar << 4);
    int8_t to[16];
    int i;
    for (i = 0; i < 16; i++)
        occ[i] = -1;
    for (i = 0; i < n; i++) {
        const int base = i * 16 / n;
        int d = 0;
        if (f) {
            const uint32_t r = ax_rand(par, AX_PUSH, bb * 16u + (uint32_t)i, 1);
            if ((int)(r % 127u) < f) {             /* it moves: a step, or (more often as the amount rises) two */
                const int mag = 1 + ((int)((r >> 8) % 127u) < f / 2 ? 1 : 0);
                d = (r >> 16 & 1u) ? mag : -mag;
            }
        }
        to[i] = (int8_t)ax_clamp(base + d, 0, 15);
        if (d == 0 || to[i] == base)
            occ[base] = (int8_t)i;                 /* (the ones in place first) */
        else
            to[i] = (int8_t)(to[i] | 0x40);        /* (marked: moved) */
    }
    for (i = 0; i < n; i++)
        if (to[i] & 0x40)
            occ[to[i] & 15] = (int8_t)i;           /* (the moved ones take their places over them) */
}
/* the first sounding place at or after `from`: its sixteenth and note, 0 none (there is one within two bars) */
static int ax_find(const uint8_t *par, uint32_t from, uint32_t *at, int *note)
{
    int8_t occ[16];
    uint32_t bar = 0xFFFFFFFFu, q;
    for (q = from; q < from + 33u; q++) {
        if ((q >> 4) != bar) {
            bar = q >> 4;
            ax_slots(par, bar, occ);
        }
        if (occ[q & 15] >= 0) {
            *at = q;
            *note = occ[q & 15];
            return 1;
        }
    }
    return 0;
}
/* arp+ in chord mode: the pattern's pool in the order picked (pitch classes), how many; 0 when KEYS is on notes or no pool is picked
 * (a key then plays itself). With a pool, the pool is the scale: a note outside it plays nothing */
static int ax_pool(seq_t *s, int t, uint8_t *ord)
{
    return s->par[t][TP_P3] ? lane_pool_order(s->P->lane, t, s->ppat[t] < NPATT ? s->ppat[t] : 0, ord) : 0;
}
/* the pitches the arp+ plays now, in the order they were given: the keys as pressed, then the step's notes as added. With a pool
 * (chord mode) each of them that is in it plays the whole pool from its own note, in the pool's order and the octave above the
 * note, wrapping round the pool; the ones not in it play nothing. Each pitch once (its first place) */
static int ax_list(seq_t *s, int t, uint8_t *list)
{
    player_t *pl = &s->player[t];
    uint8_t ord[12];
    const int np = ax_pool(s, t, ord);
    int n = 0, i, j, k, at;
    for (i = 0; i < pl->nheld + pl->nsq; i++) {
        const int key = i < pl->nheld ? pl->held[i] : pl->sq[i - pl->nheld];
        at = 0;
        if (np) {
            while (at < np && ord[at] != key % 12)
                at++;
            if (at == np)             /* not in the pool */
                continue;
        }
        for (k = 0; k < (np ? np : 1); k++) {
            const int v = np ? clamp_note(key + (ord[(at + k) % np] - key % 12 + 12) % 12) : key;
            for (j = 0; j < n && list[j] != v; j++)
                ;
            if (j == n && n < 32)
                list[n++] = (uint8_t)v;
        }
    }
    return n;
}
static void arpx_fire(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    const uint8_t *par = s->par[t];
    const uint32_t six = six_q8(s), carry = pl->arp_to_next < SEQ_DUE ? pl->arp_to_next : 0;
    uint8_t list[32];
    uint32_t pos, at, at2, k, r, gate;
    int n, ni, ni2, idx, note, vel, g, f;
    if (s->playing)                   /* the transport's nearest sixteenth (step_tick is the next one to be counted) */
        pos = s->step_tick - (s->six_to_next * 2u >= six && s->step_tick ? 1u : 0u);
    else
        pos = pl->arp_i ? pl->ax_pos : 0u;
    n = ax_list(s, t, list);
    if (!n || !ax_find(par, pos, &at, &ni)) {
        pl->arp_to_next = NEVER;
        pl->arp_i = 0;
        return;
    }
    pl->arp_i = 1;
    if (at != pos) {                  /* not a note's place: on to the first that is */
        pl->ax_pos = at;
        pl->arp_to_next = live_less(s, carry + (at - pos) * six);
        return;
    }
    arp_off(s, t, o);
    arp_pan(s, t, 0, o);
    /* which pitch: in turn through the list (a note's place in its order repeat), or a random one by the amount */
    k = ax_bar(par, AX_ORDER, pos) * (uint32_t)ax_notes(par) + (uint32_t)ni;
    idx = (int)(k % (uint32_t)n);
    if (par[TP_AP4] && (int)(ax_rand(par, AX_ORDER, k, 2) % 127u) < par[TP_AP4])
        idx = (int)(ax_rand(par, AX_ORDER, k, 3) % (uint32_t)n);
    note = clamp_note(list[idx]);
    /* velocity (down from the key's by the amount) and gate (up or down about the knob) */
    k = ax_bar(par, AX_VEL, pos) * 16u + (pos & 15u);
    vel = pl->arp_vel ? pl->arp_vel : 100;
    f = par[TP_AP2];
    if (f) {
        r = ax_rand(par, AX_VEL, k, 4) % 1024u;
        vel = ax_clamp(vel - (int)((uint32_t)vel * (uint32_t)f * r / (127u * 1024u)), 1, 127);
    }
    k = ax_bar(par, AX_GATE, pos) * 16u + (pos & 15u);
    g = par[TP_P2];
    f = par[TP_AP3];
    if (f) {
        r = ax_rand(par, AX_GATE, k, 5) % 1024u;
        g = ax_clamp(g + (int)((int32_t)g * (int32_t)f * ((int32_t)r * 2 - 1023) / (127 * 1023)), ARP_GATE_LO, 127);
    }
    player_note_on(s, t, note, vel, 0, TAG_ARP | (uint32_t)note, o);
    pl->arp_note = (uint8_t)note;
    gate = six * 16u / (uint32_t)ax_notes(par) / 127u * (uint32_t)g;     /* of the spacing the bar's notes keep */
    pl->arp_to_off = live_less(s, carry + gate);
    if (!ax_find(par, pos + 1u, &at2, &ni2)) {
        pl->arp_to_next = NEVER;
        pl->arp_i = 0;
        return;
    }
    pl->ax_pos = at2;
    pl->arp_to_next = live_less(s, carry + (at2 - pos) * six);
}
static int chord_at(const seq_t *s, const uint8_t *ch, int n, int key, uint8_t *out);
static void arp_fire(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    if (s->par[t][TP_PLAYER] == PL_ARPX) {
        arpx_fire(s, t, o);
        return;
    }
    uint32_t P = arp_period(s, t), carry = pl->arp_to_next < SEQ_DUE ? pl->arp_to_next : 0, gate;
    uint8_t list[32], ch[SN * 2];
    int n = 0, i, j, oct = s->par[t][TP_P3], range, pat = s->par[t][TP_P2], idx, note, total, cyc, style,
        len = s->par[t][TP_AP1], glide = s->par[t][TP_AP3], stereo = s->par[t][TP_AP4];
    arp_off(s, t, o);
    for (i = 0; i < pl->nheld + pl->nsq; i++) {   /* the keys through the brain, then the step's notes (through it
                                                   * already); KEYS chords: the strum's chord on each key, and on a
                                                   * step's one note (as a strum track's step). A note once */
        const int key = i < pl->nheld, own = key ? pl->held[i] : pl->sq[i - pl->nheld];
        int m = 1, k;
        ch[0] = (uint8_t)own;
        if (pl->arp_chords && pl->nchord && (key || pl->nsq == 1))
            m = chord_at(s, pl->chord, pl->nchord, own, ch);
        for (k = 0; k < m; k++) {
            const uint8_t v = key ? (uint8_t)clamp_note(ch[k]) : ch[k];
            for (j = 0; j < n && (list[j] != v || (key && !pl->arp_chords)); j++)
                ;                     /* (plain keys: each its own turn, as ever) */
            if (j == n && n < (int)sizeof list)
                list[n++] = v;
        }
    }
    if (!n) {
        pl->arp_to_next = NEVER;
        return;
    }
    range = oct < 1 ? 1 : oct > 4 ? 4 : oct;
    if (pat != 4)                     /* sorted, unless as played */
        for (i = 1; i < n; i++) {
            uint8_t v = list[i];
            for (j = i; j > 0 && list[j - 1] > v; j--)
                list[j] = list[j - 1];
            list[j] = v;
        }
    total = n * range;
    style = s->par[t][TP_AP2] > 5 ? 0 : s->par[t][TP_AP2];
    if (pat == 5)                     /* random: the style has nothing to reorder */
        idx = (int)(rng_next(&s->rng) % (uint32_t)total);
    else {
        cyc = arp_cycle(pat, total);
        idx = arp_base(pat, arp_style_pos(style, pl->arp_i, cyc), total);
        pl->arp_i++;
    }
    note = clamp_note(list[idx % n] + 12 * (idx / n));
    if (stereo) {                     /* ping-pong: narrow +-20, wide +-60 */
        arp_pan(s, t, (pl->arp_side ? -1 : 1) * (stereo >= 2 ? 60 : 20), o);
        pl->arp_side ^= 1;
    } else
        arp_pan(s, t, 0, o);
    player_note_on(s, t, note, pl->arp_vel ? pl->arp_vel : 100, glide >= 2 ? 120 : glide == 1 ? 30 : 0,
                   TAG_ARP | (uint32_t)note, o);
    pl->arp_note = (uint8_t)note;
    gate = P / 127u * (uint32_t)(len < ARP_GATE_LO ? ARP_GATE_LO : len > 127 ? 127 : len);   /* ~1..100 % of the period */
    pl->arp_to_off = live_less(s, carry + gate);
    pl->arp_to_next = live_less(s, carry + P);
}

/* the maestro: the chord moved so its lowest note is the key, in musical order (or reversed, or alternating,
 * or a random direction per strum), rolled: roll 63 = a note per sequencer step of the track, 0 = at once */
/* the remembered chord on KEY: its lowest note moved to the key and the rest by as many of the conductor's scale steps
 * (the harmonic field: a C triad gives C Dm Em F G Am Bdim on the C major keys; a note of it outside the scale keeps
 * its offset, so a learned C7 gives each degree's chord with a flat seventh); a key outside the scale, or the
 * chromatic scale: the chord as learned, moved in parallel. Returns the notes written to out (n) */
static int chord_at(const seq_t *s, const uint8_t *ch, int n, int key, uint8_t *out)
{
    const int k = 0;
    int lo = 128, i;
    const uint16_t mask = MAJOR_MASK;
    (void)s;
    for (i = 0; i < n; i++)
        if (ch[i] < lo)
            lo = ch[i];
    if (in_scale(key, k, mask) && in_scale(lo, k, mask)) {
        int steps = note_to_deg(key, k, mask) - note_to_deg(lo, k, mask);
        for (i = 0; i < n; i++) {
            int d = note_to_deg(ch[i], k, mask);
            out[i] = (uint8_t)clamp_note(deg_to_note(d + steps, k, mask) + ch[i] - deg_to_note(d, k, mask));
        }
    } else
        for (i = 0; i < n; i++)
            out[i] = (uint8_t)clamp_note(ch[i] - lo + key);
    return n;
}
static void maestro_play(seq_t *s, int t, int key, int vel, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int n = pl->nchord, i, j, pat = s->par[t][TP_P2], roll = s->par[t][TP_P1], down;
    uint8_t list[SN * 2], at[SN * 2];
    sounding_off(s, t, o);
    if (!n)
        return;
    chord_at(s, pl->chord, n, key, at);
    for (i = 0; i < n; i++) {         /* the chord on the key (chord_at), sorted up */
        uint8_t v = at[i];
        for (j = i; j > 0 && list[j - 1] > v; j--)
            list[j] = list[j - 1];
        list[j] = v;
    }
    down = pat == 1 || (pat == 2 && !(pl->arp_dir ^= 1)) || (pat == 3 && (rng_next(&s->rng) & 1u));   /* up-down: up first */
    if (down)
        for (i = 0; i < n / 2; i++) {
            uint8_t v = list[i];
            list[i] = list[n - 1 - i];
            list[n - 1 - i] = v;
        }
    for (i = 0; i < n; i++)
        pl->roll[i] = list[i];
    pl->nroll = (uint8_t)n;
    pl->roll_i = 0;
    pl->roll_vel = (uint8_t)vel;
    pl->maestro_root = (uint8_t)key;
    if (!roll) {
        for (i = 0; i < n; i++) {
            player_note_on(s, t, list[i], vel, 0, TAG_PLAYER | list[i], o);
            sounding_add(pl, list[i]);
        }
        pl->nroll = 0;
        pl->roll_to_next = NEVER;
    } else
        pl->roll_to_next = 0;         /* the first note now, the rest spaced by the roll */
}

/* strum: keys held together become its chord (the lowest eight, from the bottom) and sound as held: the strum
 * the first key started stops, the held keys play */
static void strum_learn(seq_t *s, int t, int vel, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int n = 0, note;
    sounding_off(s, t, o);
    for (note = 0; note < 128 && n < SN * 2; note++)
        if (pl->phys[note >> 5] >> (note & 31) & 1u)
            pl->chord[n++] = (uint8_t)note;
    pl->nchord = (uint8_t)n;
    for (int i = 0; i < n; i++) {
        int sh = clamp_note(pl->chord[i]);
        player_note_on(s, t, sh, vel, 0, TAG_PLAYER | (uint32_t)sh, o);
        sounding_add(pl, sh);
    }
    pl->maestro_root = pl->chord[0];
}

static void roll_fire(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    uint32_t carry = pl->roll_to_next < SEQ_DUE ? pl->roll_to_next : 0;
    int roll = s->par[t][TP_P1], note;
    if (roll > 63)
        roll = 63;
    if (pl->roll_i >= pl->nroll) {
        pl->roll_to_next = NEVER;
        pl->nroll = 0;
        return;
    }
    note = pl->roll[pl->roll_i++];
    player_note_on(s, t, note, pl->roll_vel, 0, TAG_PLAYER | (uint32_t)note, o);
    sounding_add(pl, note);
    if (pl->roll_i >= pl->nroll) {
        pl->roll_to_next = NEVER;
        pl->nroll = 0;
    } else                            /* roll / 63 of the track's step between the notes */
        pl->roll_to_next = live_less(s, carry + seq_step_q8(s, t) / 63u * (uint32_t)roll);
}

/* a step on an arp track: its notes join the keys held, for the step's length (the next step's replace them) */
static void step_arp(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8)
{
    player_t *pl = &s->player[t];
    int i;
    for (i = 0; i < n && i < SN; i++)
        pl->sq[i] = nt[i];
    pl->nsq = (uint8_t)i;
    pl->sq_to_off = len_q8 < SEQ_DUE ? SEQ_DUE : len_q8;
    if (!pl->nheld)
        pl->arp_vel = (uint8_t)vel;
    if (pl->arp_to_next == NEVER) {   /* the arp starts on the step */
        pl->arp_i = 0;
        pl->arp_to_next = 0;
    }
}

static void step_arp_end(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    pl->nsq = 0;
    pl->sq_to_off = NEVER;
    if (!pl->nheld) {
        arp_off(s, t, o);
        pl->arp_to_next = NEVER;
        pl->arp_i = 0;
    }
}

/* a step on a strum track: its chord strummed (one note: the strum's chord from it, as a key plays it), in the
 * strum's direction, rolled by its roll; every note ends with the step's length */
static void step_strum(seq_t *s, int t, const uint8_t *nt, int n, int vel, uint32_t len_q8, uint32_t tag,
                       const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int i, j, m = 0, pat = s->par[t][TP_P2], roll = s->par[t][TP_P1], down;
    uint8_t list[SN * 2];
    if (n == 1 && pl->nchord)                     /* a step's one note: the chord on it (chord_at) */
        m = chord_at(s, pl->chord, pl->nchord, nt[0], list);
    else
        for (i = 0; i < n && m < SN * 2; i++)
            list[m++] = nt[i];
    for (i = 1; i < m; i++) {         /* sorted up */
        uint8_t v = list[i];
        for (j = i; j > 0 && list[j - 1] > v; j--)
            list[j] = list[j - 1];
        list[j] = v;
    }
    down = pat == 1 || (pat == 2 && !(pl->arp_dir ^= 1)) || (pat == 3 && (rng_next(&s->rng) & 1u));
    if (down)
        for (i = 0; i < m / 2; i++) {
            uint8_t v = list[i];
            list[i] = list[m - 1 - i];
            list[m - 1 - i] = v;
        }
    if (roll <= 0) {
        for (i = 0; i < m; i++)
            emit_note(s, t, list[i], vel, 0, tag + (uint32_t)i, len_q8, o);
        pl->nsroll = 0;
        pl->sroll_to_next = NEVER;
        return;
    }
    for (i = 0; i < m; i++)
        pl->sroll[i] = list[i];
    pl->nsroll = (uint8_t)m;
    pl->sroll_i = 0;
    pl->sroll_vel = (uint8_t)vel;
    pl->sroll_left = len_q8;
    pl->sroll_tag = tag;
    pl->sroll_to_next = 0;            /* the first note now (the players run right after the steps) */
}

static void step_roll_fire(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    uint32_t carry = pl->sroll_to_next < SEQ_DUE ? pl->sroll_to_next : 0, L = seq_step_q8(s, t), left;
    int roll = s->par[t][TP_P1] > 63 ? 63 : s->par[t][TP_P1];
    if (pl->sroll_i >= pl->nsroll) {
        pl->sroll_to_next = NEVER;
        pl->nsroll = 0;
        return;
    }
    left = pl->sroll_left > L / 4u ? pl->sroll_left : L / 4u;   /* (a note rolled past the chord's end: short) */
    emit_note(s, t, pl->sroll[pl->sroll_i], pl->sroll_vel, 0, pl->sroll_tag + pl->sroll_i, left, o);
    if (++pl->sroll_i >= pl->nsroll) {
        pl->sroll_to_next = NEVER;
        pl->nsroll = 0;
    } else
        pl->sroll_to_next = carry + L / 63u * (uint32_t)roll;
}

/* the keys down of a player that plays them itself (off, random: the others' notes are in sounding[]) let go: each the
 * note its press played, whatever the conductor plays now */
static void keys_direct_off(seq_t *s, int t, int player, const seq_sink_t *o)
{
    if (player == PL_OFF || player == PL_RAND)
        for (int n = 0; n < 128; n++)
            if (s->player[t].phys[n >> 5] >> (n & 31) & 1u)
                player_note_off(s, t, s->heard[n & 31], TAG_KEY | (uint32_t)n, o);
}
/* a track's player changed (or its latch turned off, no key down) while its notes sound: they go */
static void players_follow_par(seq_t *s, const seq_sink_t *o)
{
    int t;
    for (t = 0; t < NTRK; t++) {
        player_t *pl = &s->player[t];
        int ty = s->par[t][TP_PLAYER], la = s->par[t][TP_P4] != 0;
        if (ty != pl->type_seen) {
            keys_direct_off(s, t, pl->type_seen, o);
            sounding_off(s, t, o);
            arp_stop(s, t, o);
            pl->nsroll = 0;
            pl->sroll_to_next = NEVER;
            s->t[t].st_seed_pit = st_hash(0x1234567u ^ (uint32_t)(t + 1) * 0x9E3779B9u);
            s->t[t].st_seed_rh = st_hash(0x89ABCDEFu ^ (uint32_t)(t + 1) * 0x85EBCA6Bu);
            s->t[t].st_cycle = s->t[t].st_cyc = s->t[t].st_step = 0;
            s->t[t].st_pool_epoch = 0;
            s->t[t].st_pool_lane = 0xFF;
            pl->type_seen = (uint8_t)ty;
            pl->latch_seen = (uint8_t)la;
        } else if (la != pl->latch_seen) {
            pl->latch_seen = (uint8_t)la;
            if (la || pl->nphys)
                continue;
            if ((ty == PL_ARP || ty == PL_ARPX) && pl->latched) {
                pl->latched = 0;
                pl->nheld = 0;
                if (!pl->nsq)
                    arp_stop(s, t, o);
            } else if (ty == PL_STRUM)
                sounding_off(s, t, o);
        }
    }
}

static void phys_set(uint32_t *phys, uint8_t *nphys, int note, int on)
{
    uint32_t b = 1u << (note & 31);
    int had = (phys[note >> 5] & b) != 0;
    if (on && !had) {
        phys[note >> 5] |= b;
        if (nphys)
            (*nphys)++;
    } else if (!on && had) {
        phys[note >> 5] &= ~b;
        if (nphys)
            (*nphys)--;
    }
}

/* ----------------------------------------------------------- recording --- */
/* live recording: the key into the track's pattern at the quantised step */
static void rec_key_on(seq_t *s, int t, int note, int vel)
{
    tpat_t *tp = tpat(s, t);
    if (t == s->rec_target)
        s->ext_noted = 1;              /* (the take has a note: from here a pattern may grow, extend and auto) */
    seq_trk_t *tr = &s->t[t];
    uint32_t L = tr->step_q8 ? tr->step_q8 : seq_step_q8(s, t);
    int p = tr->pos, i, q = tp->quant > 100 ? 100 : tp->quant;
    int32_t age = (int32_t)(tr->age > L ? L : tr->age) - (int32_t)s->ahead, ticks;
    int early = 0;
    step_t *st;
    if (!tr->started)
        return;
    if (age < 0) {                    /* (the look-ahead: this step has not sounded yet; the key came in the one
                                       * before, which is what the player heard) */
        p = loop_before(tp, p);
        age += (int32_t)L;
        if (age < 0)
            age = 0;
    }
    if ((uint32_t)age > L / 2u) {     /* nearer the next step */
        p = loop_after(tp, p, 0);
        age -= (int32_t)L;
        early = 1;
    }
    ticks = age * PPS / (int32_t)L;
    ticks = ticks * (100 - q) / 100;
    ticks = ticks < -12 ? -12 : ticks > 12 ? 12 : ticks;
    st = pat_stw(s->P, tp, p);
    if (!(s->rec_written[t][p >> 5 & 7] >> (p & 31) & 1u) && (s->rec_replace && t == s->rec_target)) {
        for (i = 0; i < SN; i++)      /* a new chord on the conductor (or replace): the step's old notes go */
            st->note[i] = 0;
    }
    s->rec_written[t][p >> 5 & 7] |= 1u << (p & 31);
    if (early && t < NTRK)            /* (the key sounds now: the step, still to come, leaves it out) */
        skip_add(tr, p, note, is_drum(s, t));
    if (is_drum(s, t)) {
        if (step_empty(st)) {
            st->vel = (uint8_t)vel;
            st->len = 0;
            st->nudge = (int8_t)ticks;
        }
        if (kit_add(st, note)) {
            kit_rec_fresh(s, t, p, note);
            kit_sound_vel(s->P, st, t, s->ppat[t], p, note - 1, vel);
        }
    } else if (step_empty(st)) {
        st->note[0] = (uint8_t)note;
        st->vel = (uint8_t)vel;
        st->len = 0;
        st->nudge = (int8_t)ticks;
    } else {
        for (i = 0; i < SN; i++)
            if (st->note[i] == note)
                break;
        if (i == SN)
            for (i = 0; i < SN; i++)
                if (!st->note[i]) {
                    st->note[i] = (uint8_t)note;
                    break;
                }
    }
    for (i = 0; i < 8; i++)
        if (!s->rec_note[i]) {
            s->rec_note[i] = (uint8_t)note;
            s->rec_trk[i] = (uint8_t)t;
            s->rec_step[i] = (uint8_t)p;
            s->rec_age[i] = 0;
            break;
        }
}

static void rec_key_off(seq_t *s, int t, int note)
{
    int i, j;
    for (i = 0; i < 8; i++) {
        if (s->rec_note[i] != note || s->rec_trk[i] != t)
            continue;
        {                                         /* (rec_step: a step 0..255, always one) */
            tpat_t *tp = tpat(s, t);
            step_t *st = pat_stw(s->P, tp, s->rec_step[i]);
            uint32_t L = s->t[t].step_q8 ? s->t[t].step_q8 : seq_step_q8(s, t);
            int len = (int)((s->rec_age[i] + L / 8u) / (L / 4u)), most = pat_len(tp) * 4;   /* quarter steps, rounded */
            /* QUANT pulls the length to whole steps (one at least) as it pulls the start; at 100 a one-step note has
             * the pattern's own length (0), as one written by hand. (T1-T8 only: a throw or a chord lasts as held) */
            const int q = t >= NTRK ? 0 : tp->quant > 100 ? 100 : tp->quant, whole = (int)((s->rec_age[i] + L / 2u) / L);
            len += ((whole > 1 ? whole : 1) * 4 - len) * q / 100;
            len = q == 100 && len == 4 ? 0 : step_len_code(len > most ? most : len);   /* (the pattern's length at most) */
            if (is_drum(s, t)) {
                if (kit_has(st, note))
                    st->len = (uint8_t)len;
            } else
                for (j = 0; j < SN; j++)
                    if (st->note[j] == note)
                        st->len = (uint8_t)len;
        }
        s->rec_note[i] = 0;
        return;
    }
}

static void tracks_go(seq_t *s)
{
    int t;
    for (t = 0; t < NSEQT; t++)
        s->t[t].to_next = s->ext ? NEVER : 0;
}

/* the first key after REC + PLAY: the transport starts now, with the key on step 1 of its track (the step
 * fires right after and skips this note: the key itself is its sound) */
/* the step track t starts on: step 1, or where a start from further in puts it */
static int first_step(const seq_t *s, int t)
{
    return s->t[t].start_at ? s->t[t].start_at - 1 : loop_from(tpat(s, t));
}
static void rec_step1(seq_t *s, int t, int note, int vel, int nudge)   /* the note onto the first step, sounding once */
{
    tpat_t *tp = tpat(s, t);
    if (t == s->rec_target)
        s->ext_noted = 1;              /* (the take has a note: rec_key_on) */
    const int p = first_step(s, t);
    step_t *st = pat_stw(s->P, tp, p);
    int i;
    if (is_drum(s, t)) {
        if (step_empty(st)) {
            st->vel = (uint8_t)vel;
            st->len = 0;
            st->nudge = (int8_t)nudge;
        }
        if (kit_add(st, note)) {
            kit_rec_fresh(s, t, p, note);
            kit_sound_vel(s->P, st, t, s->ppat[t], p, note - 1, vel);
        }
    } else if (step_empty(st)) {
        st->note[0] = (uint8_t)note;
        st->vel = (uint8_t)vel;
        st->len = 0;
        st->nudge = (int8_t)nudge;
    } else {
        for (i = 0; i < SN; i++)
            if (st->note[i] == note)
                break;
        if (i == SN)
            for (i = 0; i < SN; i++)
                if (!st->note[i]) {
                    st->note[i] = (uint8_t)note;
                    break;
                }
    }
    for (i = 0; i < 8; i++)
        if (!s->rec_note[i]) {
            s->rec_note[i] = (uint8_t)note;
            s->rec_trk[i] = (uint8_t)t;
            s->rec_step[i] = (uint8_t)p;
            s->rec_age[i] = 0;
            break;
        }
    skip_add(&s->t[t], p, note, is_drum(s, t));
}

static void rec_go(seq_t *s, int t, int note, int vel, const seq_sink_t *o)
{
    int i;
    s->rec_wait = 0;
    tracks_go(s);
    for (i = 0; i < NSEQT; i++)
        ext_arm(s, i);
    s->six_to_next = s->ext ? NEVER : 0;
    s->bar_six = 0;
    s->bar16 = 0;
    s->bar_fresh = 1;
    s->step_tick = 0;
    origins_zero(s);
    rec_step1(s, t, note, vel, 0);
    if (!s->ext && s->clock == SEQ_CLK_SEND)
        midi(o, 0xFA, 0, 0);
}

/* a key in the count-in's last bar, within half a step of the downbeat: it belongs to step 1 (nudged early, as
 * the quantise leaves it); the key sounds, the step skips it. Earlier keys are only heard. */
static void rec_count_in(seq_t *s, int t, int note, int vel)
{
    tpat_t *tp = tpat(s, t);
    uint32_t L = seq_step_q8(s, t), six = six_q8(s), left, q = tp->quant > 100 ? 100u : tp->quant;
    int32_t ticks;
    if (s->count_in != 1 || s->countin_six > 16 || s->ext)
        return;
    left = (s->six_to_next < SEQ_DUE ? 0u : s->six_to_next) + (16u - s->countin_six) * six;
    if (left > L / 2u)
        return;
    const int p = first_step(s, t);
    const uint32_t bit = 1u << (p & 31);
    if (s->rec_replace && t == s->rec_target && !(s->rec_written[t][p >> 5 & 7] & bit)) {   /* replace: its old notes go */
        for (int i = 0; i < SN; i++)
            pat_stw(s->P, tp, p)->note[i] = 0;
    }
    s->rec_written[t][p >> 5 & 7] |= bit;
    ticks = -(int32_t)(left * PPS / L);
    ticks = ticks * (int32_t)(100u - q) / 100;
    rec_step1(s, t, note, vel, ticks < -12 ? -12 : ticks);
}

#define REC_KEY_VEL 100                          /* what the FM-1's own keys record, as they write when stopped */
/* a key on an instrument track, inside the interrupt */
static void key_in(seq_t *s, int t, int note, int on, int vel, const seq_sink_t *o)
{
    player_t *pl;
    int player, had_phys, shifted;
    if (t < 0 || t >= NTRK || note < 1 || note > 127)
        return;
    pl = &s->player[t];
    player = s->par[t][TP_PLAYER];
    had_phys = pl->nphys;
    const int rv = s->quiet ? vel : REC_KEY_VEL;     /* (MIDI in: as played; the FM-1's keys sense no velocity) */
    if (on && s->rec && !s->rec_mod && s->playing && !s->count_in) {
        if (s->rec_wait)
            rec_go(s, t, note, rv, o);
        else
            rec_key_on(s, t, note, rv);
    } else if (on && s->rec && !s->rec_mod && s->playing && s->count_in && !s->rec_wait) {
        rec_count_in(s, t, note, rv);
    } else if (!on)
        rec_key_off(s, t, note);      /* (a no-op unless the key was recorded) */
    if (on ? is_drum(s, t) : !(pl->phys[note >> 5] >> (note & 31) & 1u) &&
                             (is_drum(s, t) || (note <= NDRUM && pl->drums_down >> (note - 1) & 1u))) {
                                      /* a sound is held while its key is down, and let go as it was pressed: a kit's
                                       * key after its engine turned synth here, a synth's after it turned kit below */
        if (note > NDRUM)
            return;
        if (on) {
            pl->drums_down |= (uint16_t)(1u << (note - 1));
            emit_drum(s, t, note - 1, vel, 0, TAG_KEY, 0, o);
        } else if (pl->drums_down >> (note - 1) & 1u) {
            pl->drums_down &= (uint16_t)~(1u << (note - 1));
            if (o->drum_off)
                o->drum_off(o->ctx, t, note - 1);
            midi_off(s, t, GM_DRUM[note - 1], o);
        }
        return;
    }
    phys_set(pl->phys, &pl->nphys, note, on);
    shifted = note;
    if (on && !s->quiet)
        s->heard[note & 31] = (uint8_t)shifted;
    else if (!on && !s->quiet)        /* (its MIDI note's off: the one its press sent) */
        shifted = s->heard[note & 31];
    switch (player) {
    case PL_ARP:
    case PL_ARPX:
        if (on) {
            if (!had_phys && pl->latched) {   /* a new phrase replaces the latched one */
                pl->nheld = 0;
                pl->latched = 0;
            }
            held_add(pl, note);
            if (player == PL_ARPX) {          /* a key outside the pool plays nothing: flag it for the screen's toast */
                uint8_t ord[12];
                int np = ax_pool(s, t, ord), q = 0;
                while (q < np && ord[q] != note % 12)
                    q++;
                if (np && q == np)
                    pl->ax_out = 1;
            }
            pl->arp_vel = (uint8_t)vel;
            if (pl->arp_to_next == NEVER) {
                pl->arp_i = 0;
                pl->arp_to_next = arp_align(s, t);
            }
        } else {
            if (s->par[t][TP_P4])
                pl->latched = 1;
            else {
                held_remove(pl, note);
                if (!pl->nheld && !pl->nsq)   /* (a step's notes keep it going) */
                    arp_stop(s, t, o);
            }
        }
        break;
    case PL_STRUM:
        if (on && had_phys)           /* a second key held and more: the keys held are the chord, as they are */
            strum_learn(s, t, vel, o);
        else if (on)
            maestro_play(s, t, shifted, vel, o);
        else if (!s->par[t][TP_P4] && !pl->nphys)
            sounding_off(s, t, o);
        break;
    case PL_HOLD:
        if (on) {
            if (!had_phys)
                sounding_off(s, t, o);
            player_note_on(s, t, shifted, vel, 0, TAG_PLAYER | (uint32_t)shifted, o);
            sounding_add(pl, shifted);
        }
        break;
    default:
        if (on)
            player_note_on(s, t, shifted, vel, 0, TAG_KEY | (uint32_t)note, o);
        else
            player_note_off(s, t, shifted, TAG_KEY | (uint32_t)note, o);
        break;
    }
}

static void keys_all_off(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    int i, w;
    for (i = 0; i < NDRUM; i++)       /* a drum track's held sounds let go, their MIDI notes too */
        if (pl->drums_down >> i & 1u) {
            if (o->drum_off)
                o->drum_off(o->ctx, t, i);
            midi_off(s, t, GM_DRUM[i], o);
        }
    pl->drums_down = 0;
    keys_direct_off(s, t, s->par[t][TP_PLAYER], o);
    for (w = 0; w < 4; w++)
        pl->phys[w] = 0;
    pl->nphys = 0;
    sounding_off(s, t, o);
    arp_stop(s, t, o);
    pl->nsroll = 0;
    pl->sroll_to_next = NEVER;
}
/* the keys held on track t let go as if lifted (a track left, a USB keyboard gone; KQ_LETGO): a held arp plays on,
 * and an arp on the steps; the rest end as a key's release ends them (keys_all_off, the transport's stop, ended every
 * arp: a tester's, at a turn of ALGORITHM, 2026-12-04) */
static void keys_let_go(seq_t *s, int t, const seq_sink_t *o)
{
    player_t *pl = &s->player[t];
    for (int i = 0; i < NDRUM; i++)
        if (pl->drums_down >> i & 1u) {
            if (o->drum_off)
                o->drum_off(o->ctx, t, i);
            midi_off(s, t, GM_DRUM[i], o);
        }
    pl->drums_down = 0;
    for (int n = 1; n < 128; n++)
        if (pl->phys[n >> 5] >> (n & 31) & 1u)
            key_in(s, t, n, 0, 1, o);
    for (int w = 0; w < 4; w++)
        pl->phys[w] = 0;
    pl->nphys = 0;
}


/* the main loop's keys, played here */
enum { KQ_KEY, KQ_ALLOFF, KQ_MIDI, KQ_FLUSH, KQ_LETGO };
static void key_queue(seq_t *s, int kind, int trk, int note, int on, int vel)
{
    uint8_t w = s->kq_w, n = (uint8_t)((w + 1) & 31);
    if (n == s->kq_r)
        return;                       /* full: the key is lost */
    s->kq[w] = (uint32_t)kind << 28 | (uint32_t)(trk & 15) << 20 | (uint32_t)(note & 127) << 8 |
               (uint32_t)(on ? 0x80 : 0) | (uint32_t)(vel & 127);
    s->kq_w = n;
}

static void keys_play(seq_t *s, const seq_sink_t *o)
{
    while (s->kq_r != s->kq_w) {
        uint32_t e = s->kq[s->kq_r];
        int kind = (int)(e >> 28), trk = (int)(e >> 20 & 15), note = (int)(e >> 8 & 127), on = (e & 0x80) != 0,
            vel = (int)(e & 127);
        s->kq_r = (uint8_t)((s->kq_r + 1) & 31);
        switch (kind) {
        case KQ_KEY: case KQ_MIDI:    /* (a key from MIDI in: quiet, and its player too till the FM-1's own key) */
            if (on && trk < NTRK)
                s->player[trk].quiet = kind == KQ_MIDI;
            s->quiet = kind == KQ_MIDI;
            key_in(s, trk, note, on, vel ? vel : 1, o);
            s->quiet = 0;
            break;
        case KQ_ALLOFF: if (trk < NTRK) keys_all_off(s, trk, o); break;
        case KQ_LETGO: if (trk < NTRK) keys_let_go(s, trk, o); break;
        case KQ_FLUSH: midi_flush(s, o); break;
        default: break;
        }
    }
}

/* ------------------------------------------------------------ transport --- */
static void do_start(seq_t *s, int from_top, const seq_sink_t *o)
{
    int t;
    const int len = song_len(&s->P->song), act = len || (s->block_on && s->block_sub);   /* (act: bars count) */
    if (from_top) {
        const int at = s->req_at;
        int six = 0, from = 0, to = 0;
        for (t = 0; t < NSEQT; t++) {     /* each track's chosen pattern (a block of the song replaces it) */
            s->ppat[t] = s->P->song.cur[t] % NPATT;
            s->pcue[t] = 0xFF;
        }
        /* from a page: that many steps of the track asked for in (its scale: the others at the same time) */
        const int32_t h = at > 0 ? (int32_t)at * ts_halves(tpat(s, s->req_at_trk % NSEQT)) : 0;
        s->bar = 0;
        if (act) {
            song_range(s, len, &from, &to);
            s->bar = (uint8_t)(s->req_bar < from || s->req_bar >= to ? from : s->req_bar);
            six = h / 2;
            if (to > from)
                s->bar = (uint8_t)(from + (s->bar - from + six / 16) % (to - from));
            six %= 16;
        }
        s->rest = 0;
        arr_apply(s);
        for (t = 0; t < NSEQT; t++)
            track_reset(s, t);
        s->req_at = 0;
        if (act || h > 0)
            for (t = 0; t < NSEQT; t++)
                seek(s, t, act ? into_block(s, t, six) : h);
        s->bar_six = (uint32_t)six;
        s->bar16 = (uint8_t)six;
        s->step_tick = (uint32_t)six;
        origins_zero(s);
    } else
        arr_apply(s);
    bar_len_update(s);
    for (t = 0; t < NSEQT; t++)
        ext_arm(s, t);
    s->mod_new = 1;                   /* (the MOD pattern from its step 1) */
    s->six_to_next = s->ext ? NEVER : 0;
    s->ext_six = 5;
    s->bar_fresh = 1;
    s->clk_to_next = 0;
    s->playing = 1;
    s->countin_six = 0;
    if (!s->rec) {
        s->count_in = 0;
        s->rec_wait = 0;
    }
    if (s->count_in || s->rec_wait) {   /* nothing moves until the count-in is over / the first key comes */
        for (t = 0; t < NSEQT; t++)
            s->t[t].to_next = NEVER;
        if (s->rec_wait)
            s->six_to_next = NEVER;
    } else {
        tracks_go(s);
        if (!s->ext && s->clock == SEQ_CLK_SEND && from_top != 2)   /* (a loop's jump: the clock runs on) */
            midi(o, from_top ? 0xFA : 0xFB, 0, 0);
    }
}

/* a take that extended (rec_extend) ends, with REC or the transport: the pattern cut back to its last bar with notes,
 * never below the length it had before */
static void ext_trim(seq_t *s)
{
    tpat_t *tp;
    int last = -1, keep;
    if (!s->ext_len0)
        return;
    tp = &s->P->pat[s->ext_trk % NSEQT][s->ext_pat % NPATT];
    for (int i = 0; i < pat_len(tp); i++)
        if (!step_empty(pat_st(s->P, tp, i)))
            last = i;
    keep = (last / 16 + 1) * 16;
    if (keep < s->ext_len0)
        keep = s->ext_len0;
    if (keep < tp_len(tp))
        tp_len_set(tp, keep);
    s->ext_len0 = 0;
}

static void do_stop(seq_t *s, const seq_sink_t *o)
{
    int t;
    s->playing = 0;
    s->rec_pend = 0;
    ext_trim(s);
    s->rest = 0;
    for (t = 0; t < NSEQT; t++) {      /* stopped: every track shows its chosen pattern */
        s->ppat[t] = s->P->song.cur[t] % NPATT;
        s->pcue[t] = 0xFF;
        s->bar_left[t] = 0;
    }
    s->count_in = 0;
    s->rec_wait = 0;
    for (t = 0; t < NSEQT; t++) {
        seq_trk_t *tr = &s->t[t];
        cancel_offs(s, t, o);
        tr->to_next = NEVER;
    }
    for (t = 0; t < NTRK; t++)
        keys_all_off(s, t, o);
    for (t = 0; t < 8; t++)
        s->rec_note[t] = 0;
    s->mod_own = s->mod_held = s->mod_n = 0;   /* (the MOD lanes let go with the locks: the knobs' values back) */
    s->mod_pat = 0xFF;
    locks_release(s, o);
    s->six_to_next = NEVER;
    if (!s->ext && s->clock == SEQ_CLK_SEND)
        midi(o, 0xFC, 0, 0);
}

/* a stop (STOP, MIDI's, the song's end); stopped already: the players let go (hold, latched arps) */
static void stop_now(seq_t *s, const seq_sink_t *o)
{
    int t;
    if (s->playing)
        do_stop(s, o);
    else
        for (t = 0; t < NTRK; t++)
            keys_all_off(s, t, o);
}

/* the sixteenth: the metronome, the count-in, the bar, the fills */
static void six_tick(seq_t *s, const seq_sink_t *o)
{
    int click = s->metronome == 2 || (s->metronome == 1 && (s->rec || s->count_in));
    uint32_t carry = s->six_to_next < SEQ_DUE ? s->six_to_next : 0;
    if (s->count_in) {
        if (s->countin_six >= 16) {
            s->countin_six = 0;
            s->count_in--;
        }
        if (s->count_in) {
            if (click && (s->countin_six & 3) == 0 && o->metro)
                o->metro(o->ctx, s->countin_six == 0);
            s->countin_six++;
            s->bar16 = (uint8_t)(s->countin_six & 15);
            s->six_to_next = s->ext ? NEVER : carry + six_q8(s);
            return;
        }
        tracks_go(s);                 /* the count-in is over: this sixteenth is the downbeat, recording begins */
        s->bar_six = 0;
        s->bar_fresh = 1;
        s->step_tick = 0;
        origins_zero(s);
        if (!s->ext && s->clock == SEQ_CLK_SEND)
            midi(o, 0xFA, 0, 0);
    }
    if (s->bar_six >= s->bar_len)
        s->bar_six = 0;
    if (s->step_tick && !(s->step_tick & 15u) && !s->bar_fresh) {   /* a bar line (16 sixteenths) */
        const int len = song_len(&s->P->song);
        uint32_t ch = 0;
        for (int t = 0; t < NSEQT; t++)       /* the patterns picked for a track come in here */
            if (s->pcue[t] < NPATT) {
                if (trk_free(s, t, len) && s->pcue[t] != s->ppat[t]) {
                    s->ppat[t] = s->pcue[t];
                    ch |= 1u << t;
                }
                s->pcue[t] = 0xFF;
            }
        if (len || (s->block_on && s->block_sub)) {   /* (the song's bars, or a loop of a pattern's) */
            int from, to, wrap = song_range(s, len, &from, &to);
            if (s->bar + 1 >= to || s->rec_pend) {
                if (!wrap) {          /* the song's over: stopped at its bar line, before this sixteenth's steps (the
                                       * sixteenth first in seq_advance) and its clock */
                    stop_now(s, o);
                    return;
                }
                song_wrap(s, from, o);
            } else {
                s->bar++;
                ch |= arr_apply(s);
            }
        } else {
            s->rest = 0;
            for (int t = 0; t < NSEQT; t++)
                s->bar_left[t] = 0;
        }
        if (ch)
            restart(s, ch);
        if (s->rec_pend) {            /* seq_rec_block's block, here now (rec only: its downbeat clicks) */
            seq_rec(s, 1);
            click |= s->metronome == 1;
        }
    }
    s->six_in_bar = (uint8_t)(s->step_tick & 15u);
    mod_tick(s, s->step_tick && !(s->step_tick & 15u), o);
    s->bar_fresh = 0;
    s->bar16 = (uint8_t)(s->bar_six & 15);
    if (click && (s->bar16 & 3) == 0 && o->metro)
        o->metro(o->ctx, s->bar16 == 0);
    s->bar_six++;
    s->step_tick++;
    s->six_to_next = s->ext ? NEVER : carry + six_q8(s);
}

/* the clock in's tempo, from one tick more (D samples after the last). A tick is seen at its block's start, so one
 * tick's time is out by up to a block (5.8 ms, a fifth of a tick at 89 BPM): the tempo is the ticks over the time
 * since the clock came (or changed tempo), halved past 8 s so a slow drift is followed, and it moves only when that
 * leaves it by 0.3 %, to a tenth of a BPM. Tick by tick it swung 88-90 BPM, and the delay, timed by it, bent its
 * echoes (up to 4 semitones). A beat 3 % off the tempo is a new tempo, from that beat */
static void ext_tempo(seq_t *s, uint32_t d)
{
    float est, raw;
    if (d >= SEQ_FS / 2u || !s->ext_lock) {  /* a new clock (or one back after a gap): count from this tick */
        s->ext_t = s->ext_beat = 0;
        s->ext_n = 0;
        s->ext_bn = 0;
        s->ext_lock = 1;
        return;
    }
    s->ext_t += d;
    s->ext_beat += d;
    s->ext_n++;
    if (!s->ext_t)
        return;
    est = (float)SEQ_FS * 60.0f * (float)s->ext_n / (24.0f * (float)s->ext_t);
    if (++s->ext_bn < 24) {
        if (s->ext_lock == 1)             /* the first beat: the tempo so far */
            s->ext_bpm = est;
        return;
    }
    raw = (float)SEQ_FS * 60.0f / (float)s->ext_beat;
    if (raw > est * 1.03f || raw < est * 0.97f) {
        s->ext_t = s->ext_beat;
        s->ext_n = 24;
        est = raw;
    }
    if (s->ext_t > 8u * SEQ_FS) {
        s->ext_t >>= 1;
        s->ext_n >>= 1;
    }
    s->ext_beat = 0;
    s->ext_bn = 0;
    if (s->ext_lock == 1 || est > s->ext_bpm * 1.003f || est < s->ext_bpm * 0.997f)
        s->ext_bpm = (float)(int32_t)(est * 10.0f + 0.5f) * 0.1f;
    s->ext_lock = 2;
}

/* external clock ticks: arm the sixteenth and the steps they complete */
static void ext_ticks(seq_t *s)
{
    uint32_t n = s->ext_pending;
    int t;
    s->ext_pending = 0;
    for (; n; n--) {
        ext_tempo(s, s->ext_since);
        s->ext_since = 0;
        if (!s->playing || s->rec_wait)
            continue;
        if (++s->ext_six >= 6) {
            s->ext_six = 0;
            s->six_to_next = 0;
        }
        if (s->count_in)
            continue;
        for (t = 0; t < NSEQT; t++) {
            seq_trk_t *tr = &s->t[t];
            if (++tr->ext_ticks < ext_tps(s, t))
                continue;
            tr->ext_ticks = 0;
            if (tr->to_next == NEVER) {
                int32_t off = tr->off_q8;   /* this step's own offset, never early */
                tr->to_next = off > 0 ? (uint32_t)off : 0;
            }
        }
    }
}

/* ------------------------------------------------------------- the API --- */
void seq_init(seq_t *s, patterns_t *P, uint8_t (*par)[NTP_ALL])
{
    uint32_t i;
    uint8_t *z = (uint8_t *)s;
    int t;
    for (i = 0; i < sizeof *s; i++)
        z[i] = 0;
    s->P = P;
    s->par = par;
    s->bpm = 120.0f;
    s->ext_bpm = 120.0f;
    s->clock = SEQ_CLK_RECEIVE;
    s->edit_trk = 0xFF;
    s->rng = 0x2545F491u;
    for (t = 0; t < NSEQT; t++) {
        seq_trk_t *tr = &s->t[t];
        tr->rng = 0x9E3779B9u * (uint32_t)(t + 1);
        tr->to_next = NEVER;
        tr->st_pool_lane = 0xFF;
        tr->jump_to = 0xFFFF;
        tr->bq_go = 0xFF;
        s->ppat[t] = P->song.cur[t] % NPATT;
        s->pcue[t] = 0xFF;
    }
    for (t = 0; t < NTRK; t++) {
        s->player[t].arp_to_next = NEVER;
        s->player[t].arp_to_off = NEVER;
        s->player[t].sent_ch = (uint8_t)t;
        s->player[t].roll_to_next = NEVER;
        s->player[t].sroll_to_next = NEVER;
        s->player[t].sq_to_off = NEVER;
        s->player[t].chord[0] = 60;   /* strum's chord until keys held together set one: a major triad */
        s->player[t].chord[1] = 64;
        s->player[t].chord[2] = 67;
        s->player[t].nchord = 3;
    }
    for (i = 0; i < NLANE; i++)
        s->lrt[i].applied = LOCK_NONE;
    s->mod_pat = 0xFF;
    s->six_to_next = NEVER;
    s->clk_to_next = 0;
    bar_len_update(s);
}

uint32_t seq_until_event(seq_t *s, uint32_t n)
{
    uint32_t m = n, mo = NEVER, e;    /* the next event; the next off (an off may wait for an event just after it) */
    int t;
    if (s->kq_r != s->kq_w || s->req_start || s->req_cont || s->req_stop || s->req_load)
        return 1;                     /* keys or requests wait: play them now */
    for (t = 0; t < NTRK; t++) {      /* the players run with the transport stopped too */
        const player_t *pl = &s->player[t];
        if (pl->arp_to_next != NEVER && (e = pl->arp_to_next >> 8) < m)
            m = e;
        if (pl->arp_to_off != NEVER && (e = pl->arp_to_off >> 8) < mo)
            mo = e;
        if (pl->roll_to_next != NEVER && (e = pl->roll_to_next >> 8) < m)
            m = e;
        if (pl->sroll_to_next != NEVER && (e = pl->sroll_to_next >> 8) < m)
            m = e;
        if (pl->sq_to_off != NEVER && (e = pl->sq_to_off >> 8) < mo)
            mo = e;
    }
    for (t = 0; t < NSEQT; t++) {
        const seq_trk_t *tr = &s->t[t];
        uint32_t pend;
        for (pend = tr->off_mask; pend; pend &= pend - 1u)   /* (the pending ones: off_mask) */
            if ((e = tr->off[__builtin_ctz(pend)].off_at >> 8) < mo)
                mo = e;
    }
    if (s->playing) {
        for (t = 0; t < NSEQT; t++) {
            const seq_trk_t *tr = &s->t[t];
            if (tr->to_next != NEVER && (e = tr->to_next >> 8) < m)
                m = e;
        }
        if (s->six_to_next != NEVER && (e = s->six_to_next >> 8) < m)
            m = e;
    }
    if (mo != NEVER && mo + SEQ_NEAR < m)   /* an off on its own: on time; else it joins the event after it */
        m = mo;
    return m ? m : 1;
}

static void dec(uint32_t *v, uint32_t dq)
{
    if (*v != NEVER)
        *v = *v > dq ? *v - dq : 0;
}

void seq_advance(seq_t *s, uint32_t k, const seq_sink_t *o)
{
    uint32_t dq = k << 8;
    int t, i, i2, guard;
    uint32_t m;
    adv_k = k;
    lane_in_call = 1;                         /* (each track's lanes made at their first use in this call: lane_mask) */
    s->ext_since += k;
    if (s->ext_pending)
        s->ext = 1;
    else if (s->ext && (s->ext_since > SEQ_FS / 2u || s->clock != SEQ_CLK_RECEIVE)) {   /* the clock gone for 0.5 s
                                                                                          (or not followed): internal */
        s->ext = 0;
        if (s->playing && !s->rec_wait) {
            for (t = 0; t < NSEQT; t++)
                if (s->t[t].to_next == NEVER && !s->count_in)
                    s->t[t].to_next = 0;
            if (s->six_to_next == NEVER)
                s->six_to_next = 0;
        }
    }
    if (s->req_stop) {
        s->req_stop = 0;
        stop_now(s, o);
    }
    if (s->req_start) {
        s->req_start = 0;
        do_start(s, 1, o);
    }
    if (s->req_cont) {
        s->req_cont = 0;
        do_start(s, 0, o);
    }
    if (s->req_load) {                /* a project loaded: its chosen patterns, no chord yet */
        uint32_t ch = 0;
        s->req_load = 0;
        for (t = 0; t < NSEQT; t++) {
            const uint8_t p = s->P->song.cur[t] % NPATT;
            if (p != s->ppat[t])
                ch |= 1u << t;
            s->ppat[t] = p;
            s->pcue[t] = 0xFF;
        }
        s->rest = 0;
        s->bar = 0;
        s->mod_new = 1;
        if (ch && s->playing)
            restart(s, ch);
        else if (ch)
            bar_len_update(s);
    }
    if (s->ext_pending)
        ext_ticks(s);
    if (s->mod_hn)
        mod_hands(s, o);
    players_follow_par(s, o);
    keys_play(s, o);
    if (s->playing)                   /* a scale or length changed: back in phase */
        for (t = 0; t < NSEQT; t++)
            resync(s, t);
    /* move time */
    for (t = 0; t < NSEQT; t++) {
        seq_trk_t *tr = &s->t[t];
        dec(&tr->to_next, dq);
        tr->age += dq;
        for (m = tr->off_mask; m; m &= m - 1u)   /* (the pending ones: off_mask) */
            dec(&tr->off[__builtin_ctz(m)].off_at, dq);
    }
    for (t = 0; t < NTRK; t++) {
        dec(&s->player[t].arp_to_next, dq);
        dec(&s->player[t].arp_to_off, dq);
        dec(&s->player[t].roll_to_next, dq);
        dec(&s->player[t].sroll_to_next, dq);
        dec(&s->player[t].sq_to_off, dq);
        s->player[t].sroll_left = s->player[t].sroll_left > dq ? s->player[t].sroll_left - dq : 0;
    }
    for (i = 0; i < 8; i++)
        if (s->rec_note[i])
            s->rec_age[i] += dq;
    dec(&s->six_to_next, dq);
    if (!s->ext && s->clock == SEQ_CLK_SEND)     /* the clock waits for a stretch's end (its byte leaves after the render anyway):
                                       * not clamped, so a late tick keeps its lateness and the next is on time */
        s->clk_to_next -= (int32_t)dq;
    /* fire what is due */
    SQ_T(qf);
    for (guard = 0; guard < 8; guard++) {
        int fired = 0;
        if (s->playing && s->six_to_next < SEQ_DUE) {   /* the sixteenth first: its bar may restart tracks */
            SQ_T(q0);
            six_tick(s, o);
            SQ_ADD(0, q0);
            fired = 1;
        }
        for (i2 = 0; i2 < NSEQT; i2++) {
            seq_trk_t *tr;
            t = i2;
            tr = &s->t[t];
            for (m = tr->off_mask; m; ) {      /* note-offs before a new step at the same time (the pending ones,
                                                * lowest first; the mask read again past each: as the scan was) */
                i = __builtin_ctz(m);
                if (tr->off[i].off_at < SEQ_DUE) {
                    fire_off(s, t, &tr->off[i], o);
                    fired = 1;
                }
                m = tr->off_mask & ~((2u << i) - 1u);
            }
            if (!s->playing)
                continue;
            if (tr->to_next < SEQ_DUE) {
                SQ_T(q1);
                fire_step(s, t, o);
                SQ_ADD(1, q1);
                fired = 1;
            }
        }
        for (t = 0; t < NTRK; t++) {
            player_t *pl = &s->player[t];
            if (pl->arp_to_off < SEQ_DUE) {
                arp_off(s, t, o);
                fired = 1;
            }
            if (pl->sq_to_off < SEQ_DUE) {     /* a step's notes end (before the arp's next note) */
                step_arp_end(s, t, o);
                fired = 1;
            }
            if (pl->arp_to_next < SEQ_DUE) {
                s->quiet = pl->quiet && pl->nheld;   /* keys from MIDI in: the arp's notes stay in (a step's go out) */
                arp_fire(s, t, o);
                s->quiet = 0;
                fired = 1;
            }
            if (pl->roll_to_next < SEQ_DUE) {
                s->quiet = pl->quiet;        /* (the maestro's roll: always a key's) */
                roll_fire(s, t, o);
                s->quiet = 0;
                fired = 1;
            }
            if (pl->sroll_to_next < SEQ_DUE) {
                step_roll_fire(s, t, o);
                fired = 1;
            }
        }
        if (!fired)
            break;
    }
    SQ_ADD(6, qf);
    if (s->playing && !s->ext && s->clock == SEQ_CLK_SEND && s->clk_to_next < (int32_t)SEQ_DUE) {
        midi(o, 0xF8, 0, 0);
        s->clk_to_next += (int32_t)(six_q8(s) / 6u);   /* 24 ppqn */
    }
    /* the smooth things: lock ramps (once a block) */
    mod_update(s, o);
    locks_tick(s, k, o);
    lane_masks_ok = lane_in_call = 0;
    if (!s->playing && !s->ext)
        s->clk_to_next = 0;
}

/* the players' notes due now (a key's first: an arp aligned to now, a roll's first note): seq_advance's own loop,
 * the players only */
static void players_due(seq_t *s, const seq_sink_t *o)
{
    for (int t = 0; t < NTRK; t++) {
        player_t *pl = &s->player[t];
        if (pl->arp_to_off < SEQ_DUE)
            arp_off(s, t, o);
        if (pl->sq_to_off < SEQ_DUE)
            step_arp_end(s, t, o);
        if (pl->arp_to_next < SEQ_DUE) {
            s->quiet = pl->quiet && pl->nheld;
            arp_fire(s, t, o);
            s->quiet = 0;
        }
        if (pl->roll_to_next < SEQ_DUE) {
            s->quiet = pl->quiet;
            roll_fire(s, t, o);
            s->quiet = 0;
        }
        if (pl->sroll_to_next < SEQ_DUE)
            step_roll_fire(s, t, o);
    }
}

void seq_keys_live(seq_t *s, uint32_t lead, const seq_sink_t *o)
{
    if (s->kq_r == s->kq_w)
        return;
    s->live_lead = lead;
    keys_play(s, o);
    players_due(s, o);
    s->live_lead = 0;
}

static void req_plain(seq_t *s)          /* a start of the song, not of a block */
{
    s->block_on = 0;
    s->rec_pend = 0;
    s->edit_trk = 0xFF;
    s->req_bar = 0;
    s->req_at = 0;
}
void seq_start_at(seq_t *s, int trk, int step)
{
    req_plain(s);
    s->req_at_trk = (uint8_t)(trk >= 0 && trk < NSEQT ? trk : 0);
    s->req_at = (int16_t)(step > 0 && step < NSTEP ? step : 0);
    s->req_start = 1;
}
void seq_start(seq_t *s, int from_start)
{
    if (from_start) {
        req_plain(s);
        s->req_start = 1;
    } else
        s->req_cont = 1;
}
void seq_start_song(seq_t *s, int bar)
{
    req_plain(s);
    s->req_bar = (uint8_t)(bar > 0 && bar < NBARS ? bar : 0);
    s->req_start = 1;
}
/* the block loop's start (the request last, so the interrupt sees all of it): la .. lb - 1, bars of the pattern (lb 0: all) */
static void block_go(seq_t *s, int trk, int bar, int step, int la, int lb)
{
    int from, to;
    if (trk < 0 || (trk >= NSEQT && trk != SONG_MOD))
        trk = 0;
    if (bar < 0 || bar >= NBARS)
        bar = 0;
    const int md = trk == SONG_MOD, mp = s->P->song.mod ? (s->P->song.mod - 1) % NPATT : 0;
    const int own = md ? mod_bars(&s->P->mod[mp]) : pat_bars(&s->P->pat[trk][s->P->song.cur[trk] % NPATT]);
    if (song_at(&s->P->song, trk, bar, &from, &to) < 0) {   /* no block: the pattern's bars from here */
        from = bar;
        to = bar + own;
    } else if (step >= 0 && to - from < own)      /* (the editor's: all of a pattern longer than its block is heard) */
        to = from + own;
    req_plain(s);
    s->block_from = (uint8_t)from;
    s->block_to = (uint8_t)(to > NBARS ? NBARS : to);
    s->block_ofs = 0;
    s->block_sub = (uint8_t)md;                   /* (MOD's: the bars count with no song too) */
    if (lb > la && la >= 0) {                     /* only those bars of it */
        s->block_from = (uint8_t)(from + la < NBARS ? from + la : NBARS - 1);
        s->block_to = (uint8_t)(from + lb < NBARS ? from + lb : NBARS);
        s->block_ofs = (uint8_t)la;
        s->block_sub = (uint8_t)(la > 0 || lb < own);
    }
    s->edit_trk = (uint8_t)trk;
    s->block_on = 1;
    if (step < 0)
        s->req_bar = (uint8_t)bar;
    s->req_at_trk = (uint8_t)trk;
    s->req_at = (int16_t)(step > 0 && step < NSTEP ? step : 0);
    s->req_start = 1;
}
void seq_start_block(seq_t *s, int trk, int bar, int step) { block_go(s, trk, bar, step, 0, 0); }
void seq_start_loop(seq_t *s, int trk, int bar, int a, int b) { block_go(s, trk, bar, 0, a, b); }
void seq_rec_block(seq_t *s, int trk, int bar)
{
    int from, to, p;
    const int md = trk == SONG_MOD;
    if (trk < 0 || trk >= NROWS || (p = song_at(&s->P->song, trk, bar, &from, &to)) < 0)
        return;
    const int here = s->bar >= from && s->bar < to &&
                     (md ? s->mod_pat == p : !(s->rest >> trk & 1u) && s->ppat[trk] == p);
    s->block_on = 0;                  /* (never half a loop to a bar line) */
    s->block_from = (uint8_t)from;
    s->block_to = (uint8_t)to;
    s->block_ofs = 0;
    s->block_sub = (uint8_t)md;
    s->edit_trk = (uint8_t)trk;
    s->block_on = 1;
    if (here)
        seq_rec(s, 1);
    else {
        seq_rec(s, 0);
        if (!md)
            s->pcue[trk] = (uint8_t)p;
        s->rec_pend = 1;
    }
}
void seq_loop_off(seq_t *s)
{
    s->block_on = 0;
    s->block_ofs = 0;
    s->block_sub = 0;
    s->rec_pend = 0;
    s->edit_trk = 0xFF;
}
void seq_stop(seq_t *s)
{
    /* Cancel only requests older than this Stop. A subsequent Start/Continue
     * queued before seq_advance must survive the deferred Stop cleanup. */
    s->req_start = s->req_cont = 0;
    s->req_stop = 1;
}
void seq_continue(seq_t *s) { s->req_cont = 1; }
void seq_ext_clock(seq_t *s)
{
    if (s->clock == SEQ_CLK_RECEIVE)
        s->ext_pending++;
}

void seq_song_load(seq_t *s) { s->req_load = 1; }

void seq_cue_pattern(seq_t *s, int trk, int pat)
{
    if (trk < 0 || trk >= NSEQT || pat < 0 || pat >= NPATT)
        return;
    if (s->playing)
        s->pcue[trk] = (uint8_t)pat;
    else {
        s->ppat[trk] = (uint8_t)pat;
        if (trk == 0)
            bar_len_update(s);
    }
}

void seq_key(seq_t *s, int trk, int note, int on, int vel) { key_queue(s, KQ_KEY, trk, note, on, vel); }
void seq_key_midi(seq_t *s, int trk, int note, int on, int vel) { key_queue(s, KQ_MIDI, trk, note, on, vel); }
void seq_key_all_off(seq_t *s, int trk) { key_queue(s, KQ_ALLOFF, trk, 0, 0, 0); }
void seq_keys_let_go(seq_t *s, int trk) { key_queue(s, KQ_LETGO, trk, 0, 0, 0); }
void seq_midi_notes_off(seq_t *s) { key_queue(s, KQ_FLUSH, 0, 0, 0, 0); }

void seq_maestro_record(seq_t *s, int trk, const uint8_t *notes, int n)
{
    player_t *pl;
    int i;
    if (trk < 0 || trk >= NTRK)
        return;
    pl = &s->player[trk];
    if (n > SN * 2)
        n = SN * 2;
    pl->nchord = 0;
    for (i = 0; i < n; i++)
        pl->chord[i] = notes[i];
    pl->nchord = (uint8_t)n;
}

void seq_rec(seq_t *s, int on)
{
    if (on && !s->rec)                    /* a new take: no step is newly written (an earlier take's marks left a
                                           * replace take's first pass skipping those steps, 2026-12-10) */
        for (int t = 0; t < NSEQT; t++)
            for (int i = 0; i < 8; i++)
                s->rec_written[t][i] = 0;
    s->rec = (uint8_t)(on != 0);
    s->rec_pend = 0;
    s->rec_wait = (uint8_t)(on == 2 && !s->playing);
    if (on) {                                         /* auto: a take on an empty pattern finds its length */
        const tpat_t *tp = s->rec_target < NSEQT ? tpat(s, s->rec_target) : 0;
        int empty = tp != 0;
        for (int i = 0; empty && i < NSTEP; i++)
            empty = step_empty(pat_st(s->P, tp, i));
        s->ext_ok = (uint8_t)(s->rec_auto && empty && !s->rec_mod);
    } else
        s->ext_ok = 0;
    s->ext_noted = 0;
    if (!on)
        ext_trim(s);
}

int seq_rec_pos(const seq_t *s, int trk)
{
    const seq_trk_t *tr;
    const tpat_t *tp;
    uint32_t L;
    if (trk < 0 || trk >= NSEQT)
        return 0;
    tr = &s->t[trk];
    tp = tpat(s, trk);
    if (!s->playing || !tr->started)
        return 0;
    L = tr->step_q8 ? tr->step_q8 : seq_step_q8(s, trk);
    if (tr->age < s->ahead) {         /* (the look-ahead: the step has not sounded yet; the one before is heard) */
        uint32_t age = tr->age + L - s->ahead;
        return age > L / 2u ? tr->pos : loop_before(tp, tr->pos);
    }
    return tr->age - s->ahead > L / 2u ? loop_after(tp, tr->pos, 0) : tr->pos;
}

void seq_rec_knob(seq_t *s, int trk, int param, int val)
{
    int k;
    if (trk < 0 || trk >= NSEQT || s->rec_mod)
        return;
    int p = seq_rec_pos(s, trk);
    k = lane_alloc(s->P->lane, trk, s->ppat[trk], param, p);
    if (k < 0)
        return;
    s->P->lane[k].val[LV(p)] = (uint8_t)(val > 254 ? 254 : val < 0 ? 0 : val);
}

int seq_step_rec(seq_t *s, int trk, int step, int note, int vel)
{
    step_t *st;
    int i;
    if (trk < 0 || trk >= NSEQT || step < 0 || step >= NSTEP || note < 1 || note > 127)
        return 0;
    st = pat_stw(s->P, tpat(s, trk), step);
    if (is_drum(s, trk)) {
        if (step_empty(st)) {
            st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
            st->len = 0;
        }
        if (!kit_add(st, note))
            return 0;
        kit_rec_fresh(s, trk, step, note);
        kit_sound_vel(s->P, st, trk, s->ppat[trk], step, note - 1, vel);
        return 1;
    }
    if (step_empty(st)) {
        st->note[0] = (uint8_t)note;
        st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
        st->len = 0;
        return 1;
    }
    for (i = 0; i < SN; i++)
        if (st->note[i] == note)
            return 0;
    for (i = 0; i < SN; i++)
        if (!st->note[i]) {
            st->note[i] = (uint8_t)note;
            return 1;
        }
    return 0;
}

int seq_step_add_notes(seq_t *s, int trk, int step, const uint8_t *notes, int n, int vel)
{
    step_t *st;
    int i, k = 0;
    if (trk < 0 || trk >= NSEQT || step < 0 || step >= NSTEP)
        return 0;
    st = pat_stw(s->P, tpat(s, trk), step);
    for (i = 0; i < n; i++)
        if (is_drum(s, trk))
            kit_toggle(st, notes[i]);
        else
            step_toggle_note(st, notes[i]);
    if (vel > 0 && !step_empty(st))
        st->vel = (uint8_t)(vel > 127 ? 127 : vel);
    if (is_drum(s, trk))
        return __builtin_popcount(kit_mask(st));
    for (i = 0; i < SN; i++)
        k += st->note[i] != 0;
    return k;
}

void seq_bar_go(seq_t *s, int trk, int go, int from, int to)
{
    seq_trk_t *tr = &s->t[trk];
    tpat_t *tp = tpat(s, trk);
    if (!tr->started || tr->to_next == NEVER) {       /* stopped: the loop now */
        tr->bq_go = 0xFF;
        tp->lstart = (uint8_t)from;
        tp->lend = (uint8_t)to;
        return;
    }
    tr->bq_f = (uint8_t)from;
    tr->bq_e = (uint8_t)to;
    tr->bq_go = (uint8_t)go;
}
