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
   **Added later 2026-12-07 (built, 162 tests pass, image 595,196 B of 597,948; 0.5 built: identity FM-1_10000500, build id F1863387; the user flashed it, said it works, and had it committed on `controls-select-algo`, which supersedes "NOT committed" and the 0.4 note above; not pushed):** with any page button held, ALGO moves through that button's pages, wrapping both ways (`held_page_turn` in `app/ui.c`); it wins over lists and the Engine page's engine change; from another group it enters the group first; with a step held it turns the lock editor's pages. The user's plan: SELECT moves vertically (rows, e.g. tracks), ALGO horizontally (e.g. song position). The user does not want a plain button hold used for "go to page 1" (hold may get other uses; today a ~1 s hold shows a help card).
   The spec as built:
   - Remove page selection from the SELECT knob. Instead each page-group button (HOME, SEQ, EDIT, ENV, FX, LFO, ARP, GLO) cycles to the next page of its group with each tap while you are in that group (wraps; from another group it still goes to the group's first page; GLO still returns to its last page from another group). Code: `page_button` / `page_turn` in `app/ui.c`. In the lock editor (a step held + EDIT/ENV/FX/LFO), pressing the same button again advances the module's page (that was SELECT's job there too).
   - SELECT then does what ALGO did: step through tracks (`track_step`). HOME-held tempo and list-row movement stay on SELECT.
   - ALGO is then free for the user's own plans. Exceptions the user confirmed: inside an open SEL list ALGO still changes the highlighted row's value (`list_change`); on the Engine page (P_ENGINE, a non-aux track) ALGO changes the engine directly, with no EDIT hold (the user's idea; `A_ENGINE` replaces the sound with the new engine's first preset, so a stray turn loses the sound; not undoable as far as checked). Hold EDIT on a kit's EDIT pages stays: keys play instead of writing steps (`kit_edit_steps`).
   - Also update the spoken/help texts that say SELECT page / ALGO track (`enc_line`, `page_footer`, `CARD`, `docs/MANUAL.md`) and `docs/HINTS-REMOVED.md`.
   - Tests: 92 of 126 `tests/scenarios/*.xy` use `turn SELECT` (257 times, mostly page turns) and `turn/spin ALGO` (191 times, mostly track steps); they need converting, and the new mapping needs its own tests.
2. Replace the scene-based song building with patterns placed directly on tracks, like a classic DAW.

## Licence

GPL-3.0 (see `LICENSE`, `LICENSING.md`). Keep licence headers and credits when changing files.
