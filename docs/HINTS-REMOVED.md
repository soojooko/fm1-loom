# The footer hints that were removed

Until the `ui-bottom-knobs` branch, the bottom 32 px of the screen showed two rows of hints about what the buttons
do right now. They came from two functions in `app/pages.c`, `enc_line` (what the encoders SELECT / ALGO / PRESET
turn: the upper row) and `page_footer` (what the keys and buttons do: the lower row). The code is still in git
history (the commit before the removal); this is the text, for a cheat sheet. `|` separates the parts of a row; a
part starts with the control's name (WHITE and BLACK are the white and black keys, KEYS all of them).

**Controls changed on 2026-12-07 (branch `controls-select-algo`):** the page buttons now go to their next page when pressed on one of their pages, SELECT steps the tracks, and ALGO changes the engine on the Engine page (and a list row's value in a list). Below, `SELECT page` means "press the button again", `ALGO track` means `SELECT track`, and the "EDIT held: ALGO change engine" line is gone. The texts the screen reader speaks in the code were updated to match.

Which row a part sat in was chosen by width, so the split below is by source, not by exact position on the screen.

## Encoder row (`enc_line`): what the three encoders turn

Not shown while a question was asked, a list was open or a help card was up.

| When | Text |
| --- | --- |
| HOME held | `SELECT tempo`, `PRESET scene`, and `KNOB 1 fine tempo` (on Arrange) or `KNOBS reset` (other pages) |
| EDIT held (a track's sound pages) | `SELECT page`, `ALGO change engine` (just `ALGO change engine` where the group has one page) |
| Arrange | nothing here (its ALGO hint was in the lower row) |
| any page with several pages in its group | `SELECT page`; on Character `SELECT insert 2`, Insert `SELECT sends`, Sends `SELECT throws`, Env `SELECT filter`, LFO `SELECT more knobs` |
| every page but Song, Throws, the master pages and Slices | `ALGO track` |
| MOD page | `ALGO lane, track` (or `ALGO next lane or track` if SELECT was not named) |
| `PRESET x` | Arrange `scene`; Song `slot`; Steps on a drum track `sound`; Steps on another sequenced track `pattern`; Engine, Play, Env on a kit `key`; Engine on an effect track `effect`; Slices `slice`; Mix `track` |

## Page row (`page_footer`): what the buttons and keys do

Checked in this order; the first that applies is shown.

### States that overrode the page's own hint
| State | Text |
| --- | --- |
| a question asked (the header holds the question) | `SEL yes` / `HOME no`; after answering, the message |
| REC held (recording settings) | `KNOBS set up recording`, `KEYS record`, `PLAY keep recording` (playing) or `PLAY record` (stopped) |
| REC held while playing on a sound page | `KNOBS record motion`, `KEYS notes`, `PLAY keep recording` |
| a help card open (hold a button) | `let go to close the help` |
| a list open | `SEL confirm` / `HOME back` for an action; `ALGO set`, `SEL confirm`, `HOME back` for a choice; `ALGO change`, `SEL back` for a setting or a knob; `HOME back` on a note; `SEL connect` / `HOME back` on a Bluetooth device; `SEL choose lane` / `HOME back` on a MOD lane |
| just after a change | `HOME+REC undo` (a short tip) |
| Steps, no button held, nothing pressed | `WHITE steps`, `PLAY play`, `hold a button for help` |
| HOME held | `REC undo`, `PLAY redo`, and `KNOB 1 fine tempo` (Arrange) or `KNOBS reset` |
| EDIT held on a sound page | `KEYS play` |

### The page's own hint
| Page | Text |
| --- | --- |
| Arrange | `WHITE cue scene, tap twice to jump` (or `WHITE cue scene at pattern end` with SCENES AT END), `BLACK mute`, `ALGO track`, `OCT 1-16` or `OCT 17-32`; a kit's black key held: `WHITE mute a sound`, `let go when done` / `let go to mute the kit` |
| Song | `WHITE add scene`, `PLAY song`, `OCT 1-16, 17-32` |
| Steps (weave track) | `BLACK 1-10 choose tracks`, `WHITE set end`; or `WHITE tap to add, again to clear` |
| Steps (a track that has no steps) | `ALGO choose another track` |
| Steps, lock page | `KNOBS lock`, `SELECT page`, `SEL hold and turn to clear` |
| Steps, trick page | `KNOB 1 3 trick`, `KNOB 2 4 value` |
| Steps, chord mode | `KEYS choose notes` or `KEYS choose chord`, `SEQ exit` |
| Steps, length key held | `let go to set length`, `KNOBS both steps` |
| Steps, steps held (kit) | `BLACK add sound`, `ARP tricks`, `EDIT ENV FX LFO lock` |
| Steps, several steps held | `WHITE add steps`, `ARP tricks`, `EDIT ENV FX LFO lock`, `SEQ notes` |
| Steps, one step held | `WHITE set length`, `ARP tricks`, `EDIT ENV FX LFO lock`, `SEQ notes` |
| Steps, step record armed | `KEYS write`, `OCT move`, `REC+OCT clear`, `REC done` |
| Steps, recording | `KEYS record`, `REC stop` |
| Steps, SEQ held | `KEYS choose sound`, or `KEYS choose notes` and `OCT shift octave` |
| Steps, a pattern over 16 steps | kit: `WHITE steps`, `BLACK sound`, `OCT bars`, `SEQ hold to choose sound`; other: `WHITE steps`, `OCT bars`, `SEQ hold to choose notes` |
| Steps, otherwise | kit: `WHITE steps`, `BLACK sound`, `SEQ hold to choose sound`; other: `WHITE steps`, `SEQ hold to choose notes` |
| Mix | `BLACK mute`, `SEL+BLACK wet only`, `hold to solo`; a kit's key held: `WHITE mute a sound`, `let go when done` |
| MOD | learning: `turn any knob to learn it`, `SEL lanes`; no pattern: `KNOB 1 choose a MOD pattern`; no lane: `SEL add a lane`, `SEL then turn a knob to learn`; a step held: `KNOB 4 set step value`, `SEL clear it`; otherwise `WHITE add a value`, `hold to set it`, `PRESET shape`, `OCT bar` |
| Throws | `KEYS hold to throw`, `REC hold to record` |
| Weave | `BLACK choose track to weave in`, `WHITE choose its pattern` |
| Master 3 | `SEL set pump and level`, `KEYS play` |
| Shared LFO | `BLACK choose tracks`, `WHITE kit sound, 12 for all` |
| Setup | `SEL Bluetooth`, `KEYS play` |
| Master, master filter, Status, Sends | `KEYS play` |
| Character, Insert, FX 1, FX 2, Master 2 | `PRESET effect`, then `SEL` followed by the effect's own extra knob names (up to four, e.g. `SEL a, b, c`), or `SEL filter` on a send effect with none; then `KEYS play` when fewer than three extras |
| Slices | `hold a key, OCT+ splits, OCT- merges` |
| Conductor (brain track) | Play: `BLACK route track`; Sub: `BLACK choose source`; others `KEYS chord` |
| Punch track | `KEYS play throws`, `REC record` |
| Weave track | `WHITE 1-10 weave a track`, `REC record` |
| another non-sound track | `KEYS play` + the track's name |
| Players: strum | `KEY strum the chord`, `KEYS together set chord` |
| Players: arp | `KEYS hold notes to arpeggiate` |
| Players: random | `hold a step + SEQ for the pool`, `WHITE steps on or off` |
| Kit, Filter | `PRESET type`, `BLACK choose sound` |
| Kit, Env 2 or kit filter | `PRESET turn on or off`, `KEYS play` (kit filter) or `KEYS play` |
| Kit, other pages | `BLACK choose sound`, `KEYS play` (or `BLACK choose sound`, `WHITE set its steps`; a step held: `KNOBS set locks`, `SEL hold and turn to clear`) |
| Engine | `PRESET next sound`, `SEL engine` |
| Filter (not acid) | `PRESET filter type`, `KEYS play` |
| Env, LFO and every other sound page | `KEYS play`, `REC hold to record` |

## What the strip also did, beyond hints

- It was where a **yes / no question** showed its answer keys (`SEL yes`, `HOME no`); the question itself is in the header.
- It showed the **undo tip** (`HOME+REC undo`) after a change, and the **help card's** "let go to close".
- In a **list** it said what SEL, ALGO and HOME do on the row.

## The piano roll (SEQ on T1-T8, added 2026-12-07)

Not shown on the screen; the screen reader says them, and they are for the cheat sheet.

| When | Hints |
| --- | --- |
| Piano roll, nothing held | `SELECT row`, `ALGO playhead`, `KEYS write notes`, `SEQ hold to just play` |
| A note's key held | `ALGO set length`, `let go when done` |
| SEQ held | `ALGO move a bar`, `KEYS play`, `OCT shift octave` |
| Step record | `KEYS write`, `ALGO move`, `REC+OCT clear`, `REC done` |
| Recording | `KEYS record`, `REC stop` |

The help card that came up on holding SEQ on the piano roll was removed on 2026-12-07 (SEQ is held to shift there). It
was headed **Notes** and said:

> A key writes its note at the playhead, or takes it away. Hold the key and turn ALGORITHM for its length. Hold SEQ to play.
