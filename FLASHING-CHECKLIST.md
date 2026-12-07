# Flashing the FM-1: checklist (for the owner, not part of upstream)

Written 2026-12-06 from the project's own docs (`docs/MANUAL.md` Troubleshooting, `base/web/installer.html`,
`BUILDING.md`). **None of this has been tried on your FM-1 yet.** Claude never flashes the device; you do.

## Update 2026-12-06: the owner already has m-bootloader installed

The owner ticked "Also install m-bootloader" when first flashing LOOM-8. **Confirmed 2026-12-06:** holding PLAY while switching
on shows an m-bootloader page.
That changes the advice in this file:
- **Recovery is better than described below.** With m-bootloader, hold **PLAY** while switching on to open its recovery menu, or
  **REC** for update mode, even when a firmware won't start; the web installer can reach the FM-1 in that mode. So the
  "blank screen, only a Mac or M-FLASHER can help" case should mostly not apply.
- **Do not use "Back to the stock firmware" casually.** The installer says it puts M-VAVE's own bootloader back, which removes
  m-bootloader, i.e. the safety net. Skip step 6 of the rehearsal unless you really want to return to stock.
- **Do not tick the m-bootloader box again**; it is already there.
- **First test (safe, nothing is written):** switch the FM-1 off, hold PLAY, switch it on. A recovery menu should appear. If it
  does, m-bootloader is confirmed. Switch off and on normally to leave.

## Before the first flash (do these once)

1. **Download M-VAVE's stock firmware and keep a copy** (the "go back" file). Link used by the installer page:
   <https://yms-file-store.oss-cn-hongkong.aliyuncs.com/software/firmware/FM-1.fwsc>
   Save it somewhere safe, e.g. `C:\work\AI\FM1\stock\FM-1.fwsc` (outside the git folder or ignored).
2. **Find M-VAVE's own tools on their website** (Downloads, PC Software): M-UPGRADE (the updater) and M-FLASHER. Download them
   now, while everything works. M-FLASHER is the project's named way to rescue an FM-1 that no longer starts, other than a Mac script.
3. Use a **USB data cable**, plugged directly into the PC (no hub). Use Chrome or Edge.
4. Know your **recovery gestures** (from the manual):
   - **Safe mode:** if the firmware crashes twice in a row while starting, the FM-1 starts in SAFE MODE: no sound, USB works,
     so the web installer can still reach it. Press PLAY to try normal start again.
   - **If even safe mode fails twice**, the FM-1 drops into the chip's own update mode (blank screen). The web installer
     can NOT see it then. Only: the Mac rescue script, M-VAVE's M-FLASHER, or a small RP2040 board (FM-1-transporter).
   - Hold **REC** while switching on = the chip's own update mode.
   - While LOOM-8 is running, hold **OCT-** and **OCT+** for 5 seconds = LOOM-8's update mode.

## The rehearsal (the unmodified code, before any of our changes)

1. In the Ubuntu terminal, start a tiny web server for the installer page (from the folder that was built):
   `python3 -m http.server 8000 --directory /mnt/c/work/AI/FM1/fm1-loomy/app/build/site`
2. In Chrome on Windows, open <http://localhost:8000/install/> and allow MIDI when asked.
3. **Do NOT tick** "Also install m-bootloader". It replaces M-VAVE's bootloader (the one piece we do not want to touch yet).
4. Plug in the FM-1, press Install. Do not unplug until the page says Done (can take several minutes).
5. Check it starts, plays, and the screen works.
6. **Go back to stock once:** on the same page use "Back to the stock firmware", choose your saved `FM-1.fwsc`, install.
   Confirm the FM-1 runs the original firmware. Now you know the way back works.

## Every later flash

- Build with `./build.sh --release 0.1` (the installer only accepts a release-style build), then
  `python3 tools/make_pages.py app/build/loom-0.1.fwsc 0.1 app/build/site`, then reload the page and press Install.
- Read what changed first. Flash only after the tests pass. Never unplug while it says writing.
- If the FM-1 crashes, don't switch it off: connect USB and press "Read the crash report" on the installer page first.
