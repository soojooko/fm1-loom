/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8 pattern store: the plain-data helpers of pattern.h (main loop side; the sequencer only reads). */
#include "pattern.h"

const char *const GR_NAME[NGROOVE] = {"swing", "lilt", "weave", "stretch", "drunk", "jitter", "accent", "lazy",
                                      "push pull", "sway", "swell"};

static void zero(void *p, uint32_t n)
{
    uint8_t *b = (uint8_t *)p;
    while (n--)
        *b++ = 0;
}

/* ----------------------------------------------------------------- pages --- */
const step_t STEP_NONE;
_Static_assert(sizeof(tpat_t) == TPAT_SET + NQUART && sizeof(page_t) == PAGE_STEPS * sizeof(step_t), "a pattern's settings, then its pages");
volatile uint8_t pat_no_room;
static step_t scratch;                /* pat_stw's step with no room: written, never read back */

uint8_t pat_held[NQUART];
static void pages_used(const patterns_t *P, uint32_t *used)   /* a bit a page some pattern (or the undo) names */
{
    used[0] = used[1] = used[2] = 0;
    for (int q = 0; q < NQUART; q++)
        if (pat_held[q] && pat_held[q] <= NPAGE)
            used[(pat_held[q] - 1) / 32] |= 1u << ((pat_held[q] - 1) % 32);
    for (int k = 0; k < NSEQT * NPATT; k++) {
        const tpat_t *tp = &P->pat[k / NPATT][k % NPATT];
        for (int q = 0; q < NQUART; q++) {
            unsigned g = tp->pg[q];
            if (g && g <= NPAGE)
                used[(g - 1) / 32] |= 1u << ((g - 1) % 32);
        }
    }
}
int pat_pages_free(const patterns_t *P)
{
    uint32_t used[3];
    int n = 0;
    pages_used(P, used);
    for (int g = 0; g < NPAGE; g++)
        n += !(used[g / 32] >> (g % 32) & 1u);
    return n;
}
static step_t *pat_page_new(patterns_t *P, tpat_t *tp, int i)
{
    uint32_t used[3], f = pat_lock();
    int q = (int)((unsigned)i / PAGE_STEPS % NQUART), g;
    step_t *st;
    if (tp->pg[q] && tp->pg[q] <= NPAGE) {   /* (taken meanwhile: the interrupt's recording) */
        st = &P->page[tp->pg[q] - 1].st[(unsigned)i % PAGE_STEPS];
        pat_unlock(f);
        return st;
    }
    pages_used(P, used);
    for (g = 0; g < NPAGE && (used[g / 32] >> (g % 32) & 1u); g++)
        ;
    for (int k = 0; k < NSEQT * NPATT && g >= NPAGE; k++) {   /* none free: a page wholly past its pattern's length (the
                                                      * steps a shorter LENGTH kept), with its locks */
        tpat_t *o = &P->pat[k / NPATT][k % NPATT];
        for (int r = NQUART - 1; r > 0 && g >= NPAGE; r--)
            if (o->pg[r] && r * PAGE_STEPS >= tp_len(o)) {
                g = o->pg[r] - 1;
                o->pg[r] = 0;
                for (int j = 0; j < NLANE; j++)
                    if (P->lane[j].used && lane_page(&P->lane[j]) == r && P->lane[j].trk == k / NPATT &&
                        P->lane[j].pat == k % NPATT)
                        lane_clear(P->lane, j);
            }
    }
    if (g >= NPAGE) {
        pat_unlock(f);
        pat_no_room = 1;
        zero(&scratch, sizeof scratch);
        return &scratch;
    }
    zero(&P->page[g], sizeof P->page[g]);
    tp->pg[q] = (uint8_t)(g + 1);     /* (after its steps are clear: the interrupt may read it from here) */
    pat_unlock(f);
    return &P->page[g].st[(unsigned)i % PAGE_STEPS];
}
int pat_hold(patterns_t *P, int q)
{
    uint32_t used[3], f = pat_lock();
    int g;
    pages_used(P, used);
    for (g = 0; g < NPAGE && (used[g / 32] >> (g % 32) & 1u); g++)
        ;
    if (g < NPAGE)
        pat_held[q % NQUART] = (uint8_t)(g + 1);   /* (named before the lock goes: the interrupt's take passes it by) */
    pat_unlock(f);
    return g < NPAGE ? g : -1;
}
step_t *pat_stw(patterns_t *P, tpat_t *tp, int i)
{
    unsigned g = tp->pg[(unsigned)i / PAGE_STEPS % NQUART];
    return g ? &P->page[g - 1].st[(unsigned)i % PAGE_STEPS] : pat_page_new(P, tp, i);
}
void pat_free(tpat_t *tp)
{
    for (int q = 0; q < NQUART; q++)
        tp->pg[q] = 0;
}
int pat_copy(patterns_t *P, tpat_t *dst, const tpat_t *src)
{
    int r = 0;
    if (dst == src)
        return 0;
    for (unsigned k = 0; k < TPAT_SET; k++)
        ((uint8_t *)dst)[k] = ((const uint8_t *)src)[k];
    for (int q = 0; q < NQUART; q++) {
        unsigned g = src->pg[q];
        if (!g || g > NPAGE) {
            dst->pg[q] = 0;
            continue;
        }
        step_t *d = pat_stw(P, dst, q * PAGE_STEPS);
        if (d == &scratch) {
            r = -1;
            continue;
        }
        const step_t *s = P->page[g - 1].st;
        for (int k = 0; k < PAGE_STEPS; k++)
            d[k] = s[k];              /* (d: the first step of dst's page, the page's steps after it) */
    }
    return r;
}

void pattern_init(tpat_t *p)
{
    zero(p, sizeof *p);
    tp_len_set(p, 16);
    p->scale = TS_1;
    p->old_groove = 0;
    p->quant = 100;
    p->nlen = 50;                     /* half a step */
    p->shape = 0;
}

void patterns_init(patterns_t *P)
{
    int t, k;
    zero(P, sizeof *P);
    zero(pat_held, sizeof pat_held);
    for (t = 0; t < NSEQT; t++)
        for (k = 0; k < NPATT; k++) {
            pattern_init(&P->pat[t][k]);
        }
    for (k = 0; k < NLANE; k++)
        P->lane[k].used = 0;
    modpats_init(P);                  /* (the song empty, going round; pattern 1 chosen everywhere: zeroed) */
}

/* ------------------------------------------------------------- the song --- */
int pat_bars(const tpat_t *p)
{
    static const uint8_t HALVES[NTS] = {1, 2, 4, 6, 8, 10, 12, 16, 32};   /* a step in half sixteenths */
    int from, to, h;
    pat_loop(p, &from, &to);
    h = (to - from) * HALVES[p->scale < NTS ? p->scale : TS_1];
    return (h + 31) / 32;
}
int song_at(const song_t *sg, int row, int bar, int *from, int *to)
{
    int a = bar, b, v;
    if ((unsigned)bar >= NBARS || (unsigned)row >= NROWS)
        return -1;
    while (a >= 0 && bar_get(sg, row, a) == BAR_CONT)
        a--;
    v = a < 0 ? 0 : bar_get(sg, row, a);
    if (!v || v >= BAR_CONT)
        return -1;
    for (b = bar + 1; b < NBARS && bar_get(sg, row, b) == BAR_CONT; b++)
        ;
    if (from)
        *from = a;
    if (to)
        *to = b;
    return v - 1;
}
int song_len(const song_t *sg)
{
    int n = 0;
    for (int row = 0; row < NROWS && (row != SONG_MOD || n); row++)
        for (int bar = NBARS - 1; bar >= n; bar--)
            if (bar_get(sg, row, bar)) {
                n = bar + 1;
                break;
            }
    return n;
}
/* bars from bar on, bars of them or as many as are empty (past `own`: the block's own end); the cells written */
static int fill_on(song_t *sg, int row, int bar, int bars, int own)
{
    int n = 1;
    while (n < bars && bar + n < NBARS && (bar + n < own || !bar_get(sg, row, bar + n)))
        bar_set(sg, row, bar + n++, BAR_CONT);
    return n;
}
int song_place(song_t *sg, int row, int bar, int bars, int pat)
{
    int n;
    if ((unsigned)bar >= NBARS || (unsigned)row >= NROWS || (unsigned)pat >= NPATT || bar_get(sg, row, bar))
        return 0;
    n = fill_on(sg, row, bar, bars, 0);
    bar_set(sg, row, bar, pat + 1);
    return n;
}
void song_remove(song_t *sg, int row, int bar)
{
    int from, to;
    if (song_at(sg, row, bar, &from, &to) < 0)
        return;
    while (to > from)
        bar_set(sg, row, --to, 0);
}
int song_resize(song_t *sg, int row, int bar, int bars)
{
    int from, to, n;
    if (song_at(sg, row, bar, &from, &to) < 0)
        return 0;
    n = fill_on(sg, row, from, bars < 1 ? 1 : bars, to);
    while (to > from + n)
        bar_set(sg, row, --to, 0);
    return n;
}
int song_shift(song_t *sg, int row, int bar, int d)
{
    int from, to, p = song_at(sg, row, bar, &from, &to);
    if (p < 0 || (d > 0 ? to >= NBARS || bar_get(sg, row, to) : from <= 0 || bar_get(sg, row, from - 1)))
        return 0;
    if (d > 0) {
        bar_set(sg, row, to, BAR_CONT);
        bar_set(sg, row, from + 1, p + 1);
        bar_set(sg, row, from, 0);
    } else {
        bar_set(sg, row, from - 1, p + 1);
        bar_set(sg, row, from, BAR_CONT);
        bar_set(sg, row, to - 1, 0);
    }
    return 1;
}
void song_repair(song_t *sg)
{
    for (int row = 0; row < NROWS; row++)
        for (int bar = 0, open = 0; bar < NBARS; bar++) {
            int v = bar_get(sg, row, bar);
            if (v > BAR_CONT || (v == BAR_CONT && !open))
                bar_set(sg, row, bar, v = 0);
            open = v != 0;
        }
}

/* ---------------------------------------------------------- the MOD track --- */
void modpats_init(patterns_t *P)
{
    for (int k = 0; k < NPATT; k++) {
        md_len_set(&P->mod[k], 16);
        P->mod[k].scale = TS_1;
    }
}
int mod_lanes(const lane_t *L, int pat, uint8_t *out)
{
    int n = 0;
    for (int k = 0; k < NLANE && n < NMODL; k++)
        if (L[k].used && lane_is_mod(&L[k]) && lane_mod_pat(&L[k]) == pat && !lane_page(&L[k]))
            out[n++] = (uint8_t)k;
    return n;
}
int mod_lane_find(const lane_t *L, int pat, int tgt, int param)
{
    for (int k = 0; k < NLANE; k++)
        if (L[k].used && lane_is_mod(&L[k]) && lane_mod_pat(&L[k]) == pat && lane_mod_tgt(&L[k]) == tgt &&
            L[k].param == param && !lane_page(&L[k]))
            return k;
    return -1;
}
int mod_lane_pg(const lane_t *L, int k, int step)
{
    if (k < 0 || k >= NLANE || (unsigned)step < PAGE_STEPS)
        return k;
    for (int j = 0; j < NLANE; j++)
        if (lane_on(&L[j], step) && L[j].trk == L[k].trk && lane_mod_pat(&L[j]) == lane_mod_pat(&L[k]) &&
            L[j].param == L[k].param)
            return j;
    return -1;
}
int mod_lane_pgw(lane_t *L, int k, int step)
{
    int j = mod_lane_pg(L, k, step);
    return j >= 0 || k < 0 || k >= NLANE ? j : lane_alloc(L, L[k].trk, L[k].pat, L[k].param, step);
}
void mod_lane_drop(lane_t *L, int k, int wipe)
{
    for (int q = NQUART - 1; q >= 0 && k >= 0 && k < NLANE; q--) {   /* (the first page's last: it names the rest) */
        int j = mod_lane_pg(L, k, q * PAGE_STEPS);
        if (j < 0)
            continue;
        if (wipe)
            for (int i = 0; i < PAGE_STEPS; i++)
                L[j].val[i] = LOCK_NONE;
        else
            lane_clear(L, j);
    }
}
int mod_lane_add(lane_t *L, int pat, int tgt, int param, int shape)
{
    uint8_t ix[NMODL];
    int k = mod_lane_find(L, pat, tgt, param);
    if (k >= 0)
        return k;
    if (mod_lanes(L, pat, ix) >= NMODL)
        return -2;
    return lane_alloc(L, (int)LANE_MOD + tgt, pat | lane_shape_bits(shape), param, 0);
}

int mod_lane_retarget(lane_t *L, int k, int tgt, int param)
{
    const int o = mod_lane_find(L, lane_mod_pat(&L[k]), tgt, param);
    if (o >= 0)
        return o == k ? k : -1;
    for (int q = 1; q < NQUART; q++) {           /* its later pages' lanes first, while they still match it */
        int j = mod_lane_pg(L, k, q * PAGE_STEPS);
        if (j >= 0) {
            L[j].used = 0;
            lane_epoch++;
            L[j].trk = (uint8_t)((int)LANE_MOD + tgt);
            L[j].param = (uint16_t)param;
            L[j].gen++;
            L[j].used = (uint8_t)(1 + q);
        }
    }
    L[k].used = 0;                    /* (gone for the interrupt while it changes) */
    lane_epoch++;
    __asm__ volatile("" ::: "memory");
    L[k].trk = (uint8_t)((int)LANE_MOD + tgt);
    L[k].param = (uint16_t)param;
    L[k].gen++;
    __asm__ volatile("" ::: "memory");
    L[k].used = 1;                    /* (a MOD lane: the first page's) */
    lane_epoch++;
    return k;
}

/* ----------------------------------------------------------------- lanes --- */
int lane_find(const lane_t *L, int trk, int pat, int param, int step)
{
    int k;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].trk == trk && L[k].pat == pat && L[k].param == param)
            return k;
    return -1;
}

volatile uint16_t lane_epoch;

int lane_alloc(lane_t *L, int trk, int pat, int param, int step)
{
    int k, i;
    k = lane_find(L, trk, pat, param, step);
    if (k >= 0)
        return k;
    for (k = 0; k < NLANE; k++)
        if (!L[k].used)
            break;
    if (k == NLANE)
        return -1;
    L[k].trk = (uint8_t)trk;
    L[k].pat = (uint8_t)pat;
    L[k].param = (uint16_t)param;
    for (i = 0; i < PAGE_STEPS; i++)
        L[k].val[i] = LOCK_NONE;
    L[k].gen++;                       /* the interrupt sees a new generation: a fresh runtime */
    __asm__ volatile("" ::: "memory");
    L[k].used = (uint8_t)(1u + (unsigned)step / PAGE_STEPS % NQUART);
    lane_epoch++;
    return k;
}

void lane_clear(lane_t *L, int k)
{
    if (k >= 0 && k < NLANE) {
        L[k].used = 0;
        lane_epoch++;
    }
}

int lane_count(const lane_t *L)
{
    int k, n = 0;
    for (k = 0; k < NLANE; k++)
        n += L[k].used != 0;
    return n;
}

int step_has_lock(const lane_t *L, int trk, int pat, int step)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return 0;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].trk == trk && L[k].pat == pat && !lane_is_note(L[k].param) && L[k].val[LV(step)] != LOCK_NONE)
            return 1;
    return 0;
}

int step_tune(const lane_t *L, int trk, int pat, int step)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return 0;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].param == LANE_TUNE && L[k].trk == trk && L[k].pat == pat)
            return L[k].val[LV(step)] == LOCK_NONE ? 0 : (int)L[k].val[LV(step)] - TUNE_0;
    return 0;
}

int step_tune_own(const lane_t *L, int trk, int pat, int step, int sound)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return LOCK_NONE;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].param == LANE_TUNE0 + (unsigned)sound && L[k].trk == trk && L[k].pat == pat)
            return L[k].val[LV(step)];
    return LOCK_NONE;
}

int step_vel(const lane_t *L, int trk, int pat, int step, int sound)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return 0;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].param == LANE_VEL0 + (unsigned)sound && L[k].trk == trk && L[k].pat == pat)
            return L[k].val[LV(step)] == LOCK_NONE ? 0 : L[k].val[LV(step)];
    return 0;
}

const hit_t *step_hit(const patterns_t *P, int trk, int pat, int step, int sound)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS || sound < 0 || sound >= NDRUM)
        return 0;
    for (k = 0; k < NLANE; k++) {
        const lane_t *l = &P->lane[k];
        if (lane_on(l, step) && l->param == LANE_HIT0 + (unsigned)sound && l->trk == trk && l->pat == pat)
            return l->val[LV(step)] < NHIT && !hit_plain(&P->hit[l->val[LV(step)]]) ? &P->hit[l->val[LV(step)]] : 0;
    }
    return 0;
}

/* a random pattern's pitch-class pool: val[0] the low eight bits, val[1] the top four (one lane for the
 * pattern, not a per-step lane) */
uint16_t lane_pool_get(const lane_t *L, int trk, int pat)
{
    int k = lane_find(L, trk, pat, LANE_POOL, 0);
    return k < 0 ? 0u : (uint16_t)(L[k].val[0] | (uint16_t)(L[k].val[1] & 0x0Fu) << 8);
}

int lane_pool_set(lane_t *L, int trk, int pat, uint16_t mask)
{
    int k = lane_find(L, trk, pat, LANE_POOL, 0);
    mask &= 0x0FFFu;
    if (!mask) {                      /* an empty pool: no lane at all */
        if (k >= 0)
            lane_clear(L, k);
        return 0;
    }
    if (k < 0 && (k = lane_alloc(L, trk, pat, LANE_POOL, 0)) < 0)
        return -1;
    L[k].val[0] = (uint8_t)mask;
    L[k].val[1] = (uint8_t)(mask >> 8);
    return 0;
}

/* a track leaves the random player: its pools (one lane per pattern) go, so no lane stays taken that nothing shows */
void lane_pool_free(lane_t *L, int trk)
{
    int k;
    for (k = 0; k < NLANE; k++)
        if (L[k].used && L[k].trk == trk && lane_is_pool(L[k].param))
            lane_clear(L, k);
}

void step_clear_locks(lane_t *L, int trk, int pat, int step)
{
    int k;
    if (step < 0 || step >= NQUART * PAGE_STEPS)
        return;
    for (k = 0; k < NLANE; k++)
        if (lane_on(&L[k], step) && L[k].trk == trk && L[k].pat == pat && !lane_is_note(L[k].param))
            L[k].val[LV(step)] = LOCK_NONE;
}

void pattern_clear_locks(lane_t *L, int trk, int pat)
{
    int k;
    for (k = 0; k < NLANE; k++)
        if (L[k].used && L[k].trk == trk && L[k].pat == pat && !lane_is_note(L[k].param))
            L[k].used = 0;
}

/* COND_AB + k -> A:B in the order 1:2 2:2 1:3 2:3 3:3 1:4 ... 8:8 (X0X's) */
void cond_ab(int k, int *a, int *b)
{
    int n = 2;
    if (k < 0)
        k = 0;
    if (k >= COND_NAB)
        k = COND_NAB - 1;
    while (k >= n) {
        k -= n;
        n++;
    }
    *a = k + 1;
    *b = n;
}

/* ----------------------------------------------------------------- steps --- */
void step_set_notes(step_t *st, const uint8_t *notes, int n, int vel)
{
    int i;
    for (i = 0; i < SN; i++)
        st->note[i] = i < n ? notes[i] : 0;
    st->vel = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
}

void step_toggle_note(step_t *st, int note)
{
    int i;
    if (note <= 0 || note > 127)
        return;
    for (i = 0; i < SN; i++)
        if (st->note[i] == note) {    /* there: remove it, close the gap */
            for (; i < SN - 1; i++)
                st->note[i] = st->note[i + 1];
            st->note[SN - 1] = 0;
            return;
        }
    for (i = 0; i < SN; i++)
        if (!st->note[i]) {
            st->note[i] = (uint8_t)note;
            if (!st->vel)
                st->vel = 100;
            return;
        }
}

int step_empty(const step_t *st)
{
    int i;
    for (i = 0; i < SN; i++)
        if (st->note[i])
            return 0;
    return 1;
}

/* the kit's steps (seq.h): the interrupt reads note[0] and note[1] apart, so a change between them plays at
 * most one step half old */
void kit_set(step_t *st, uint32_t mask)
{
    mask &= KIT_ALL;
    st->note[2] = st->note[3] = 0;
    st->note[1] = (uint8_t)(mask >> 8);
    st->note[0] = (uint8_t)(mask & 255u);
}
void kit_toggle(step_t *st, int sound)
{
    if (sound < 1 || sound > NDRUM)
        return;
    kit_set(st, kit_mask(st) ^ 1u << (sound - 1));
    if (!st->vel)
        st->vel = 100;
}
int kit_add(step_t *st, int sound)
{
    if (sound < 1 || sound > NDRUM || kit_has(st, sound))
        return 0;
    kit_set(st, kit_mask(st) | 1u << (sound - 1));
    return 1;
}
int kit_first(const step_t *st)
{
    uint32_t m = kit_mask(st);
    return m ? __builtin_ctz(m) + 1 : 0;
}

