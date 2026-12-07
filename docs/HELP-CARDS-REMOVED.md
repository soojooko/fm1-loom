# The help cards that were removed

Holding a button on its own for about a second (0.9 s) used to bring up a card over the page that explained it. The cards
were removed on 2026-12-07, in version 0.10 (the owner found them in the way). The screen reader read them out, so it
no longer does. Letting go after such a long hold still does nothing, as before.

Their texts are recorded here word for word, by button, with the page each was shown on. Some were already out of date
when removed (they speak of the grid of steps, or of SELECT turning pages). The code was the `CARD` table in `app/pages.c`,
as it was in version 0.9.

## HOME

| Shown on | Heading | Text |
| --- | --- | --- |
| Every page | Arrange | Press white keys for scenes and black keys to mute tracks. Hold HOME and press REC to undo or PLAY to redo. |

Holding HOME never brought its card up on screen (HOME is the shift key).

## SEQ

| Shown on | Heading | Text |
| --- | --- | --- |
| Piano roll (SEQ on T1 to T8); removed first, in version 0.9 | Notes | A key writes its note at the playhead, or takes it away. Hold the key and turn ALGORITHM for its length. Hold SEQ to play. |
| MOD track's Lanes page | MOD lanes | Each lane moves a knob over the pattern's steps. Tap a step for a value, or hold it and turn KNOB 4. SEL adds lanes, SELECT picks. |
| Every other page | Steps | The white keys are the bar's 16 steps. Hold SEQ and play notes, then press steps to write them. Hold several to edit them all. |

## EDIT

| Shown on | Heading | Text |
| --- | --- | --- |
| Steps pages of the conductor, throws and weave | Lock | Hold a step and press EDIT, ENV, FX or LFO to edit that step. Turn a knob to set it. Hold SEL and turn to clear. |
| Slices page | Slices | Press a key or turn PRESETS to choose a slice. Hold its key and press OCT+ to split it, OCT- to merge it back. |
| Every other page | Engine | Press PRESET for the next sound. ALGORITHM picks the engine. EDIT held, PRESETS the page. |

## ENV

| Shown on | Heading | Text |
| --- | --- | --- |
| Mod env 1 and 2 | Mod env | Moves one setting of the sound from the start of each note. Press SEL to set the target, sustain and loop. |
| Every other page | Envelope | Amp envelope, filter, filter envelope, two mod envelopes. On Filter, PRESET changes its type. Kit sound pages come first. |

## FX

| Shown on | Heading | Text |
| --- | --- | --- |
| Every page | Effects | Insert 1 and 2, Sends and Throws. Keys play throws. Press PRESET for the next effect, SEL to list them all. |

## LFO

| Shown on | Heading | Text |
| --- | --- | --- |
| Every page | LFO | Turn KNOB 1 for the type and the others to shape it. Press LFO again for two more knobs. |

## ARP

| Shown on | Heading | Text |
| --- | --- | --- |
| Every other page | Players | Arp, strum, hold or random. Weave is last. Random: tap steps on or off. Hold one and press SEQ for the pool. |
| Steps pages of the conductor, throws and weave | Tricks | Hold a step and press ARP. Turn KNOB 1 and 3 to choose tricks, KNOB 2 and 4 to set them. Let go of the step when done. |

## GLO

| Shown on | Heading | Text |
| --- | --- | --- |
| Master filter page | Master filter | KNOB 1 for drums, KNOB 2 for melodic, KNOB 3 for the mix. Left is low-pass, right high-pass. KNOB 4 sets resonance. |
| Every other page | Mix | Black keys mute. Hold SEL for wet only. Hold a key to solo. Hold a kit's key; white keys mute its sounds. SEL for projects. |

## SEL

| Shown on | Heading | Text |
| --- | --- | --- |
| Insert 1 and 2, FX I, FX II, Master FX | Effects | Effects first, then extra settings. Press SEL to use one. Dimmed ones don't fit in memory. |
| Every other page | Lists | Actions come first, then knobs. Press SEL to run an action. Turn SELECT to move and ALGORITHM to change a value. |

## SAVE

| Shown on | Heading | Text |
| --- | --- | --- |
| Steps pages of the conductor, throws and weave | Save | Tap to save. Hold a step and press SEL to clear its locks. Hold SAVE and press white key 1 to 3 to save to that project. |
| Sound pages (EDIT, ENV, the inserts, LFO, Slices) | Save | Tap to save the project. Hold SAVE and press a white key to save the sound as a preset. |
| Every other page | Save | Tap to save now. LOOM-8 also saves when stopped and quiet. Hold SAVE and press white key 1 to 3 to save to that project. |

## PLAY

| Shown on | Heading | Text |
| --- | --- | --- |
| Piano roll (SEQ on T1 to T8) | Play | Plays from the playhead. Press twice quickly to play from the top. Hold HOME and press PLAY to redo. |
| Song page | Play | Press to play the song from the chosen slot. Press again to stop. Hold SEQ and press PLAY to loop the change into the slot. |
| Every other page | Play | Press to start or stop. Press twice quickly to play from the top. Hold HOME and press PLAY to redo. |

## REC

| Shown on | Heading | Text |
| --- | --- | --- |
| Piano roll (SEQ on T1 to T8) | Recording | Stopped, tap REC and play: each note moves the playhead on. Hold REC and play to record live. |
| Every other page | Recording | When stopped, tap REC and play keys to write steps. Hold REC and play to record live, or turn knobs to set it up. |

## OCT−

| Shown on | Heading | Text |
| --- | --- | --- |
| Piano roll (SEQ on T1 to T8) | Octave | Keys and view down an octave. A kit: back a bar. Hold SEQ and press to move the pattern's notes. |
| Steps pages of the conductor, throws and weave | Bar | Navigate to previous bar. Hold a step and tap to nudge earlier. In step record, press to go back. |
| Slices page | Octave | Press to move the keys down an octave. Hold a slice's key and press to merge it back. |
| Every other page | Octave | Press to move the keys down an octave. |

## OCT+

| Shown on | Heading | Text |
| --- | --- | --- |
| Piano roll (SEQ on T1 to T8) | Octave | Keys and view up an octave. A kit: on a bar. Hold SEQ and press to move the pattern's notes. |
| Steps pages of the conductor, throws and weave | Bar | Navigate to next bar. Hold a step and tap to nudge later. In step record, press to go forward. |
| Slices page | Octave | Press to move the keys up an octave. Hold a slice's key and press to split it. |
| Every other page | Octave | Press to move the keys up an octave. |
