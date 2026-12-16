# CLAUDE.md

Notes for Claude about this project and its owner. Read this first in every session.

## Where things stand (2026-12-16, 0.67 flashed and committed; 0.60 to 0.67 pushed; read this first, it overrides older notes below)

- **Version 0.67 was flashed; the user: "looks good. im happy with it"; committed and pushed (the user asked, 2026-12-16)** (identity FM-1_10006700, build id from `app/build/loom-0.67.fwsc`; installer `app/build/site`, way back `app/build/site-0.66`, then `-0.65` .. `-0.60`). The user asked for it **to try on the device before deciding** on the proposals (decided: all kept) ("I would like to see your proposals on the device before I decided. Go ahead and build 0.67"), so some of these may be changed or backed out after they look. The aim (the user, 2026-12-16): **remove the tiny 12 px font wherever possible.** Mock-ups were reviewed first (`app/build/mock_p2/`: `pages_mock3.c`, `apply_pics.py`, shots `m_a.png`, `m_b.png`, `rails.png`, `ops_modes.png`); the user's answers: kit slot name on the title's right yes, 4-letter kit rail names yes ("row height will be a problem"), message rewording yes, "enlarging the piano roll labels will give us problems height wise".
  - **BELLOWS (organ)** (`pic_organ`): six horizontal drawbars with the footage at 15 px on the left, the rotor on the right with a 15 px "rotor"; it has no text rows, so it uses the whole height (`MAIN_H - 4 - py`).
  - **Kit pads** (`pic_drumline`): 11 pads in rows of 4, 4 and 3, the model's name at 15 px, **no pad numbers, no foot row**; the title's right shows the selected slot's name (kick, snare, hat, open ...) instead of the track's sound name. The large-type `PAD4` and its branch are gone.
  - **MIDI engine** (`pic_midi`): eight equal columns, the CC under each at 15 px, **the DIN port graphic gone** (it only lit when a note went out: that indicator is gone, `eng_midi_hit` is still kept and hashed in `draw_engine`). EDIT page 1 ("ENGINE") lights the left four, page 2 ("ENGINE 2") the right four (the user did not know the second page existed). **Operators** (`draw_rayon_ops`): boxes 56 x 17, ratio at 15 px (the numbers are each operator's pitch ratio to the key: "1", "1:1+5c", "5.19:1").
  - **Roll rail** (`dk_short`, `draw_roll`, `mm_strip`): the Cs ("C4", "C5") at 15 px (cramped at the top and bottom rows); the kit's sound names **in capitals**, KICK SNR HAT OPN CLP LTM HTM CGA SHK STR FM (lowercase 4-letter names collided: the tails of p and g touched the next row, and the layout audit flagged four overlaps and failed 270 tests; capitals have no tails); the MOD strip's rail two 15 px lines (VEL / 1/1, or the key's name). **The "MOD" label under the grid (the marks row, 11 px high) is gone**; the marks stay.
  - **Also:** the song's ruler numbers and "No blocks yet", Mix's "W", tulle's scan arrow and its ten grain arrows, "reinstall LOOM-8" and the sample-page text for an empty sample, all 15 px; the random pool line's 12 px fallback removed (the user was right: every 11-note pool fits 15 px, I had said they did not; the 12-note pool shows "all notes").
  - **Header messages reworded** (`say / say_no`, `app/ui.c`; ten pairs were too wide at 15 px): "EIGHT LANES / the limit", "LANES FULL / 96 at most", "PASTED, LOCKS FULL / some left out" (and COPIED), "LOOKING / for headphones", "THREE PROJECTS / white keys 1-3", "PAST THE SONG / blocks left out", "NO BAR HERE / past the end", "NO EMPTY PATTERN / clear one". Found by scanning every `say / say_no` call against the real font widths (`PIL` with `base/assets/fonts`); no test checks these texts. SEL lists: swept every page and engine, none needs 12 px.
  - **Still 12 px (`FONT_XS` / `LFONT_XS`) on purpose or as a last resort:** the header message's second part, a SEL list value and a knob value when nothing else fits (nothing found), and the dead code (large type, the old Steps grid / chord / pool pages via `grid 1`, the debug page).
  - **Tests:** 174 ok, update-path tests ok; none changed. Manual shots redone (11): `beat`, `beat-playing`, `card`, `drum-engine`, `drum-key`, `engine-bellows`, `roll`, `song`, `song-seq`, `steps-mod`, `steps-vel`. Image 563,264 B (about 34,700 free); RAM free 22,792 B (1,656 kept). **Next version: 0.68** (copy `app/build/site` to `app/build/site-0.67` first).
  - **Asked and answered (2026-12-16):** the 12 px face (`LFONT_XS`, about 7 KB with its tables) is constant data in the **image (flash), not RAM**, so stripping it would not free any RAM, only about 7 KB of image. To do it: point `FONT_XS` / `LFONT_XS` at `LFONT_S` (`app/gfx_loom.c`) and drop XS from `tools/gen_font.py`; the last-resort fallbacks would then be cut to fit instead of shrunk. **RAM is not a problem: 22,792 B free, 1,656 kept (about 21 KB spare); image 34,684 B free.**

- **Version 0.66 was flashed; the user: "looks good"; not committed** (identity FM-1_10006600, build id BBDC46C9; installer `app/build/site`, way back `app/build/site-0.65`, then `-0.64` .. `-0.60`). One change, asked by the user (2026-12-16, "Go ahead and shorten them, show me first", then "Package 0.66"): **a knob value too wide for the 15 px face is shortened on the screen only, instead of dropping to 12 px** (`knob_vshort`, `VSHORT`, `vfits`, before `knobs_paint` in `app/pages.c`). The page's text rows, the SEL lists and the manual keep the full names (the user asked, checked: "only the knob values").
  - **Rule:** only when the value does not fit 50 px (`KN_V`) at 15 px bold. The first form that fits wins: a unit shortened (12.5 kHz > 12.5k, 1011 ms > 1.01 s, 10.00 Hz > 10.0 Hz, 1:1+10c > +10c, 909 kick > 9 kick, 1/8D capped > 1/8D cap, then 1/8D), each also with its letters 1 px closer (`loom_track`); then the value itself with its letters closer (kept: shimmer, half-dim, first note, one-shot, low pulse, harmonic, saw sine); then the table: PSX room / half echo / space echo / chaos echo / one echo > room / half / space / chaos / one, PSX studio S/M/L > studio S/M/L, tambourine > tamb, ping-pong > ping, saw down > saw dn, low square > lo square. "PSX hall" fits and is as it was. None fits: the old 12 px.
  - **Measured first** (2026-12-16, at the user's request): a simulator sweep of every knob through all its values on 83 setups (every engine, filter / LFO / player type, every insert effect, 30 kit models, the GLO pages also GLO held, SEQ pages also SEQ and REC held; scripts `app/build/mock_p2/gen_kv.py`, `kv/`, `run_kv2.sh`, with a temporary printf in `knobs_paint`, since removed) found 321 distinct values at 12 px: about 250 frequencies from 10 kHz, release 1011 to 1500 ms, rate 10.00 Hz, rayon's ratio, the reverb types (TYPE is reverb's extra knob: it shows only with GLO held on GLO's FX1 / FX2 / Master FX tabs, **not** on a track's FX page; the user was confused by this), kit MODEL, delay TIME "capped", and a few words. After the change none is left at 12 px (the first version's full sweep; the final ordering re-checked on the GLO and effect scripts). Not covered: a user sample's or kit's long name.
  - **The 12 px uses still left** (the audit of 2026-12-16): the roll's rail (rows 11-13 px: the limit), the song's ruler numbers and "No blocks yet", engine-picture labels (organ footage and "rotor", kit pad names / numbers, MIDI CC numbers, FM operator numbers, tulle's arrows), sample / wavetable error texts, Mix's "W", header messages and list values when too wide, the random pool line with 11 notes; the rest is dead code.
  - 174 tests ok, update-path tests (`ota_test`, `ldr_test`) ok on the package. No test changed. Image 563,768 B (34,180 free); RAM free 22,792 B (1,656 kept). Source states kept in `app/build/mock_p2/` (`pages_065.c` is 0.65, `pages_066c.c` 0.66). **Next version: 0.67** (copy `app/build/site` to `app/build/site-0.66` first).

- **Version 0.65 was flashed; the user: "working well"; not committed** (identity FM-1_10006500; installer `app/build/site`, way back `app/build/site-0.64`, then `-0.63` .. `-0.60`). One change, asked by the user (2026-12-16, after an audit of the 12 px face and mock-ups in `app/build/mock_p2/`, "looking good", "go ahead and build it"): **the ARP, GLO LFO, Master, Master filter and Setup pages' small text at 15 px** (`app/pages.c`):
  - **ARP pages** (Players, Players 2, Hold): band 3 (148 px, `ink_follow`), the `pg_head` layout: the player's name a large title, the keys the picture (`PG_Y + 4`, `PG_H - 14` tall), row 1 what it does (shortened to fit 216 px: "held notes play in turn", "each key adds its chord", "one key strums, more set the chord", "SEL + a key: add or remove", "each note holds until the next", "keys play normally"), row 2 the held notes / chord / pool in `K_TEXT`. A kit track: "NO PLAYER" / "kit keys play their sounds" (the stale "press ARP to reach WEAVE" is gone). `title_sub` and `F_CAP` removed (no other user).
  - **GLO LFO**: band 3 too; the title is the shape (TRIANGLE, OFF), the wave in the picture with the T1-T8 route boxes under it (18 px high, 15 px text), row 1 "moves cutoff", row 2 "on kits: all sounds"; off: "the shared LFO is off" / "turn KNOB 1 to pick a shape".
  - **Master EQ / Master out**: the bar labels ("drive", "64 keeps a band flat", drums / melodic / comp / pump) at 15 px, band 4 as before. **Master filter**: each curve has a left column with its name and its value ("drums" / "LP 5.8 kHz") at 15 px, the curve drawn in the rest (78 px in).
  - **Setup**: 15 px for the rows' second line, the OPEN / SAVE / NEW buttons (now 42 wide, 44 apart from x 104) and the questions. **The three questions are only their bold title** ("LOSE UNSAVED CHANGES?", "REPLACE PROJECT n?", "WIPE PROJECT n?") with "SEL yes" and "HOME no" under it at the left (the sub-texts "in the open project" etc. gone, the user's call).
  - **From the audit, not done (the user has not asked):** the other 12 px uses: knob values that fall to 12 px when wider than 50 px (a shorter-words job, not measured which), the roll's rail (rows are 11 px high: 12 px is the limit), the song's ruler numbers and "No blocks yet", engine-picture labels (organ footage and "rotor", kit pad names, MIDI CC numbers, FM operator numbers, tulle's arrows), the sample / wavetable error texts, Mix's "W". About a third of the 84 `FONT_XS` uses are dead code (large type is compiled out; the old Steps grid, chord and pool pages are reachable only through `grid 1`).
  - **Random's pool line** (`draw_players`): all twelve notes shows "all notes" (same as none picked; the twelve did not fit 216 px and `scenario-poolpick` caught it); eleven notes still fall to 12 px (`FONT_XS`) to fit.
  - **No test changed.** 174 tests ok, update-path tests (`ota_test`, `ldr_test`) ok on the package. Build id F1B15B84. Manual shots redone: `screen-players`, `screen-master`, `screen-master-filter`, `screen-master-out`, `screen-setup`. Image 562,748 B (35,200 free); RAM free 22,792 B (1,656 kept). Mock-up files: `app/build/mock_p2/` (`pages_064.c` is the 0.64 source, `pages_mock2.c` the mock-up before `title_sub` came out, `shotsA/B/C.xy`, `run.sh`). **Next version: 0.66** (copy `app/build/site` to `app/build/site-0.65` first).

- **Version 0.64 was flashed; the user: "it works, much better"; not committed** (identity FM-1_10006400; installer `app/build/site`, way back `app/build/site-0.63`, then `-0.62`, `-0.61`, `-0.60`). One change, asked by the user (2026-12-16, "Yes, scale them"): **the engine pictures that were small by design now fill the 216 x `PG_H` area** (`app/pages.c`):
  - rayon: the ring and the modulator's dots together reach half the picture's height less 3 (`r1 + r2 <= rm`; ring 60 to 100 % of what is left after the dots; dots 12 to 32 % of `rm`). A low BRIGHT is still a small ring (it is the parameter).
  - knit: the waves' height `h * 0.3` (was `h / 6`); the fan up and down still fits (`fan` is what is left of half the height).
  - cane: string swing `h * 0.42`, nut and bridge `h * 3 / 10`; the tube `h * 3 / 10` (flute) and `h * 46 / 100` (reed), its holes bigger, the mouthpiece and breath scaled with it; the bell 1.4 wider and taller, its base line and rings wider; the drum head 92 x 16 (was 60 x 12).
  - lace: the bar and marimba 196 long (was 150) and `h * 0.2` thick, the block 110 x `h * 0.4`; the string 200 long, its pegs 24 high and a bigger swing; the plate 200 x `h - 18` (52 x 18 sand points); the bowl 62 wide and taller; the gong's frame 168 wide, its gong `32 * k8`. The bell and the glass were already as tall as the area and are as they were.
  - **Not done:** the 12 px text inside pictures (kit pad names, MIDI CC numbers, ops boxes); sample / slice / tulle waveforms keep 200 px; ARP pages, GLO's LFO, Master filter untouched; the cane and lace pictures shake only while the track sounds, so their biggest swing was not looked at in a shot (the code keeps it inside the area: string `h * 0.42` of half `h / 2`).
  - No test changed. Manual shots redone: `engine-rayon`, `engine-knit`, `engine-cane`. Image 563,240 B (34,708 free); RAM free 22,792 B (1,656 kept). Mock-up scripts: `app/build/mock_pages/mk_sc.py`, `run_sc.sh` (`sh run_sc.sh NAME` in WSL; `pagemem` does not reset the page after an engine's first shot, so each engine is set once and its params changed). **Next version: 0.65** (copy `app/build/site` to `app/build/site-0.64` first).

- **Version 0.63 is packaged, not flashed or committed** (superseded by 0.64; identity FM-1_10006300; its installer is `app/build/site-0.63`, way back `app/build/site-0.62`, then `-0.61`, `-0.60`). One change, asked by the user (2026-12-15, after mock-ups in `app/build/mock_pages/`, "happy with your suggestions", "go for it"): **the EDIT, ENV and LFO pages follow the effect pages' pattern**: a large title (FONT_M, capitals), the picture across the band (`PG_Y` 31, 216 wide, `PG_H` = `MAIN_H - 73` tall; these pages use band 3, 148 high), two rows of 15 px text at the foot (`pg_head(title, l1, l2)`, rows at `MAIN_H - 36` / `- 19`). The user's one change: **Levels (knit's Sub page) has no title** (the header says it), its picture from y 4.
  - **Titles and rows (Claude's choices, told with the mock-ups):** ENV: "AMP ENVELOPE", "FILTER ENVELOPE", "MOD ENV 1/2" (row 1 "to cutoff", row 2 "+50 %, loop", or "press SEL to choose a target"), "303 ENVELOPE", the filter's type ("LP24", "303"), "KICK ENVELOPE", "KIT ENVELOPE", a kit's filters "OFF" with two rows when none. LFO: the TYPE ("OFF / WAVE / WOBBLE / DRIFT / PUMP"; row 1 the target, or a description). EDIT: the engine's name (the sound's name beside it), row 1 what the picture used to say inside ("osc 1", "kick, root C4", "channel 2", the chord, struck / blown / bowed), sample / slice / tulle also row 2 (`pg_a / pg_b`: their pictures write their lines there instead of drawing them); Play = the voice mode with 16 pads; Play 2 = "VOLUME" or MIDI's "OCTAVE" boxes; knit's Mod = "OSC 2 MOD"; "FM DECAY", "OPERATORS", the grain's shape, acid's drive (OFF / SOFT / RAT), "KICK SENDS" (also FX's Sends page, which now uses band 3 too).
  - **Not done:** engine pictures small by design (rayon's ring, cane's line, lace's bar, knit's wave) do not fill the area; 12 px text still inside pictures (kit pad names, MIDI CC numbers, ops boxes); sample / slice / tulle waveforms keep their 200 px (their column cache); ARP pages, GLO's LFO and Master filter not touched.
  - **Tests changed:** `modview.xy` (the envelope dot's x: 12 + 216 wide, five expectations), `slices_picture.py` (`band`: the wave at screen y 55, 75 tall). Manual shots redone: 21 (`engine*`, `envelope`, `filter`, `lfo`, `play`, `sends`, `drum-*`, `sample-engine`, `slice-engine`, `slices`, `custom-slices`; others in `docs/img` differ for older reasons: left).
  - **How:** `pg_head`, `PG_Y / PG_H / pg_a / pg_b` (after `F_CAP`, `app/pages.c`); `draw_engine`, `draw_play`, `draw_volume`, `draw_play2`, `draw_rayon_fall`, `draw_knit_x`, `draw_knit_mod`, `draw_rayon_ops`, `draw_tulle_grain`, `draw_acid_x`, `draw_sends`, `draw_env`, `draw_key_env`, `draw_key_filter`, `draw_filter`, `draw_lfo`; band 3 in `ink_follow`. The filter pictures' `ys` arrays are 217 wide. Image 563,032 B (34,916 free); RAM free 22,792 B (1,656 kept). **Next version: 0.64** (copy `app/build/site` to `app/build/site-0.63` first).

- **Version 0.62 is packaged, not flashed or committed** (identity FM-1_10006200; installer `app/build/site`, way back `app/build/site-0.61`, then `site-0.60`). It is 0.61 plus the picture scaled to its area (the user said yes to the offer, 2026-12-15): the characteristic curves' full swing now fills the picture to 3 px from its edge (`(hh/2 - 3) / 1.05`, clamp +-1.05; was `(hh/2 - 6) / 1.2`, about 70 %), and the reverb's rings scale with the picture's height (largest ring, size 100, fills it; 64 points a ring). Image 562,056 B (35,892 free); RAM free 22,888 B (1,656 kept); 175 tests ok; update-path tests ok on the package. **Next version: 0.63** (copy `app/build/site` to `app/build/site-0.62` first). The 0.61 paragraph below still describes the layout; its "Not done, offered" curves / rings item is now done.
- **0.61 (superseded by 0.62, never flashed):** one change, asked by the user (2026-12-15): **the effect pages' text at 15 px** (it was the 12 px XS face, hard to read). The user's design, from mock-ups (`app/build/mock_fxtext/`, patch `mock_fx2.patch`): the title on top, the **picture across the screen** (x 12..228, from y 31 to the text), **two rows of 15 px text under it** (what the effect does, or the reverb's type with a dot; then where it is: "on all of T1's keys"), full width so the longest description (177 px) fits. Chosen over a left column, and over a picture at the foot / top with the text in a right column (that cut 8 of 18 descriptions; they would need shortening). Also tried and not chosen: the picture 20 % narrower, centred.
  - **How:** `draw_slot` (`app/pages.c`): `x0 12, w 216, y0 31, hh MAIN_H - 73`, rows at `MAIN_H - 36` and `- 19`; INSERT 1 / 2 (`P_INSERT`, `P_CHARACTER`) now use band 3 (148 high, down to the tag) in `ink_follow`; GLO's FX1 / FX2 / SEND / MASTER FX stay on band 4 (120 high, so a shorter picture, about 47 px). The curve's `ys / ds` are `int16` in 16ths (217 wide, same stack as the old 101 floats). "memory full, so it's silent" now takes the first text row (was a third block). `wrap / wrap_do` gone (no other user). Manual shots redone: `screen-character`, `screen-fx1`, `screen-fx2-hall`.
  - **Not done, offered:** the curves use only about 70 % of the picture's height (margin 6 px and the 1.2 headroom in the drawing); the reverb's rings keep a fixed size, so they look small in the taller picture. Other 12 px text elsewhere (the user wants those replaced too: "many places"): the next step is a list of `FONT_XS` uses that sit in the free band above the knobs, page by page.
  - Image 562,036 of 597,948 B (35,912 B free); RAM free 22,888 B (1,656 kept). 174 tests ok, update-path tests ok on the package. **Next version: 0.62** (copy `app/build/site` to `app/build/site-0.61` first).

- **Version 0.60 was flashed; the user: "it works"** (identity FM-1_10006000; installer `app/build/site`, way back `app/build/site-0.59`). One change, asked by the user (2026-12-15): **CHANCE counts within a song block and starts again when a new block begins**, now also when the song loops round to a block at its start (`song_wrap`, `app/seq/seq.c`: a track whose block begins there gets pass 0; a loop of the block being edited, `block_on`, still counts on or a ratio would never be heard). A new block elsewhere already reset (`restart` -> `track_reset`). Host `expect pass T N`; test `chancepass.xy`; manual's CHANCE section updated. Image 562,076 of 597,948 B; RAM free 22,888 B (1,656 kept). 174 tests ok, update-path tests on the package too. **Next version: 0.61** (copy `app/build/site` to `app/build/site-0.60` first). Committed and pushed (the user asked, 2026-12-15).
- Also in 0.60 (the user asked, 2026-12-15): the manual's roll screenshot redone (`tools/manual_screens.xy` puts a 1/2 and a 1/3 on two notes for the roll shot and takes them off after; only `roll.png` and `list.png` were rewritten, `list.png` unchanged); the `pattern.h` comment on `COND_FILL / COND_LAST / COND_NFILL` corrected (they still work, now against the end of the track's song block; the UI cannot set them).

- **Version 0.59 was flashed; the user: "it works"** (identity FM-1_10005900; installer `app/build/site`, way back `app/build/site-0.58`). It brings CHANCE back on the piano roll's KNOB 2 (see "0.59" below). Image 562,056 of 597,948 B (35,892 B free); RAM free 22,888 B (1,656 kept). 173 tests ok, update-path tests on the package too. **Next version: 0.60** (copy `app/build/site` to `app/build/site-0.59` first). Committed and pushed (commit 9a93da7, the user asked, 2026-12-15).
- **0.58 was flashed** (identity FM-1_10005800; way back `app/build/site-0.57`; older ones kept down to `site-0.34`). The user: "all working nicely. awesome".
  - 0.58 fixed 0.57's open-project square not moving on OPEN: `proj_slot` was OR-ed into bits `0x5E700` already sets in `draw_setup`'s redraw hash. `expect openmark N` (host) reads the square off the screen (`setupproj.xy`). A test that only reads state cannot catch a redraw that never happens.
  - 0.58 also took the settings summary off GLO held on SETUP (the user: distracting; SEL has it all).
- **Waiting:** nothing asked for. The ARP work stays pinned (2026-12-13): do not start on the open items.
- **Git: 0.53 to 0.67 are committed on branch `glo-sections` (off `lanes-select`) and pushed to `origin`** (the user asked, 2026-12-14 to 16): one commit for 0.53 to 0.55 (GLO), one for 0.56 to 0.58 (the projects), one for 0.59 (CHANCE), one for 0.60, one for 0.61 to 0.67 (the 15 px text work; the notes for 0.61 to 0.66 say "not committed", they are now). Start new work from this branch. 0.52 is on `lanes-select`; 0.35 to 0.49 on `mod-row`, 0.50 and 0.51 on `mix-page`, all pushed. Nothing is merged into `main`. Further commits and pushes need the user's say-so.
- Sizes on 0.58: image 560,648 of 597,948 B (37,300 B free); RAM free 22,888 B of which 1,656 must stay. All tests pass (171 ok, 3 skipped: no node / emcc), update-path tests on the package too.
- **Read a whole test run's failures** (grep FAIL, no `head`): a cut-off list hid two failures while 0.50 was packaged. When replacing a span of a long doc by script, check `git diff --numstat` after (0.50's script took the manual's master / LFO / Setup text with it; restored in 0.51, so `site-0.50`'s manual lacks it). Do not rebuild the simulator while a full test run is going (it uses the same binary).
- `git status` run inside WSL shows `base` as changed (CRLF, the files are untouched): use Windows git (Git Bash).
- **Saved projects are format 42; only format 42 loads** (older loads as defaults, "OLD FORMAT"; the user chose start fresh). User sound presets and kits are unaffected. Nothing since 0.34 changed the format (0.45 uses the drum velocity lanes the format already had).
- **Open items (none asked for yet; do not start or guess which comes first):**
  - SEL lists not yet gone through: EDIT, ENV, FX, LFO, ARP, GLO's Mix and Setup. (HOME's list is gone with its page.)
  - KNOB 2 on the piano roll is free. NOTES can take more jobs.
  - The selection on the Lanes page was floated ("same rules later"), not asked for (the Song page has it since 0.48).
  - Still deciding whether to keep CONTROL X-Y (0.31).
  - **ARP knob moves record but do nothing on playback** (noted 2026-12-13 at the user's request, "for later"; not asked to fix). Live REC, SEQ + knob and MOD lanes all accept the numeric ones (random: all; arp: RANGE, GATE, HOLD), but recorded values only reach the synth (`s_lock` -> `synth_lock`, `app/engine.c`), while the players read the knob (`s->par` in `app/seq/seq.c`). Simulator: DENSITY locked 0 % on every step still played them all (arp / strum: from the code, not tested). RATE, PATTERN, STYLE, GLIDE, STEREO are named choices and cannot be recorded at all (`lockable` in `app/pages.c`). A fix: the players read the recorded values.
  - About fifteen of the manual's screenshots are older than the app.
- The accessibility pass is paused. Work in this folder itself, not a git worktree (the build tools in `base/.toolchain/` are git-ignored).
- When writing notes through a shell heredoc, never put backticks inside a quoted string: the shell runs them. For edits with many quotes, write a Python script to the scratchpad with the Write tool and run it (python3 is in WSL, not in Git Bash).

## 0.59: CHANCE on the piano roll's KNOB 2 (the user, 2026-12-15)

- **Found first:** the original LOOM-8 CHANCE was never stripped from the sequencer or the data (`step_t.cond`, `cond_plays` in `app/seq/seq.c`, kit hits' own `hit_t.cond` through LANE_HIT0 lanes, saved in projects). What went with the piano roll (0.6) was the way to set it: the held-step KNOB 3, now only reachable through the simulator's `grid 1`.
- **The user's design:** CHANCE on KNOB 2 ("NOTES does not fit: it does not act on the notes physically"); **ratios only** (A/B: plays on the A-th of every B passes), no percentages; a note with a ratio is drawn **hollow**; the notes that sit out the pass **fade while playing**; in a selection a ratio note is a **white outline** (still tinted inside) so selected and ratio both show. With a selection **a turn sets every note to the one turned to** (the user's choice over relative / fill-in).
- **Claude's choices (told to the user):** list off, 1/2, 2/2, 1/3 .. 8/8 (`cond_ab`'s 35, `COND_AB` + k); mixed notes show `<>`, first click right = 1/2, left = off; no note = "-" and "NO NOTE"; same target as FUNC (box with notes and cursor in it, else the note under the cursor); a synth step's chord shares one ratio, a kit's sounds each their own (`hit_put`, uses lanes: "NO LANE LEFT"); an old percent / FILL / LAST value shows as before ("50%") and the next turn goes into the ratios (FILL / LAST can no longer be set; their comments in `pattern.h` still say "scene change"); a CHANCE turn ends a LENGTH / ROTATE run; a run of turns is one undo (fresh stage after 1 s).
- **Checked in 0.60:** a new block resets the pass count (`track_reset`); the song looping round did not, now fixed (see "Where things stand"). The manual's roll screenshot is not redone.
- **How:** `chance_span / chance_get / chance_text / ch_ratio` (`app/pages.c`, after `hit_view`), `roll_look` (hollow, tint, fade; called from `draw_roll` for the notes and the box's white ones), the knob in `seq_knobs`; `chance_turn` and the K2 branch of `knob_do` (`app/ui.c`). Host: `expect chancetext TEXT`. Tests `chance.xy`, `chancekit.xy`. Mock-ups of four looks (dot, hollow, segments, digits) in `app/build/mock_chance/`. No format change.

## 0.57: SETUP is the projects (the user, 2026-12-15)

(0.58 took the GLO-held settings view off SETUP: see "Where things stand".)

- **The user's spec:** the main area loads / saves projects (the settings summary gone, or on GLO held): three rows, ALGO (their Y) picks the row, at its right end OPEN / SAVE / NEW picked with SELECT (X), HOME does it; each row what SEL showed (open one marked, BPM, song bars, none when empty); the four knobs gone; KNOB 3 STOP (all notes off), KNOB 4 BPM. From mock-ups (`app/build/mock_setup/`) they chose **B: all three actions shown**.
- **Claude's choices (told with the mock-ups or after; the questions on the first three were not answered):** asks before what loses work (OPEN with unsaved changes, SAVE over another, NEW on a used row), in the row itself, SEL yes / HOME no; NEW = `project_defaults` (plain sounds, **no random band**), saved at once and open; CLOCK and NOTES left off (they are in the hidden USB group: `docs/MENUS-REMOVED.md`); the project rows and TEMPO gone from SEL; an empty row's OPEN is greyed; BPM a whole BPM a click ("122", "98.5"); STOP leaves the transport running; the pick goes back to the open row, OPEN, on leaving the page; SAVE (the button) with no slot: project 1, asked.
- **How:** `ui.slot_row / slot_act / slot_q`, `SA_* / SQ_*`, `slot_row / setup_asking / setup_slot / draw_setup`, `setup_peek` (`glo_down`), `bpm_text` (`app/pages.c`); `setup_act / setup_ask / new_proj`, `setup_knob`, A_LIGHTS / A_CLOCK / A_NOTES (`app/ui.c`; LIGHTS, THEME, CLOCK, NOTES are list rows of their own, no longer knob rows); A_PROJ*, A_SAVE_TO, A_NEW_PROJ, `pick_save` gone. In scripts `turn SELECT` picks the row, `turn ALGO` the action; `projnew` still makes the old random project in the first free slot. Test `setupproj.xy`; manual shot `screen-setup.png`. No format change.

## 0.56: Setup's Bluetooth and USB / MIDI rows left off (the user, 2026-12-15)

- **The user's request:** they will not use them (but may one day): take them off SETUP's SEL list, "keep them documented so we can add them back".
- **To put them back:** `#define SETUP_BT_USB 1` in `app/pages.c`. The rows and what they do: `docs/MENUS-REMOVED.md` (add to that file whenever rows are hidden this way).
- Hidden only: nothing is switched off, the code and the manual's text stay. The simulator's `setupfull 1` shows them, so their tests still run (`expect listrows` counts an open list's rows).
- Told the user: BT MIDI stays as last set (on for a new FM-1), so turn it off before flashing 0.56 if not wanted.

## 0.55: FX's SEND tabs and the held-GLO knobs (the user, 2026-12-15)

- **The user's design:** FX's tabs are **FX1, FX2, SEND1, SEND2** (that order: they will mostly use FX1 / FX2, so those sit together); SEND tabs look like the FX tab, knobs **HP, LP, >FX2**; **PRESETS changes the effect on all four**; the picture need not react to HP / LP. GLO held = a second knob set, as SEQ on the song and roll, so that all of delay's extras are on knobs.
- **Now:** GLO held: FX1, FX2, MASTER FX: the effect's extras (knob r = extra r); MASTER OUT: SOURCE, RELEASE, ACCENT, LEVEL. SEL lists on GLO: FX1, FX2, MASTER FX (effects only) and SETUP; everything else has none.
- **Claude's choices (told to the user):** no SEL list on SEND tabs; SEND2's third knob blank; an effect with no extras (or a page with no second set) keeps its normal knobs while GLO is held; SETUP's list left as it is, its four repeated knob rows too (the user never answered: do not ask again); no MOD lanes for HP / LP / >FX2 (offered as a separate job).
- **How:** pages `P_SEND1 / P_SEND2` (after `P_MOD`, so no page range moved), `send_page / fx_of_send`; `glo_held / glo_extra / glo_knobs` (`app/pages.c`), `send_knob / glo_turn` (`app/ui.c`); `knob_target` gives nothing while held; `list_slot` stops at the effects on GLO's pages; `list_out`, the A_FX_* and A_PUMP_* row handlers gone. Test `glosend.xy`. No format change.
- The manual's "FX I / II have EDIT pages of their own" was stale (EDIT from an effect strip goes to the instrument; checked in `glosend.xy`) and is removed.

## 0.54: GLO's SEL lists follow the page (the user, 2026-12-14)

- **The user's request:** GLO's SEL menu contextual to the section / tab; the project rows (open, SAVE TO, NEW PROJECT) only on SETUP. Asked about pages left with nothing but copies of their knobs, they chose **no list**.
- **Now:** FX1, FX2, MASTER FX their effects (as before); MASTER OUT: PUMP SOURCE, RELEASE, ACCENT, MASTER LEVEL; SETUP (and Debug): projects + settings; MIX, EQ, FILTER, LFO: none ("LIST nothing here").
- **Not decided:** SETUP's list still repeats its own knobs (LIGHTS, CLOCK, NOTES, THEME); Claude suggested removing those four rows, the user has not answered.
- **How:** `list_out` replaces `list_mix`; the B_GLO branch of `list_build` (`app/pages.c`). Test `glolists.xy`; tests that load projects go to Setup (four more `tap GLO` from Mix). No format change.

## 0.53: GLO in five sections (the user, 2026-12-14)

- **The user's spec:** GLO had 9 sub pages, hard to navigate: five sections, MIX, FX (FX1 / FX2), MASTER (EQ / FX / FILTER / OUT), LFO, SETUP; SELECT (theirs: the code's ALGORITHM role) picks the sub section; header = track number, section bold, sub section plain ("4 MASTER / FILTER"); tabs under the header, the current one highlighted. From mock-ups (`app/build/mock_glo/`) they chose **A, solid white** tabs.
- **Claude's choices (told to the user with the mock-ups, not objected to):** SELECT goes round the tabs; FX and MASTER each keep their tab; GLO taps (and GLO + PRESETS) step the sections and GLO returns to the one left; the line above the knobs has a part a section; the number is the selected track on every section (MIX shows F1 / F2 on an effect strip); **FX I / FX II are now FX1 / FX2 everywhere on screen** (and "send 1 / 2"); SEL lists unchanged; a debug build has Debug as a sixth section.
- **Also:** the effect pages' long description wraps to two lines (it ran into the picture).
- **How:** `glo_sec / glo_tab_n / glo_tab`, `GLO_*` tables, `hdr_trk`, `draw_tabs`, `BANDS[4]` (picture 22 px lower, in the band that was free), `ui.glo_tab` (`app/pages.c`); `grp_index` of a GLO page is its section, `grp_page` its section's remembered page; the tab knob and memory (`app/ui.c`). `list_mix` lists its pages from its own table. Test `glosections.xy`; in scripts `turn ALGO 1` is the next tab. No format change.

## 0.52: the dot selection on the Lanes page (the user, 2026-12-14)

- **The user's request:** the HOME selection of Steps' MOD strip on the song's Lanes page, working the same (draw, drag, taps for bar / pattern, VALUE moves all, HOME + VALUE deletes).
- **Claude's choices (told to the user):** SEQ + HOME + the cursor knob draws / drags a bar a click; choosing another lane keeps the selection, leaving the page or changing MOD pattern drops it; no selection during a take; **undo added for Lanes value edits** (there was none): VALUE turns, drags and deletes, not CLEAR / REMOVE LANE or a take.
- **How:** the strip's code now serves both: `dots_on / dots_len / dots_at / ms_live` (`app/pages.c`), `dots_move / dots_undo / dots_room / ms_get / ms_set`, `undo_mod` (`U_MOD`, in the undo stage's union, no new RAM) in `app/ui.c`; `ui.ms_own` says whose the selection is; `lane_clear_at` gone (`mm_delete` does it). Test `lanesel.xy` (host: `expect laneat`). No format change.

## 0.50: the Mix page redesigned (the user, 2026-12-14)

- **The user's spec:** horizontal, like the Song page, same track numbers, T1-T8 shown, FX I / FX II scrolled to; ALGO picks the track, SELECT is the level (as they use them, CONTROL X-Y: in the code SELECT's role picks the track, ALGORITHM's sets the level); dark grey bars with 0 / -12 / -24 lines and **no labels**; the fader a plain white rectangle. From mock-ups they chose **B** (the meter fills the bar), then: the level as a number after the bar (up to 30 % of the width allowed), keys aligned with the Song page but **no SEQ needed**, and on a drum track the black keys mute / solo its sounds, the solo within the kit.
- **Claude's choices (told to the user):** all **11** black keys (the user said "the first 8"; a kit has 11 sounds); wet only kept as SEL + white key; black keys do nothing on a synth or FX track; **no key plays on Mix**; KNOB 4 empty; SEQ + the level knob makes the level's lane (KNOB 4 did); no peak-hold tick and no "SOLO" word any more; a drum sound's mute / solo shows on the key lights and as a message only.
- **How:** `draw_mix`, `mix_x` (`app/pages.c`); `mix_key`, `KM_KSOLO`, `ui.ksolo / ksolo_lat`, `mix_send`, `leds` (`app/ui.c`). Host: `expect ksoloT / bfull / bmid / bdim`. Test `mixkeys.xy`. No format change (a kit solo is not saved).

## 0.51: the Mix page's first tweaks (the user, 2026-12-14)

- **Asked:** no wrap between T1 and FX II, a hard stop at both ends; darker muted tracks, the fader too.
- **Done:** `track_step` clamps on Mix (PRESETS too); a muted bar is `grey_at(K_TEXT, 8)`, its fader `grey_at(K_TEXT, 24)` (neutral greys: a plain mix of black and the panel colour came out green). Tests `mixkeys.xy`, `algo.xy`.

## 0.49: mix keys and grey muted rows on the Song page (the user, 2026-12-13/14)

- **The user's spec:** on the Song page with SEQ held the keys stop playing and become a mix deck: white keys 1-8 are T1-T8; on and selected keep their brightness (mid, full), muted dim; tap / double tap as on Mix. **Do not model it on the Mix page otherwise: the Mix page gets an overhaul later.** Wet only does not matter here.
- **Look (from mock-ups in `app/build/mock_mute/`):** a muted row in **neutral grey** (no saturation), blocks at 30 %, its number at 50 %. Colour at 50 % / 30 % was "a bit messy". Shown all the time, not only with SEQ held.
- **Claude's picks (told to the user, not objected to):** a key also moves the song's cursor to the track (not while recording), so T7 / T8 scroll in; hold = solo while held kept; a selected track that is muted shows dim; the lights come with the knobs' swap (400 ms), a key works at once.
- **How:** `deck / deck_key` (reuses `KM_SOLO`, its release and `holds()`), `leds` (`app/ui.c`); `grey_at`, `draw_song` (`app/pages.c`). Test `songmix.xy` (host: `expect wfull / wmid / wdim`, the white keys' lights). No format change, no new RAM.

## 0.48: the roll's selection tools on the Song page (the user, 2026-12-13)

- **The user's request:** the roll's HOME selection (draw, tap, drag, taps to widen) and NOTES / FUNC knobs on the Song page, on blocks. No ROTATE. Three taps = the whole song. **The user's rule: a box takes only full patterns, never half of one.** Look: the same as the roll (mock-ups in `app/build/mock_song/`), sharing code with it.
- **Claude's picks, accepted:** knobs MOD, -, **BLOCKS** (LEN, C<>P, DEL), **FUNC**; MOVE gone; blocks stay on their own tracks (drag and paste along the song only; a paste lands on the tracks copied from); a drag passes over blocks untouched, what it is let go or pasted on is replaced (a partly covered block is trimmed and its pattern starts anew); two taps = the cursor's 4 bars; taps take MD too, a drawn box is T1-T8 or MD; LEN counts bars, ADD places the track's chosen pattern; the clipboard is apart from the notes'; CLEAR SONG off the SEL list.
- **The unit of "full pattern" is one pass, not the whole block** (proposed, accepted with "build it"): a block is split only where its pattern is back at step 1 on a bar line (`song_unit`); a short last pass comes only with the whole block in the box; a tap takes the whole block; an empty MOD pattern cuts anywhere.
- **Claude's choices while building (told to the user):** LEN on a box that takes part of a block changes the whole block; HOME + SELECT while dragging says CAN'T MOVE; SEQ held draws / drags 4 bars a click; a box with no whole pattern under the cursor: LENGTH "-" and NO WHOLE PATTERN; empty bars in a copy leave what is there; a selection on one page drops the other's; the cursor on a white block is dark.
- **How:** `sgrid_t` (the song's grid as a type) and `song_unit / song_part / song_pick / song_lift / song_drop / song_stretch` (`app/seq/pattern.c`); state `ui.box_*` with `box_trk` SONGBOX, `sg_clip / sg_src / sg_pick / sg_work`, `sbox_*`, `sfunc_knob`, `sel_tint / sel_frame / ghost_fill / ghost_frame` (shared with the roll and MOD strip), `draw_song` (`app/pages.c`); `sbox_turn / sbox_tap / sclip_* / sdelete / slen_click / sfunc_turn` (`app/ui.c`). `song_shift` and `do_clear_song` gone. Test `songbox.xy`. No format change.

## 0.47: a chord keeps its note order through box edits (the user, 2026-12-13)

- The user asked whether the arp's PATTERN "played" follows piano roll chords: it does (the step's `note[]` is in the order added), but LENGTH, ROTATE, a drag and a paste took the notes off and put them back low to high. They said fix it.
- **How:** `bnote_t.at` (shares `hv`, a kit's only, so no RAM): a synth note's place in its step; `box_collect` walks the step's own order; `box_put(.., at)` inserts there, or after what is there (`SN`: a paste, or a note arriving on another step); `box_dx / box_dy` tell a drag back home. `app/ui.c`. Test `noteorder.xy`. No format change.
- Told the user, unchanged: notes must start on one step to be a chord; back-to-back chords do not restart the arp, so the second starts partway through its order (a gap restarts it); the roll does not show the order.

## 0.46: the random player's note pool, picked on the ARP pages (the user, 2026-12-13)

- **The user's design:** with PLAYER on random, the keys pick the pool, **SEL held** so that playing cannot change it; the pool shows on the keyboard drawn above the knobs and on the key lights. From mock-ups (`app/build/mock_pool/`) they chose **dots (B)** over filled keys. Why: the only way in was hold a step + SEQ on the old grid, which the piano roll took from T1-T8.
- **Claude's choices (told to the user):** any of the three ARP pages; pitch classes only (any C toggles C); "pool P1: C Eb G" / "all notes" over the keys (the app's note names, with flats); the keys drawn 8 px lower on random; a pick sounds, but while recording it is silent and not recorded; with a SEL list up no pick.
- **Existing behaviour, told or worth telling:** leaving PLAYER random empties all the track's pools (`lane_pool_free`); pattern paste does not carry the pool; SEL + REC undoes picks (one run of picks together).
- **How:** `pool_page / pool_pick`, `key_down`, `key_plays`, `leds` (`app/ui.c`); `draw_players` (`app/pages.c`). Test `poolpick.xy`. The old grid picker (`draw_step_pool`, chord mode) is still there, reachable only with the simulator's `grid 1`. No format change.

### Random, as explained to the user (they found it confusing; use these words, no metaphors)

- Screen labels: "new note" shows as **NEW PIT**, "new beat" as **NEW RHY** (`knob_short`). Name knobs as the screen does.
- NEW PIT 0 % = repeat this tune, 100 % = a new one each time. No tune can be picked or gone back to.
- **Decided, keep as it is (the user, 2026-12-13):** every loop wrap, new block and PLAY resets the random seeds (`track_reset` from `song_wrap` / `restart`), so with blocks on the song the phrase starts over (confirmed in the simulator). A change was offered; they are fine with it "for now". Do not offer it again.

## 0.45: velocity as the MOD strip's first row (the user, 2026-12-13)

- **The user's design:** velocity is a row of MOD, edited with the MOD tools; a kit's list shows only the lanes of the sound shown (ALGO changes it, their X-Y) plus velocity, so scanning the sounds shows by the mini row which have moves. From mock-ups (`app/build/mock_vel/`) they chose **stems** (B) over dots.
- **Claude's choices (proposed before the mock-up, accepted with it):** velocity always first, even when nothing is set; the mini row marks only a velocity other than 100; the kit's own (not a sound's) lanes show under every sound; another sound keeps the same knob by name, else velocity; no line, no SHAPE, dashes at 100; VALUE in steps of 4 from 1 to 127 (never takes the note); selection moves them together, held at 1 and remembered; HOME + VALUE puts back 100; **velocities cannot be dragged** (HOME held in the selection starts a new one); **live recording from the FM-1's keys writes 100, not 127** (MIDI in as played; the keys still SOUND at 127 while played).
- Also fixed on the way: a drum sound joining a step (written, recorded, moved or pasted) keeps its own velocity instead of taking the step's; a sound taken off a step takes its own velocity with it.
- Consequences: live takes made before 0.45 (at 127) show marks; acid live takes are no longer accented by themselves (accent is 112 up).
- **Velocity and loudness (asked after flashing; the original engines, unchanged):** drums are linear (`vel / 127`: 1 is about 40 dB under 100, near silent); synths and samples are `0.25 + 0.75 vel^2` (never below a quarter: 1 is about 9 dB under 100); acid ignores it but for the accent. Offered a wider synth range: **the user said leave it.**
- **How:** `ui.mm_par == MM_VEL` (0xFFFF); `vel_pages / vel_in / vel_at`, `knob_of_sound`, `mm_strip`, `mm_knobs`, `pat_marks` (`app/pages.c`); `ms_get / ms_set / ms_value / mm_delete`, `mm_knob`, `mm_resound`, `kit_vel_set` (`app/ui.c`); `kit_sound_vel` (`app/seq/pattern.c`); `REC_KEY_VEL` (`app/seq/seq.c`). Test `modvel.xy`; in scripts the MOD knobs are one further on (`turn K1 2` is the first lane). No format change.

## 0.44: dot selection on the MOD strip, VALUE in 32 steps (the user, 2026-12-13)

- **The user's design:** HOME on the strip as on the roll (held + the cursor's knob draws; a tap drops; two taps the bar, three the pattern; no single-dot selection). VALUE with the cursor in the selection moves every dot by the same amount and reads "multi"; **the dots' heights are remembered**, so ones gone off the bottom or held at the top come back when turned back. Held HOME with the cursor in the selection drags the dots. **SEL + VALUE became HOME + VALUE** (Steps' strip and Lanes): the dot at the cursor, or all the selection's with the cursor in it. VALUE never has more than 32 steps, on the strip and Lanes only (sound pages unchanged).
- **Claude's choices (told to the user):** the selection is its own (not the note selection), kept when MOD's knob changes, dropped with MOD off; it keeps empty steps empty; a turn's step is `ceil(range / 32)` (0-127: 4), counted from the middle on centred knobs; lists, switches, semitones and counts stay 1; no fast-spin speed-up on VALUE; a lone off-grid dot snaps to the grid, a selection's dots move by whole steps without snapping (shape kept); no song-page (Lanes) selection.
- **How:** `ui.ms_*`, `ms_live / ms_in` and the band in `mm_strip` (`app/pages.c`); `val_step / val_snap`, `ms_turn / ms_value / mm_delete / ms_wide` and `ms_mem / ms_off` in `app/ui.c` (a step changed by anything else is taken as it is). Test `modsel.xy` (host: `expect msfrom / msto / multi`). No format change.
- **Packaged as 0.44** (2026-12-13; flashed, "working perfectly"): sizes and package details are in "Where things stand".

## The piano roll now (as of 0.42; the user's design, built 0.35 to 0.42)

The user says "SELECT" / "ALGO" for the knobs as they use them, with CONTROL X-Y; the code works by role (Y-X names), and the swap is made after the encoders are read.

- **Cursor:** on Steps the plain track / row knob moves the ROWS, SEQ held changes TRACKS; the other moves steps (SEQ held: a bar).
- **HOME has no page**; it is the selection button (0.43: two or three quick taps select a bar or the pattern, see below). Held with the cursor's knobs: draws a box from the cursor (held with the cursor already in a box: drags the box and its notes, passed-over notes untouched). **A drawn box keeps the size drawn, even empty**, until a HOME tap or a track / pattern change. A tap on a note (outside a box) selects that note; this box fits it and follows it (`ui.box_fit`). A note is in a box when it STARTS in it.
- HOME's old jobs: undo / redo SEL + REC / PLAY, tempo SEL + SELECT; knob reset and RANDOMIZE SOUNDS are gone; HOME still answers "no" and closes a list. One hold time for all buttons: 400 ms (`HOLD_MS`).
- **Knobs:** 1 MOD, 2 empty, **3 NOTES** (LEN, C<>P, ROT, DEL), **4 FUNC**, labelled by what a turn does. SEQ held: PATTERN, LENGTH (of the pattern), START, LOOP.
- **What FUNC works on:** the box when the cursor is in it and it holds notes (`box_sel`), else the note under the cursor. ROT and DEL only a box ("-" without).
  - LEN: LENGTH (steps, or "<>" when they differ). Right moves the end later; left pulls it to one step, then the note starts earlier, ending where it began. A step a click for every note; stops at the next note on its row. A drawn box stretches LEFT to keep a note that grows out that way; **it does not stretch right: the user was asked and chose to keep that** (the box's width is what ROT and copy use).
  - LEN on an empty step: ADD (one click, one note; the rest of the twist ignored until the knob rests 400 ms).
  - C<>P: CLIP (" <> ", "O<>" once copied, "O<>O" 600 ms after a paste). Left copies, right pastes (adds to what is there). Copy on an empty step empties the clipboard. **The paste keeps the cursor where it was in the copied box** (0.42). While something is copied, a dashed preview with faint notes shows where it lands.
  - ROT: ROTATE, round the box's width. DEL: DELETE; NOTES stays on DEL (the user), a drawn box stays.
  - A run of LENGTH or ROTATE turns is worked from the notes as they were (turning back restores), ends at any other control, and is one undo.
- **Data limit the user knows:** notes on one step share one length and (synth tracks) one velocity, 4 at most, so a chord's length changes together; a kit's sounds have their own velocity.
- A key writes or removes a note on the stopped roll **only with REC on**.
- **How:** `ui.box_*`, `ui.fn*`; `box_live / box_in / box_sel`, `func_knob`, `func_len`, `seq_knobs`, `draw_roll`, `roll_ghost`, the clipboard (`box_clip*`) in `app/pages.c`; `box_turn`, `box_tap`, `box_hug`, `box_collect / take / put / place`, `clip_copy / paste`, `func_turn`, `fn_*`, `func_delete` in `app/ui.c` (`box_drag` holds a drag's or a run's originals). Tests: `homesel.xy` (selection), `funcknob.xy` (NOTES and FUNC).
- **In test scripts:** a big `turn` of the cursor knobs accelerates, so reach step 1 with `press SEQ` / `turn ALGO -4` / `release SEQ`; `tapkey k` is note 53 + k; `notes T PAT S LEN VEL N..` takes LEN in steps (length code 4 a step); `expect slen T S CODE`.

## 0.43: HOME taps, and the Steps list cut down (the user, 2026-12-12)

- **The user's design:** a double tap of HOME selects the cursor's bar, a triple tap the whole pattern, so those rows can leave SEL; DELETE BAR stays.
- **Claude's choices (told to the user):** the taps work wherever the cursor is (note, then bar, then pattern), each within 400 ms of the last (`HOLD_MS`), nothing between (`ui.tap_n`, `ui.tap_t`; `box_tap`, `box_wide` in `app/ui.c`); a toast "SELECTED bar 1 / pattern"; a bar or pattern box holds every row (1..127, a kit 1..11), and a drag up or down of an every-row box moves the notes inside it (`box_turn`, `tall`); a box's side edge is not drawn where it runs on past the screen; DELETE BAR names its bar on the row (the list is now too short for the section heads); DEL is not limited to NBOX (512), the other jobs are.
- **Steps list now:** COPY TO EMPTY, COPY PATTERN, PASTE (when a pattern is copied), DOUBLE PATTERN, DELETE BAR, then the settings. Gone: CLEAR (notes / locks / both), ROTATE, SHIFT NOTES, COPY BAR, PASTE bar, CLEAR BAR, DUPLICATE BAR (actions and `act_clear_notes / locks / rotate / dup_bar`; `CK_BAR`). Knob moves are cleared by SEL + the knob on its page (no per-bar way any more, and a bar copy no longer carries them).
- `ui.fn_w` and `box_clip_w` are 16-bit (a whole 16-bar pattern is 256 columns). Tests: `hometaps.xy`; `copyempty`, `edits`, `undotip` converted; cutsweep now drops the undo stage before each action (its first action changes nothing and was undoing an earlier line). `docs/img/screen-list.png` redone.

## To build, test and package (the routine used this session)

- Simulator and tests: see "How to build and test" below; `sh tests/run_tests.sh` takes about 6 min.
- Package: `sh ./build.sh --release X.Y`, then `python3 tools/make_pages.py app/build/loom-X.Y.fwsc X.Y app/build/site` (it ends with "no app/build/emu/app.wasm": expected). Export `AC79_SDK` first or the update-loader test fails.
- Then the update-path tests on the package itself (in WSL): `gcc -w -o app/build/tests/ota_test base/tests/ota_test.c && app/build/tests/ota_test app/build/loom-X.Y.fwsc`; then `head -c 200000 app/build/loom.bin > app/build/tests/old_app.bin && python3 base/tools/fm1pkg_make.py app/build/tests/old_app.bin app/build/loader/ota.bin app/build/tests/old.fwsc && gcc -w -o app/build/tests/ldr_test base/tests/ldr_test.c && app/build/tests/ldr_test app/build/tests/old.fwsc app/build/loom-X.Y.fwsc`.
- The user's flash command, for their Ubuntu terminal (give it in a `text` block): `python3 -m http.server 8000 --directory /mnt/c/work/AI/FM1/fm1-loomy/app/build/site` (the way back: the same with `site-X.Y`).
- `docs/MANUAL.md` is kept up to date with each change. Its screenshots: `tools/manual_screens.xy` through `sh tools/gen_screens.sh` (in WSL, carriage returns stripped from the script first); it rewrites every image, so to redo only some, run the simulator on the script into `app/build/` and copy those (twice the size, nearest neighbour).

## Version history of the 2026-12-12 session and before (short; details in git and the sections below)

- 0.34: the SEL look (bold capital headers). Committed and pushed.
- 0.35: the roll's track / row knob flipped. 0.36: HOME becomes the selection button, CLIP and ERASE knobs. 0.37: paste leaves the box; box hugs its notes. 0.38: one hold time, 400 ms. 0.39: hugging always; HOME tap selects a note; MOVE knob gone from the roll (the song keeps MOVE).
- 0.40: NOTES / FUNC knobs replace ERASE and CLIP. 0.41: DEL stays on DEL; drawn boxes keep their size; paste preview. 0.42: the paste keeps the cursor's place from the copy.

## SEL lists cleanup (the user's principle, 2026-12-11/12): SEL is for extras the main UI cannot do

- **Status of the pages:** Lanes (round 1, 0.32) and Song (round 2, 0.33) are DONE. The piano roll's list is left for later (the user). HOME's list is gone: HOME has had no page since 0.36. The other SEL lists (EDIT, ENV, FX, LFO, ARP, GLO's Mix and Setup) have not been gone through.

### The look of every SEL list (the user, 2026-12-12; version 0.34: built, tested, packaged, not flashed; committed and pushed)

- **The user's spec (after a first version and a mock-up in two greys, `app/build/lanes_sel/shotsA|B`):** section header rows are a **lighter grey band (`K_LINE`; the user chose it over `K_PANEL`) with bold CAPITALS**, the normal rows on black (only the row picked keeps its light `K_TEXT` bar); the header text the same size as the rows and bold with an existing font (no new fonts); **24 px high** (`LIST_HH`, large type 28) with **10 px of black above every header but the first** in the list (`LIST_HG`; `list_rh` counts it, `list_paint` offsets the band).
- **Done in `list_paint` / `list_rh` (`app/pages.c`):** `FONT_B` (= `LFONT_B`, 15 px bold, already used for the values) in `K_TEXT`, the name upcased into a local buffer and cut to 206 px by `text_fit`; the old small `FONT_XS` dim text and the rule after it are gone. A list with several headers shows fewer rows before it scrolls (the piano roll's list: 8 rows and both headers).
- **Known, not changed:** a header that scrolls to the top of the view still has its 10 px gap above it (the gap is counted in the row's height whenever it is not the list's first row); a long header name is cut at 206 px.
- Image 544,084 B (132 B more than 0.33). All tests pass. Only `docs/img/screen-list.png` was regenerated. **When all the manual's screenshots are regenerated, about fifteen others differ from the committed ones (roll, song, mix, master ...): they were already out of date or differ for another reason (not looked into); they were left alone.**

### Round 1: the Lanes list (version 0.32: flashed, "working well"; committed with 0.33)

- **Packaged as 0.32:** identity FM-1_10003200, build id 5789800D; installer `app/build/site`, way back `app/build/site-0.31`; image 543,896 of 597,948 B, RAM free 38,104 B; update-path tests also run on the package. **Next version: 0.33** (copy `app/build/site` to `app/build/site-0.32` first). The one build warning (`keep_t` unused in `list_build`) was there before.

- **The user's principle:** SEL is for extras the main UI cannot do; what the page's own controls can do leaves the list. This is the first of the SEL lists they want to go through (the song's and the piano roll's lists may be next).
- **The Lanes list is now:** "lane N, T2 cutoff" head: **SHAPE, CLEAR LANE, REMOVE LANE** (that order; only with a lane picked), then "pattern": SCALE (kept: Claude's call, the user agreed). Gone: the lanes section (KNOB 1 picks), TARGET TRACK / PAGE / KNOB, LEARN TARGET (**a lane can no longer be retargeted: remove it and add one**), the whole "new lane" section (ADD LANE; a lane is added with SEQ held on a sound page + a knob, or by recording a take).
- **KNOB 2 on Lanes is empty** (the user's choice: SHAPE knob removed; MOD, -, ZOOM, VALUE). The shape is PRESETS on the page and SHAPE in the list. PRESETS with no lane now says "NO LANE / hold SEQ, turn a knob".
- **Code removed** (`app/pages.c`, `app/ui.c`): `A_MOD_LANE / TRK / PG / KNOB / ADD / LEARN / TTRK / TPG / TKNOB / TLEARN` and their ACTION_NAME strings, `ui.mod_learn`, `ui.mpick_*`, `mod_pages`, `mod_tgt_at / place`, `mod_pick_*`, `mod_locate`, `mod_row_lane`, `mod_retarget`, `mod_retarget_step`, `mod_free_knob`, `mod_learned`, the "LEARN OFF" on pressing SEQ, `mod_lane_retarget` (`app/seq/pattern.c / .h`). `mod_page_param` stays (`knob_target` uses it). No format change. Image 543,888 B (3.9 KB less than 0.31), RAM free 38,104 B unchanged.
- **Tests:** `modtrack.xy` (a lane learned from T2's cutoff: the song's cursor must really be on MD, so `turn K1 -1` then `turn K1 1` on the song; the host's `track 12` does not set it), `lanes.xy` (shape by PRESETS, KNOB 2 does nothing), `pagememory.xy` (the LEARN TARGET lines gone). All tests pass (158 ok, 3 skipped lines: no node / emcc). Manual: Lanes text, control table and `docs/img/screen-mod.png` (regenerated from `tools/manual_screens.xy`) updated.

### Round 2: the Song list (version 0.33: packaged, not yet flashed; committed)

- Done after the user said 0.32 "is working well".
- **Song list now:** AT END, TEMPO, GROOVE TYPE, GROOVE AMOUNT, CLEAR SONG, then "other": ALL NOTES OFF. **PLAY FROM TOP gone** (`A_PLAY_SONG` and its case in `app/ui.c` deleted; tests `songend`, `export_fixture`, `export_midi`, `export_slices` now `tap SEQ` + `tap PLAY`, the cursor on bar 1). **RANDOMIZE SOUNDS** is off the Song list only: `list_home` is shared with HOME, whose list still has it (and ALL NOTES OFF); the user said it "sounds rubbish", so it probably goes from HOME too when that list is gone through (`do_random_sounds` is also used by the host's cutsweep test; NEW PROJECT's own random band, `project_random_sounds`, is separate and stays).
- **ALL NOTES OFF (A_PANIC): the user asked what it is; explained (silences all voices, drum sounds, held keys and sends MIDI note-offs; leaves the transport and patterns alone; also on Setup's list and run by NEW PROJECT). The user decided to KEEP it on the Song list (2026-12-12).**
- Manual: the song's SEL sentence updated.

## 0.31: CONTROL, SELECT and ALGO swapped (the user, 2026-12-11)

- **The user's spec:** they kept using SELECT to go left / right; they want to try both. Setup's SEL list, **last row** (after ALL NOTES OFF): **CONTROL**, "Y-X" (as before: SELECT rows / tracks, ALGO along) or "X-Y" (swapped **completely**, alt functions too: SEQ held, HOME held tempo, the SEL lists' rows and values, the Engine page's engine). Agreed defaults: swap everything, no exceptions; toast on change.
- **How:** `CTRL_XY` = `proj.rsv[3]` bit 16 (`project.c`; it joins `DEV_BITS3`, so it is **the FM-1's own setting like the theme / CPU, not per project**: loads and new projects keep it; saved with the next save / autosave, not at once). `ctrl_xy()` (`pages.c`); the swap is two lines after the encoder read in `ui_poll` (`app/ui.c`: `ev[EN_SELECT]` and `ev[EN_ALGO]` traded, so every handler and `accel` role stays untouched); `A_CONTROL` (`pages.c` list_setup, `ui.c` list_change_do, pick_sets); the "has no steps. Turn SELECT / ALGO" line. `project_apply` now clears only rsv[3] bit 8 (the old LACE bit; 16 was LACE's too). Host: `expect ctrl`. Test `control.xy`. Manual: control table and Setup.
- Because the swap is at once, in the list the knob that set X-Y is then the row knob: turn the other one to set Y-X back (the manual says so). Image +264 B (547,776 of 597,948; 50,172 free), RAM free 38,104 B unchanged.
- All older tests and notes assume Y-X (the default); notes that say SELECT / ALGO describe Y-X.

## 0.30: the header (the user, 2026-12-11)

- **The user's spec:** drop the SECTION word (the lit button already says it); the PAGE in bold (as the section was); then the pattern, `P 1`, so Steps shows which pattern is edited now that PATTERN sits under SEQ held; then the bar as `BAR n-m` (the bar shown, then the bars in all). Mock-ups in `app/build/mock_header2/` (`compare.png`); the user chose **capitals** (`BAR 1-2`) over `Bar 1-2`.
- **Claude's choices:** on the Song page `P n` is the block at the cursor (the playhead's bar while playing) and is left out on an empty spot, and m is the song's length (`song_len`; with no song only `BAR n`); Lanes (MOD) got the same format with the pattern edited; the SECTION is gone on every page (`EDIT / ENGINE` is just `ENGINE`). A part too long for the room: `BAR` goes, then the bar, then the pattern.
- **How:** `hdr_title` and the `bar` word built in `draw_header` (`app/pages.c`): bits 0-7 the bar, 8-15 the bars, 16-23 the pattern, each + 1 (0: none). The manual's header line and `header.xy`'s comment were updated; no test checks the header's text (the battery is what `header.xy` tests).

## 0.29: one knob layout (the user, 2026-12-11)

- **The user's spec:** "less often used parameters in the alt-knobs menu (SEQ held)": PATTERN, LENGTH (the song: BARS) on SEQ-held knobs 1-2, START and LOOP on 3-4, **on the Song page too**; main knobs there and on Steps: **MOD, MOVE**, 3 and 4 empty. **MOD on the Song page** (off / on) replaces SEQ + SELECT; on Lanes MOD lists the lanes (no "off"), same label on all three.
- **Claude's choices:** SEQ + SELECT on the song does nothing now; picking a pattern while playing toasts "NEXT P2" (the knob that shows "1>2" is out of sight); the SEL list on the roll keeps PATTERN and LENGTH rows (it is built from the page's knobs: `seq_knobs` returns them when a list is open); SELECT on Steps / Lanes and mod mode's knobs unchanged.
- **How:** `seq_knobs`, `mod_knobs` (`app/pages.c`); `knob_do`'s SEQ and roll branches, `case P_SONG` (`app/ui.c`). Test `seqknobs.xy`; the older tests were converted with `app/build/conv/convert.py` (it used a log of each turn's page from a 0.28 build).
- Older notes below that give the Song / Steps knobs are out of date.

## 0.28: after living with 0.27 (the user, 2026-12-11)

- **Asked:** turning VALUE past its lowest removes the dot (a click up to get it back); Lanes lines looked stepped even on "smooth"; swap LANE / MOD with VALUE on both screens.
- **Done:** `value_turn` (`app/ui.c`; "-" is below the lowest, down from "-" does nothing; up again right after an overshoot gives the lowest, else the knob's own value; `ui.val_gone`). The stepped look was 0.27's own drawing (a rectangle a pixel column); slopes are anti-aliased `cv_linef` again, on Lanes and Steps' SHAPE. **MOD / LANE = KNOB 1, VALUE = KNOB 4**, so the piano roll's **PATTERN moved to KNOB 4** (MOD has to stay on one knob, on and off).
- **A 0.27 bug fixed:** the knob rows of Steps' SEL list (SHAPE, QUANT, GATE: P_BAR's) were taken by the MOD knob: `mm_on` and the routing now require `P_STEPS`.
- Test `modvalue.xy`. In older notes below, KNOB 1 / 4 of mod mode and Lanes are the other way round.

## Knob moves on Steps, SEQ + knob, Lanes cursor (the user, 2026-12-10/11; version 0.27, same branch `mod-row`)

**The user's design** (after mock-ups in `app/build/mock_lanes/`): lines and dots (clearer than columns); Steps KNOB 4 **MOD** (off, then each knob with a lane) opens a **thin** strip under the keys ("only a rough representation of the value; step timing matters"; notes and mod must be seen together), ALGO moves, SEQ + ALGO bars, SEQ + SELECT still moves the rows; a thin mark under steps with moves when MOD is off; **SEQ held + a knob on a sound page = a lane** (toast "TURN KNOB TO LEARN"), replacing the LEARN row; Lanes (MD) edited with ALGO + a value knob, the keys free to play, a zoom.

**Claude's choices (told to the user; they may change them)**
- Mod mode knobs: VALUE, SHAPE, -, MOD; SEL + VALUE clears; keys only play (a live take still records them); changing page, track or pattern turns MOD off; 10 rows of today's size (kits 8 of 11, scrolling), 12 / 11 rows with the marks.
- Where SEQ + knob puts the lane: after MD (the song's cursor on MOD), or for master / FX knobs: a MOD lane in the block's pattern at the cursor; else a lock lane of the track's pattern. The turn leaves the sound as it is; the page stays. SEQ held over 300 ms on such a page no longer opens SEQ on release.
- Lanes knobs: VALUE, SHAPE, ZOOM (1 bar, 2, all), LANE; SEQ held: PATTERN, LENGTH; SCALE in the SEL list; OCT is the keys' octave (a drum lane: a bar); PRESETS still the shape.
- Not done: playing keys on Lanes with the sound at the cursor's value (floated, not asked).

**How:** `mm_*`, `pat_knobs`, `pat_marks`, `mm_strip`, `draw_roll`, `draw_mod`, `mod_knobs` (`app/pages.c`); `mm_turn`, `mm_knob`, `mod_knob`, `cursor_move`, `lane_trk`, `learn_target`, `seq_learn` (`app/ui.c`; `ui.mm_par`, `ui.lane_col / zoom / first / free`, `ui.ktrk`). No format change (locks and lanes as before). Tests `modmode.xy`, `lanes.xy`; `modtrack`, `modrow`, `pagememory` converted.

## Page memory, replace, LEARN (the user, 2026-12-10; version 0.26, same branch `mod-row`)

**The user's choices:** every page button opens the page it was last on (SEQ too: Song, Steps or Lanes); MD recording follows REC MODE, **replace clearing the lane currently selected on Lanes**; ALGO picks the lane; Steps replace must clear on the first pass.

**Claude's choices (told to the user; they may change them)**
- A remembered page the track lacks: the button's first. The memory is not saved over power-off. Changing track on another page, then SEQ: Steps shows the new track (its block's pattern); Lanes comes back as Lanes.
- MD replace: the passed steps hold the knob's own value; a lane left flat is emptied when the take ends; it clears on every pass (as Steps' replace does) and even from another page. auto / overdub / extend: unchanged.
- LEARN stays armed through SELECT; pressing SEQ to come back without a knob turns it off ("LEARN OFF"). The knob that taught it is ignored until it rests (400 ms): the rest of the twist used to change PATTERN / LENGTH on Lanes.
- SEQ + SELECT on Lanes does nothing now.

**The replace bug:** `seq.rec_written` (a bit a step, so replace spares what was just played) was never cleared between takes; now cleared when a take starts, and 256 steps wide (was 64).

**How:** `ui.last_pg`, `page_button_go`; `take_erase`, `take_erased`, `roll_track_in`, `ui.knob_mute` (`app/ui.c`). Tests `pagememory.xy`, `replace.xy`; the simulator's **`pagemem 0`** (host only) gives a script the old "first page" navigation: 13 older tests and `tools/layout_sweep.py` use it.

## SELECT, REC knobs, Lanes text (the user, 2026-12-10; version 0.25, same branch `mod-row`)

**The user's requests:** CLICK, COUNT-IN, REC MODE off the SEL lists, onto the first 3 knobs with REC held; SELECT changes tracks everywhere, on Steps too (T1-T8 and MD), SEQ + SELECT moving the cursor up / down the grid; MD Lanes text bigger, using the room; its bar dots replaced by the bar line Song / Steps use. The user has more changes in mind but wants to play first. They were away while this was built ("use your best judgment").

**Claude's choices (told to the user; they may change them)**
- +STEP moved from REC-held KNOB 1 to KNOB 4. Labels show as CLICK, COUNT, MODE (the full names were too tight).
- Lanes got the same SELECT rule: plain = track (left of MD: T8), SEQ + SELECT = lane. The song page is unchanged (SELECT T1-T8, SEQ + SELECT = MD).
- Changing track on the roll keeps the cursor's step and opens that track's block pattern at the song cursor; the song's cursor follows the track. Arriving on MD disarms a stopped REC.
- Lanes: 15 px text, the lane's name in the 23 px face, the picture down to the knobs; the underline under the curve is gone too (the top line says the same).

**How:** `editor_track`, `lane_step` (`app/ui.c`); `rec_knob`, `rec_settings`, `draw_mod`. Test `seltrack.xy`.

## MOD as a row on the song (the user, 2026-12-10; version 0.24, branch `mod-row`)

**Why (the user):** keep patterns short and sweep a setting across all the repeats, plus intro / outro sweeps. A second MOD row maybe later, once this one works.

**The user's choices**
- Layout B: T1-T6 + MOD pinned at the bottom, 18 px rows. SELECT walks T1-T8 only (edge scrolling) and **never goes on to MOD** (0.25: Steps and Lanes are the exception).
- SEQ + SELECT right = to MOD, left = back; on MOD, plain SELECT scrolls the tracks above.
- The song carries on to the end of the last MOD block; MOD blocks alone are still an empty song. No MOD block = nothing moves.
- Lanes KNOB 1 picks the pattern edited, never changes the song. Recording is automatic (a knob turned gets a lane). An empty MOD pattern grows to its block (16 bars at most).

**Claude's choices while building (told to the user; they may change them)**
- A take: a new lane holds the knob's own value up to the turn, then the moves are written to the end of the pass; **the knob's own value comes back when the take ends**; recorded lanes are linear. Only the FM-1's knobs are recorded (not MIDI CC, not SEL-list rows). No undo for a take.
- From MOD: EDIT / ENV / FX / LFO / ARP / GLO / HOME go to the last track; the song remembers the cursor was on MOD; SEQ goes Lanes and back; keys play the last track.
- REC on the Lanes page is a press and needs a block (before: hold REC + KNOB 4). PLAY there loops the block. The piano roll's PLAY loops its block, so MOD plays only that stretch of a sweep.

**How it works**
- `NROWS` 9, row `SONG_MOD` (= `NTRK`); `song_len` counts it only past a T1-T8 block. `pats.song.mod` = the pattern edited.
- `mod_want` / `mod_tick` (`app/seq/seq.c`): the row's block at the bar playing, the step computed from the block's start (`mod_from`). The block loop with `edit_trk == SONG_MOD` plays the edited pattern.
- `seq.rec_mod` stops notes and locks being written. The take: `take_*` and `song_rec` in `app/ui.c`. Screen: `draw_song` (`app/pages.c`; `ui.song_top`, `ui.song_mod`).
- Host: `block 9 ..` is MOD, `unblock T BAR`, `expect songtop`, `expect mlenP`. Tests: `modrow.xy`, `modplay.xy`, `modrec.xy`; the seq tests' `mod_block`.

## The second cleanup: tricks, COND, THROW, WEAVE gone (the user, 2026-12-09/10; version 0.23, branch `play-start`)

The user's decisions: remove ALL step tricks, the conductor track (COND), the THROW slot and the WEAVE track (they never use them); keep MOD (automation lanes, LEARN, REC on Lanes) and the FX I / FX II tracks; "start fresh" for old projects (no migration).
- **Data model (format 41):** `pattern.h`: `NTRK 8`, `enum { AUX_GLFO = NTRK, AUX_FX1, AUX_FX2, NALLTRK }` (**NALLTRK 11**; AUX_GLFO is no track: its parameter array holds the shared LFO's knobs, the conductor's old slot), `NSEQT = NTRK` (8), `AUX_MOD = NALLTRK`. `step_t` is **8 bytes** (note[4], vel, len, nudge, cond), `page_t` 512 B, `NPAGE = NSEQT * NPATT` = 64 pages (RAM saving about 28 KB), `hit_t` is just `cond`, `song_t` has no weave and 8 rows (`NROWS NTRK`) with `rsv[128]`, `patterns_t` has no weave / spare, `PAT_SAVE = sizeof(patterns_t)`. Track numbers in scripts (1-based): T1-T8 1-8, FX I 10, FX II 11, MOD 12 (9 is the LFO slot, never selected).
- **Sequencer:** no step components (pulse, hold, ratchet, velocity, ramps, random, glide, bend, tonality, jump, skips, flam), no conductor (`brain_*`, FOLLOW, `TP_BRAIN`), no weave, no throws (0.22). The maestro's harmonic field is fixed C major (`MAJOR_MASK`). `step_note` is a clamp. Tartan lost its "in key" / "conductor" chords (`TT_NCHORD 16`). Pump sources: 0-7 tracks, 8 metronome (`DUCK_METRO`), 9 kicks (`DUCK_KICK`).
- **`TP_SPARE`** (synth.h) is the old `TP_BRAIN` slot kept as an unused parameter, so the TP_ layout, user presets and kits stay compatible.
- **UI:** SELECT walks T1-T8 then MOD (Mix: T1-T8, FX I, FX II); ARP's pages are Players, Players 2, Hold (arp / random only); the FX button on a MIDI track toasts "NO FX". `project.c` loads format 41 only (settings and patterns streams); the old migrations, scenes, `migrate_old`, `pages_from_old`, `song_from_scenes`, `groove_one` are gone (the old `fx_old` / `old_*` helpers stay: the preset and kit loaders use some).
- **Not done (dead code that could go):** the step-grid UI (`steps_page` on non-roll tracks: `draw_steps`, held steps, the lock editor, chord mode, step record `srec`, `hit_*` editing, `host_grid`), reachable only through the simulator's `grid 1`; large type's `LARGE` branches; `drum()`'s short_gate / long_tail parameters; `perf_t`'s hp / long_tail. About 32 scenarios still use `grid 1`.
- **Tests changed:** `seq_test.c` (conductor, weave, tricks tests gone), `synth_test.c` (tartan conductor chords, pump sources), `tests/slices_keys.py` / `slices_picture.py` (no conductor), `lane_loops_test.py`, scenarios deleted: brain, harmony, weavelabel, weavepage, weavetrack, migrate, migrate36, migrate37, migrate39, migrate40, liverec, jump, ticks, melcells, hits, migrate17, punch; many converted (track numbers, `brain` lines); the DSP fingerprint reference was refreshed (only tartan changed: the harness's out-of-range chord clamps to a different chord).
- Method that worked: a Python edit script per file written to `app/build/clean1/` (write it with the Write tool, not a shell heredoc), the compiler / `tests/host/seq_test.sh` / `app/build/clean1/rerun.sh NAME..` (rebuilds the host and runs named scenarios).

## The cleanup (the user, 2026-12-09; version 0.22, branch `play-start`)

The user wanted resources freed before new features. Their decisions and what was done:
- **Toast:** no icon, no white row, no 19 px faces. A dark grey row (RGB 40,40,46), the text always in capitals, 15 px: the first part bold white (`LFONT_B`), the second `LFONT_S` light grey (then 12 px, then cut), and a 3 px line under it in the context colour (info blue, done green, undo / redo blue, question amber, error red). `toast_row` / `toast_caps` in `app/pages.c`; the H19 / R19 faces are gone from `tools/gen_font.py`. Mock-ups were in `app/build/mock_toast2/`.
- **Screen reader removed** from the app: `speak`, the `sp_*` functions, the hint generators (`page_footer`, `enc_line`, `slot_hint`, `ctl_len`; their text is in `docs/HINTS-REMOVED.md`), the `ann_*` calls. fm1-base's own `ann_*` stays (base/ is untouchable). Host only: a small `sp_msg` in `ui.c` keeps the tests' `said` working for toasts; tests that depended on page / knob speech were converted or dropped.
- **Face L (31 px) gone**, and with it the resource region's LFL1 section and the scaled-face drawing: the splash "LOOM-8" and the MOD / FX page titles use M (23 px, capitals only: titles are upcased). Large type stays compiled out (`LOOM_LARGE_TYPE 0`, `lt_on` is a constant 0; its many `LARGE` branches in `pages.c` are dead and could be deleted).
- **Throws stripped** (the live-play effects: mute, stutter, repeat, echo, build, floor, jumble, warble, pan, octave, chop, ring; the Throws page, HOME + key, the THROW track's steps, LOOP THROWS, fills, echo, the ghost notes of a muted track, the engine's warble / pan LFO / ring). The **AUX_PUNCH slot stays as an unused placeholder track** (NSEQT 10, `proj.trk[AUX_PUNCH]`, its patterns, WEAVE's bit for it): taking it out needs a format bump and a migration; the UI never shows it (SELECT skips it). MIDI tracks: the FX button toasts "NO FX" and stays on Engine. `proj.rsv[2]` bit 8 (LOOP_FREE) is unused. `drum()` still has its short_gate / long_tail parameters (always 0) and `perf_t` its hp / long_tail fields. Old projects with throw steps load fine; the steps never fire.
- Tests: `tests/host/seq_test.c` lost its throw tests (punch keys, duck, loops, echo, fills, ghost ...); scenario `punch.xy` deleted; `pages`, `algo`, `midiengine`, `demo_cmds`, `res` converted; `tools/demos/*.xy` lost their `throw` lines; `tools/size_fns.py` lost the removed functions' names (it fails on a name that does not exist).
- Other live features measured, not removed: WEAVE 1.6 KB, the arp 1.4 KB, players (strum / maestro / hold) 0.8 KB, live recording 2.2 KB, MIDI CC 0.4 KB. Not live but big: the conductor 9.7 KB, MOD lanes 6.6 KB, parameter locks 3.8 KB, chord mode 1.6 KB.

## Loop as a START option (the user, 2026-12-09; version 0.21, branch `play-start`)

- **The user's spec:** START's 4th option "loop" on the song (song / pattern / bar / loop) and on Steps (pattern / bar / step / loop); SEQ-held **KNOB 2 = LOOP**: "off" unless START is loop; "1-1" before any loop is set; turned left the loop's first bar = the cursor's bar, right its last; an end before the start (or a start past the end) makes the loop that one bar, the start's, and toasts "INVALID LOOP"; switching away and back remembers the loop; the SEL rows LOOP FROM HERE / LOOP TO HERE / LOOP are gone; PLAY and REC begin at the loop's first bar. Steps' loop = whole bars of the pattern, never past its end; the same yellow marker.
- **Built and packaged as 0.21; not yet flashed.** Identity FM-1_10002100; installer `app/build/site`, way back `app/build/site-0.20` (0.19's: `site-0.19`); all tests pass (new `loopstart.xy`, `loopsteps.xy`; `songplay`, `recstart`, `migrate39`, `tools/layout_sweep.py` converted), update-path tests also run on the package; image 588,856 of 597,948 B (9,092 B free), RAM free 1,728 B. No format bump.
- **How:** the song's loop is the old `loop_from` / `loop_to` + `SG_LOOP` (= START "loop"; `start_song()` returns 3 for it). Steps' loop: 2 bytes per pattern (from, to; 0 = none = bar 1) in `song_t.rsv` (`steps_loop_at` in `app/pages.c`), **play-only** (the pattern's own `lstart` / `lend` crop is untouched; nothing in the UI sets it since the Bar page went). `loop_get`, `start_turn` (pages.c); `loop_turn`, `song_from`, `step_from`, `play_here`, `song_rec` (ui.c). Sequencer: `seq_start_loop` / `block_go`: bars a..b-1 of the pattern at its block, `block_ofs` keeps the pattern's phase, `block_sub` makes the bars count even with no song (do_start / the bar tick use `act`). The roll's loop marker: yellow bar segments at the top of the grid (the shown bar white between).
- **REC with loop on the song:** the cursor's track's block at the loop's first bar must exist (else "PATTERN NOT SELECTED"); the song then loops the stretch and records into whatever pattern that track plays; the REC click while playing just turns recording on. PLAY twice quickly with a loop set still lands in the loop (the song enters it).
- Loop edits are undoable (`undo_arr`, runs of 1 s). The host has `expect loopfrom / loopto / sloopfrom / sloopto` (1-based).

## START per page and the white message row (the user, 2026-12-09; version 0.20, branch `play-start` off `rec-switch`)

- **Superseded in 0.22 (the cleanup, above): the message row is no longer white with a disc and 19 px faces; it is a dark grey row with capitals and a coloured line. The START part below still stands.**

- **The user's spec:** START leaves the REC knobs and goes to **SEQ-held KNOB 1** on the song and on the piano roll (T1-T8), so it rules plain PLAY as well as REC. The two pages' settings are **apart**: song = song / pattern / bar (default bar); Steps = pattern / bar / **step** (default bar). Aux tracks' step pages have none (SEQ + PLAY from the bar on screen stays). +STEP moved to REC-held KNOB 1 (the song's REC-held knobs are empty).
- **Built and packaged as 0.20; not yet flashed.** Identity FM-1_10002000; installer `app/build/site`, way back `app/build/site-0.19`; all tests pass (new `playstart.xy`; `recstart`, `recswitch`, `pianoroll`, `midisteprec`, `reader` converted), update-path tests also run on the package; image 588,168 of 597,948 B (9,780 B free: the two 19 px faces cost about 5.8 KB), RAM free 1,720 B. Storage: `proj.rsv[RSV_REC]` bits: song `REC_TOP` / `REC_PAT` (neither = bar), Steps `REC_SP_PAT` / `REC_SP_STEP` (neither = bar); no format bump (a 0.19 project keeps the song's value; Steps starts at bar). `start_song`, `start_steps`, `start_turn` in `app/pages.c`; `song_family`, `song_from`, `step_from`, `play_here` in `app/ui.c`; the host's `expect startsong / startsteps`.
- **PLAY** now begins at START and a toast says where: PLAY FROM SONG / PATTERN / BAR n / STEP n. PLAY twice quickly = from the top. On other pages (HOME, FX ...) PLAY follows whichever of the song or Steps was last on, with that page's START (before: from the top). REC + PLAY on Steps uses Steps' START.
- **White message row (the user chose variant C from mock-ups in `app/build/mock_toast/`):** every header message, question, error and the Bluetooth PIN is a solid white row, no border: a 20 px disc in the context's colour (info blue, done green, undo / redo blue, question amber, error red) with its sign, then the text in 19 px capitals, the first part bold and dark, the second SemiBold and grey, **the same cap height** (13 rows; Medium rounds to 14, so SemiBold was used) on one baseline. Too wide: 15 px, then the second part 12 px. `toast_row`, `toast_sign` in `app/pages.c`; faces H19 / R19 in `tools/gen_font.py` (capitals only). Count-in and "Play a note" rows are unchanged.
- Claude's choices (tell the user): START "pattern" on the song with no block at the cursor plays from the cursor's bar; the second part of a message is capitals at 19 px (no lower case face); the old shared START is gone (0.19 projects keep their value only for the song).

## REC as a switch (the user's spec, 2026-12-09; version 0.16, branch `rec-switch` off `seq-hold-free`)

- **The spec.** Steps: keys only play unless REC is on; REC on + stopped = a key draws / removes at the playhead, no advance; REC's knobs: QUANT gone, **+STEP** (0 / 1, default 0) in its place; REC on + PLAY = record (no holding); REC click while playing turns recording on / off without a restart. Song: REC with no block under the cursor = "PATTERN NOT SELECTED"; on a block = play (count-in), loop that block, record into it, stay on the song, MODE as set; the same while the song plays; REC again = stop recording, the song plays on.
- **Built and packaged as 0.16 on 2026-12-09 while the user was away; the user flashed it: "working nicely".** Identity FM-1_10001600, build id F5E241F5; installer `app/build/site`, way back `app/build/site-0.15`. All tests pass (new: `recswitch.xy`; 3 skipped lines: no node / emcc), update-path tests also run on the package; image 581,496 of 597,948 B, RAM free 1,720 B. +STEP is `proj.rsv[3]` bit 128 (`REC_STEP`, unused before, so no format bump).
- **Claude's choices (tell the user, they may change them):** REC+PLAY still records; armed + PLAY starts at step 1 (as REC+PLAY did); stop turns REC off; entering the song page disarms; on sound pages a stopped REC writes nothing on T1-T8 (the old step record is now only COND / THROW); on sound pages while playing, holding REC still records while held (knob punch-in) and a click latches; on Steps and the song, holding REC only shows the settings; song playing elsewhere: the jump to the block is at the next bar line (`seq_rec_block`, `rec_pend`); while the song records, its cursor and blocks are locked; REC off while waiting for a "first note" stops the transport; +STEP moves one step even after a length set with ALGO.
- Known limit, unchanged: in a block loop, MODE extend / auto cannot grow a pattern past its block.

## START knob, and the cursor apart from the playhead (the user, 2026-12-09; version 0.17, same branch `rec-switch`)

- The user flashed 0.16 ("working nicely") and asked: (1) CLICK, COUNT, MODE off the REC knobs into the SEQ / Song SEL lists; a **START** knob: "Song / Pattern" or "Bar" (where a take starts); song start with no block at the track's bar 1 = the "no pattern" toast. (2) While playing, the Steps cursor decoupled from the playhead, so notes can be edited (e.g. moved).
- **Built and packaged as 0.17; the user flashed it** (problems found: see "Fixes after 0.17"). Identity FM-1_10001700, build id 9B8DF4ED; installer `app/build/site`, way back `app/build/site-0.16`; all tests pass (3 skipped lines: no node / emcc), update-path tests also run on the package; image 582,064 of 597,948 B, RAM free 1,720 B. REC held: KNOB 1 START, KNOB 2 +STEP (song page: START only); KNOBs 3-4 empty. SEL "record" section: CLICK, COUNT-IN, REC MODE. START is `proj.rsv[RSV_REC]` (byte 9, unused before) bit `REC_TOP`; no format bump.
- Claude's choices (tell the user): START defaults to **bar**; it applies only to takes that start from stopped (playing: 0.16's behaviour); song "bar" starts at the cursor's bar inside the block and loops the whole block; song "song" moves the cursor to bar 1; while playing the grid follows the playhead until the cursor is moved, then stays with it until the stop; keys still do not write at the cursor while playing (REC off: audition; REC on: live take at the playhead).
- `roll_at` is now the cursor, `roll_head` the playhead, `roll_view_at` what the grid follows (`ui.roll_free`). Test `recstart.xy`.

## Fixes after 0.17 (the user, 2026-12-09; version 0.18, same branch `rec-switch`)

- The user flashed 0.16 / 0.17 and reported: playback at double speed while the click was right; START on Steps always from step 1; the playhead jumping somewhere random on PLAY with a 1-bar count-in; live-recorded note lengths ending part-way through a step.
- **Double speed was not a bug in the clock:** the pattern's SCALE was "1/2" (reproduced: SEL on Steps, SCALE was the first row, one ALGO click). SCALE now sits after QUANT / GATE / SHAPE. Projects keep the "1/2" until the user sets SCALE back to "1" (per pattern).
- Fixed: START "bar" is the grid's 16 steps at any SCALE; a block shorter than the pattern is stretched to the pattern's bars when playing / recording **from Steps** (the Song page still loops the block); the count-in / first-note wait shows the playhead at the start step.
- Live record: QUANT now also pulls lengths to whole steps (100: whole, one step stored as 0 like a hand-written note; 0: as played). T1-T8 only.
- Note: blocks do not follow a pattern's LENGTH when it is changed on Steps (BARS on the song sets it). Not asked to change.
- **Built and packaged as 0.18; the user flashed it: "It works".** Identity FM-1_10001800, build id 46045304; installer `app/build/site`, way back `app/build/site-0.17`; all tests pass (3 skipped lines: no node / emcc), update-path tests also run on the package; image 582,200 of 597,948 B, RAM free 1,720 B. Test `recfix.xy`.

## Song START gets "pattern" (the user, 2026-12-09; version 0.19, same branch `rec-switch`)

- The user: the Song page's START should also offer "pattern", between "song" and "bar" (the block under the cursor, from its beginning). The last piece of this round of recording work.
- Built and packaged as 0.19 (identity FM-1_10001900, build id 14B87893; installer `app/build/site`, way back `app/build/site-0.18`; all tests pass, update-path tests also run on the package). `proj.rsv[RSV_REC]`: `REC_TOP` (song), new `REC_PAT` (pattern), neither = bar; one setting for both pages (the pattern editor shows "pattern" for either, and turning there does not turn "song" into "pattern"). No format bump.

## SEQ-hold knobs freed (the user, 2026-12-08; version 0.15, branch `seq-hold-free` off `song-groove`)

- After having them explained, the user chose: nothing on the knobs while SEQ is held (song and pattern editor alike, all four free for future editing features); QUANT on REC held (knob 3) and in the editor's SEL list; GATE and SHAPE in that SEL list.
- **Built as 0.15; the user flashed it: "working as expected" and had it committed on `seq-hold-free` and pushed to `origin`** (commit 8b7895e; further pushes still need their say-so) (identity FM-1_10001500, build id 84A937F9; installer `app/build/site`, way back `app/build/site-0.14`). All tests pass (3 skipped lines: no node / emcc); image 580,328 of 597,948 B, RAM free 1,720 B. No project format change (still 40).
- `P_BAR` and `bar_knob` stay: the SEL list's three rows are made from them. Older notes that say "SEQ held: QUANT, GATE, GROOVE, SHAPE" are out of date.

## One groove for the song (the user, 2026-12-08; version 0.14, branch `song-groove` off `ui-header`)

- The user's spec: no per-pattern groove amount; the song's SEL list has GROOVE AMOUNT under GROOVE TYPE; every pattern follows those two.
- **Built as 0.14; the user flashed it, said "working great" and had it committed on `song-groove` and pushed to `origin`** (further pushes still need their say-so) (identity FM-1_10001400, build id 030CAD6B; installer `app/build/site`, way back `app/build/site-0.13`). All tests pass (3 skipped lines: no node / emcc); image 580,360 of 597,948 B, RAM free 1,720 B.
- Format 40: `proj.groove_amt` (the old unused `swing` byte). Older projects take the first amount set, T1's patterns first (`groove_one` in `app/project.c`; test `migrate40.xy`). 0.14 projects do not open in 0.13.
- Knobs left empty by it: knob 3 with SEQ held on the roll; knob 4 on the aux tracks' step page. The amount has no undo (like tempo and type).
- The simulator's `pat ... GROOVE` argument now sets the song's amount.

## About the user

- New to GitHub and the terminal. Explain things simply, in plain language, and say what a command does before running it.
- **Ask before installing anything**, and **ask before changing anything outside this folder** (this includes WSL's home folder, `~/.jieli`, `~/fw-AC79_AIoT_SDK`, system packages, and git/global settings).
- **Never commit or push to GitHub without asking first.**
- When explaining how a feature works: short, plain, the labels as the screen shows them, and concrete steps to try. No metaphors (they made it harder, 2026-12-13).

## The project

- This is the user's fork of Loom-8 (upstream: `charlesvestal/fm1-loom`; the fork's remote is `origin` = `soojooko/fm1-loom`), a GPL-3.0 firmware for the M-VAVE FM-1 synth. It is for the user's own use.
- Build system: see `BUILDING.md`. `./build.sh` runs `base/tools/build.py` (fm1-base, a git submodule in `base/`, with felucca-bsp inside it as `base/bsp`), driven by `app/fm1.toml`. Output goes to `app/build/` (`loom.fwsc` is the installable package).
- Needs the JieLi toolchain (`~/.jieli/toolchain`) and three files from the JieLi AC79 SDK (`~/fw-AC79_AIoT_SDK`) -- neither is in this repo.

## Environment

- Windows 11, with the project in a Windows folder: `C:\work\AI\FM1\fm1-loomy` (in WSL: `/mnt/c/work/AI/FM1/fm1-loomy`).
- Builds run in **WSL2 Ubuntu** (x86-64, so the JieLi toolchain runs natively and Docker is not needed).
- Because the source is under `/mnt/c`, flag any build problem that may come from that: slow file access (a build can be much slower than on WSL's own disk), CRLF line endings on scripts (`core.autocrlf` is `true` here), missing executable bits, file-locking or case-sensitivity oddities.

## How to build and test (verified working, 2026-12-06)

All tools live inside the project, in `base/.toolchain/` (git-ignored); nothing is installed in WSL's home except `python3-pil` and `libraqm0` (apt). `app/fm1.toml` sets `toolchain = "open"`, which BUILDING.md does not mention: the build needs the open pi32v2 LLVM too. With JieLi's compiler alone the image is ~22 KB too big for the app slot.

- JieLi toolchain: `base/.toolchain/jieli/toolchain` (pinned, from `base/tools/setup_toolchain.sh`)
- AC79 SDK's 3 files: `base/.toolchain/ac79-sdk/cpu/wl82/tools/{uboot.boot,cfg_tool.bin,cfg/eq_cfg_hw.bin}` (fetched directly from Gitee's raw URLs because the sparse `git clone` hung; SHA-256 match `SDK_SHA256` in `base/tools/build.py`)
- Open compiler: `base/.toolchain/pi32v2-llvm/pi32v2-llvm-23.1.6-2-linux-x64/bin` (GitHub jvitkauskas/pi32v2-llvm, hash-checked)

Run from WSL (Ubuntu), in `/mnt/c/work/AI/FM1/fm1-loomy`:

```sh
export AC79_SDK=$PWD/base/.toolchain/ac79-sdk
export JIELI_TOOLCHAIN=$PWD/base/.toolchain/jieli/toolchain
export FM1B_OPEN_TC=$PWD/base/.toolchain/pi32v2-llvm/pi32v2-llvm-23.1.6-2-linux-x64/bin
sh ./build.sh            # about 25 s; output app/build/loom.fwsc
sh tests/run_tests.sh    # about 6 min; 161 ok, 3 skipped, all passed (0.45)
```

- From Windows, Claude runs it as `MSYS_NO_PATHCONV=1 wsl.exe -d Ubuntu -- bash -s <<'EOF' ... EOF` (a heredoc on stdin; `$vars` inside `bash -c '...'` get eaten).
- The test run skips the browser emulator and DSP-fingerprint tests (no Node/emcc; no `dsp_hash.sh save` reference yet). Before changing DSP code, run `tests/host/dsp_hash.sh save`.
- On `/mnt/c`: `mv` of a directory can fail with "Permission denied" (Windows locking); unpack into the final folder instead. Builds were not slow.
- 1,656 B of RAM must stay free (how much is free now: "Where things stand").
- The simulator: `sh ./build.sh --host`, then `app/build/host/loom_host SCRIPT.xy OUTDIR` (screenshots with `shot`). `app/build/tests/*.log` keeps logs of deleted tests: clear them before reading failures from them.

## The device

- The user's FM-1 holds no data they need, and they can restore the stock firmware at any time.
- **Do not flash the device.** The user flashes from Windows themselves. Claude only builds the firmware.

## Safety rules for firmware changes (do not break these without asking)

- **Never change the loader, the hardware layer or the memory layout**: `base/` (fm1-base, felucca-bsp), `app_end` and the other layout values in `app/fm1.toml`, the update loader. Changes belong in `app/` (UI, sequencer, project format).
- The user's flashing steps and recovery gestures are in `FLASHING-CHECKLIST.md`. The user says they already installed m-bootloader (open bootloader, replaces M-VAVE's; hold PLAY at power-on for its recovery menu; confirmed 2026-12-06: PLAY at power-on shows its page). Never tell them to tick the m-bootloader box again, and don't suggest "Back to the stock firmware" casually: it puts M-VAVE's bootloader back and removes that safety net.
- Before any change that moves the firmware near its limits, check the build's size lines (image limit 597,948 B; RAM spare at least 1,656 B). A build that fails its checks must never be offered for flashing.
- Changing the saved-project format (scenes to patterns): bump the project format version and add a migration for older projects, as the project's earlier `migrate*.xy` tests do.
- Work on a git branch, not `main`. Never commit or push without asking.
- Before the user flashes, tell them what changed, what to try first, and how to go back.

## The user's goals (details to come)

1. Make the UI text bigger, and redesign the labels that take up too much space.
   **Spec so far (the user, 2026-12-07)**, for the pages with 4 big values (the 4 knobs) and a hint strip along the bottom:
   - Remove the bottom strip of keybind hints (`draw_footer`, `page_footer`, `enc_line` in `app/pages.c`), **but record what it said first** so it can be recalled (record the texts, with the page each belongs to).
   - Move the 4-knob panel to the bottom of the screen; the freed space goes to the rest of the page.
   - Make the knob panel about 20 % taller. Use the extra height for bigger gaps between a knob's label, its value and its value bar (on parameters that have a bar).
   - The value bar gets 50 % less height (now 6 px: `knob_bar` in `app/pages.c`).
   - Where the code is: `BANDS[3]` and `knob_large` / `knobs_paint` / `draw_knobs` in `app/pages.c`. Screen is 240x240. Normal: knobs at y 158, 50 tall; hints at y 208 and 224 (16 px rows). Large type (Setup > SEL > LARGE TYPE): knobs at y 136, 72 tall; Steps page in large type has one hint row. Both type sizes need handling.
   - **Answers (2026-12-07):** normal type only (the user doesn't use large type; leave it working, don't polish it); remove the footer on every page; a cheat sheet for the hints will be made later. Branch `ui-bottom-knobs`: hint text recorded in `docs/HINTS-REMOVED.md`; the text generators (`page_footer`, `enc_line`, `slot_hint`, `ctl_len`) are KEPT because the screen reader (ui.c `speak`) reads them aloud; only the drawing (`draw_footer*`, `bot_*`) is deleted. Normal band is now `{24, 24, 120, 166, 14, 180, 60, ...}`: a free 22 px between the page (ends y 144) and the tag; knob panel y 180..240, 60 tall; `KN_LBL/KN_VAL/KN_BAR` set the spacing; bar 3 px. `draw_foot_blank` clears what a list leaves below it. The yes/no question's answer keys (`SEL yes`, `HOME no`) were only in the footer: now unshown.
   - **Round 2 (2026-12-07), user chose variant A:** no grey panel (normal type only), labels in capitals (a label too wide gets its letters 1 px closer: `loom_track`), cells' content 54 px wide (`KN_W`; values 50, `KN_V`), bar 52 px, band 54 px tall at y 186, breadcrumb/divider row at y 172 (must stay), thin lines between cells (`KN_SEP 1`), `KN_LBL 3 / KN_VAL 17 / KN_BAR 47`. Version 0.2 built (identity FM-1_10000200, build id 9875EB6B), 161 tests pass; flash with the local installer (see FLASHING-CHECKLIST.md). Not committed.
   - **Round 3 (2026-12-07):** the divider row above the knobs (normal type) is now text-free: one 4 px line across the screen (`KT_*` in `draw_tag`), one equal segment per page of the page group (`group_n`), current page bright (`K_TEXT`), others grey (`K_LINE`), a lone page grey. Version 0.3 built (identity FM-1_10000300, build id A99291FF), 161 tests pass. Large type's tag is unchanged. Not committed.
   - Earlier open questions (now answered): which type size the user uses; what pages without knobs (Arrange, lists, cards) should show at the bottom; where messages go.
   **Controls change (the user, 2026-12-07): BUILT and tested on branch `controls-select-algo` (off `ui-bottom-knobs`, which holds commit ae8fc9e).**
   Status: 162 tests pass (161 + `pagebuttons.xy`), image 594,832 B. NOT committed. 0.4 package built (identity FM-1_10000400, build id 18F857EF, installer site in `app/build/site`); the user has not yet reported flashing it. `ui-bottom-knobs`'s notes above saying "not committed" are out of date (it is committed).
   Still stale: `docs/MANUAL.md`'s tutorial and page text (only its control table was updated), `tests/fixtures/make_*.xy` and `tools/demos/*` (they still turn SELECT for pages and ALGO for tracks; not run by the tests).
   Correction to the note below: an engine change IS undoable (HOME+REC; `holdedit.xy` checks it).
   **Added later 2026-12-07 (built, 162 tests pass, image 595,196 B of 597,948; 0.5 built: identity FM-1_10000500, build id F1863387; the user flashed it, said it works, and had it committed on `controls-select-algo`, which supersedes "NOT committed" and the 0.4 note above):**
   **Backup (2026-12-07):** `ui-bottom-knobs` and `controls-select-algo` pushed to `origin` (the user's PUBLIC fork), with the user's OK after being told their name and Gmail show in the commits. The user chose to leave the fork public for now. Further pushes still need their say-so. with any page button held, ALGO moves through that button's pages, wrapping both ways (`held_page_turn` in `app/ui.c`); it wins over lists and the Engine page's engine change; from another group it enters the group first; with a step held it turns the lock editor's pages. The user's plan: SELECT moves vertically (rows, e.g. tracks), ALGO horizontally (e.g. song position). The user does not want a plain button hold used for "go to page 1" (hold may get other uses; today a ~1 s hold shows a help card).
   The spec as built:
   - Remove page selection from the SELECT knob. Instead each page-group button (HOME, SEQ, EDIT, ENV, FX, LFO, ARP, GLO) cycles to the next page of its group with each tap while you are in that group (wraps; from another group it still goes to the group's first page; GLO still returns to its last page from another group). Code: `page_button` / `page_turn` in `app/ui.c`. In the lock editor (a step held + EDIT/ENV/FX/LFO), pressing the same button again advances the module's page (that was SELECT's job there too).
   - SELECT then does what ALGO did: step through tracks (`track_step`). HOME-held tempo and list-row movement stay on SELECT.
   - ALGO is then free for the user's own plans. Exceptions the user confirmed: inside an open SEL list ALGO still changes the highlighted row's value (`list_change`); on the Engine page (P_ENGINE, a non-aux track) ALGO changes the engine directly, with no EDIT hold (the user's idea; `A_ENGINE` replaces the sound with the new engine's first preset, so a stray turn loses the sound; not undoable as far as checked). Hold EDIT on a kit's EDIT pages stays: keys play instead of writing steps (`kit_edit_steps`).
   - Also update the spoken/help texts that say SELECT page / ALGO track (`enc_line`, `page_footer`, `CARD`, `docs/MANUAL.md`) and `docs/HINTS-REMOVED.md`.
   - Tests: 92 of 126 `tests/scenarios/*.xy` use `turn SELECT` (257 times, mostly page turns) and `turn/spin ALGO` (191 times, mostly track steps); they need converting, and the new mapping needs its own tests.
2. Replace the scene-based song building with patterns placed directly on tracks, like a classic DAW. (Design agreed 2026-12-08: "Song on SEQ, no scenes" below.)

## SEQ as a piano roll (the user's spec, 2026-12-07; built as 0.6, see the end of this section)

Same LOOM-8 patterns underneath; only the way they are entered changes.
- Left rail: a piano keyboard (white and black keys) on instrument tracks; the drum sounds' names on drum tracks.
- Grid: 16 step columns; 13 rows on instruments (just over an octave); 11 rows on drum tracks (all the sounds).
- On the SEQ screen SELECT picks the row (not the track): the selected row stays centred and the grid scrolls; near the top or bottom of the range the grid stays put and the selection moves.
- ALGO moves a step-wide, semi-transparent white playhead, a step per click; it is where PLAY starts from (`seq_start_at` already exists), where a note is placed or edited, and it scrolls the grid for patterns over 16 steps.
- Mockups (hand-drawn, not firmware): `app/build/mockups_roll/` (A knobs kept, 11 px rows; B no knobs, 16 px rows; C drums).
- Facts that constrain it (`app/seq/pattern.h`): a step holds at most 4 notes, which share one velocity, length, nudge, chance and tricks; a kit step holds any of 11 sounds as bits, sharing the same; patterns are up to 256 steps; about 2.7 KB of flash free and no spare RAM.
- **The user's answers (2026-12-07):** (1) a key of the FM-1's keyboard writes its note at the playhead, again removes it; a drum's black key likewise. (2) No track switching needed on SEQ for now (they go to HOME); maybe later hold SEQ + SELECT. (3) The knobs stay as they are today on this page (PATTERN, LENGTH, SCALE, GROOVE), so layout A; contextual knobs maybe later. (4) The keyboard is no longer a mini step sequencer: it adds notes at the playhead. (5) The playhead follows the music; on stop it returns to where it was before playing (to be revisited with use). (6) Piano roll on the sound tracks T1-T8 only; the aux tracks (COND, THROW, ...) unchanged for now (so the step-grid code stays for them).
- **Confirmed by the user 2026-12-07** ("yes", to building it in a new session with these suggestions): selected row is for scrolling/highlight only, and pressing a key moves it to that note; build order: measure and free space, draw grid and rail and show simulator screens, SELECT scroll and ALGO playhead, note entry and length, play from the playhead, tests and a package (next version 0.6). And: hold a note key + ALGO sets its length; several keys at once = a chord on that step (4 max); stopped, keys write, hold SEQ to play without writing; playing, keys just play unless recording; OCT shifts the keyboard's octave and the grid follows; step features reached by holding a step (velocity, chance, locks, tricks, chord mode) have no home on T1-T8 for now.
- **BUILT (2026-12-07, branch `seq-piano-roll`; all of it, up to 0.10, committed and pushed to `origin` on 2026-12-07 at the user's request; not merged into `main`, so start new work from this branch): 0.6, which the user flashed and said "looks good"; then 0.7** (identity FM-1_10000700, build id 44D89569; installer `app/build/site`, way back: `app/build/site-0.6`, older `app/build/site-0.5`), **not yet flashed**. 0.7 tests: 159 ok, 4 skipped (no node / emcc / dsp reference). Image 592,460 of 597,948 B, RAM free 1,680 B.
  - 0.7 (the user's suggestions): the grid scrolls a step at a time instead of paging by bar; the playhead moves freely between visible columns 5-14, past them the grid scrolls (not past the pattern's ends), playing too; the stop restores the view (`roll_follow`, `ui.roll_first`/`roll_kept`). Brighter line (K_DIM) at each bar. Test `pianoscroll.xy`.
  - **0.8** (flashed; the user: "perfect - its looking good"): after flashing 0.7 the user asked for the right margin to match the left, so the playhead moves between visible columns **5-12** (not 5-14): 4 cells on each side before the grid scrolls. Way back: `app/build/site-0.7`. 159 tests ok.
  - **0.9** (flashed; the user: "Works well"; identity FM-1_10000900, build id CE4245FB; way back `app/build/site-0.8`; 159 tests ok, image 592,552 of 597,948 B, RAM free 1,680 B). The user's knob rule: **PRESETS** is the preset of what is on screen (on the piano roll: the track's sound; a drum track: the next kit, `kit_turn`), and **a page button held + PRESETS** turns its pages (this replaces page button + ALGO above). **ALGO** is contextual: HOME held = scenes, SEQ held on the roll = the playhead a bar, any other page button held = nothing. No help card when SEQ is held on the roll. FX, Filter, Mix, Arrange, MOD pages keep their own PRESETS job.
  - **0.10** (built 2026-12-07, not yet reported flashed; identity FM-1_10001000, build id B257C014; way back `app/build/site-0.9`; 159 tests ok, 4 skipped; image **587,624** of 597,948 B = 10,324 B free; RAM free 1,680 B). The user's two changes: the **help cards are gone** (a long hold still makes the release do nothing; texts in `docs/HELP-CARDS-REMOVED.md`, hint strip texts in `docs/HINTS-REMOVED.md`), and **SEQ + ALGO stops at the first and last step** (`roll_jump`; plain ALGO still wraps, and so does a drum track's OCT bar jump).
  - **The user's plans (2026-12-07):** to change completely how HOME works and **get rid of scenes completely** (so HOME + ALGO for scenes is temporary). Fits goal 2.
  - The user runs the installer's web server from an **Ubuntu terminal**: `python3 -m http.server 8000 --directory /mnt/c/work/AI/FM1/fm1-loomy/app/build/site` (no `wsl` prefix; give it in a `text` block, not `powershell`).
  - Large type is switched off at compile time (`LOOM_LARGE_TYPE 0` in `app/gfx_loom.c`; the user OK'd it), its setting hidden, its test runs removed. Screen reader kept (help cards removed later, in 0.10).
  - Code: `roll_page`/`roll_at`/`roll_find`/`draw_roll` in `app/pages.c`; `roll_row`/`roll_move`/`roll_write`/`roll_key`/`roll_length` in `app/ui.c`. Test: `tests/scenarios/pianoroll.xy`.
  - Choices made while building (tell the user if revisiting): a key on a note that is sounding under the playhead removes that note (also mid-way through a long one), at the key's release; a drum's white keys write too (any key writes what it plays); notes on one step share a length; OCT on a drum track = a bar back/on; step record replaces the step (as before) starting at the playhead; PLAY twice quickly = from the top; REC+PLAY live record still starts at step 1.
  - Tests: the simulator has `grid 1` (host build only, no firmware bytes) giving T1-T8 the old grid; 32 of 128 scenarios use it (30 whole, `midisteprec`/`pagebuttons` in part), mostly testing held-step features that have no UI on T1-T8 for now. When those get a home, move the tests to it.
- Earlier open list (now answered or covered above): how to place/remove a note; how to change track on SEQ (proposed: hold SEQ + SELECT); what the knobs show; the existing white-key step features (step edit, locks, tricks, chord mode, step record); playhead while playing and after stop; layout A or B.

## Song on SEQ, no scenes (the user's spec, agreed 2026-12-08; built as 0.11; next version 0.12)

**The user's direction (2026-12-08): the song screen and the piano roll are one family.** "Aim for as much cohesion and unified UI as we can between these two screens": patterns on one, notes on the other, both are blocks; later features (move, copy ...) should work the same on both. The user wants memory used efficiently and will accept design changes for it; measured: sharing the two editors' drawing code would save only about 150-300 B of flash and no RAM (`draw_roll` 1,270 B, `draw_song` 952 B), so it was not done.

**Added and built 2026-12-08 (after the first screenshots; `tests/scenarios/songscreen.xy`, `movenotes.xy`; flashed as part of 0.11)**
- One scrolling rule for both (`view_follow`): the cursor moves freely in the middle half, a quarter of the columns each side (4 of 16 steps, 2 of 8 bars).
- Knobs. Song: PATTERN, BARS, **MOVE**, (empty). Piano roll: PATTERN, LENGTH, **MOVE**, (empty; SCALE went into the editor's SEL list, the user's choice). **GROOVE is with SEQ held** on the roll: QUANT, GATE, GROOVE, SHAPE. The song's SEQ-held knobs are empty. The held set shows after 300 ms (`SEQ_ALT_MS`) or at once when used; releasing then changes no page. The aux tracks' step pages keep PATTERN, LENGTH, SCALE, GROOVE.
- MOVE: the note (a drum's hit) or block under the cursor, a step / bar a click, the cursor with it; stopped by another one on its row or by the ends; roll: stopped playback only. A note passing through a step it shares shows that step's length and velocity (the data model has one per step) and gets its own back past it; stopping there keeps the step's. Drum sounds' own velocity, chance, tricks and pitch move with the hit; parameter locks stay (they are automation).
- Song controls: SELECT T1-T8, ALGO a bar (SEQ held: 4), clamped at the ends; PATTERN places / changes / removes (a block still at its pattern's length follows the new pattern's), BARS resizes from the start, the cursor kept on the block.

**BUILT: 0.11 (2026-12-08). The user flashed it, said it works and had it committed on `song-on-seq` and pushed to `origin` (commit 5e54a1e; not merged into `main`: start new work from this branch). Further pushes still need their say-so.** Identity FM-1_10001100, build id 7858573D; installer `app/build/site`, way back `app/build/site-0.10`. All tests pass (157 ok, 3 skipped lines: no node / emcc); image 580,604 of 597,948 B, RAM free 1,720 B (64 B over the 1,656 kept). Projects saved by 0.11 (format 39) do not open in 0.10.
- Since the first screenshots: SCALE moved off knob 4 into the editor's SEL list (the user), the song's SEL list (PLAY FROM TOP, LOOP FROM / TO HERE, LOOP, AT END, TEMPO, GROOVE TYPE, CLEAR SONG), the editor opens the block at the song cursor, `migrate39.xy` (fixture `store_v38.bin` from a 0.10 build), the tests converted (scene-only ones deleted).
- HOME held + KNOB 1 on the HOME page = tempo in tenths.
- Known limits / not done: browser export code changed but never built (no emcc); live record with EXTEND cannot grow a pattern past its block; parts of `docs/MANUAL.md` outside the song chapter and control table still describe scenes and old knobs, and `docs/img` has no new screenshots; PRESETS does nothing on the song screen; spoken hints still say "hold a button for help".
- Done: format 39 + migration (`song_from_scenes` in `app/project.c`), `song_t` in `app/seq/pattern.h` (11 rows x 128 bars in the old scenes' and song's place; saved length `PAT_SAVE` is 4 B shorter to tell formats apart), the sequencer (`arr_apply`, `song_wrap`, `seq_start_song`, `seq_start_block`), scenes / Song slots / risers removed everywhere, the song screen (`draw_song` in `app/pages.c`), a blank HOME.
- Claude's choices while building (tell the user): while the song has no blocks, every track plays its chosen pattern (as before scenes went); PLAY on other pages does what the last SEQ page would; the power-on page is still the piano roll; old projects: a pattern with nothing in it gets no block.

Goal 2. Scenes and the Song page go completely; patterns are placed directly on tracks, like a classic DAW. It lives on **SEQ, not HOME** (the user: semantically it is sequencing, and it frees HOME for later features). Mockups (hand-drawn): `app/build/mockups_home/` (`song_agreed.png` is the song screen; `seq_sheet.png` shows the page flip, but its song knobs and the earlier `home_*.png` are superseded). Work on a new branch off `seq-piano-roll`.

**SEQ's two pages**
- A tap on SEQ from elsewhere opens page 1, the song; again, page 2, the piano roll (the usual page cycling). If two taps to the roll annoys the user, later: remember the last SEQ page, as GLO does.
- Page 1 (song): rows **T1-T8 only**, 8 bars across, a bar ruler, blocks in the track's colour with "P1".."P8", a cursor (one bar of one track), the playhead line, the looped stretch marked on the ruler. SELECT = track (vertical), ALGO = bar (horizontal); the view scrolls.
- Page 1's knobs: **KNOB 1 PATTERN** and **KNOB 2 BARS**, nothing else. KNOBs 3-4 and all four SEQ-held knobs stay **empty on purpose**, kept for later editing features. Everything infrequent goes in the **SEL list**.
- Placing is by knob only (the keys just play the track's sound): PATTERN at the cursor "-" (empty) or P1..P8; turning it on an empty bar places a block, on a block changes the whole block's pattern, to "-" removes the block. BARS = the block's length from its start.
- Page 1's SEL list: TEMPO, GROOVE TYPE, AT END (loop / stop), LOOP FROM HERE, LOOP TO HERE, LOOP on/off, PLAY FROM TOP, CLEAR SONG (asks), ALL NOTES OFF, RANDOMIZE PRESETS.
- Page 2 (piano roll): as built in 0.10, knobs PATTERN, LENGTH, SCALE, GROOVE. **SEQ held: the knobs become QUANT, GATE, GROOVE, SHAPE** (today's "Steps 2" page, which goes away as a page). The knobs swap only after a short hold (no flicker on a tap), and releasing SEQ after a knob turn must not change page. SEQ held keeps its other jobs (ALGO a bar, OCT the pattern's octave, keys play without writing, PRESETS turns the page).
- The roll edits the block under the song cursor on that track, its playhead starting at the cursor's place in it. Its PATTERN knob only chooses what is being edited; it never changes the song (placing is page 1's job). On an empty spot it picks any pattern without placing it.

**PLAY (the user's choice)**
- Page 1: the song from the cursor's bar. With LOOP on, it loops the marked stretch (**loop a stretch is wanted in the first version**).
- Page 2: loops the block being edited (an empty spot: the pattern's length in whole bars), the other tracks playing what they have there, starting at the playhead. The edited track plays the pattern on screen.

**Details confirmed by the user 2026-12-08** (building started that day on branch `song-on-seq`, off `seq-piano-roll`)
- A new block is as long as its pattern in whole bars (at least 1), shorter if the next block is closer.
- Song page, SEQ held + ALGO: 4 bars.
- The scenes' note mutes (black keys) go; muting live is the Mix page's mutes only (it has kit-sound mutes too), and silence in the song is an empty stretch. (Claude's call for MIDI CC 9: it follows the Mix mute.)
- HOME for now: **nearly empty** (the top bar and a blank screen). Its held shortcuts stay (undo, redo, HOME+SELECT tempo, throws; HOME+ALGO scenes goes).

**CO, TH, MD, WEAVE (aux tracks): no rows in the song** (agreed). Their features stay; each plays one pattern of its own, chosen on its page, through the whole song, so they cannot be arranged for now. Conductor key and scale: one for the project. Memory is reserved for CO/TH/MD rows later.

**Goes:** scenes (32), the song slot list, risers and their tail, LOOP LEAD-IN / loop-a-change, SWITCH SCENES AT, COPY/PASTE/CLEAR SCENE, scene switching over MIDI (Program Change, ch 11 notes 36-67) and SCENES OUT, "N scenes" in GLO's project list (show bars or nothing), the "S1" in the header. **Changes meaning:** the FILL / LAST step conditions ("the bar before a scene change") become the last bar of the track's block.

**Wanted later, not in the first version** (plan for the room, do not build): move blocks along a track and between tracks; delete, duplicate, copy, paste; a track colour picker from the existing theme inks; more knob functions on page 1. Note for the user: patterns belong to a track, so moving a block to another track means copying its notes into a free pattern of that track. There are 8 patterns per track.

**Facts and constraints** (measured on 0.10)
- RAM free 1,680 B, 1,656 must stay (about 24 B spare); image 587,624 of 597,948 B. `pats` is in the pool, so it must not grow.
- Reuse `scene[32]` (832 B) + `song` (132 B) + `scene_mod[32]` (32 B) = 996 B (`app/seq/pattern.h`; `scene_mod` is not next to the other two: `hit`, `mod` come between).
- Proposed store: 4 bits per bar per row (0 empty, 1-8 a block starts with P1-P8, 9 it goes on), 11 rows x **128 bars** = 704 B (about 4 min at 120 BPM). The other 292 B: loop from/to, at-end, the aux tracks' pattern choices, and spare for track colours and later features (so they need no second format change).
- Undo: `U_ARR` in `app/ui.c` (song + scenes + weave) becomes the arrangement.
- Format 38 -> 39 with migration (`app/project.c`; use `loom_io_buf` as scratch, as `pages_from_old` does): song slots become blocks (muted tracks empty), cut at 128 bars; no song: the starting scene as one block; conductor key and the aux patterns from the starting scene. Lost: risers, scenes not in the song, per-scene key / MOD changes. The patterns themselves are all kept.
- Also touches: `seq.c` (bar_end, scene_read, to_change, riser_plan, cl_*, mod_want), `engine.c` (C_SCENE, riser), `midicc.c`, `render.c` / `web.c` (export renders scenes and slots), `host.c`, the screen reader's texts, `docs/MANUAL.md`.
- Tests built on scenes (`scenes`, `scenesknob`, `sceneclear`, `songprog`, `songend`, `riser`, `loopchange`, `fillcond`, and others in passing) need rewriting or removal; add a `migrate39.xy` and tests for the new screen. Run `tests/host/dsp_hash.sh save` before touching `engine.c`.

**Build order** (check the size lines at each step; offer nothing for flashing until the last)
1. Branch; baseline build, tests, sizes, DSP hash.
2. The store, format 39 and its migration; the sequencer plays the arrangement; scene and Song UI removed; migration tests.
3. The song screen, drawing only: show the user simulator screenshots before going on.
4. Song controls: cursor, PATTERN / BARS, the SEL list, undo.
5. SEQ's page flip, the roll following the cursor, the SEQ-held knobs.
6. PLAY: from the cursor, the roll's block loop, the loop stretch.
7. HOME placeholder, header, MIDI, export, screen reader, manual.
8. Tests, package 0.11 (way back: `app/build/site`'s 0.10 copied to `app/build/site-0.10` first); tell the user what changed, what to try, how to go back.

**Parked, not for this build unless asked:** step features on T1-T8 have no home (velocity, chance, locks, tricks, chord mode); a cheat sheet from the two removed-text docs; `docs/MANUAL.md`'s tutorial and page text, `tests/fixtures/make_*.xy` and `tools/demos/*` still use the old knobs; yes/no questions don't show their answer keys (SEL yes, HOME no); 32 tests still use `grid 1`; contextual knobs on SEQ; SEQ + SELECT to change track.

## Accessibility round (started 2026-12-08, branch `ui-knob-labels` off `song-on-seq`)

The user lists UI tweaks one at a time; mock up in the simulator first (copy of the project in `app/build/mock_labels/`), they pick.

- **0.12 packaged 2026-12-08** (identity FM-1_10001200, build id 353E2EC8; installer `app/build/site`, way back `app/build/site-0.11`; image 580,780 B; update-path tests also run on the package itself), **flashed; the user: "much better/more readable now"** and had it committed on `ui-knob-labels` and pushed to `origin` (commit ccc388f; not merged into `main`: start new work from this branch; further pushes still need their say-so); next version 0.13. (`tools/make_pages.py` always ends with "no app/build/emu/app.wasm" here: the browser pages are skipped, the installer is complete.)
- **Knob labels (in 0.12):** the user chose "bigger bold, same grey" over brighter. Labels now `FONT_B` (15 px) in 58 px (`KN_LW`), 2 px clear of the screen edges; `knob_short` in `app/pages.c` shortens on screen only: KEY TRK, NEW PIT, NEW RHY, OCT DN, LOOP IN, MOD DEC, BIT RATE, HARD (names open to the user's changes). 157 tests ok, 3 skipped; image 580,772 of 597,948 B, RAM free 1,720 B.
- "SEND TO FX II" is dead code: no button path shows FX I's old knob page (its settings are in the FX page's SEL list).
- **Header, 0.13 (2026-12-08, branch `ui-header` off `ui-knob-labels`; flashed; the user: "Both look right" (header and battery; not said which battery states they saw, so charging / full may still want a look); committed on `ui-header` and pushed to `origin` (commit a6b8b7e; not merged into `main`: start new work from this branch; further pushes still need their say-so)):** identity FM-1_10001300, build id 124358D1; installer `app/build/site`, way back `app/build/site-0.12`; 158 tests ok, 3 skipped; image 580,332 B, RAM free 1,752 B; next version 0.14. Meter gone; track = bold number in its colour (CO TH F1 F2 WV MD for aux); `SEQ / STEPS / BAR 1 OF 2` capitals (section bold, rest `LFONT_S` grey; the user chose **15 px** over 19 px / narrow 21 px mock-ups, `app/build/mock_header/`); tempo bold, red while recording; unsaved = small square by the battery; battery = 5 blocks (`batt_state`/`draw_batt`, `hdr_title` in `app/pages.c`; test `header.xy`).
  - The user OK'd switching on fm1-base's `APP_BATTERY_RAW` (`app/app.h`): `plat_battery_raw` / `plat_battery_charging` (P33 power registers, **not measured on an FM-1**). Blocks at raw 531/551/571/591; green when state 2 (top block held back); state 1 and 0 show the level white. **To check on the device:** unplugged level sensible; part-drained and plugged in shows green (if white, the charger flag does not work on the FM-1); full shows 5 white.
- `app/build/tests/*.log` keeps logs of deleted tests; clear them before reading failures from them.

## How recording worked on 0.15 (history; changed by 0.16-0.18, see the sections near the top)

The user wants to tweak recording, **both inserting notes by hand and recording while playing**, in a new session. They have not said what to change: ask, or wait for it. Part of the editor work below.

How it works on 0.15 (T1-T8; check the code before telling the user more):
- **Stopped, on the piano roll:** a key writes its note at the playhead (velocity 100, one step: GATE's length); the same key removes it; a key held + ALGO sets the length; keys held together make a chord (4 at most); SEQ held plays without writing. `roll_write`, `roll_key_up`, `roll_length`, `roll_key` in `app/ui.c`.
- **Step record** (REC tapped while stopped): each note or chord replaces the step at the playhead and moves on. `step_rec_*` in `app/ui.c`.
- **Live record:** while playing, hold REC (`rec_down` / `rec_up`) for as long as it is held; REC+PLAY starts at step 1. Without recording, keys just play. Into the pattern: `rec_key_on`, `rec_key_off`, `rec_count_in`, `rec_go` in `app/seq/seq.c`. Knobs turned while recording are written as locks.
- **Settings** (REC held: knobs CLICK, COUNT, QUANT, MODE auto / overdub / replace / extend): `rec_knob` in `app/ui.c`, `rec_mode`, `rec_settings` in `app/pages.c`. QUANT is per pattern; the others are the project's.
- Tests: `pianoroll.xy`, `liverec.xy`, `recextend.xy`, `recfollow.xy`, `recknob.xy`, `firstnote.xy`, `midisteprec.xy`, `chordmode.xy`, `multistep.xy`.

## The song and pattern editors (the user, 2026-12-08)

**Do not build from the lists below without being asked.**

- Standing direction: the two screens are one family; keep their controls and look unified (see "Song on SEQ").
- How the user likes to work: simulator mock-ups first when it is visual, they pick, then build, test and package; they flash; commit and push only when they say.
- Code: drawing `draw_song`, `draw_roll`, `view_follow`, `roll_find`, `seq_alt` in `app/pages.c`; controls `roll_*` in `app/ui.c` (undo: `U_ARR`); playing `arr_apply`, `song_wrap`, `seq_start_song`, `seq_start_block` in `app/seq/seq.c`; data `app/seq/pattern.h`; migration `song_from_scenes` in `app/project.c`. Tests: `songscreen.xy`, `movenotes.xy`, `pianoroll.xy`, `pianoscroll.xy`, `header.xy`, `migrate39.xy`.
- Known gaps, from the notes above: no copy / paste / duplicate / delete or moving blocks between tracks; step features (velocity, chance, locks, tricks, chord mode) have no home on T1-T8 (about 30 tests still use `grid 1` for them); the SEQ-held knobs (both screens) and the song screen's knob 4 are empty; PRESETS does nothing on the song screen; live record with EXTEND cannot grow a pattern past its block; CO / TH / MD / WEAVE have no rows in the song; SEQ + SELECT to change track was only floated.
- A change to what a project saves needs a format bump (format is 42; see "Where things stand" on old projects).

**Left for the next accessibility pass** (seen, not asked for): small 12 px text on the grids (block names, bar numbers, drum and note names); faint grid lines and black-key rows; the 1 px cursor; black text on dimmed blocks; PATTERN sits very close to LENGTH on the roll.

## Licence

GPL-3.0 (see `LICENSE`, `LICENSING.md`). Keep licence headers and credits when changing files.
