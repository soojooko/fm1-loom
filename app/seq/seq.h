/* SPDX-License-Identifier: MPL-2.0 */
/* LOOM-8 sequencer: runs in the audio interrupt, sample accurate (X0X's shape):
 *
 *     while (n) {
 *         k = seq_until_event(&seq, n);        // samples until the next due event (>= 1)
 *         render k samples;
 *         seq_advance(&seq, k, &sink);         // moves time, fires what is due
 *         n -= k;
 *     }
 *
 * Eight sequenced tracks, each on its own pattern, with its own step counter, length and
 * scale. The song (pattern.h song_t) places patterns on T1-T8 in bars of 16 sixteenths; while it is empty each
 * track plays its chosen pattern, and a pattern picked comes in at the next bar line. Time is counted in ticks
 * (PPS a sixteenth) at the tempo, swung and grooved per track.
 *
 * The step's condition decides whether it fires. Parameter locks: before a step fires, each lane of the pattern sets its
 * value (ramped toward the next lock when the pattern's shape says so) through the sink.
 *
 * Players: the keys reach the engine through seq_key(): arp (clocked here), maestro (the recorded
 * chord, transposed, rolled), hold.
 *
 * Clock: internal (BPM) or MIDI clock in (24 ppqn, seq_ext_clock); clock and transport out through
 * the sink. SEQ_CLK_* (the project's byte: 0 and 1 were off and on): internal neither follows nor sends, send sends
 * and ignores a clock in, receive follows one (its own tempo when none comes) and sends none. Everything the main loop changes is a flag or a byte, picked up at the next block. */
#pragma once
#include <stdint.h>
#include "pattern.h"
#include "../dsp/synth.h"
#define NTP_ALL NTP                   /* aux tracks use the same parameter array as the instrument tracks */

#define SEQ_FS 44100u
enum { SEQ_CLK_INTERNAL, SEQ_CLK_SEND, SEQ_CLK_RECEIVE, SEQ_NCLK };

typedef struct {
    void (*note_on)(void *ctx, int trk, int note, int vel, int glide_ms, uint32_t tag);
    void (*note_off)(void *ctx, int trk, uint32_t tag);
    void (*drum)(void *ctx, int trk, int sound, int vel, int pitch_semi, int short_gate, int long_tail);
    void (*lock)(void *ctx, int trk, int param, int val);          /* LOCK_NONE = back to the knob */
    void (*bend)(void *ctx, int trk, int cents);                   /* the bend component, each chunk */
    void (*midi)(void *ctx, uint8_t status, uint8_t d1, uint8_t d2);
    void (*step)(void *ctx, int trk, int step);                    /* UI playheads */
    void (*metro)(void *ctx, int accent);                          /* a metronome click (accent: the bar) */
    void (*pan)(void *ctx, int trk, int pan);                      /* the arp's stereo: the track's pan offset
                                                                    * -64..63 for its next notes (0 = centre) */
    void (*drum_off)(void *ctx, int trk, int sound);               /* a drum's key / step ends (gated and loop play
                                                                    * modes stop; the engine's drumline_release) */
    void *ctx;
} seq_sink_t;

#define SEQ_PENDING 16                /* note-offs a track may have waiting */
typedef struct {
    uint32_t off_at;                  /* samples left, Q8 (counted down; due under SEQ_DUE: seq.c) */
    uint32_t tag;
    uint8_t used;
    uint8_t kind;                     /* OFF_NOTE: sink note_off; OFF_DRUM: sink drum_off (note = the sound + 1) */
    uint8_t note;                     /* the MIDI note echoed, 0 none */
} seq_off_t;
enum { OFF_NOTE, OFF_DRUM };

typedef struct {                      /* one track's runtime (interrupt only) */
    uint8_t pos;                      /* the step playing */
    uint8_t started;
    uint8_t grid_h, grid_len;         /* the scale (half-sixteenths a step) and length - 1 it last stepped with */
    uint32_t origin_h8;               /* when its step 1 began: half-sixteenths since start, Q8 (the phase) */
    uint16_t pass;                    /* passes of the pattern since start (conditions) */
    /* random (PL_RAND), interrupt only: the phrase seeds, re-rolled at a generator cycle's wrap, and the
     * pool lane's cache (pattern.h LANE_POOL) */
    uint16_t jump_to;                 /* the step to go to next (a bar jump, a re-sync), 0xFFFF none (a step to 255) */
    uint32_t st_seed_pit, st_seed_rh;
    uint16_t st_cycle, st_pool_epoch;
    uint8_t st_cyc, st_step, st_pool_lane;   /* the generator step, the step firing, cached lane */
    uint16_t start_at;                /* the first step after a start from a page (seq_start_at): step + 1, 0 none */
    uint32_t to_next;                 /* samples to the next step, Q8 */
    uint32_t step_q8;                 /* the current step's length (the groove) */
    uint32_t rng;
    seq_off_t off[SEQ_PENDING];
    uint16_t off_mask;                /* bit i: off[i].used (the scans skip a track with none) */
    uint8_t last_note[SN];            /* the notes sounding (step mode: one step at a time) */
    volatile uint8_t perc;            /* Play 2's GROUP (the UI's): 0 the engine's (a slice track drums, the rest
                                       * melodic), 1 drums, 2 melodic: seq_is_perc (the filter, the sends) */
    uint16_t skip_pos;                /* the step the skips are for, 0xFFFF none */
    volatile uint8_t bq_go, bq_f, bq_e;   /* a bar jump / loop queued for the next bar line: go to step bq_go (0xFF none), the loop bq_f .. bq_e (0 = all) */
    uint8_t nlast;                    /* notes in last_note[] */
    uint8_t last_step;                /* the step last_note[] came from */
    uint8_t last_vel, last_glide;     /* (the last step's) */
    uint8_t ext_ticks;                /* external clock: ticks into this step */
    uint8_t skip_note[SN];            /* notes live recording put on step skip_pos just before it plays (the key already sounded them):
                                       * that step does not sound them again */
    uint16_t skip_kit;                /* a kit's sounds (bit k: sound k + 1), the same */
    uint32_t age;                     /* samples since the step fired, Q8 (live record quantise) */
    int32_t off_q8;                   /* the current step's timing offset (groove, nudge), Q8 */
} seq_trk_t;

typedef struct {
    uint8_t gen, applied;             /* lane runtime: the value last applied (LOCK_NONE = none) */
    uint8_t from, to;                 /* the ramp across this step (shape) */
    uint8_t ramp;                     /* ramping toward `to` */
    uint8_t trk;                      /* whose value is applied: a cleared lane is released through them */
    uint16_t param;
    uint32_t age, len, hold;          /* samples into the gap, its length, the part held flat before the ramp */
} lane_rt_t;

typedef struct {                      /* a player (per track; the arp's clock runs here) */
    uint8_t held[16], nheld;          /* the keys down, in order */
    uint8_t latched;                  /* hold: notes stay */
    uint8_t arp_oct, arp_dir;
    uint32_t arp_i;                   /* the arp's position in its cycle (arp+: 0 = starting, else running) */
    uint32_t ax_pos;                  /* arp+ with the transport stopped: its sixteenth since it began (playing: the transport's) */
    uint8_t ax_out;                   /* arp+: a key outside the pool was pressed (the screen shows a toast and clears this) */
    uint8_t arp_note;                 /* sounding arp note, 0 none */
    uint8_t arp_vel;                  /* the last key's velocity: the arp's */
    uint8_t arp_side;                 /* stereo: the side of the next note */
    int8_t pan_sent;                  /* the pan last sent through the sink */
    uint32_t arp_to_next, arp_to_off; /* Q8 */
    uint8_t chord[SN * 2], nchord;    /* maestro: the recorded chord (up to 8 notes) */
    uint8_t maestro_root;             /* the key playing it, 0 none */
    uint8_t roll_i; uint32_t roll_to_next;
    uint8_t sounding[16], nsounding;  /* notes the player holds on the engine (for their offs) */
    uint32_t phys[4];                 /* the keys physically down (bit note) */
    uint8_t nphys;
    uint8_t roll[SN * 2], nroll;      /* maestro: the strum in its order */
    uint8_t roll_vel;
    uint8_t arp_wait;                 /* the first arp note waits for the grid */
    uint16_t drums_down;              /* a drum track: bit sound = its key is down (released through drum_off) */
    uint8_t type_seen, latch_seen;    /* TP_PLAYER and TP_P4 last seen: a change lets the old player's notes go */
    uint8_t quiet;                    /* the last key came in over MIDI: what the player plays from it is not sent */
    volatile uint8_t arp_chords;      /* the arp's KEYS (the UI's): 1 = each key gives it the strum's chord on that key
                                       * (chord_at: in the conductor's key and scale), not its one note (#50) */
    uint8_t sq[SN], nsq;              /* arp: the step's notes, held with the keys for the step's length */
    uint32_t sq_to_off;               /* Q8, NEVER none */
    uint8_t sroll[SN * 2], nsroll;    /* strum: a step's chord in its order, rolled */
    uint8_t sroll_i, sroll_vel;
    uint32_t sroll_to_next, sroll_left;   /* Q8: to the next note; to the chord's end (each note's off) */
    uint32_t sroll_tag;               /* TAG_STEP | the step's: a note's tag adds its index */
    uint32_t sent[4];                 /* the MIDI notes on out on the track's channel (bit note): their offs follow
                                       * them, MIDI OUT turned off meanwhile or not */
    uint8_t sent_ch;                  /* the channel they went out on (a channel changed: they end there first) */
} player_t;

typedef struct {
    patterns_t *P;                    /* the project's patterns, lanes, song */
    uint8_t (*par)[NTP_ALL];          /* each track's parameters (NALLTRK of them): TP_PLAYER.., mutes */
    volatile uint8_t playing;
    volatile uint8_t bar;             /* the song's bar playing */
    volatile uint8_t rest;            /* bit t: T1-T8 with no block at this bar, silent */
    volatile uint8_t block_on;        /* a block loop (SEQ's pattern editor): bars block_from .. block_to - 1 again and */
    volatile uint8_t block_from, block_to;   /* again, */
    volatile uint8_t block_sub;       /* (it is only some bars of the pattern: with no song, the bars count all the same) */
    volatile uint8_t block_ofs;       /* (a loop of bars inside a pattern: those bars of it come before block_from) */
    volatile uint8_t edit_trk;        /* this track playing its chosen pattern there (0xFF none) */
    volatile uint8_t rec_pend;        /* seq_rec_block: to the block at the next bar line, recording from there */
    volatile uint8_t req_bar, req_load;      /* a start's bar; a project loaded (seq_song_load) */
    uint8_t bar_left[NSEQT];          /* bars left of the track's block, this one counted (0: none): FILL, LAST */
    uint8_t six_in_bar;               /* the sixteenth of the bar being played, 0..15 */
    volatile uint8_t ppat[NSEQT];     /* each track's pattern (its block's, its chosen one, or cued) */
    volatile uint8_t ext, clock, send_notes;   /* clock: SEQ_CLK_* */
    volatile uint8_t metronome;       /* 0 off, 1 while recording, 2 on */
    volatile uint8_t rec;             /* live recording: the keys write steps */
    volatile uint8_t rec_wait;        /* seq_rec(2): the transport waits for the first key, which lands on step 1 */
    volatile uint8_t count_in;        /* bars of count-in left before rec */
    volatile uint8_t groove_type;     /* the project's groove GR_* (the UI / engine writes) */
    volatile int8_t groove_amt;       /* and its amount -99..99, every pattern's */
    float bpm, ext_bpm;
    /* runtime */
    seq_trk_t t[NSEQT];
    lane_rt_t lrt[NLANE];
    player_t player[NTRK];
    uint32_t bar_to_next;             /* Q8 */
    int32_t clk_to_next;              /* Q8; the MIDI clock's goes below 0 when it waits for a stretch to end */
    uint32_t ext_since;               /* samples since the last clock tick */
    uint32_t ext_t, ext_beat;         /* the clock in's tempo: samples over ext_n ticks, and this beat's (ext_bn ticks) */
    uint16_t ext_n;
    uint8_t ext_bn, ext_lock;         /* lock: 0 no clock, 1 its first beat, 2 a beat measured */
    volatile uint32_t ext_pending;
    volatile uint8_t req_start, req_stop, req_cont, req_from_start;
    volatile int16_t req_at;          /* seq_start_at: the step the start is from (0: step 1) */
    volatile uint8_t req_at_trk;      /* and the track whose step it is (its scale: the others' steps at that time) */
    uint32_t rng;
    uint32_t step_tick;               /* sixteenths since start (the metronome, the arp grid) */
    uint8_t metro_beat;
    /* added runtime */
    volatile uint8_t crop_dirty;      /* a queued loop was applied to a pattern: the main loop marks the project unsaved */
    volatile uint8_t pcue[NSEQT];     /* a pattern cued per track, 0xFF none */
    volatile uint32_t kq[32];         /* the keys from the main loop, played in the interrupt */
    volatile uint8_t kq_w, kq_r;
    uint8_t heard[32];                /* (interrupt) a key of the FM-1's: the note its press played, through the
                                       * conductor (by note % 32: its 27 keys differ), which its release ends; the
                                       * Slices page selects by it */
    uint8_t quiet;                    /* (interrupt) a key from MIDI in, or its player, is playing: no MIDI notes on */
    uint32_t six_to_next;             /* samples to the next sixteenth, Q8 */
    uint32_t bar_six;                 /* sixteenths since the bar count started */
    uint32_t bar_len;                 /* the bar in sixteenths (track 1's span, at least 16) */
    uint8_t bar16;                    /* the sixteenth of the bar, 0..15 */
    uint8_t countin_six;
    uint8_t bar_fresh;                /* the bar count just restarted: the next sixteenth is not a bar's end */
    uint8_t ext_six;                  /* external clock: ticks into the sixteenth */
    uint8_t rec_note[8], rec_trk[8], rec_step[8];   /* live record: keys down and the steps they took */
    volatile uint8_t rec_replace;     /* live record replaces: the steps the playhead passes on rec_target are
                                       * cleared, unless written in this pass (the UI's MODE) */
    volatile uint8_t rec_target;      /* the track the keys record into (the UI's) */
    volatile uint8_t rec_extend;      /* live record extends (the UI's MODE): rec_target's pattern, at its end, grows a bar
                                       * instead of going round (up to 64 steps); when the take ends it is cut back to
                                       * its last bar with notes, never below the length it had (seq_rec) */
    uint8_t ext_len0, ext_trk, ext_pat;   /* the pattern grown: its length before (0: none grown), its track, pattern */
    volatile uint8_t rec_auto;        /* the UI's MODE auto: a take that starts on an empty pattern extends it (ext_ok,
                                       * set when the take starts); on one with notes, it overdubs */
    uint8_t ext_ok, ext_noted;        /* (ext_noted: a note recorded into rec_target in this take: only then does a
                                       * pattern grow, it loops at its length till you play) */
    uint32_t rec_written[NSEQT][8];   /* this take's steps written since the playhead last passed them, a bit a step
                                       * (replace leaves them a pass; a new take starts with none) */
    uint32_t rec_age[8];
    /* the look-ahead (engine.c): the sequencer run a block ahead of the sound, its calls queued and played at their
     * frames. ahead: how far ahead it is now (samples Q8, 0 when live); live_lead: the same while seq_keys_live plays
     * the keys, which happen at the sound's time: what they set counting from now counts from that much earlier */
    volatile uint32_t ahead;
    uint32_t live_lead;
    /* the MOD track (seq.c mod_*; pattern.h AUX_MOD): the MOD pattern playing (0xFF none), its step, the sixteenths
     * into it; its lanes (pool indexes) and their targets (trk << 9 | param), and bit i: lane i holds its target (own),
     * a knob took it until its next value (held); the knobs turned since (mod_hq: their targets, seq_mod_hand); a
     * restart due at the next sixteenth (a scene, a start); the pool's epoch the lanes were read at; the master's
     * values (proj.master: where a glide on one starts) */
    uint8_t mod_pat, mod_pos, mod_six, mod_n, mod_own, mod_held, mod_hn, mod_new;
    uint8_t mod_from;                 /* the bar the MOD pattern's block (or loop) began at */
    volatile uint8_t rec_mod;         /* the take is MOD's (the UI's): knobs into its lanes (ui.c), keys only
                                       * play, no pattern written */
    volatile uint8_t mod_edit;        /* (the UI) the MOD lanes' values, glide or the pattern edited: planned again now */
    uint8_t mod_lane[NMODL];
    uint16_t mod_tgt[NMODL], mod_hq[4], mod_epoch;
    const uint8_t *mst;
} seq_t;

void seq_init(seq_t *s, patterns_t *P, uint8_t (*par)[NTP_ALL]);
uint32_t seq_until_event(seq_t *s, uint32_t n);
void seq_advance(seq_t *s, uint32_t k, const seq_sink_t *o);
/* the look-ahead: the keys (and what they make due now: a player's first note) played at once through o, while the
 * sequencer is lead (samples Q8) ahead of the sound; seq_advance then finds none */
void seq_keys_live(seq_t *s, uint32_t lead, const seq_sink_t *o);

/* main loop / MIDI side (flag writes, picked up at the next block) */
void seq_start(seq_t *s, int from_start);
void seq_start_at(seq_t *s, int trk, int step);   /* from the top, but from track trk's step (0..): every track from
                                                  * the step it would be on then, in its loop */
void seq_stop(seq_t *s);
void seq_continue(seq_t *s);
void seq_ext_clock(seq_t *s);                  /* one 24-ppqn tick */
void seq_start_song(seq_t *s, int bar);        /* the song from that bar (the looped stretch: inside it) */
/* the block loop: trk's block at bar (none there: its pattern's bars from bar; from a step, a block shorter than the
 * pattern is stretched to it) again and again, trk playing its chosen
 * pattern, from its step `step` (below 0: from bar `bar` itself, a bar of the block); the others what the song has there */
void seq_start_block(seq_t *s, int trk, int bar, int step);
/* the pattern editor's loop: bars a .. b - 1 of the pattern at the block (or, none there, from that bar), again and again */
void seq_start_loop(seq_t *s, int trk, int bar, int a, int b);
/* playing: trk's block at bar looped from here on, and recorded: at once if it is the one sounding, else the transport
 * goes to it at the next bar line and recording starts there (no restart). seq_loop_off: the song on from where it is */
void seq_rec_block(seq_t *s, int trk, int bar);
void seq_loop_off(seq_t *s);
void seq_song_load(seq_t *s);                  /* a project loaded: its chosen patterns */
void seq_bar_go(seq_t *s, int trk, int go, int from, int to);   /* jump to step GO and play the loop FROM .. TO (to 0 = all), at the next bar line (at once while stopped) */
void seq_cue_pattern(seq_t *s, int trk, int pat);   /* one track's pattern at its wrap */
float seq_tempo(const seq_t *s);
uint32_t seq_step_q8(const seq_t *s, int trk);     /* a step of track trk in samples Q8 (its scale, no groove) */
int seq_bar_step(const seq_t *s);                   /* 0..15: the sixteenth of the bar (UI, metronome) */

/* the keys (main loop): through the track's player, to the engine; tag = the key */
void seq_key(seq_t *s, int trk, int note, int on, int vel);
/* a key that came in over MIDI: played and recorded as seq_key's, but nothing of it goes back out (its notes, and
 * what a player makes of it: a DAW monitoring the FM-1 would loop) */
void seq_key_midi(seq_t *s, int trk, int note, int on, int vel);
void seq_key_all_off(seq_t *s, int trk);
/* the keys held on trk let go as if lifted (a track left, a USB keyboard gone): a held arp plays on */
void seq_keys_let_go(seq_t *s, int trk);
/* ALL NOTES OFF's last word: an off for every MIDI note still on out there (after the tracks' seq_key_all_off) */
void seq_midi_notes_off(seq_t *s);
void seq_maestro_record(seq_t *s, int trk, const uint8_t *notes, int n);   /* the maestro's chord (up to 8) */
int seq_is_perc(const seq_t *s, int trk);           /* a kit, or a synth track in the drums group (seq_trk_t perc) */
/* the MOD track. A lane plays from its first value: at a step with a value a step lane sets it, a glide lane sets it
 * and ramps to the lane's next value (in this pass) over the steps between; past the last value it holds; before the
 * first a glide lane ramps there from the value its target has now (a step lane waits). While a lane holds its
 * target, the pattern's own locks on it wait (they come back when it lets go). A knob turned by hand (the engine's
 * C_PARAM, C_MASTER: seq_mod_hand, in the interrupt) takes its target back until the lane's next value. A scene
 * with another MOD pattern starts it at step 1 (the same: it carries on); a lane letting go (none, "-", a mute, a
 * pattern without its target, the lane removed) gives its target back to the pattern's lock or the knob (it glides
 * there: the targets' slew); a lane of the next pattern on the same target carries on from its value. An edit
 * (mod_edit) plans the lanes again from where they are. A glide's value is sent once a block (never cutting it) */
void seq_mod_hand(seq_t *s, int trk, int param);   /* (the interrupt) a knob turned: trk MODT_MST for the master's */
int seq_mod_value(const seq_t *s, int trk, int param);   /* the value a MOD lane plays on a target now, -1 none */
/* live / step recording (main loop) */
/* on: 0 off; 1 the keys write steps (quantised) while playing (momentary: on while REC is held); 2 the same,
 * and if the transport is started afterwards it waits for the first key, which lands on step 1 (the OP-XY's
 * live recording); count_in (bars) stays as an option on top */
void seq_rec(seq_t *s, int on);
void seq_rec_knob(seq_t *s, int trk, int param, int val);   /* REC held + a knob: a lock on the step playing */
int seq_rec_pos(const seq_t *s, int trk);           /* the step live keys land on now */
int seq_step_rec(seq_t *s, int trk, int step, int note, int vel);   /* step record: the note into the step of the
                                                     * track's pattern (overdubs; the UI moves its cursor); 1 = written */
int seq_step_add_notes(seq_t *s, int trk, int step, const uint8_t *notes, int n, int vel);   /* a step held + keys:
                                                     * each note toggled on the step; returns the notes it holds after */
/* step helpers (main loop) */
void step_set_notes(step_t *st, const uint8_t *notes, int n, int vel);
void step_toggle_note(step_t *st, int note);
int step_empty(const step_t *st);
/* a random track's active slots: the steps holding a note or a trick; when none is set, every step plays */
static inline int step_slot_set(const patterns_t *P, const tpat_t *p, int s)
{
    const step_t *st = pat_st(P, p, s);
    return !step_empty(st) || st->cond;
}
static inline int step_slot_on(const patterns_t *P, const tpat_t *p, int s)
{
    int from, to, any = 0;
    pat_loop(p, &from, &to);
    for (int i = from; i < to && !any; i++)
        any = step_slot_set(P, p, i);
    return !any || step_slot_set(P, p, s);
}
