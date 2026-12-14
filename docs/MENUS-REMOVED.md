# Menu rows left off

Rows taken off a SEL list because they are not used, to be put back if they ever are. The code is all still there.

## Setup's list: Bluetooth, and USB and MIDI (version 0.56, 2026-12-15)

**To put them back:** in `app/pages.c`, change `#define SETUP_BT_USB 0` to `1` and build. Nothing else is needed.

| Group | Row | What it does | A new FM-1's setting |
| --- | --- | --- | --- |
| Bluetooth | BT MIDI | Bluetooth MIDI on or off | on |
| Bluetooth | MIDI DEVICE | the MIDI device connected; SEL chooses one | none |
| Bluetooth | BT AUDIO | Bluetooth audio (headphones, a speaker) on or off | off |
| Bluetooth | AUDIO DEVICE | the device playing; SEL chooses one | none |
| USB and MIDI | USB AUDIO | the level of the audio sent over USB | follows volume |
| USB and MIDI | CLOCK | internal, receive or send | receive |
| USB and MIDI | NOTES | send MIDI notes | on |
| USB and MIDI | CC IN | what a controller's knobs send: absolute or relative | absolute |
| USB and MIDI | CC OUT | send a CC when a knob is turned | on |

(USB HOST is in the code too, but not built.)

- **Nothing is switched off.** USB (updating the FM-1 too), MIDI and Bluetooth work as before, at the settings the FM-1
  last saved. BT MIDI is on unless it was switched off before the row went.
- Since 0.57 the SETUP screen is the projects: its lines for tempo source, CLOCK, notes out, USB audio, BT audio and BT
  MIDI are gone, and so are the CLOCK and NOTES knobs. Putting the rows back gives CLOCK and NOTES again; the screen's
  lines are not put back by it (they are in git: `draw_setup` in `app/pages.c` up to 0.56).
- The manual (`docs/MANUAL.md`, Bluetooth and MIDI) still describes these rows.
- Their tests still run: the simulator's `setupfull 1` shows the rows.
