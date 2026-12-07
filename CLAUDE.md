# CLAUDE.md

Notes for Claude about this project and its owner. Read this first in every session.

## About the user

- New to GitHub and the terminal. Explain things simply, in plain language, and say what a command does before running it.
- **Ask before installing anything**, and **ask before changing anything outside this folder** (this includes WSL's home folder, `~/.jieli`, `~/fw-AC79_AIoT_SDK`, system packages, and git/global settings).
- **Never commit or push to GitHub without asking first.**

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
sh tests/run_tests.sh    # about 5.5 min; 161 ok, all passed
```

- From Windows, Claude runs it as `MSYS_NO_PATHCONV=1 wsl.exe -d Ubuntu -- bash -s <<'EOF' ... EOF` (a heredoc on stdin; `$vars` inside `bash -c '...'` get eaten).
- The test run skips the browser emulator and DSP-fingerprint tests (no Node/emcc; no `dsp_hash.sh save` reference yet). Before changing DSP code, run `tests/host/dsp_hash.sh save`.
- On `/mnt/c`: `mv` of a directory can fail with "Permission denied" (Windows locking); unpack into the final folder instead. Builds were not slow.
- Memory is tight: the build passes with exactly its 1656 B RAM spare; the image is 595,968 of 597,948 B. Any UI/font growth (goal 1) will hit these limits.

## The device

- The user's FM-1 holds no data they need, and they can restore the stock firmware at any time.
- **Do not flash the device.** The user flashes from Windows themselves. Claude only builds the firmware.

## Safety rules for firmware changes (do not break these without asking)

- **Never change the loader, the hardware layer or the memory layout**: `base/` (fm1-base, felucca-bsp), `app_end` and the other layout values in `app/fm1.toml`, the update loader. Changes belong in `app/` (UI, sequencer, project format).
- The user's flashing steps and recovery gestures are in `FLASHING-CHECKLIST.md`. The user says they already installed m-bootloader (open bootloader, replaces M-VAVE's; hold PLAY at power-on for its recovery menu; confirmed 2026-12-06: PLAY at power-on shows its page). Never tell them to tick the m-bootloader box again, and don't suggest "Back to the stock firmware" casually: it puts M-VAVE's bootloader back and removes that safety net.
- Before any change that moves the firmware near its limits, check the build's size lines (image 595,968 of 597,948 B; RAM spare 1,656 B). A build that fails its checks must never be offered for flashing.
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
2. Replace the scene-based song building with patterns placed directly on tracks, like a classic DAW.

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

## Next session (planned 2026-12-07)

**Topic: HOME and the song, without scenes** (goal 2). The user wants to change completely how HOME works and remove scenes; patterns get placed directly on tracks, like a classic DAW. **Discuss and show mockups first; no code until the user agrees on a design.**

1. Read the code and report in plain language what scenes and the Song page hold today (patterns per track, mutes, conductor key, weave, MOD pattern, song slots) and what needs a new home or can go.
2. Measure the room first: RAM is the tight one (1,680 B free, 1,656 B must stay: about 24 B to spare), so an arrangement must reuse the memory scenes and song use now. Flash has about 10 KB free.
3. Agree the HOME screen with mockups. The user's earlier idea: SELECT moves vertically (tracks), ALGO horizontally (song position).
4. Then the saved-project format: bump the version, migrate old projects (scenes to patterns), with `migrate*.xy`-style tests.

**Parked, not for that session unless asked:** step features on T1-T8 have no home (velocity, chance, locks, tricks, chord mode); a cheat sheet from the two removed-text docs; `docs/MANUAL.md`'s tutorial and page text, `tests/fixtures/make_*.xy` and `tools/demos/*` still use the old knobs; yes/no questions don't show their answer keys (SEL yes, HOME no); 32 tests still use `grid 1`; contextual knobs on SEQ; SEQ + SELECT to change track.

## Licence

GPL-3.0 (see `LICENSE`, `LICENSING.md`). Keep licence headers and credits when changing files.
