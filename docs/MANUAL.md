# LOOM-8 manual

LOOM-8 turns your M-VAVE FM-1 into a pocket groovebox: eight tracks of sound and a song to arrange them in. This is the manual for a personal fork of [LOOM-8](https://github.com/charlesvestal/fm1-loom), version 0.58. It differs a lot from the original: patterns are written on a piano roll and placed on a song as blocks, and knob moves are drawn under the notes. The original's step tricks, conductor, throws, weave, scenes and screen reader are not in it.

Each track plays one of nine synths, a sample, a chopped-up break, a cloud of grains, a drum kit, or another synth over MIDI. Write patterns of up to 256 steps, place them on the song, and move any knob, inside a pattern or across the whole song.

- [Quick start](#quick-start)
- [Cheat sheet](#cheat-sheet)
- [Getting around](#getting-around)
- [The song](#the-song)
- [The piano roll](#the-piano-roll)
- [MOD](#mod)
- [Recording](#recording)
- [Sounds](#sounds)
- [Effects](#effects)
- [Players](#players)
- [Mix and master](#mix-and-master)
- [Saving](#saving)
- [Page by page](#page-by-page)
- [Questions](#questions)
- [Troubleshooting](#troubleshooting)

## Quick start

This takes you from a new project to a short song. Count the white keys 1 to 16 from the left, and the black keys 1 to 11. The track you are on shows as a number at the top left.

1. **A beat.** LOOM-8 opens on T1's piano roll, which is a drum kit. Tap **REC**. Press black key 1 for a kick. Turn **ALGORITHM** four clicks to step 5 and press black key 1 again, then do the same at steps 9 and 13. Go back and add the snare (black key 2) on steps 5 and 13, and a hat (black key 3) wherever you like. Tap **REC** to finish and press **PLAY**.

   <img src="img/screen-beat-playing.png" width="240" alt="The piano roll on T1, a drum kit, playing: kick, snare and hats on the grid, the playhead lit" title="The beat playing">
2. **A bass line.** Hold **SEQ** and turn **SELECT** to T2. Tap **REC** and play notes, moving along with **ALGORITHM**. To make a note longer, hold its key and turn **ALGORITHM**. Tap **REC** to finish.

   <img src="img/screen-roll.png" width="240" alt="The piano roll on T2: a bass line, the piano keys at the left, the playhead as a pale column, two notes with a CHANCE ratio drawn hollow, and CHANCE on KNOB 2" title="A bass line">
3. **A sound.** Press **EDIT** and turn **PRESETS** until you like what you hear. **KNOB 1** to **4** shape it.
4. **A knob move.** Press **ENV** twice for the Filter page. Hold **SEQ** and turn the cutoff knob: the cutoff gets a lane in the pattern. Press **SEQ** to go back to the piano roll, and turn **KNOB 1** (MOD) past "velocity" to the cutoff. Now move along with **ALGORITHM** and set values under your notes with **KNOB 4**. Turn **KNOB 1** back to "off".

   <img src="img/screen-steps-mod.png" width="240" alt="The piano roll with MOD on: a strip under the keys with the cutoff's values as dots under the notes" title="Knob moves under the notes">
5. **A song.** Press **SEQ** for the song. Hold **SEQ** and turn **KNOB 1** to place T2's pattern, and **KNOB 2** to make the block 4 bars long. Turn **SELECT** to T1 and do the same. Press **PLAY**.

   <img src="img/screen-song.png" width="240" alt="The song: blocks on T1 and T2, and a block on the MD row at the bottom" title="The song">
6. **A sweep over the whole song.** On the song, turn **KNOB 1** (MOD) right to reach the grey MD row. Hold **SEQ** and place a block there, 4 bars long. Click **REC**, go to the filter's page and turn the cutoff. Click **REC** again.
7. **Save.** Press **SAVE**.

## Cheat sheet

### The words

- A **track** (T1 to T8) is one sound and its patterns.
- A **pattern** (P1 to P8) holds a track's notes, up to 256 steps (16 bars). Each track has eight. All patterns share room for 64 groups of four bars, so long patterns take room from the others. When it is full, the screen says NO ROOM.
- A **step** is one column of the piano roll. It holds up to four notes, or any of the eleven drum sounds.
- A **block** is a pattern placed on the song, on one track, for a number of bars.
- The **song** is the blocks of all the tracks, over 128 bars.
- A **lane** is one knob with values along steps. A pattern has lanes of its own, which repeat with it. The **MD** row of the song has lanes that run over whole stretches of the song.
- **MOD** is the knob that opens lanes: on the song it goes to the MD row, on the piano roll it opens a pattern's lanes.
- An **engine** is the way a track makes its sound: nine synths (knit, rayon, jacquard, bellows, tartan, cane, lace, voile and acid), three sample engines (sample, slice and tulle), a drum kit, and MIDI out.
- A **preset** is a sound to load. 169 come with LOOM-8, and 64 are your own.
- A **player** changes what the keys do on a track: arp, strum, hold or random.
- There are eighteen **effects** in one list. Each track has two inserts; FX1 and FX2 are the send effects, and Master FX is on the whole mix.
- A **groove** is a feel for timing and velocity, one type and one amount for the whole song.
- **Pump** makes everything but the drums duck on each kick and swell back.

### How do I…

"Hold **SEL** and press…" means keep **SEL** down while you press the next thing.

| How do I… | Do this |
| --- | --- |
| choose a track | Turn **SELECT**. On the piano roll, hold **SEQ** and turn it. |
| write a note | On the piano roll, tap **REC** and press a key. Press it again to take it away. <!-- hint: press REC; white 3 --> |
| make a note longer | While **REC** is on, hold its key and turn **ALGORITHM**. <!-- hint: turn ALGORITHM; white 3 --> |
| write a chord | While **REC** is on, press the keys together. <!-- hint: press REC; white 3,5,7 --> |
| move along the steps | Turn **ALGORITHM**. Hold **SEQ** and turn it to move a bar. |
| see other notes | On the piano roll, turn **SELECT**. |
| select notes | On the piano roll, hold **HOME** and turn **ALGORITHM** and **SELECT** to draw a box. Tap **HOME** on a note to select just that one, anywhere else to drop the box. |
| select a bar or the pattern | Tap **HOME** twice quickly for the cursor's bar, three times for the whole pattern. |
| move notes | Put the cursor in the box, hold **HOME** and turn **ALGORITHM** or **SELECT**. For one note: tap **HOME** on it first. |
| copy and paste notes | Turn **KNOB 3** to C<>P. With the cursor on a note or in the box, turn **KNOB 4** left. Move the cursor and turn it right. |
| delete notes | Select them with **HOME**, turn **KNOB 3** to DEL and turn **KNOB 4**. |
| change the length of notes | With **KNOB 3** on LEN, put the cursor on a note or in the box and turn **KNOB 4**. |
| add a note with a knob | With **KNOB 3** on LEN and the cursor on an empty step, turn **KNOB 4**. |
| rotate a selection | Select it with **HOME**, turn **KNOB 3** to ROT and turn **KNOB 4**. |
| change the pattern | Hold **SEQ** and turn **KNOB 1**. |
| change a pattern's length | Hold **SEQ** and turn **KNOB 2**. |
| place a block | On the song, hold **SEQ** and turn **KNOB 1**. |
| make a block longer | On the song, hold **SEQ** and turn **KNOB 2**. |
| select blocks | On the song, hold **HOME** and turn **ALGORITHM** and **SELECT**. Tap **HOME** on a block to select that one. See [selecting blocks](#selecting-blocks). |
| select 4 bars or the song | On the song, tap **HOME** twice quickly for the cursor's 4 bars, three times for the whole song. |
| move blocks | On the song, with the cursor in the selection, hold **HOME** and turn **ALGORITHM**. |
| copy and paste blocks | Turn **KNOB 3** (BLOCKS) to C<>P, turn **KNOB 4** left, move the cursor and turn it right. |
| delete blocks | Select them, turn **KNOB 3** (BLOCKS) to DEL and turn **KNOB 4**. |
| loop a stretch | Hold **SEQ**, turn **KNOB 3** to "loop", then turn **KNOB 4** left for the first bar and right for the last, each at the cursor. |
| add a knob lane | On a sound page, hold **SEQ** and turn the knob. <!-- hint: hold SEQ; turn KNOB 1 --> |
| change how hard notes play | On the piano roll, turn **KNOB 1** (MOD) to [velocity](#velocity), move with **ALGORITHM** and set it with **KNOB 4**. |
| edit a pattern's knob moves | On the piano roll, turn **KNOB 1** (MOD) to the knob, move with **ALGORITHM** and set values with **KNOB 4**. |
| open a filter over 8 bars | On the song, turn **KNOB 1** right to the MD row, hold **SEQ** and place a block of 8 bars. Click **REC**, turn the cutoff on its page, and click **REC** again. |
| remove one value | With the cursor on it, turn **KNOB 4** left past its lowest value, or hold **HOME** and turn it. <!-- hint: hold HOME; turn KNOB 4 --> |
| select knob values | On the piano roll with MOD on, hold **HOME** and turn **ALGORITHM**, or tap **HOME** twice for the bar, three times for the pattern. |
| change many values at once | With the cursor in the selection, turn **KNOB 4**. |
| delete many values | With the cursor in the selection, hold **HOME** and turn **KNOB 4**. |
| clear a knob's moves | On the knob's page, hold **SEL** and turn it. This clears the pattern's lane. <!-- hint: hold SEL; turn KNOB 1 --> |
| record what you play | Tap **REC**, then press **PLAY**. |
| record while it plays | Click **REC**, and click it again to stop. |
| set the record settings | Hold **REC**: **KNOB 1** CLICK, **KNOB 2** COUNT-IN, **KNOB 3** REC MODE, and on the piano roll **KNOB 4** +STEP. |
| change the sound | Press **EDIT** and turn **PRESETS**. |
| change the engine | On the Engine page, turn **ALGORITHM**. Hold **SEL** and press **REC** to undo. |
| edit a drum sound | On a kit, press **EDIT** and press the sound's black key. <!-- hint: press EDIT; black 1 --> |
| change the filter type | Press **ENV** to the Filter page and turn **PRESETS**. |
| put an effect on a track | Press **FX** and turn **PRESETS**. Press **FX** again for Insert 2. |
| mute a track | On Mix, tap its white key (1 to 8). On the song, hold **SEQ** and tap it. <!-- hint: press GLO; white 1 --> |
| solo a track | On Mix, hold its white key. <!-- hint: press GLO; white 1 --> |
| play | Press **PLAY**. Twice quickly starts from the top. |
| pick the random player's notes | On the **ARP** pages, hold **SEL** and tap keys. See [the note pool](#the-note-pool). |
| undo | Hold **SEL** and press **REC**. Hold **SEL** and press **PLAY** to redo. |
| set the tempo | Hold **SEL** and turn **SELECT** (with CONTROL set to X-Y, **ALGORITHM**). Or turn **KNOB 4** on SETUP, or use TEMPO in the song's **SEL** list. |
| save | LOOM-8 saves by itself when stopped and quiet. Press **SAVE** to save at once. |
| keep a sound | On a sound page, hold **SAVE** and press a white key (U1 to U16). <!-- hint: hold SAVE; white 1 --> |
| load a project | Press **GLO** until you reach [SETUP](#setup-the-projects). Turn **SELECT** to the project and press **HOME** (OPEN). |

### The buttons

| Control | What it does |
| --- | --- |
| **PLAY** | Starts and stops, from where START says (hold **SEQ**, **KNOB 3**). A message says where it started. Twice quickly starts from the top. With **REC** on, it records. |
| **REC** | A click turns recording on and off. Hold it for the record settings. |
| **SEL** | Opens a list of this page's settings and actions. When LOOM-8 asks a question, **SEL** means yes. Hold it as a shift key: **REC** undoes, **PLAY** redoes, **SELECT** sets the tempo (**ALGORITHM** with CONTROL set to X-Y), and turning a knob clears its recorded moves. |
| **HOME** | On the piano roll and the song, draws and drags the selection (of [notes](#selecting-notes) or [blocks](#selecting-blocks)); a tap selects or drops it, two or three quick taps select more. Answers "no" to a question and closes a list. On SETUP, does the action picked for the project. |
| **SEQ** | Opens the song or the piano roll, whichever you used last. Press again for the other. With the cursor on MD, it goes between the song and Lanes. Hold it for the less used knobs; on the song, the white keys then [mute and solo tracks](#muting-on-the-song). |
| **EDIT**, **ENV**, **FX**, **LFO**, **ARP**, **GLO** | Open their pages. Press again for the next one (**GLO**: the next [section](#glos-sections)). Every button comes back to the page you were last on (forgotten at power-off). |
| **SAVE** | Saves. Hold it and press a white key to save to a slot, or to keep a sound. |
| **OCT−** / **OCT+** | Move the keys an octave. On a drum track's piano roll, they go back or on a bar. |
| **SELECT** | Chooses the track. On the piano roll it chooses the row, and the track with **SEQ** held. After T8 on the piano roll and Lanes comes MD; on Mix, FX1 and FX2 do. In a list, it moves up and down. (With CONTROL set to X-Y, **SELECT** and **ALGORITHM** swap jobs: see CONTROL under Setup.) |
| **ALGORITHM** | On the song, moves the cursor a bar (**SEQ** held: four). On the piano roll and Lanes, moves a step (**SEQ** held: a bar). On the Engine page, changes the engine. On GLO's FX and MASTER, chooses the tab. In a list, changes the value. |
| **PRESETS** | With a page button held, moves through that button's pages. Otherwise picks the preset of what the page shows: a sound, a kit, a drum key, an effect, a filter type, a lane's shape. |
| **KNOB 1–4** | Set the four values at the bottom of the screen. |

When you turn a master filter, a pan or a pitch through its middle, it stops there for a couple of clicks, so a sweep can rest at off.

## Getting around

### The screen

<img src="img/screen-beat.png" width="240" alt="The piano roll stopped: the header, the grid, the line above the knobs and the four knobs" title="The piano roll">

- **The header** shows the track's number in its color (MD, F1 or F2 for the others), the page in bold, then the pattern and the bar, such as STEPS / P 1 / BAR 1-2 (the bar shown, then how many bars there are), and the tempo, which turns red while you record. At the right, five blocks show the battery. A small gray square beside them means there are changes you haven't saved.
- **The middle** is the page itself.
- **The line above the knobs** has one part for each page of the button you are on (on **GLO**, one for each section). The bright one is where you are.
- **The knobs** show their names and values.

The screen comes in three themes, chosen with THEME on Setup: **tape deck**, **blueprint** and **b/w** (the one a new FM-1 starts in). Each instrument track has its own color.

### Messages

Short messages cover the header for a moment: a dark gray row with a colored line under it. Blue is news or an undo, green means something is done, amber is a question waiting for **SEL** (yes) or **HOME** (no), and red means LOOM-8 couldn't do something, and says why.

### The tracks

Turn **SELECT** to choose a track (on the piano roll, hold **SEQ** and turn it). On the piano roll and Lanes, MD (the [MOD row](#mod)) comes after T8. On Mix, **SELECT** steps through T1 to T8 and then FX1 and FX2. On the sound pages the keys play the track you chose; on a drum track the black keys are its eleven sounds.

### The lights

**PLAY** is green while it plays and red while you record. **REC** lights while recording is on. **SAVE** lights when there is something to save, and the current page's button is lit. On the piano roll the keys of the notes under the playhead light. On Mix, the first eight white keys show T1 to T8: lit for the selected track, half lit while heard, dim when muted. With a drum track selected, the black keys show its sounds the same way. With **SEQ** held on the song, the first eight white keys show the mutes ([Muting on the song](#muting-on-the-song)). LIGHTS on Setup chooses what lights up.

## The song

Press **SEQ** for the song. Patterns are blocks placed on tracks T1 to T8, left to right in bars of 16 sixteenths, with the grey MD row at the bottom. The screen shows 8 bars and six tracks at a time, and the song holds 128 bars. The line over the grid and the number in the header show where you are.

- **SELECT** chooses the track and **ALGORITHM** moves the cursor a bar. Hold **SEQ** and turn **ALGORITHM** to move four bars.
- **KNOB 1** (MOD) turned right moves the cursor to the [MD row](#mod), and left back to your track.
- **KNOB 3** (BLOCKS) and **KNOB 4** work on [the selected blocks](#selecting-blocks), or the block under the cursor.

With **SEQ** held, the knobs are:

- **KNOB 1** (PATTERN): places a block on an empty bar, changes the pattern of the block under the cursor, or removes it (turn it down to "-"). A new block is as long as its pattern.
- **KNOB 2** (BARS): how long the block is. A pattern shorter than its block goes round inside it.
- **KNOB 3** (START): where PLAY and REC begin on the song: "song" (bar 1), "pattern" (the start of the block under the cursor), "bar" (the cursor's bar, the one a new project starts with) or "loop".
- **KNOB 4** (LOOP): with START on "loop", turn it left to set the first bar of the loop to the cursor's, and right to set the last. A marker over the bar numbers shows it.

<img src="img/screen-song-seq.png" width="240" alt="The song with SEQ held: PATTERN, BARS, START and LOOP on the knobs" title="SEQ held on the song">

The keys play the selected track, except with **SEQ** held, when they [mute and solo tracks](#muting-on-the-song). A track with no block at a bar is silent there. While the song has no blocks at all, every track plays its chosen pattern round and round, so you can write patterns first and arrange them later.

The **SEL** list has AT END (loop the song or stop), TEMPO, GROOVE TYPE, GROOVE AMOUNT and ALL NOTES OFF. To play from the start, put the cursor on bar 1 (START on "bar") or set START to "song".

### Muting on the song

With **SEQ** held, the keys play nothing, and the first eight white keys are tracks T1 to T8.

- **Tap** a track's key to mute it. Tap it again to bring it back.
- **Hold** a key to solo that track while you hold it. Hold several to hear several.
- **Tap twice quickly** to solo a track so that it stays. One more tap ends the solo.

A track's key is lit when it is the cursor's track, half lit when it is heard, and dim when it is muted or left out of a solo. Pressing a key also moves the cursor to that track, so T7 and T8 scroll into view (while you record, the cursor stays where it is). A muted track's row turns grey, and stays grey after you let go of **SEQ**.

These are the same mutes as the [Mix page's](#mix-and-master): they turn off the track's sound, not its notes, and the project saves them.

### Selecting blocks

**HOME** selects blocks as it selects notes on the piano roll.

- Hold **HOME** and turn **ALGORITHM** and **SELECT** to draw a box from the cursor (hold **SEQ** too to go four bars a click). The box can cover several tracks. On the MD row it goes along that row only.
- Tap **HOME** with the cursor on a block to select that block. A tap anywhere else, or in a box, drops the selection.
- Tap **HOME** twice quickly for the cursor's 4 bars (1-4, 5-8 and so on) on every track and MD, or three times for the whole song.

A box takes **whole patterns only**. A block longer than its pattern plays it several times over, and the box takes each full time through that is inside it: from a 16 bar block of a 1 bar pattern it can take any bars, but it never takes half of a 4 bar pattern. If a block ends part way through its pattern, that last part comes only with the whole block. A pattern that isn't a whole number of bars can only be split where it starts on a bar line. What the box takes turns white.

- **Move:** with the cursor in the selection, hold **HOME** and turn **ALGORITHM**. Blocks stay on their own tracks. The blocks you pass over are left alone; where you let go, the moved ones replace what is under them. What is left of a partly covered block starts its pattern from the beginning.

**KNOB 3** (BLOCKS) chooses what **KNOB 4** does. It works on the selection when the cursor is in it, otherwise on the block under the cursor.

- **LEN:** turn **KNOB 4** to make blocks longer or shorter, a bar a click. A block stops at the next one. Turned left past one bar, it starts earlier instead. With a part of a block selected, the whole block changes. On an empty bar the knob says ADD and places the track's current pattern.
- **C<>P:** turn **KNOB 4** left to copy, right to paste. A faint picture shows where the paste will go. It goes onto the tracks it was copied from, with the cursor's bar where it was in the copy, and replaces what is under its blocks. Bars that were empty in the copy are left as they are. Turned left on an empty bar, it empties the clipboard. Copied blocks and copied notes are kept separately.
- **DEL:** turn **KNOB 4** to delete what is selected.

Hold **SEL** and press **REC** to undo any of these. To clear the song, tap **HOME** three times and use DEL.

## The piano roll

Press **SEQ** on the song, or again, for the piano roll of the track you are on. It opens the block under the song's cursor. The left edge is a piano keyboard, or on a drum track the names of its sounds. Beside it are 16 steps, with each note drawn as long as it plays, and a brighter line where each bar starts. The line over the grid shows the pattern's bars.

### Moving around

- Turn **SELECT** to choose a row. The grid scrolls so the row stays in the middle.
- Hold **SEQ** and turn **SELECT** to change track. Past T8 comes MD.
- Turn **ALGORITHM** to move the playhead, the pale column, a step per click. Hold **SEQ** and turn it to move a bar. The grid scrolls once the playhead nears the edge.
- **OCT−** and **OCT+** move the keys and the view an octave (on a drum track, a bar).

### Writing notes

The keys only play until you tap **REC**.

- With **REC** on and stopped, a key writes its note at the playhead, and the same key takes it away. Keys held together make a chord of up to four notes.
- Hold a key and turn **ALGORITHM** to set its length. The notes that start on a step share one length.
- With +STEP at 1 (hold **REC**, **KNOB 4**), the playhead moves on after each note.
- Hold **SEQ** to play without writing.
- A MIDI keyboard writes the same way.

### The knobs

- **KNOB 1** (MOD) opens the pattern's [knob moves](#knob-moves-in-a-pattern).
- **KNOB 2** (CHANCE): a note plays only on some passes of the pattern. See [CHANCE](#chance).
- **KNOB 3** (NOTES): what **KNOB 4** does: LEN, C<>P, ROT or DEL. See [NOTES and FUNC](#notes-and-func).
- **KNOB 4**: does it. Its label says what a turn will do.

With **SEQ** held:

- **KNOB 1** (PATTERN): P1 to P8. While playing, the new pattern comes in at the next bar, and a message says NEXT.
- **KNOB 2** (LENGTH): the pattern's length in steps, a step at a time up to 64, then a bar at a time up to 256.
- **KNOB 3** (START): where PLAY and REC begin here: "pattern" (step 1), "bar" (the start of the bar the playhead is in), "step" or "loop".
- **KNOB 4** (LOOP): with START on "loop", the bars of the pattern to loop.

**PLAY** loops the block you are editing, with the other tracks playing what they have there. While it plays, the grid follows the music until you move the playhead.

Turn **PRESETS** to change the track's sound, or on a drum track its kit.

### Selecting notes

- Hold **HOME** and turn **ALGORITHM** and **SELECT**: a box is drawn from the cursor. It stays exactly as you drew it when you let go, with or without notes in it. A note is in the box when it starts in it; those show white.
- Tap **HOME** twice quickly to select the whole of the cursor's bar, every row of it, or three times for the whole pattern. A message says which. A side of the box is left open where it runs on past the screen.
- With the cursor in the box, hold **HOME** and turn them again to drag the box and its notes. Notes it passes over are left alone. A selected bar or pattern holds every row, so turning **SELECT** moves its notes up or down inside it, until one reaches the top or bottom. With the cursor outside, this draws a new box instead.
- Tap **HOME** with the cursor on a note to select that note alone: this box fits the note, follows its length and goes when the note goes. A tap anywhere else, or in a box, drops it. Changing track or pattern drops it too.
- To draw a new box starting inside one, tap **HOME** first: holding it there drags the old one.

Notes that start on the same step share one length, and on a synth track one [velocity](#velocity); four at most. A note dragged or pasted onto a step with other notes takes on theirs. A drum sound keeps its own velocity.

A box holds 512 notes at most to move, copy, rotate or change in length. DEL has no limit.

### NOTES and FUNC

**KNOB 3** (NOTES) picks a job and **KNOB 4** does it. Each works on the box when the cursor is in it and it holds notes. Otherwise LEN and C<>P work on the note under the cursor. ROT and DEL only work on a box with notes, and show "-" without one.

| NOTES | KNOB 4 says | Turning it |
| --- | --- | --- |
| LEN | LENGTH: the steps, or <> when they differ | right is longer, left shorter |
| LEN, on an empty step | ADD | either way writes one note |
| C<>P | CLIP | left copies, right pastes |
| ROT | ROTATE | moves the notes a step round the box |
| DEL | DELETE | either way removes the box's notes; a box you drew stays, and NOTES stays on DEL |

- **LENGTH.** Right moves a note's end later. Left pulls the end back until the note is one step long, then the note starts earlier and still ends where it began. A note stops at the next one on its row. In a box, every note changes by a step for each click. Turning back retraces it, until you use another control. A box you drew stretches to the left if a note grows out of it that way.
- **Lengths and shared steps.** Notes on one step have one length, so lengthening one note of a chord lengthens them all.
- **CLIP** shows " <> " with nothing copied and "O<>" once there is. The cursor keeps the place in the box it had when you copied: move it a bar on and the paste lands a bar on. While something is copied, the piano roll shows where it would be pasted: a dashed outline of the copied box, with its notes faint. The paste adds to what is there, and your box stays where it was. Notes that would fall outside the pattern are left out. Copy on an empty step empties the clipboard.
- **ROTATE** works across the box's width, so a box a bar wide rotates the whole bar. A note that leaves one side comes in at the other.
- Each run of turns is one undo.

### CHANCE

**KNOB 2** gives a note a ratio, A/B: it plays on the A-th of every B passes of the pattern. **1/2** plays the first time round and skips the second, then plays the third, and so on. **2/2** plays on the second pass of every two. **3/3** plays on every third pass. Turning right goes through off, 1/2, 2/2, 1/3, 2/3, 3/3, 1/4 and on up to 8/8; left comes back down to **off**, where the note plays every time. The count starts at 1 when you press PLAY, and it starts again at 1 whenever a new block begins on the track, including the first block when the song goes round. A block of one pattern repeated plays its ratios in the same way every time through. When you loop a single block on the piano roll with PLAY, the count carries on round the loop, so you can hear the ratio.

It works on the box when the cursor is in it and it holds notes, otherwise on the note under the cursor. With a box, every note in it takes the ratio you turn to, whatever it had. If they differ, the knob shows "<>", and the first click right gives 1/2 and the first click left gives off. With no note under the cursor the knob shows "-" and does nothing.

- **On a synth track** the ratio belongs to the step, so the notes of a chord share it.
- **On a drum track** each sound on a step has its own: the kick can be 1/2 while the hat on the same step plays every time. Each sound with a ratio uses one of the pattern's lanes, so a pattern full of locks may say NO LANE LEFT.
- **On the screen** a note with a ratio is drawn hollow. In a box it is a white outline instead of a white block. While the song plays, the notes that sit out this pass fade.
- A note moved, copied or pasted takes its ratio with it. Each run of turns is one undo.

### The pattern's list

Press **SEL** for the actions.

<img src="img/screen-list.png" width="240" alt="SEL on the piano roll: the pattern's actions, then its settings" title="The pattern's list">

- **COPY TO EMPTY** copies the pattern into the track's first empty pattern, with its lanes, and switches to it.
- **COPY PATTERN** copies it, and **PASTE** (pattern, or locks only) puts it where you want. A kit's steps paste only onto a kit.
- **DOUBLE PATTERN** makes the pattern twice as long, playing itself twice.
- **DELETE BAR** takes out the bar named on its row, and the pattern gets a bar shorter.

For the notes of a bar or of the whole pattern, [select them](#selecting-notes) and use NOTES and FUNC, or drag them. A knob's recorded moves are cleared on its own page (hold **SEL** and turn it).

Further down are PATTERN and LENGTH, then QUANT (how far notes recorded live are pulled onto the steps, and their lengths to whole steps), GATE (the length of notes that have none of their own, as a percentage of a step), SHAPE (see below) and SCALE (how long a step is: 1 to 16 sixteenths, or half of one).

### Knob moves in a pattern

A pattern can move any knob of its sound, and the moves repeat with it. A thin mark under the grid shows the steps that have one, or a [velocity](#velocity) other than 100. On a drum track it shows only the sound you are on, and what belongs to the whole kit.

**Adding a lane.** With the song's cursor on a track, go to the knob's page, hold **SEQ** (the message says TURN KNOB TO LEARN) and turn the knob. The sound doesn't change; the pattern gets an empty lane for that knob. Recording a knob (see [Recording](#recording)) adds one too.

**Editing.** On the piano roll, turn **KNOB 1** (MOD) from "off": first comes [velocity](#velocity), then each knob that has a lane. On a drum track the list holds only the lanes of the sound you are on and the kit's own. Pick a knob. A strip opens under the keys: a dot is a value you set, the line is what plays, and the dotted line is the knob's own setting.

<img src="img/screen-steps-mod.png" width="240" alt="MOD on: the cutoff's strip under the piano roll, the cursor running through notes and strip" title="MOD on the piano roll">

- **ALGORITHM** moves the cursor through notes and strip together, and with **SEQ** held a bar.
- **KNOB 4** (VALUE) sets the value at the cursor, in at most 32 [steps](#value-steps). Turn it past the lowest value, or hold **HOME** while you turn it, to take the value off.
- **KNOB 2** (SHAPE) is the pattern's: at 0 a value holds until the next note, which goes back to the knob's own setting unless it has a value too. Turned up, the values slope from one to the next.
- **SELECT** still moves the rows, and the keys only play (while a live take runs, they are still recorded). On a drum track, moving to another sound shows that sound's knob of the same name, or its velocity if it has none.

<a id="velocity"></a>
**Velocity.** It is the first row of MOD, always there: how hard each note plays, from 1 to 127. Each note has a stem with a dot, and the dotted line marks 100, what a note written by hand or played live on the FM-1's keys gets. (A MIDI keyboard's notes keep the velocity you played.)

<img src="img/screen-steps-vel.png" width="240" alt="MOD on velocity: a stem and dot under each note of a bass line, a dotted line at 100" title="Velocity on the MOD strip">

- **KNOB 4** (VALUE) changes the velocity at the cursor, 4 at a time. It stops at 1: the note is never taken away. Where there is no note it does nothing.
- How much quieter a low velocity is depends on the sound. A drum hit at 1 is as good as silent. A synth or sample note at 1 is still clearly heard. An acid note's loudness doesn't change: velocity only [accents](#acid) it, at 112 or more.
- On a synth track, the notes of a chord share one velocity, so they have one stem.
- On a drum track, each sound has its own, even on the same step.
- Selections work as below, except that one can't be dragged: velocities stay with their notes. Holding **HOME** and turning **KNOB 4** puts them back to 100.
- Giving a drum sound a velocity of its own on a step it shares with another sound uses one of the project's 96 lanes (one covers that sound for up to 4 bars of the pattern).

<a id="selecting-dots"></a>
**Selecting dots.** **HOME** works on the strip as it does on the notes, for steps only:

- Hold **HOME** and turn **ALGORITHM** to draw a selection from the cursor.
- Tap **HOME** twice quickly for the cursor's bar, three times for the whole pattern. One tap drops the selection.
- With the cursor in the selection, turn **KNOB 4**: every dot in it moves by the same amount, and empty steps stay empty. VALUE reads "multi" when they differ.
- A dot turned below the lowest value disappears, and one that reaches the top stays there. Turn back and each returns to where it was, for as long as the selection stays.
- With the cursor in the selection, hold **HOME** and turn **KNOB 4** to delete all its dots. This clears an area, a bar or the whole pattern.
- With the cursor in the selection, hold **HOME** and turn **ALGORITHM** to drag the dots. Dots they pass over are left alone; ones they are dropped on are replaced.

The dot selection is separate from the note selection, and you can keep it while you turn **KNOB 1** to another knob. Turning MOD off drops it.

Turn **KNOB 1** back to "off" to leave. Changing page, track or pattern does too. To clear a knob's moves altogether, hold **SEL** on the knob's own page and turn it.

## MOD

MOD moves knobs over whole stretches of the song: open a filter over 8 bars in an intro, push a send for one bar, or sweep a bass line's cutoff across every repeat of a one-bar pattern. It has no sound and no notes, only lanes. There are eight MOD patterns, each with up to eight lanes, a length and a scale.

**Its row on the song.** MD is the grey row at the bottom of the song, always in view. Turn **KNOB 1** (MOD) right to move the cursor to it, and left to go back. While you are on MD, **SELECT** alone scrolls the tracks above, so you can line a sweep up with them. Its blocks are placed and moved as the tracks' are. A block starts its pattern from step 1. Where the row has no block, nothing moves. MD blocks alone don't make a song, but once a track has a block, an MD block that reaches further makes the song longer.

**Recording knobs.** Put the cursor on an MD block and click **REC**. The block loops. Go to any sound page and turn a knob: it gets a lane by itself. Up to the moment you turn it the lane holds the knob's own value, and from there to the end of the pattern your moves are written. Click **REC** again, or stop, to finish: the knob goes back to its own value. While you record, the keys play but write nothing. An empty MOD pattern takes its block's length first, up to 16 bars. A take has no undo; REMOVE LANE in the Lanes page's **SEL** list takes a lane away.

REC MODE works on a take like this. **auto**, **overdub** and **extend** only write the knobs you turn. **replace** also clears the lane picked on the Lanes page as the playhead passes it, even while you are on another page. It clears again on every pass, so click **REC** at the end of your pass to keep what you recorded.

### The Lanes page

With the cursor on MD, press **SEQ**. Press it again to go back to the song. **PLAY** there loops the block. The page draws one lane: its values as dots and what plays as a line, in its track's color (white for the master, FX1 and FX2). The pale column is the cursor.

<img src="img/screen-mod.png" width="240" alt="Lanes: T2 cutoff over a bar, a smooth line through dots, the cursor column, the knobs MOD, ZOOM and VALUE" title="The Lanes page">

- **ALGORITHM** moves a step, and with **SEQ** held a bar.
- **KNOB 1** (MOD) chooses the lane.
- **PRESETS** chooses the lane's shape: **step** jumps at each value, **ramp** moves in an even line, **slow start** goes slow and then fast, **slow end** the opposite, and **smooth** is slow at both ends. The **SEL** list has it too.
- **KNOB 3** (ZOOM): 1 bar, 2 bars or the whole pattern.
- **KNOB 4** (VALUE): the value at the cursor, in at most 32 [steps](#value-steps). Turn it past the lowest, or hold **HOME** while you turn it, to take the value off.
- With **SEQ** held, **KNOB 1** chooses which MOD pattern you edit (it never changes the song) and **KNOB 2** its length, up to 256 steps.
- The keys play the lane's track, so you can play along. **OCT−** and **OCT+** change their octave (on a drum lane, they move a bar).
- **HOME** selects dots, as it does on the piano roll's [MOD strip](#selecting-dots). Hold it and turn **ALGORITHM** to draw a selection (with **SEQ** held too, a bar a click). Tap it twice for the cursor's bar, three times for the whole pattern, once to drop it. With the cursor in the selection, **KNOB 4** moves all its dots together, **HOME** and **KNOB 4** deletes them, and **HOME** and **ALGORITHM** drags them. It stays when you choose another lane, and leaving the page drops it.
- Hold **SEL** and press **REC** to undo a change to the values.

<a id="value-steps"></a>
**VALUE steps.** On the Lanes page and the piano roll's MOD strip, VALUE crosses a knob's whole range in at most 32 clicks, however fast you turn. The lowest, highest and middle values are all still there, and so is the knob's curve. A value in between, such as one recorded live, moves to the next step on the first click. Choices, counts and semitones still move one at a time. For a finer setting, use the knob on the sound's own page.

**Adding a lane.** With the song's cursor on MD, go to the knob's page, hold **SEQ** and turn the knob. Any knob of a sound, a kit's keys, FX1, FX2 and the master can have a lane. Knobs that choose something, such as an engine or an effect, can't. A lane keeps its knob: to move it to another, remove the lane and add one there.

The **SEL** list has, for the lane picked, its SHAPE, CLEAR LANE (its values) and REMOVE LANE, and the pattern's SCALE, from a sixteenth a step up to a bar.

### What wins

While a lane holds a knob, the knob shows the value playing. Turning the knob by hand takes it back until the lane's next value. A song lane (MD) wins over the pattern's own moves on the same knob, which wait and play again when MD lets go. When MD lets go, the knob glides back to its own value or the pattern's. When you stop, every knob goes back to its own value. Lanes send no MIDI CCs.

The project holds 96 lanes in all, patterns' and MD's together; one covers 4 bars of one knob at a sixteenth a step. Drum sounds with their own [velocity](#velocity) on a shared step use them too.

## Recording

- **Writing by hand.** Stopped, on the piano roll, click **REC**. The cursor turns red. See [Writing notes](#writing-notes). The sound pages write nothing while stopped.
- **Recording live.** With **REC** on, press **PLAY**. START says where from. Recording starts at once, after the count-in if you set one. Keys write notes as you play, quantized by the pattern's QUANT. With COUNT-IN on "first note", nothing moves until you play, and that note lands where the take starts. Press **PLAY** to stop.
- **While it plays,** click **REC** to start recording and again to stop. On a sound page, holding **REC** records only while you hold it.
- **On the song,** put the cursor on a block and click **REC**. With no block there it says PATTERN NOT SELECTED. The block loops and is recorded into, from where START says. If another part of the song is playing, it moves to your block at the next bar. Click **REC** again and the song plays on.
- **Knobs** you turn while recording are written into the pattern's lanes as they play. On an MD block they go to MD instead (see [MOD](#mod)).

**The record settings** are on the knobs while you hold **REC**: **KNOB 1** CLICK (off, while recording, on), **KNOB 2** COUNT-IN (off, 1 or 2 bars, or "first note"), **KNOB 3** REC MODE and, on the piano roll, **KNOB 4** +STEP. REC MODE is **auto** (an empty pattern grows from your first note, a bar at a time; one with notes is added to), **overdub** (adds at the pattern's length), **replace** (clears the steps the playhead passes) or **extend** (grows on every take).

Hold **SEL** and press **REC** to undo the last change, and **SEL** and **PLAY** to redo it. There is one level of undo.

## Sounds

Each track plays one sound engine, and each engine comes with its own presets. Press **EDIT** to see the track's sound on the Engine page, and turn **PRESETS** to step through the engine's sounds. Press **SEL** for the list:

- Use PRESET to choose a preset by name. Use ENGINE to change the engine, which also loads that engine's first sound.
- SCRAMBLE gives you a random sound.
- Use SAVE AS PRESET to keep the sound as one of your 64 user presets, U1 to U64. Turn **ALGORITHM** to the slot and press **SEL**. If the slot already holds a preset, LOOM-8 asks first. For U1 to U16 there's a shortcut: hold **SAVE** and press a white key. Use RESET SOUND to set the sound back to the engine's defaults.
- To put the same sound on another track, use COPY SOUND, then PASTE SOUND on that track. As with loading a preset, the track keeps its own level, pan, player and MIDI OUT. You can paste a synth's sound onto a synth track and a kit onto a kit track, and undo takes it back.

<img src="img/screen-engine.png" width="240" alt="The Engine page on T2: the engine, its picture, the preset name, and its four knobs from 00 to 99" title="The Engine page"> <img src="img/screen-play.png" width="240" alt="Play: voice mode, portamento, bend range and octave" title="The Play page">

| Engine | Knobs | Presets |
| --- | --- | --- |
| knit | wave, detune, voices, width | 40 |
| rayon | bright, ratio, edge, tine | 18 |
| jacquard | table, scan, bend, ripple | 11 |
| bellows | stops, pedal, rotor, rate | 9 |
| tartan | chord, spread, rotate, detune | 16 |
| cane | model, timbre, color, damp | 8 |
| lace | material, bright, damp, position | 14 |
| voile | model, timbre, color, breath | 7 |
| sample | sample, start, length, mode | 18 |
| slice | sample, slices, pitch, gate | 11 |
| tulle | sample, position, spray, scan | 9 |
| acid | wave, accent, slide, tune | 8 |
| kit | the model knobs of the key shown | |
| midi | eight knobs, each sending a CC | |

The Engine page shows the track's engine and a picture of it. The picture moves as you turn the knobs, and while the track plays, it follows their lanes too. Below it are the four knobs, with values from 00 to 99. When you turn **PRESETS**, you get the engine's factory presets first, then any user presets you saved from it. The message tells you what the sound is for and where you are in the list, for example "PAD 3/11". The roles are bass, lead, keys, pluck, bell, stab, brass, strings, pad, voice, chord, fx, drum and loop, and a user preset shows "PRESET". Each engine's presets start from its plain sound and run through basses, leads, keys, plucks and bells to pads. Most are dry, but pads, strings, voices and bells send to the reverb, and some plucks and leads send to the delay.

Rayon, tartan, lace, acid and tulle have a second page of knobs. To reach it, press **EDIT** again. It's called Sub on most of them, Exciter on lace and Voices on tartan. Rayon, tartan and tulle have a third page after it: Ops on rayon, Morph on tartan and Grain on tulle. Knit has three more pages instead: Osc 2, Mod and Levels.

### Knit

<img src="img/screen-engine-knit.png" width="240" alt="Engine on T3 knit, the ribbon preset: two square waves of the unison drawn; knobs wave 50, detune 20, voices 2, width 63" title="Knit">

Knit is the everyday subtractive voice. Use it for basses, brass, strings, stabs and pads. **wave** sweeps from a
saw through a square to a narrow pulse. Put an LFO on it for PWM. **voices** stacks one to seven copies of that wave
in unison. **detune** spreads their pitches, finely at first and widely toward the end, and **width** spreads them
across the stereo field. With a single voice, **detune** gives a slow drift of the pitch instead.

Osc 2 adds one more copy of the wave. To set it up, press **EDIT** again for the Osc 2 page. **interval** puts osc 2 up to 24 semitones above or below the note. **fine** tunes it by up to 50 cents either way, without the drift or spread that detune brings. **detune** on the Engine page also tunes osc 2 up to 20 cents above its interval, however many voices you have. For the classic sound of two oscillators beating, set the interval to 0 semitones and add a little detune. **wave** starts at same, which makes osc 2 play osc 1's wave and follow an LFO on it. Turn it to saw, square, pulse, triangle or sine to give osc 2 a wave of its own. **shape** sweeps osc 2 from a saw through a square to a narrow pulse, as **wave** does for osc 1. It only counts when osc 2's wave is saw, square or pulse, and turning **wave** to one of those sets **shape** to match.

Press **EDIT** again for the Mod page, where osc 2 shapes osc 1 and you choose the sub's wave. **sync** restarts osc 2 each time osc 1 starts a new cycle, so osc 2 always plays at osc 1's pitch and its interval changes its tone instead. For the SH-101's saw and pulse from one oscillator, turn on **sync** and set osc 2 to pulse in unison on the Osc 2 page. **sweep** lets the filter envelope raise osc 2's pitch, by up to 48 semitones at the envelope's peak, and with **sync** on, a sweep gives the classic sync lead. **cross** lets osc 2 move osc 1's frequency, for metallic and growling tones. It works even when osc 2's level is 0, so you hear only its effect. **sub** chooses the sub's wave: a sine or a square an octave down, or a square or a narrow pulse two octaves down, like the SH-101's. With all four at 0 or off, the Mod page changes nothing. To hear the Mod page, try the presets sync lead, rubber bass, poly sync, cross growl and step bleeps.

On the Mod page, the **SEL** list has two extras after the knobs. Use **OSC 1 LEVEL** to turn osc 1 down from 100% to 0, so that in a synced patch you hear only osc 2, or to balance the two oscillators either way. Use **SWEEP TO** to choose what **sweep** moves: osc 2's pitch, as it always did, or osc 1's pulse width, so the filter envelope narrows the pulse as a Prophet-5's Poly-Mod does. Both start where knit always was, so older projects and presets sound the same.

Press **EDIT** once more for the Levels page. **osc 2** sets how loud osc 2 is, and at 0 osc 2 is off. **sub** sets how loud the sub is, and **noise** adds noise. **analog** makes knit behave more like an analog synth: each oscillator drifts slowly in pitch on its own, each note comes out a little different in pitch, brightness and envelope, the edges of the wave get softer, and the sound saturates a little before the filter. At 0, knit is exact. To hear what osc 2 does, try the presets fifth lead, pulse bass, chime keys and reed pad, and for analog, try warm poly, old strings and old lead. Knit's Play and Play 2 pages come last, after Levels, and as on the other engines, Play 2 has the track's volume.

Some of knit's presets come with an effect on Insert 2. The Juno-style ones (juno pad, juno brass, juno bass, juno str) have the juno chorus, and so do hoover, deep stab, liquid pad and rave stab. Dub chord has a delay, rat stab and noise burst have the rat, hypnotic and dirty reese have a phaser, and neuro has an autowah. Rumble is made for techno: put it on its own track and play a low note with each kick, and its rumble rings on under the beat.

A wide unison costs more than an ordinary voice, so knit plays at most six voices, or five when its unison is set
to seven. A new note beyond that takes over the oldest one.

### Rayon

<img src="img/screen-engine-rayon.png" width="240" alt="Engine on T3 rayon, the glass bell preset: the carrier's circle with the modulator turning on it; knobs bright 47, ratio 3.5:1, edge 00, tine 23" title="Rayon">

Rayon is FM synthesis in the DX style, built from a pair of operators with an optional second pair. Use it for e-pianos, bells, mallets and basses, and add the second pair for growls, clavs, digital leads and layered bells. **bright** sets how much the modulator moves the carrier, and softer notes get less. **ratio** sets the modulator's pitch relative to the note. The left half of the knob gives a detuned 1:1 for slow beating, and the right half gives ratios from 0.5:1 to 8:1, including the inharmonic ones that make bells. **edge** feeds the modulator back into itself, which turns it from a sine toward a saw. **tine** adds a high partial that you hear as the note is struck and that dies away within a quarter of a second. The harder you play, the louder it is, and it gives an e-piano its bark.

On the Sub page, **fm decay** sets how fast the brightness falls from the start of the note, and at 0 it holds. **fm hold** sets how much brightness is left, and **keyscale** makes high notes less bright.

Press **EDIT** once more for the Ops page, where ops 3 and 4 join the pair. **ops** sets how they join. At off, rayon is the pair alone. On stack, ops 3 and 4 move the modulator, for denser and harsher sounds such as growls, metal and digital leads. On layer, they play as a second pair beside the first, for sounds such as a bell over a soft body. **ratio** sets op 3's pitch relative to the note, from 0.5:1 to 16:1, with inharmonic ratios at the top of the knob. **depth** sets how much op 4 moves op 3, and on stack, how much op 3 moves the modulator. It falls as the brightness does. **feedback** feeds op 4 back into itself for grit. To hear the Ops page, try the presets clav, growl bass, digital, grit brass, layer pad, metal hit and bell layer.

### Jacquard and bellows

<img src="img/screen-engine-jacquard.png" width="240" alt="Engine on T3 jacquard, the spiral pad preset: the wave drawn; knobs table spiral, scan 39, bend 08, ripple 16" title="Jacquard"> <img src="img/screen-engine-bellows.png" width="240" alt="Engine on T3 bellows, the gospel preset: six drawbars, the 8-foot one lit, and the rotor; knobs stops 4, pedal 3, rotor 6, rate 7" title="Bellows">

**Jacquard** plays wavetables. **table** chooses one of nine: shapes, nasal, grit, vocal, spiral, fold, octaves, glass and chirp. **scan** moves through the table's frames, and **bend** bends the shape of the wave. **ripple** wobbles the wave with a second oscillator, slowly at first and then as fast as the note itself.

You can add your own wavetables on the samples page ("Add wavetables"), and **table** then goes on past the nine, from U1 up to U16, each shown by name ("U1 resonant"). Each one is a WAV file of one of two kinds:

- A **wavetable** has frames of 2048 samples back to back, as Serum and Vital save them. A `clm` chunk in the file can give another frame size.
- A **single cycle** is one wave that fills the whole file.

LOOM-8 keeps 16 frames, spread across the table. Each frame is 128 samples, which is 128 bytes, so a table takes 2 KB, and LOOM-8 smooths each frame to the harmonics a 128-sample wave can hold. Wavetables live in the sample bank beside your samples, and each one takes one of the 32 places your samples use, plus room in the bank. To load one from a computer, use `tools/loom_samples.py load ... wt:FILE.wav`, or `wt:FILE.wav#8` to keep 8 frames.

**Bellows** is the organ, with six drawbars, and its four knobs go from 1 to 8. **stops** chooses the registration: transistor, combo, jazz, gospel, rock, theater, pipe or church. **pedal** adds the low 16' bar, and at 1 it's left out. **rotor** sets how deeply the rotating speaker swirls, with no swirl at 1, and **rate** sets how fast it turns.

### Tartan

**Tartan** brings the Chordism chord synth to LOOM-8 as an engine. Each key plays a chord of four voices, and each voice has its own wave, level and place in the stereo field. Use it for chord stabs, pads and keys from single notes. These are its knobs:

| Knob | What it does |
| --- | --- |
| chord | Chooses the chord: octaves, fifth, minor, min7, min9, min11, major, maj7, maj9, sus4, 6/9, min6, 10th, dom7, 7b9 or half-dim. |
| spread | Spreads the voicing in whole semitones. At 50 you hear the chord as it is. Lower values pull the voices closer, and higher values push them wider. |
| rotate | Turns the chord's voices around, from 0 to 3, so each voice's level and place, set on the Morph page, falls on another note. |
| detune | Detunes each voice a little more than the one before. |

The Voices page sets the sound of the four voices. **waves** chooses their waves together: saws, sines, pulses, squares, glass, harmonic, or one of the mixes. **shape** changes every wave: the sine folds, the triangle leans, the saw blends with its octave, the pulses narrow, and harmonic adds partials. **width** spreads the voices across the stereo field, and **fm** lets the first voice bend the other three's phase, for bells and metal.

The Morph page moves the voices. **morph** sets how loud each voice is, from sixteen shapes such as all equal, rising, falling, the outer two and the inner two, and **amount** sets how far the shape goes. **pan** sets where each voice sits, from sixteen patterns, and **sway** sweeps each voice's shape a quarter cycle apart, so the chord's color slowly moves. The picture shows the chord, with each voice at its place, as high as its note and as big as it is loud.

Tartan is a track like any other. Use the filter, envelopes, LFO and players as usual, and send it to the effects. Each note is already a chord of four, so a tartan track plays two chords at a time: the one you play and the last one ringing out its release. A third takes over the oldest. Its presets are sixteen of Chordism's own, converted.

### Cane and voile

These two engines come from Braids, which Émilie Gillet designed for Mutable Instruments as a macro oscillator. Each engine is a family of Braids models, and you turn **model** to choose one. **timbre** and **color** are Braids' own two knobs, and what they do depends on the model. The fourth knob is LOOM-8's own.

**Cane** plays the physical models. These are instruments built from their parts, such as a string, a tube or a bell.

<img src="img/screen-engine-cane.png" width="240" alt="Engine on T3 cane, the koto preset: the string drawn between its two ends; knobs model pluck, timbre 55, color 23, damp 43" title="Cane">

| Model | timbre | color |
| --- | --- | --- |
| pluck | how long the string rings | how wide the pluck is, from hollow to full |
| bow | how hard the bow presses | where it crosses the string |
| reed | how steady the breath is (less noise) | the tone of the body |
| flute | the breath, from breathy to clean as you turn it up | how hard it is blown |
| bell | how long it rings, and at the top it never stops | how far apart the partials are pulled |
| drum | how long it rings | from tone to rattle |

**damp** darkens the sound. The pluck gets softer, the bridge or bore duller, and on the bell and the drum the
upper partials die first. The pluck and the strikes play once on each note. The bow and the breath start again on
each note, and when you play legato they carry on while the pitch moves. Cane plays at most five voices at once,
because each voice keeps its own strings and tubes in memory. A new note beyond that takes over the oldest one. If a
note is too low for the bow or the flute, you hear it an octave up.

**Voile** plays the voices.

<img src="img/screen-engine-voile.png" width="240" alt="Engine on T3 voile, the ooh choir preset: the voice's formants drawn as peaks; knobs model choir, timbre 78, color 23, breath 23" title="Voile">

| Model | timbre | color |
| --- | --- | --- |
| vosim | the first formant | the second formant |
| vowel | the vowel, through nine of them | shifts the formants |
| choir | the vowel: a, e, i, o, u | the singer, from bass to soprano |
| whisper | how sharp the two peaks are | how far the second peak is from the note |

**breath** is the noise in the voice. On vosim and choir, it is the air passing through. On vowel, it is the
consonant at the start of each note, from none to long. On whisper, it sets the balance of noise against a buzz.
Turn it all the way up for a pure whisper.

Most of these models cost about as much as any other voice, or less. Cane's bell, with its eleven partials, costs
about a third more.

### Lace

**Lace** is a resonator. Its twelve tuned modes are the ways a bar, a bell, a bowl or a string rings. Something sets them ringing, and each one dies away at its own speed. Use it for mallets, bells, singing bowls, plucked and bowed strings, glass and gongs. These are its knobs:

| Knob | What it does |
| --- | --- |
| material | Picks what rings: bar, marimba, church, glass, plate, string, wood, gong or bowl. Church is a church bell, with its hum two octaves under the note. Bowl is a singing bowl, with its modes in pairs that beat. |
| bright | Sets how loud the higher modes are, from dark to bright. |
| damp | Sets how fast the modes die away. The higher ones always die first. |
| position | Sets where it's struck, from near the end to the middle. Each spot leaves out different modes. |

The Exciter page sets what makes it ring. **exciter** chooses what plays it: a mallet strikes once on each note, noise breathes for as long as the note lasts, and a bow drives it with a held scrape that settles into a tone. **stretch** pulls the modes closer together or further apart, from glassy to metallic. **spread** sends the modes across the stereo field, and **hardness** sets how hard the mallet is, how bright the noise is or how hard the bow presses. Lace rings in the release of the amp envelope, so its presets hold the sustain at the top and leave a long release.

The picture shows what rings, shaking as it sounds. The mallet, the breath or the bow sits where it's struck, so turning **position** moves it. **bright** sends sparks off it, **damp** presses a felt pad on it, and **hardness** gives the mallet a soft, fuzzy head or a small, hard one. Up to five lace notes play at once across all tracks, and a sixth takes over the oldest. Each note keeps its modes in memory, so a repeated note on a ringing voice strikes it again, but after you change the preset, the next note starts on silent modes. A note frees its voice once its modes have died away, so a long release doesn't hold one of the five. There are fourteen presets: lace, rosewood, kalimba, church bell, glass harp, air glass, harp, bowed wire, steel plate, wood block, gong, storm bell, prayer bowl and rubbed bowl.

### Acid

**Acid** is a bass line machine after the TB-303. It's X0X's 303, which is Open303 with the Devilfish's extra controls. Because it's the whole instrument, with its own filter, envelopes, accent and slide, an acid track's pages hold the 303's knobs. Each Devilfish knob starts where a stock 303 has it.

| Page | Knobs |
| --- | --- |
| Engine | **wave** chooses saw or square. **accent** sets how hard an accented note hits. **slide** sets how long a slide takes, from 2 to 360 ms. **tune** tunes the 303, about a semitone and a half either way. |
| Envelope | **attack** sets how the filter opens on a note without an accent, from a snap to a swell (0.3 ms to 3 s). **decay** sets how long the filter takes to close (0.2 to 2 s). **acc dec** does the same for an accented note (30 ms to 3 s). **length** sets how long a held note takes to fade (30 ms to 3 s). |
| Filter | **cutoff** sets where the filter sits before the envelope opens it, from 60 Hz to 2.4 kHz. The top half of the knob works as on a stock 303, from 870 Hz up. The bottom half goes darker than a 303 can, since a 303's cutoff stops at 314 Hz. **reso** sets the resonance. **env mod** sets how far each note opens the filter. **low cut** sets how much bass stays in the resonance, from 350 down to 100 Hz. |
| Sub | **drive** sets how hard the distortion is pushed. **type** chooses off, soft or rat, and rat clips like a distortion pedal. **shaper** sets how square the square wave is. It works only with **wave** on square, and most of its change is in the bottom third of the knob. |

The picture on the Envelope page draws three seconds of the filter opening and closing. An accented note's curve is drawn dimmer, and a line shows the held note's level. An acid track has no filter envelope page, and its filter type is always the 303's own. It plays one note at a time, whatever the Play page's mode says.

Accents, slides and ties come from the notes:

- A note with a velocity of 112 or more plays with an **accent**. Notes written by hand or played live on the FM-1's keys have a velocity of 100; notes from a MIDI keyboard keep their own. Raise a note's [velocity](#velocity) on the MOD strip to accent it. The "accent" groove adds velocity on the beats, so it accents them.
- A **slide** happens when a note still sounds as the next one starts, and the next note slides in without a new attack. To slide, make the note long enough to reach the next one. When you play live, keys held legato slide.
- A **tie** is a long note.

Two acid tracks can play at once. A third takes over the oldest one.

### Kit

A kit track plays drums. It has eleven keys, which you play on the black keys, and each key has its own drum model. There are simple models such as a kick, a snare and a plucked string, as well as the x models, sophie, clang and the 909 models. To choose the key the knobs edit, press a black key or turn **PRESETS**.

Only three kit tracks can play at once, because each kit takes its own share of the FM-1's memory, even with only one sound in use. If you make a fourth kit track, LOOM-8 tells you which track is silent, for example "T4 SILENT, only 3 kits play", and that track's Engine page shows its pads faded behind "SILENT, only 3 kits play". It starts playing as soon as you switch one of the other kit tracks to another engine.

The knobs on the Engine page depend on the key's model:

<img src="img/screen-drum-engine.png" width="240" alt="Engine on T1 kit: the eleven keys as pads, the snare picked; its knobs pitch, length, wires, punch" title="A drum key&#x27;s knobs"> <img src="img/screen-drum-key.png" width="240" alt="The Sound page: the snare&#x27;s model, random, pan and volume" title="The Sound page"> <img src="img/screen-drum-envelope.png" width="240" alt="ENV&#x27;s Kit env page on a drum track: delay, attack, random and length for the whole kit" title="The kit&#x27;s envelope">

| Model | Knobs |
| --- | --- |
| kick | pitch, length, punch, tone |
| snare | pitch, length, wires, punch |
| hat | pitch, length, metal, focus |
| clap | tone, length, spread, tail |
| shaker | color, length, swell, return |
| tambourine | tone, length, jingle, hiss |
| string | pitch, length, bright, pluck |
| conga | pitch, length, slide, drive |
| tom | pitch, length, sweep, rate |
| fm | pitch, length, mod, feedback |
| sample | sample, pitch (24 semitones each way), start, reverse |
| x kick | pitch, length, tone, sweep · click, harm, drive |
| x snare | pitch, length, tone, snap · wire, body, drive |
| x hat | pitch, length, tone, res · noise, metal, drive |
| x clap | tone, length, drive |
| x tom | pitch, length, tone, sweep · noise, fm, drive |
| x rim | pitch, length, tone, sweep · noise, drive |
| x fm | pitch, length, ratio, mod decay · click, index, drive |
| x noise | tone, length, drive |
| sophie | pitch, length, color, metal · model, feedback, sweep, crush |
| clang | pitch, length, color, metal · model, sweep, feedback, fold |
| 909 kick | pitch, decay, attack, sweep · depth, drive, shape |
| 909 snare | pitch, decay, snappy, tone · drive, shape |
| 909 tom | pitch, decay, attack, size · drive, shape |
| 909 rim | pitch, drive, shape |
| 909 clap | tone, tail, drive, shape |
| 909 hat, 909 open | pitch, decay, drive, shape |
| 909 ride, 909 crash | pitch, decay, drive, shape |

The knobs after the dot are on a second Engine page. Press **EDIT** again to reach it.

- The **x models** are the eight drum engines from Omodaka9375's MACHINEDRUM, which is a drum machine that runs in the browser. Their pitch is a note number, where 60 is middle C. Long lengths and high pitches turn the hat into cymbals. On x fm, mod decay sets how soon the brightness falls.
- **sophie** is Matt Estela's Sophie, which makes metallic FM percussion. Turn its model knob to choose the voice: fuse, stack, split, shard, pipe, boom, or its kick. color sets the inharmonic partials, metal sets how much FM, and feedback sets how much the operator feeds itself. Turn sweep right to drop the pitch, or left to raise it. crush lowers the bit depth.
- **clang** is digisophie, which is Sophie as made for the Digitakt. It has two operators, sounds coarser and uses less of the FM-1's time than sophie, and adds a wavefolder, which you set with fold.
- The **909 models** come from athousanddetails' 9W9. They are circuit models of the TR-909's kick, snare, toms, rim shot and clap, with the 909's knobs. On the kick, attack sets the beater's click, sweep sets how long the pitch takes to fall, and depth sets how far it falls. On the snare, snappy sets the wires and tone sets how long they ring. On the tom, size chooses the low, mid or high tom, and attack sets the stick. shape chooses 9W9's distortion (diode, clip, sat, fuzz, pdist, fold, crush), and drive pushes it. Eight 909 hits can sound at once across every drum track, and a ninth takes over the oldest.
- The **909 hat, open hat, ride and crash** are 9W9's cymbals. They play the samples the TR-909 plays its cymbals from (ER-99's, as 9W9 has them), with 9W9's knobs. pitch plays the sample slower or faster, up to two octaves each way, and decay sets how long it rings. As on the 909, both hats play the same sample. To make the hat and the open hat cut each other off, give them the same choke group. The samples are stored beside the firmware, not in it, along with jacquard's nine wavetables and the largest letters. The installer writes all of them after an update, which takes a few seconds for about 90 KB. Until it has, these four models are silent, and choosing one shows NO SAMPLES. Jacquard's tables play as a sine (**scan** turns it into a triangle), and its Engine page says "reinstall LOOM-8". The largest text looks rougher. To fix all of this, install again from the site, and the installer writes everything that is missing.

The x models and clang use up to twice as much of the FM-1's time as a voice of a built-in model, and sophie and the 909 models up to three times as much. Even with a kit made of them, the busiest demo stays well within what the FM-1 can do.

On every sound page of a drum track, press a black key to choose the key the knobs edit. On **EDIT**'s pages, the white keys then put that key on the bar's steps, in the bar the piano roll shows. Tap a white key to add the key to that step, tap again to take it off, and the white keys light where it plays. That way you can shape a sound and write it without leaving the page. To lock a knob on a step, hold its white key and turn the knob, and the key goes on the step if it wasn't there already. To clear the lock, hold **SEL** and turn the knob. To play the kit on the white keys instead, hold **EDIT**, or record.
Press **EDIT** again for the Sound page, and once more for the Sends page, which has the shown key's sends to FX1 and FX2. The Sound page has the model, random (a variation on every hit), pan, and volume in dB, and you set the play mode on its **SEL** list: one-shot, gated, loop, or choke group 1 to 3. When you change a key's model, the new model starts from its own knob settings. COPY DRUM copies the drum on the key shown, and PASTE DRUM puts it on another key, in this kit or another. It copies the model, knobs, envelope, filter and sends, which makes it a quick way to start two snares tuned apart. On **ENV**, the **SEL** list has the sound's filter type (SOUND FILTER) and the kit's bus filter (KIT FILTER, on or off) on all four pages.

You can load and save whole kits. On a kit track, **EDIT**'s **SEL** list has **KIT** and **SAVE KIT**. Use KIT to load a whole kit onto the track. You get its eleven keys with all their settings, plus the kit's envelope, filter, LFO and inserts, while the track's level, pan, player and MIDI OUT stay as they are. LOOM-8 comes with eleven kits, named for fibers and cloth:

- **Loom** is the kit a new project starts with.
- **Nylon** uses the x models throughout.
- **Elastane** uses sophie throughout. It's rubbery, with a bouncing kick, crushed ticks, a latex snap and toms that boing.
- **Wire** uses clang throughout. It's hard and metallic, short, bright and folded.
- **Burlap** is rough and quick, with a tight kick, a cracking snare, a ghost snare on the clap's key and a ride.
- **Sequin** is shiny, with a long boom, a full-bodied snare and clap, FM toms and a driven shaker.
- **Frayed** is crushed and folded, with Sophie's crusher and digisophie's fold.
- **Denim** has the factory 909 samples, with sophie's toms and the x models' conga and shaker.
- **Linen** is short and dry, with a tight kick, ticking hats, clicks and a small clap.
- **Velvet** is deep, with a round, long kick, the 909 clap, dusty hats and a round conga.
- **Twill** has the 909's own circuits and cymbals (9W9's kick, snare, toms, clap, rim shot and hats).

Loom is tuned to C: kick G1, snare G3, low tom C3, high tom G3, conga C4, string C3, fm C5. The other kits keep its layout of kick, snare, closed hat, open hat, clap, low and high tom, conga, shaker, string, and fm (a short FM blip), with the two hats sharing choke group 1. That way a pattern plays the same parts on every kit.

SAVE KIT stores the track's kit in one of eight user kits, K1 to K8, named after the track's sound. LOOM-8 asks
before it replaces one. After that, KIT loads your kits just like the others, in any project. User kits are kept
with the user presets, and a backup includes them too.

**ENV** on a drum track has four pages: press **ENV** again to step through them. The first two belong to the key shown, and follow its model:

- **Envelope** has attack, hold, decay and delay. Attack rises from silence over up to a second, and hold keeps the key at full level for up to a second. Decay falls to silence, and at "off" the model's own length decides. Delay starts the key up to 60 ms late, for a lazy snare or a flam. The picture draws the shape, and the line above the knobs shows the key's name.
- **Filter** has cutoff (50 Hz to 20 kHz), resonance, env and drive. Env sets how far the key's envelope moves the cutoff, up or down, so with a decay set you get a sweep on every hit. Drive squares off the key while keeping its level. Turn **PRESETS** to choose the type: off, low-pass, high-pass or band-pass. The picture draws the curve, and shows faintly where the envelope takes it.

A key left at its defaults sounds like its model alone and costs nothing extra. The defaults are attack, hold and
delay at 0, decay off, no filter and no drive. The next two pages are for the whole kit:

- **Kit env** has delay, attack, random and length. Delay adds a wait before every hit, random varies every key's knobs on each hit, and length scales the length of every model.
- **Kit filter** works on the kit's bus, after the keys are mixed together, with low cut, compression, drive and high cut. Turn **PRESETS** to switch it on or off.

Each key has its own sends, and a kit has no sends besides those of its keys. Press **FX** until you see Sends to see the shown key's sends to FX1 and FX2, and press a black key or turn **PRESETS** to choose the key. This lets you send the clap into the reverb and keep the kick and the hats dry. In a new kit, the clap and the fm key send a little to the reverb, and the rest are dry.


<img src="img/screen-drum-key-envelope.png" width="240" alt="ENV on T1 kit: the snare&#x27;s own envelope, attack 3 ms, hold 4 ms, decay 550 ms, delay 0, its shape drawn" title="A key&#x27;s envelope"> <img src="img/screen-drum-key-filter.png" width="240" alt="ENV&#x27;s Filter page on T1 kit: the snare through a low-pass at 1.2 kHz, resonance 71 %, the envelope opening it, drive 24 %" title="A key&#x27;s filter">

The **sample** model plays a sample from the bank on the key. For the bank, see [Samples](#samples). Turn sample to choose the sample, pitch to tune it up to 24 semitones either way from its own rate, start to make it begin later, and reverse to play it from the end back to the start. It plays to the end of the sample, or for as long as the key's decay allows. Four sample keys can sound at once, and a fifth takes over from the oldest.
### Samples

LOOM-8 carries a bank of samples: seventeen of its own, then thirty-two slots for yours, user 1 to user 32. The sample model on a drum key and the sample engine on a synth track both play them, and the knob shows each one's name.

LOOM-8's seventeen sounds are a 909 kick, snare, hat and clap, a noise sweep, piano, upright bass, strings, brass, flute, an orchestra hit, a vinyl loop, four breaks for the slice engine (classic, heat, choke and ecstasy), and a singing bowl for tulle called bowl. They live in the sample bank, in the FM-1's flash, beside yours. The bank holds 200 KB of sound, about 17 seconds at 22 kHz, and the thirteen sounds other than the breaks take about 110 KB of it. The installer puts them there after your samples. (Before 0.8, they were built into the firmware.) They don't use up user slots, so user 1 to user 32 are all still yours. The sounds keep their own places on the sample knob, so kits, presets and your projects can find them.

If your samples leave no room for LOOM-8's sounds, the installer asks you first. You can make room by storing the
samples it names at a lower rate, install without the sounds, or stop. A lower rate loses everything above half
that rate, and you can't undo it on the FM-1, so keep the original files. Without the sounds, the kits and presets
that use them are silent, and the picture says "add sounds on the samples page". To add them later, open
the site's Samples page ([The site's pages](#the-sites-pages)), press **Add LOOM-8's sounds**, then Send.
You can also run `tools/loom_samples.py factory`, and add `--make-room` to make room the same way.

Since 0.7, the four breaks aren't in the firmware either. To add them, press **Add the breaks** on the samples
page, then Send, or run `tools/loom_samples.py load breaks`. They take 92 KB. They keep their own places on the
sample knob, so the slice presets and your projects find them by name. Until you add them, the breaks are silent
and the picture says "add the breaks on the samples page".

To build a kit from your own samples, use **Make a kit** on the samples page. Give each black key a drum model, one
of the samples in the bank or a new file, then name the kit and save it to a user kit, K1 to K8. The page sends any
new samples first. The rest of the kit, such as each key's tuning, envelope and filter, comes from the kit you start
from, so shape it on the FM-1 afterwards and save it again.

The **sample** engine plays a sample at the pitch of the note. The sample's root note plays it at its own rate, and an octave up plays it twice as fast. These are its knobs:

| Knob | What it does |
| --- | --- |
| sample | Chooses the sample. An empty user slot plays nothing. |
| start | Sets where it begins, 0 to 99 % of the way in. |
| length | Sets how much of the rest plays. At 100 % it plays to the end. |
| mode | one-shot plays once, then the note ends. loop plays over and over, and a sample with its own loop loops that part. reverse plays once, backwards. ping-pong plays forward, then back. |

The picture shows the sample's waveform. The part that plays is drawn bright, a dot marks where it starts, and the loop's ends are marked. In loop and ping-pong modes, **EDIT** has one more page, Loop, right after Engine. Use **loop start** to set where the loop begins within the part that plays, and **loop len** to set how much of the rest it loops. At 0, loop len reads "auto" and uses the sample's own loop, or loops to the end if it has none. The loop point is crossfaded over 8 ms, so you won't hear a click wherever you set it. After that, the track's envelopes, filter, inserts and LFO shape the sound as they do for any engine. There are eighteen presets:

- piano is looped, with a little tape. dusty keys is darker, with the tape wobbling. piano stab is short and
  bright, and rev piano is the piano backwards.
- upright and dusty bass are the upright bass, plucked. dusty bass is short and deep in the tape.
- strings is the string section. str stab is its attack, cut short, and swell is the strings backwards.
- brass and horn stab.
- flute and air flute. air flute is an octave down, played as a pad.
- orch hit is the orchestra hit, and dark hit is the same an octave down.
- vinyl is the run-out groove, riser is the noise sweep, and boom is the kick, low and long.

<img src="img/screen-sample-engine.png" width="240" alt="Engine on T3 sample: the piano&#x27;s waveform, its root C4, in loop mode; knobs sample, start, length, mode" title="The sample engine">

### Slice

The **slice** engine cuts a loop, such as a break, into slices and plays one slice per note. Use it to replay a break, or to build a new beat from its pieces in any order, with repeats and gaps. The sample's root note plays slice 1, the next note up plays slice 2, and so on, and after the last slice it wraps around to the first. With eight slices, F3 to C4 play slices 1 to 8, and C#4 plays slice 1 again. Below the root, the notes count back from the last slice. With the keys at their own octave, F3 (the lowest key) plays slice 1 of a factory break. To replay a break cut in eight over a bar, put slice 1 on step 1, slice 2 on step 3, and so on, one on every other step. These are its knobs:

| Knob | What it does |
| --- | --- |
| sample | Chooses the loop, which can be a factory break or one of yours. |
| slices | Cuts it into 4, 8, 16 or 32 even slices. Choose custom to use your own slice points, which are the track's if you edited them on the FM-1, or else the sample's. If there are none, you get 8 even slices. |
| pitch | Tunes it up to 24 semitones either way. Turned down, a slice plays slower and runs longer than its place. Turned up, it plays faster and shorter. |
| gate | Sets how much of each slice plays. At 100 % the whole slice plays. Both ends get a short fade, so a cut never clicks. |

With **slices** on custom, press **EDIT** again to open the Slices page, and edit the slices there:

- Press a key to play its slice and select it. To select a slice without playing it, turn **KNOB 1** or **PRESETS**.
- Turn **KNOB 2** to move the slice's start, and **KNOB 3** to move it in the smallest steps. Turn **KNOB 4** to zoom in, up to x16. Press the key again to hear the change. A slice that's playing keeps the start and end it began with.
- Hold a slice's key and press **OCT+** to split the slice in half, or **OCT-** to remove its start. The slice before
  it then plays on through its sound.
- Press **SEL** for a list. SPLIT SLICE and MERGE SLICE do the same for the selected slice. EVEN SLICES makes 4, 8, 16 or 32 even slices. Turn **ALGORITHM** to choose how many. USE SAMPLE'S SLICES goes back to the sample's own slices, or to 8 even slices if it has none.

Hold **SEL** and press **REC** to undo an edit, or **PLAY** to redo it. Your edits belong to the track and are saved with the project. The sample and the other tracks stay as they are. Adding or removing a slice renumbers the ones after it, and your patterns don't follow, so do that first and then make the pattern. Moving a start doesn't renumber anything, so you can do it while the pattern plays. Nothing before slice 1's start plays, so move it to skip silence or a pickup. To move it, use 31 slices or fewer, because with 32, slice 1 starts at the beginning of the sample. Each slice is at least 64 samples long. Each track with slices of its own uses one of the project's 96 parameter lock lanes. The edits belong to one sample, so if you choose another, the track plays that one's points until you choose the first again.

<img src="img/screen-slices.png" width="240" alt="The Slices page on T3 slice: the classic break's waveform, slice 5 of 7 selected and playing; knobs slice, start, fine and zoom" title="Slices">

You can also make slice points for the sample itself, which every track then starts with. Open the site's Samples page ([The site's pages](#the-sites-pages)) in Chrome
or Edge, press Connect, and press Edit slices on a sample. Click the waveform to add a point, and drag a point to move
it. You can also press Start from 4, 8, 16 or 32 to begin with even slices, Add point to split the chosen slice in half,
Remove point to take one away, and Clear to remove them all. Press Play slice to hear the chosen slice in the browser.
On the keyboard, Tab reaches the points as one control. Use the up and down arrows to choose a slice and the left and
right arrows to move its point. Hold Shift and press an arrow to move it further, use Home and End to move it as far as
its neighbors allow, and press Delete or Backspace to remove it. On this page, slice 1 always starts at the beginning of the sample,
so its point does not move. Start from and Clear have no undo, but nothing on the FM-1 changes until you press Send, and
Discard changes reads the samples from the FM-1 again.

After Send, turn **slices** to custom on a track with the slice engine. If you add four points, the sample plays as five slices, and the notes wrap after the last one. An LFO on **slices** does not change the slices while custom is selected. LOOM-8 0.20.3 and earlier ignore all slice points, including those you edit on the FM-1, and cut evenly. If you save a project in one of those versions, its edited slices are lost. Sending the samples again with an older copy of the samples page or `loom_samples.py` loses the points.

<img src="img/screen-custom-slices.png" width="240" alt="Engine on T3 slice: the classic break&#x27;s waveform cut in seven slices at points of its own, slice 5 playing; knobs sample classic, slices custom, pitch 0 st, gate 100 %" title="Custom slices">

A loop with a bar count follows the tempo, so each of its bars lasts one bar of the song. A factory break plays slower at a slower tempo, with each slice still on its steps, and the pitch knob works on top of that. A sample without a bar count plays at its own speed, and the picture says "own speed".

How notes overlap depends on the play mode:

- In poly mode, each note plays its slice up to its gate and overlaps the next one.
- In mono mode, a new note cuts off the playing slice with a quick fade and starts the new slice from its
  beginning.
- In legato mode, a new note moves to the same position in the new slice, so the time keeps running.

The slice engine plays in mono, so each slice cuts off the one before, as in the break itself. Set the Play page's mode to poly to let slices overlap.

After that, the envelopes, filter, inserts and LFO shape the sound as they do for any engine. The presets keep
the filter's key tracking at 0, so every slice sounds alike. A slice always plays to its gate, however short the
note. The gate sets the length, not the step, so slices on the steps play through just as the break did.


The picture shows the loop's waveform cut at the slices. Each slice's gated part is drawn, and what the gate
leaves out is faint. The playing slice is lit, with a line at the play position, and slice 1 has a dot. Above
the waveform are the loop's name and bars, and the slice count or the slice playing. There are eleven presets:

- breaks, heat, choke and ecstasy play each break in eight slices, as it was played.
- jungle plays classic in sixteenths, driven, with each slice cutting off the last.
- roller plays choke in sixteenths, tight.
- two step plays choke in sixteenths, short, with a touch of delay.
- dusty loop plays ecstasy three semitones down, in the tape.
- half time plays classic an octave down, dark.
- hits plays classic's eighths one at a time, short, so you can play them as a kit.
- ghosts plays classic's sixteenths, soft and short, to sit under another beat.

<img src="img/screen-slice-engine.png" width="240" alt="Engine on T3 slice: the classic break&#x27;s waveform (1 bar) cut in eight, slice 5 playing; knobs sample classic, slices 8, pitch 0 st, gate 100 %" title="The slice engine">

You can add your own samples from a computer. Connect the FM-1 to it by USB with LOOM-8 running, open the samples page at the site's Samples page in Chrome or Edge, and press Connect to read the samples on the FM-1. From there you can:

- add files (WAV, AIFF, MP3 or FLAC) by dropping them on the page
- replace a sample by dropping a file on it
- rename, move up or down, or remove samples
- set each sample's root note and, for a loop, its bars
- set where the slice engine cuts a sample, with Edit slices (see [Slice](#slice))

Then press Send. The samples already on the FM-1 are kept exactly as they were. Use Quality to choose the rate new samples are stored at. On auto, the page uses the best rate at which everything fits.

You can do the same from the command line, in the firmware's folder:

```sh
pip install mido python-rtmidi numpy
python3 tools/loom_samples.py load kick.wav snare.wav "vox=ah_A3.wav" "pad=pad.wav:57" "amen=amen.wav@1%32k"
python3 tools/loom_samples.py info
python3 tools/loom_samples.py erase
```

`load` replaces the user samples with the files you give, in that order: user 1, user 2, and so on, up to 32.
Each WAV can be any rate, mono or stereo, 8 to 32 bit. The tool converts it to mono at its own sample rate and
evens out its peak level.

- `NAME=` sets the name shown on the screen (11 characters). Without it, the tool uses the file's name.
- `:ROOT` sets the note that plays the sample at its own pitch on a synth track. Without it, the tool uses a note
  in the file's name (such as "ah_A3"), or C4.
- A loop stored in the WAV is kept.
- `@BARS` marks the file as a loop of that many bars (1 to 16), for the slice engine. The loop then follows the
  tempo, and its root (slice 1) is F3 unless `:ROOT` says otherwise. The tool prints the tempo the loop has at its
  own speed. Trim the loop to exactly its bars first, because even slices are cut from
  the whole file.

The tool keeps the slice points of samples it reads back, such as those in `bank:FILE.bin` or a backup you restore, and of the samples already on the FM-1 when `factory` adds LOOM-8's sounds. It can't make points, so use the samples page for that.

The bank holds 200 KB of sound, and how much fits depends on the rate. Each sample keeps its own rate, and a lower rate fits more:

| rate | keeps sound up to | fits in all |
|---|---|---|
| 32000 Hz (`%32k`) | 16 kHz: bright drums and loops | 11.9 seconds |
| 22050 Hz (`%22k`) | 11 kHz: most sounds | 17.3 seconds |
| 16000 Hz (`%16k`) | 8 kHz: bass, pads, voices | 23.9 seconds |
| 11025 Hz (`%11k`) | 5.5 kHz: lo-fi, sub bass | 34.6 seconds |

Put `%RATE` after a file to set its rate, or put `--rate RATE` right after `load` to set the rate for the rest. Otherwise the tool chooses the highest of 22050, 16000 and 11025 Hz at which everything fits. It prints each sample's rate, length and size, and the seconds left at each rate. A bar at 120 BPM is two seconds, so eight one-bar breaks fit at 22050 Hz. A sample plays at its own pitch whatever its rate, and a loop with `@BARS` keeps the tempo. A higher rate only costs room, plus a little more of the FM-1's time while it plays. One sample can be up to about 16 seconds long at 22050 Hz.

The sound stops while the FM-1 writes the samples, and a fuller bank takes longer. When the screen says LOADED,
the FM-1 has checked every byte. A track that was playing a sample keeps pointing at the same slot, so user 2 is
still user 2, whatever is in it now.

### Tulle

**Tulle** plays a sample as a cloud of grains, which are short, overlapping pieces of it, each with its own fade, place, pitch and position in the stereo field. Use it for pads, drones, frozen moments, shimmers and smeared textures. Notes play the grains at their pitch, just as the sample engine plays a sample. These are its knobs:

| Knob | What it does |
| --- | --- |
| sample | Chooses the sample. It can be one of LOOM-8's own or one of yours. |
| position | Sets where in the sample the grains come from. |
| spray | Scatters each grain's position and its start in time. At 0 the grains start at a steady rate, for a pitched buzz, and turned up, they start at random, for a cloud. |
| scan | Moves the position through the sample on its own. At 0 it stays still, for a frozen sound. |

The Engine page sets where in the sample the grains come from, and the Sub page shapes the grains themselves. **size** sets how long each grain is, from 10 ms (a buzz) to half a second (a smear). **density** sets how many grains start each second, from 2 (sparse) to 60 (a thick cloud). **pitch** detunes each grain at random, by up to an octave at the top, and **width** spreads the grains across the stereo field. To move through the sample by hand or with a pattern, put an LFO or a lane on **position**.

Press **EDIT** once more for the Grain page. **shape** changes each grain's fade. At 0, each grain swells and fades evenly, and turned up, it starts sharply and rings out, like a pluck. **reverse** sets how many grains play backwards, from none to all of them. A new tulle track starts on **bowl**, which is a singing bowl that comes with LOOM-8 for tulle.

The picture shows the sample's waveform, with the part the grains come from lit and a dot at the position. While
a note plays, each grain shows as a line at the spot it reads from, rising and fading as the grain does. Up to five
tulle notes play at once across all tracks, and a sixth takes over the oldest. Each note has up to 8 grains sounding
at once. When size and density ask for more, the grains spread out evenly instead. Tulle sounds best on a long, changing sample, such as a voice,
a field recording or a pad of your own. LOOM-8's own sounds are short. There are nine presets: tulle, frozen keys,
flute glow, brass haze, vinyl dust, hit stutter, thick cloud, backwards and bowl rain.

### MIDI

Use the **midi** engine to play an outside synth instead of one of LOOM-8's own sounds. The track makes no sound
on the FM-1. Its notes from the keys, the steps, the arp and strums go out over USB and Bluetooth on the track's
channel, set by MIDI CHANNEL on its **SEL** list. They go out whether or not the track's MIDI OUT is on.

It has eight knobs, four on the Engine page and four more on Engine 2. To reach Engine 2, press **EDIT** again. Each knob sends a CC on the track's channel whenever it moves, whether you turn it, or a lane moves it. The picture shows all eight as bars, with the current page's four bright and each one's CC number under it. To change which CC a knob sends, press **SEL** and set KNOB 1 CC to KNOB 8 CC (0 to 119). They start as 74, 71, 73 and 72, which are cutoff, resonance, attack and release on most synths. The next four are 1, 75, 91 and 93: mod wheel, decay, reverb and chorus.

A MIDI track has no envelope, filter, LFO, inserts or sends, so **ENV** and **LFO** take you to its knobs, and **FX** says NO FX. The Play page keeps its glide, voice mode and octave. SCRAMBLE sets the eight knobs at random and leaves their CC numbers alone. The Mix page's mutes turn off sound, so they leave a MIDI track's notes alone; to silence a MIDI track, remove its blocks. CCs coming in on its channel do nothing, so a synth that echoes CCs back can't change the CC numbers.

### The synth pages

Synth tracks share the same pages for how a sound plays, its envelopes and filter, its effects and its LFO. **EDIT**'s pages start with the sound and end with how it plays. On most engines, press **EDIT** again from the Engine page for the Play page. Some engines have pages before it. Knit has Osc 2, Mod and Levels (see [Knit](#knit)), rayon has Sub and Ops, tartan has Voices and Morph, tulle has Sub and Grain, lace has Exciter, acid has Sub and midi has Engine 2. The sample engine has Loop when the sample loops.

On the Play page, set the voice mode (poly, mono, legato or retrig), portamento, the bend range (off, 1 to 7 semitones, or an octave) and the sound's octave, from two down to two up. These four knobs are the same on every synth engine. Mono restarts the envelopes from where they are, so with a slow release, a new note starts partway up. Retrig is mono with both envelopes starting from zero on every note, which gives the same attack and filter sweep however the release is set. Bass presets come an octave or two down, and the octave moves every note the track plays, including the written ones. Press **EDIT** once more for Play 2. Use **GROUP** (**KNOB 1**) to put the track with the drums or the melodic tracks. The group decides which master filter it goes through, the drums' or the melodic one. A slice track starts as drums and every other engine as melodic. Set a slice track to melodic for a sliced vocal or chord, or a synth track to drums for a synth kick. A kit is always drums. Use **low cut** (**KNOB 3**) to take the lows out of each note before the filter, like the Juno-106's high-pass slider. It's off at 0, then runs from 20 Hz up to 2 kHz. Use it to thin out pads, strings and stabs so they sit above the bass. **KNOB 4** sets the track's volume.

<img src="img/screen-envelope.png" width="240" alt="ENV: the amp envelope&#x27;s attack, decay, sustain and release, drawn" title="The Envelope page"> <img src="img/screen-filter.png" width="240" alt="ENV&#x27;s Filter page: an lp24 filter at 481 Hz, its curve drawn; PRESETS turns the type" title="The Filter page"> <img src="img/screen-lfo.png" width="240" alt="LFO: a wave LFO at 1/4 moving the filter cutoff, its shape drawn" title="The LFO page">

**ENV** opens on the amp envelope. Its attack, decay and release go from 1 ms to 10 s over most of the knob, and keep going past that up to about 40 s, for slow swells and long, sweeping releases. The filter's envelope works the same way. A MIDI CC reaches only 10 s, so set the longer times by hand. Next comes the filter, with cutoff in Hz, resonance, envelope amount and key tracking. Turn **PRESETS** to change its type (lp24, ladder, lp12, hp12, bp12, off). Then comes the filter's envelope, and last the two mod envelopes (see [Mod envelopes](#mod-envelopes)). **FX** has the track's two inserts (see [Effects](#effects)), then its sends to FX1 and FX2, its pan and its level. The two send effects themselves are on **GLO**. **LFO** has the type and its first three knobs on page 1, and its fourth and fifth on page 2. Press a button again for its next page.
When you choose a new type, it starts from its own defaults:

| Type | Page 1 | Page 2 |
| --- | --- | --- |
| wave | rate, amount, target | control, shape |
| drift | rate, amount, target | control, envelope |
| wobble | rate, vibrato, volume | envelope, shape |
| pump | source, amount, hold | release |

The wave's shapes are square, sine, ramp, saw and random. Random holds a new value for each cycle, like the sample and hold on an SH-101. Put it on the filter's cutoff for stepped bleeps.

Turn the rate knob left for synced rates, from 2/1 to 1/64, or right to run it free in Hz. Use target to choose a module, and control to choose one of that module's knobs:

- synth: the engine's four knobs, then the engine's other knobs that a mod envelope can move. On knit, that's osc 2's interval, level and fine tune, the sub, the noise, and sync's sweep and cross. On rayon, it includes the FM depth and feedback.
- envelope: attack, decay, sustain, release
- filter: cutoff, resonance, envelope, key tracking, low cut
- voice: volume, pitch, pan, insert 1 (Insert 1's first knob)

A target marked "free", such as "filter free", keeps running instead of restarting on each note.

The pump ducks the track each time its source plays. Turn **source** to choose a track, the metronome or **kicks**. A kit track as the source ducks on every one of its hits, hats and snares too. **kicks** ducks only on kicks, from every kit track: black key 1, or any key with the kick model. A muted kick still counts. Give the bass, the chords and the pad each a pump on **kicks** with its own amount and release.

#### Mod envelopes

The last two pages of **ENV** are **Mod env 1** and **Mod env 2**. Each is an envelope you point at one knob of the sound, and every note runs its own from its start, as the amp envelope does. Use them for a wavetable scan on every note, a pitch blip at the start of a pluck, an FM index that falls, or a filter that opens slowly on a pad.

The knobs are attack, decay, release and amount. Release sets how long the envelope takes to fall back once you let go of the key. It starts at the same setting as decay, so the envelope falls after the note just as it does during it. Amount is 0 at the middle, so turn it right to push the target up, or left to pull it down. At the ends it moves the target through its whole range, or 12 semitones for pitch. Press **SEL** for the rest:

- **TARGET** chooses the knob it moves: pitch, the engine's four knobs, the engine's second page, knit's osc 2 and Mod pages, rayon's Ops depth and feedback, cutoff, resonance, filter envelope, key tracking, pan or low cut. Turn **ALGORITHM** to step through the ones the track's engine has.
- **SUSTAIN** sets the level it holds at after the decay while you hold the key. It's 0 at first, so the envelope rises, falls and is done. Set it higher for a filter that opens and stays open while you hold a note.
- **LOOP** runs the attack and decay again and again while you hold the key, for a rhythmic wobble on each note.

The envelope adds to the knob, and to a lane's value, the way the LFO does. The LFO and both envelopes can move the
same knob together. A kit and a MIDI track have no mod envelopes.

MOD VIEW shows what the LFOs and envelopes do to the selected track's newest note while it sounds. A knob that the track's LFO or the shared LFO is moving gets a thin tick on its bar, at the value it has now, and a lane's red dot can show beside it. The Filter page draws its curve at the cutoff you hear, with the filter envelope and the LFOs added, and a faint line stays where the knob is set. On the Envelope pages, a dot travels along the curve as the note goes through its attack, decay, sustain and release. When the track is silent, you still see a free-running LFO and the shared LFO, because they keep moving the sound between notes. The envelopes and an LFO that restarts on each note wait for the next note. MOD VIEW is on to start with. To turn it off, set MOD VIEW to off in Setup's **SEL** list (**GLO**). It pauses while the sound takes more than 80 % of the processor, and comes back once that falls under 70 %.

## Effects

LOOM-8 has one list of effects, and you choose from it wherever an effect goes: each track's two inserts, the two send effects FX1 and FX2, and Master FX on the whole mix. An effect has the same name, the same three knobs and the same sound wherever it sits, and the fourth knob is always its mix. On an insert and on Master FX, the mix goes from dry to wet. On FX1 and FX2, it sets the return level.

### The list

The effects come in four groups, and you turn **PRESETS** to step through them in this order. When you choose an effect, its knobs go to their starting values. Settings that don't fit on the knobs are in an insert's **SEL** list, under the effects. On FX1, FX2 and Master FX, they're on the knobs while you hold **GLO**.

At their starting values, the effects sound about as loud as the sound without them, within about 1.5 dB on a track at an everyday level. So when you scroll through them, you compare sounds, not levels. The dirt effects keep the level, tremolo keeps it on average, and the effects with a dry and a wet sound (chorus, juno, lofi, delay, reverb) are as loud half mixed as dry. Rumble is the one effect that adds level, because its tail rings between the kicks, while the kicks stay as loud as dry.

| Group | Effect | Knob 1 | Knob 2 | Knob 3 | In SEL | Memory |
| --- | --- | --- | --- | --- | --- | --- |
| | off | | | | | |
| dirt | drive | amount: how hard it saturates; the level stays the same | tone: a low-pass after it, 400 Hz to 20 kHz | | | |
| dirt | rat | distort: after the RAT pedal, more gain and darker as it rises | filter: darker turned up | level: at its starting value (80) it's as loud as without the effect, whatever the distortion and however loud the track; turn it to trim from there | | |
| dirt | fold | amount: how far the wave folds over | bias: away from the center it folds one side more | | | |
| dirt | crush | amount: how far the bits and the sample rate drop | bits/rate: to the left it lowers the sample rate, to the right the bits, and in the middle both | | | |
| dirt | ring | depth of the ring modulation | ratio of its sine to the note, 0.25:1 to 7:1 | | | |
| dirt | tilt | pivot, 150 Hz to 6 kHz | tilt: darker to the left, brighter to the right, 6 dB each way at the ends | | | |
| color | tape | amount: worn tape, with saturation and a pitch wow that deepens as you turn it up | tone: the top-end roll-off, 1.5 to 18 kHz | | | for its wow, on FX1, FX2 and Master FX |
| color | sampler | amount: an old sampler's grain, 26 kHz and 14 bits down to 11 kHz and 11 bits | tone: its output filter, 2 to 20 kHz | | | |
| color | lofi | rate | bits | smooth | width | yes |
| movement | tremolo | rate: synced divisions to the left, free rates to the right, as on the LFO | depth | pan: at 0 both sides rise and fall together; turn it up and they move apart, until it auto-pans at the top | | |
| movement | phaser | freq | depth: how far the notches sweep | rate | feedback: sharper, more ringing notches | |
| movement | univibe | rate, as on tremolo | depth | vibrato: at 0 you hear the classic chorus; turn it up for the swept sound alone, a pitch wobble | | |
| movement | chorus | rate | depth | feedback | width | yes |
| movement | juno | mode: I, II or I+II, like the Juno-60's three buttons | tone: turn it down for a darker sound, like the Juno's bucket-brigade chips | | | yes |
| movement | autowah | sense: how far your playing opens the filter | reso | decay: how slowly it closes again | | |
| space | delay | time: a note value at the tempo | repeats | tone: how bright the repeats are | fine, width, wobble, smear | yes, a lot |
| space | rumble | decay: how long it rings after each kick | tone: its low-pass, 80 to 320 Hz | | | yes |
| space | reverb | size | decay (the plate: motion) | tone | type, damp (shimmer: shimmer) | yes, by its type |

A knob that chooses from a list moves one value a click. That goes for the delay's time, juno's mode, a synced rate and the reverb's type. On a synth track, ring and tape work on each note separately: ring's sine follows each note's pitch, and tape's wow bends every note together. On a kit, on FX1 and FX2, and on Master FX, ring uses a ratio of C4, and tape's wow runs through a short delay line.

The delay's **time** runs from 1/32 to 1/4D of the tempo, one value a click, with triplets and dotted values. Use **fine** to move it up to 25 % either way. A delay takes only the memory its time needs, so a short delay leaves room for other effects. It holds at most a second, so below 60 BPM a 1/4 plays at half its time, and below 90 BPM a 1/4D does, and the knob says "max". If you turn the time up and there's no memory for it, the delay keeps the memory it has and plays at half time, and LOOM-8 tells you "CAPPED AT 1/8, REMOVE AN EFFECT". To make room, turn off an effect you don't need or choose a smaller reverb. When there is memory, the echoes fade out for a moment and start again at the new time. At 56, **repeats** gives about eight echoes, and each 14 steps up doubles them. At 127 the knob says "hold", and the echoes ring on until you turn it down. **width** sets how far apart the echoes bounce, from the center at 0 to hard left and right at 127. **wobble** makes the time drift slowly, like tape, more with each repeat, and **smear** blurs each repeat a little more than the last, until the echoes turn into a wash. Turn **repeats** up high and add a little wobble and smear, and a single pluck rings on for many bars.

The reverb has thirteen types. Choose one by name with **TYPE**, and it starts at its own settings. When you choose the reverb, it starts as **lush S**, a small, wide reverb built like lush (Jon Dattorro's plate) at the scale of the reverbs in Mutable Instruments' Clouds and Rings. It needs the least memory of the smooth types. Turn **TYPE** to go through the types in this order: lush S, the PSX types, lush, shimmer, and the plate last. Nine types are the reverbs the original PlayStation's games used on its sound chip, and their names start with PSX: **PSX room**, **PSX studio S**, **PSX studio M**, **PSX studio L**, **PSX hall**, **PSX half echo**, **PSX space echo**, **PSX chaos echo** (it almost never stops) and **PSX one echo** (a single repeat). They run at the console's 22 kHz, so their top is soft and a little grainy, as the games sounded. **lush** is a smooth, wide plate based on Jon Dattorro's. **shimmer** is lush with its own sound fed back an octave up, so the tail rises in octaves, and its **shimmer** setting decides how much goes back in. **plate** is the reverb LOOM-8 started with, after 9W9's. The bigger types need more of LOOM-8's effects memory. If two delays already hold memory, say on a track's insert and on FX1, the largest types aren't offered until one of them goes. On the console types, **size** stretches their delays, from small and metallic up to the console's own at the top. **decay** sets how long the tail lasts, with the console's own in the middle, **tone** darkens the tail below the middle and thins it above, and **damp** softens the reflections. On lush and lush S, size also lengthens the gap before the tail, and damp darkens the tail as it fades. Lush S's size goes from a small room to about half of lush's. The page shows "Reverb" with the type's name under it.

**Rumble** is for techno. It treats the kick's reverb as a bass instrument: it keeps the lowest part of the kick out, filters the tail steeply, saturates it a little, and ducks on each kick so the tail swells back between them. Its decay starts at about 1.8 s, and you can turn it up to eight seconds or down to a short thump at 0. On a kit, rumble hears only the kicks, which are the first key and any key with the kick model, so the snare and hats stay out of it.

The effects marked in the Memory column share one pool of memory with FX1, FX2 and Master FX. An effect that holds memory keeps it, so a slot only offers the effects that would find room there now, counting the memory it already has. A delay you change to a reverb, for example, can use the delay's memory. When you turn **PRESETS**, it skips the effects that don't fit, and in the **SEL** list they're dimmed with "no memory" beside them. Pressing **SEL** on one says "no memory" and changes nothing. Turn another effect off or change it, and they come back. A new project's delay and lush S leave room for another delay or two, a few reverbs, or many choruses. A big reverb type takes more than a small one, and the reverb's **TYPE** skips the ones that won't fit.

An effect can still end up where there's no room, from a preset, a kit, a lane, MIDI or a project. It then passes the sound through unchanged (a send stays silent), and its page says "memory full, so it's silent" until something else gives its memory back. When a project loads, it gives out memory in a fixed order: FX1, FX2, Master FX, then the tracks in order, with Insert 1 before Insert 2. So a project that played when you saved it plays the same when you load it. When you stop, a delay's repeats and the tail of a reverb or rumble ring out.

### Insert 1 and Insert 2

Each track has two inserts, one after the other, after its filter and before its sends. Press **FX** for Insert 1, and again for Insert 2. Each takes any effect from the list. They work on the whole track, as a pedal would. A chord's notes go through them together, so a driven chord growls as one, and turning the track's level down on the Mix page doesn't change how hard it drives. On a kit, the inserts work on the whole kit, after its bus filter, and the keys' sends are taken before them.

<img src="img/screen-character.png" width="240" alt="FX&#x27;s Insert 1 page on T2: drive, a soft saturation, its curve drawn; knobs amount, tone and mix" title="Insert 1">

The page shows the effect's name, what it does and where it sits, with a picture of what it does to the sound: the curve a sample goes through (the faint line is the sound without it), the delay's repeats, the reverb's rings or the phaser's notches. Use **KNOB 1** to **3** for the effect's settings and **KNOB 4** for the mix, and at mix 0 the insert is off. Turn **PRESETS** to step to the next effect. The **SEL** list has every effect in its groups, then the effect's extras, and you press **SEL** on an effect to use it.

An effect's knobs can have [lanes](#mod) like any knob. To move Insert 1's first knob with the track's LFO, set its **control** knob on LFO page 2 to "insert 1". To move it with the shared LFO, set the shared LFO's destination to "insert 1". Each factory preset carries its inserts, so a preset is a whole sound, and COPY SOUND carries them too.

### FX1 and FX2

FX1 and FX2 are the two send effects, and every track shares them. Set how much each track sends to them on its Sends page: press **FX** until you see Sends. Because they're shared, their own pages are under **GLO**, right after Mix, and you can go straight there by choosing FX1 or FX2 in the Sends page's **SEL** list. Their pages work like an insert's page. Choose any effect from the list, use its three knobs, and turn **PRESETS** for the next effect. **KNOB 4** is the **return**, which sets how loud the effect comes back. An effect on a send returns only the sound it makes, and the track's own sound stays on the track. The keys play the track you were on.

<img src="img/screen-fx1.png" width="240" alt="GLO&#x27;s FX1 page: the delay with time, repeats, tone and return" title="FX1"> <img src="img/screen-fx2-hall.png" width="240" alt="GLO&#x27;s FX2 page: the reverb, lush S, with size, decay, tone and return" title="FX2, the reverb">

The **SEL** list has the effects. Hold **GLO** for the effect's extras on the knobs.

What goes into each effect has its own tab. On **SEND1** and **SEND2**, **KNOB 1** is **HP**, the send's high-pass, and **KNOB 2** is **LP**, its low-pass. On SEND1, **KNOB 3** is **>FX2**, which feeds FX1 into FX2. These tabs show the effect's screen, and **PRESETS** changes the effect from them too.

A new project starts with a delay on FX1 and lush S on FX2, and their high-passes keep the lows dry, so the echoes start at about 130 Hz and the reverb at about 230 Hz.

### Master FX

Master FX puts one effect on the whole mix, after the master EQ and before the compressor. To reach it, press **GLO** until you reach MASTER, then turn **ALGORITHM** to its FX tab. It's the same page again, with the mix on **KNOB 4**, and at 0 the effect is off. A new project starts with Master FX off. An effect that needs memory shares the pool with the sends and the tracks, and when a project loads, Master FX gets its memory after FX1 and FX2 and before the tracks. A project from an older version keeps its master tape or sampler, which becomes the effect on Master FX with the same settings.

## Players

Press **ARP** and turn **KNOB 1** to choose the player: off, arp, strum, hold, random or arp+. The player plays what you hold on the keys, and the pattern's notes. Press **ARP** again for the player's other pages.

<img src="img/screen-players.png" width="240" alt="Players: the arp at 1/16, up, one octave, with C4 E4 G4 held" title="The arp">

- **arp** plays the held notes one after another. Page 1 has the rate (1/4D to 1/64, with triplets and dotted values), the pattern (up, down, bounce, bounce+, played, random) and the range. Page 2 has the gate (how long each note lasts), a style, glide and stereo. Page 3 has hold and KEYS: with KEYS on **chords**, each key gives the arp a whole chord, the one the strum plays. With the pattern on **played**, a chord written on the piano roll plays in the order its notes were added. Moving, lengthening, rotating and pasting keep that order, and a note moved onto another step goes last. To change the order, remove a note and add it again. Notes must start on the same step to count as one chord, and chords that run straight into each other don't restart the order.
- **strum** plays a chord from one key, in C major: the white keys give C, Dm, Em, F, G, Am and Bdim. Hold up to eight keys together and they become the chord; from then on one key plays that chord moved along the scale. Roll strums it.
- **hold** keeps the notes you play until you play the next ones.
- **random** makes up each step's note, from the pattern's [note pool](#the-note-pool), or from all twelve notes when the pool is empty. Where the pattern has notes, those steps play, and a note's pitch sets the register; with no notes, every step plays, from C4. Its settings are over three pages:
  - **density** is the chance a step sounds.
  - **new note** and **new beat** (on screen: NEW PIT and NEW RHY) are the chance the notes, or the rhythm, change when a cycle ends. At 0 % the phrase repeats exactly. A block or the song looping round, a new block and PLAY all start again from the track's first phrase. NEW RHY also changes which steps late %, vel % and gate % pick; with those at 0 and density at 100 %, it does nothing.
  - **late %** is the chance a step comes late, by up to half a step.
  - **length** is the length of a cycle, 1 to 64 steps.
  - **vel %** and **gate %** are the chances a step's velocity or length changes.
  - **oct down** and **oct up** set how many octaves below and above a note may stray.
- **arp+** plays the held notes like the arp, but you choose how many notes fall in each bar, and how loosely. Every random choice comes from a **seed** you can set, so a pattern you like comes back when you turn back to the same number. It plays in time with the transport. Three pages:
  - **Arp+** has PLAYER, **NOTES** (1 to 16 notes a bar, spread as evenly as the bar's sixteen steps allow: 16 plays every step, 4 plays 1, 5, 9 and 13, 9 gives 1, 2, 4, 6, 8, 9, 11, 13, 15), **GATE** (the length of each note, as a share of the space the bar gives it) and **KEYS**. With KEYS on **notes**, the held keys play in turn, **in the order you pressed them**: press G, then C, then E and it plays G, C, E. The notes of a step play in the order they were added to it, after any held keys. With KEYS on **chord**, the [note pool](#the-note-pool) is the scale: a key that is in the pool plays the whole pool **starting from that note**, in the order the pool was picked, wrapping round, all in the octave above the key you pressed. Pick A, A#, C#, D and E, in that order: A plays A, A#, C#, D, E, and C# plays C#, D, E, A, A#. Pick A, C#, G, A#, E and D: G plays G, A#, E, D, A, C#. The pool is not moved to the key, so a note that is **not in the pool plays nothing**: the screen says NOTE NOT IN POOL and the note is ignored. With several keys held, each one that is in the pool plays its own run, the first pressed first: A3 then A4 plays the pool up from A3, then up from A4. A pitch that two runs share plays once, at its first place. The notes of a step that are not in the pool are silent, with no message. With no pool picked, the key plays itself. Hold **ARP** and **KNOB 4** becomes **HOLD**.
  - **Random** has **PUSH**, **VEL**, **GATE** and **ORDER**. Each is an amount, from 0 (regular) up. PUSH moves notes off their place by a step or two: a low amount moves a few, one step; more moves more, and further. A note pushed onto another one's step takes its place, so the bar has fewer notes and an uneven feel, even at 16 notes a bar. A note pushed past the start or end of the bar stays in it. VEL lowers some velocities from the key's. GATE lengthens and shortens some notes. ORDER plays that share of the notes from a random place in the list, not the next one. **Hold ARP** and the four knobs become the four **seeds** (PUSH SD, VEL SD, GATE SD, ORD SD), each 0 to 127.
  - **Repeat** sets, for PUSH, VEL, GATE and ORDER, the **bars** after which that one starts again from the beginning (1 to 16 bars, or **never**, which keeps on making new bars). Set 3 bars and the pattern of those three bars plays again, the same, for as long as you play.
  - Each of the four has its own seed and its own bars, so you can keep a push you like and look for a new velocity. The bars are counted from PLAY (or from the key, with the transport stopped). Leaving arp+ for another player empties the track's pools, as with random. Patterns' notes play through arp+ as they do through the arp.

### The note pool

The pool is the set of notes **random** may pick from, and the scale **arp+** plays when its KEYS is on chord. The pool also remembers the order you picked its notes in: a note taken out closes the order up, and one put back goes last. With the player on random, or on arp+ with KEYS on chord, on any of the **ARP** pages, hold **SEL** and tap a key to put its note in the pool. Do the same again to take it out.

- The pool holds note names, not keys: any C puts C in or takes it out, and the dots show on every C. The octave you hear comes from the pattern's note (C4 with no notes) and from **oct down** and **oct up**.
- A dot marks each note of the pool on the screen's keyboard, and its keys light up (with key lights on). The line above names the pattern and its notes, or says "all notes". On arp+ the notes are named in the order they were picked, the order they play in.
- A key without **SEL** only plays. While recording, a pick makes no sound and isn't recorded.
- Each pattern of each track has its own pool, saved with the project. **SEL** and **REC** undoes a pick.
- Changing the player to anything but random or arp+ empties the track's pools. Pasting a pattern doesn't bring its pool along.

The arp plays a pattern's note for as long as it lasts, together with any keys you hold, so a longer note gets more of the arp. When you change the player, or turn its hold off with no key down, it lets go of what it was holding.

## Mix and master

**GLO** has five sections: **MIX**, **FX**, **MASTER**, **LFO** and **SETUP**. Press **GLO** again for the next one. **GLO** opens the section you were last in, so press it until you reach MIX. On MIX, each track has a row: its number, a bar, and its level in dB. The bar fills with the track's colour as it sounds, the white block on it is the level, and the three faint lines are 0, -12 and -24 dB. T1 to T8 are on screen, and FX1 and FX2 (F1 and F2) scroll into view under them. The selection stops at T1 and at F2.

**SELECT** chooses the track and **ALGORITHM** sets its level. (With CONTROL set to X-Y they swap, as everywhere.) On FX1 and FX2 the level is how loud the effect comes back. Turn **KNOB 1** and **KNOB 2** to set the sends to FX1 and FX2, and **KNOB 3** to set the pan. **KNOB 4** does nothing here. On a drum track, you set the sends for each key on the Sends page of **FX**. To make a [lane](#mod) for the level, hold **SEQ** and turn **ALGORITHM**.

The keys play nothing on Mix. They work the mixer's mutes, which turn off a track's sound, not its notes. The track keeps playing underneath, so whatever is already in FX1 and FX2 rings out, and a mute stays as it is whatever the song does. The project saves these mutes.

The first eight white keys are tracks T1 to T8. Pressing one also selects its track.

- **Tap** a key to mute the track. Its own sound and its sends fade out over a few milliseconds. Tap it again to bring it back. A muted track's row turns grey.
- **Hold** a key to solo that track until you let go. Hold several to hear several. When you let go of the last one, the tracks come back as they were. A soloed track is heard even if you had muted it.
- **Tap twice quickly** to solo a track so that it stays, on every page. One more tap on any track's key ends the solo.
- Hold **SEL** and tap a key to make the track **wet only**. Its own sound goes off, but its sends stay on, so you hear only its reverb and echoes. A "W" shows at the end of its bar. To bring the track back, do the same again, or just tap the key.

With a drum track selected, the eleven black keys are its sounds. Tap, hold and double tap work as they do for tracks, but a solo stays inside that kit: the other sounds of the kit go quiet, and the other tracks play on. A lit key is a sound you hear, the brightest is the last one you pressed, and a dim key is muted or left out of a solo.

### GLO's sections

Press **GLO** again to go from MIX to FX, MASTER, LFO, SETUP and round to MIX. The header shows your track's number, the section, and on FX and MASTER the tab you are on, such as **4 MASTER / FILTER**.

FX and MASTER have **tabs** under the header. Turn **ALGORITHM** to go from tab to tab, round both ways. (With CONTROL set to X-Y, it's **SELECT**.) **SELECT** still chooses the track. Each of the two sections opens on the tab you left it on.

- **FX** has FX1 and FX2, the two send effects, then SEND1 and SEND2, what goes into each (see [FX1 and FX2](#fx1-and-fx2)).

**SEL** lists only what belongs to the page you are on:

- FX1, FX2 and MASTER's FX tab: their effects.
- SETUP: the FM-1's settings.
- The other pages have everything on their knobs, so there is no list, and **SEL** says "LIST nothing here".

**Hold GLO** for a page's second knobs, as **SEQ** does on the song and the piano roll. They change after a moment, or as soon as you turn one, and letting go then stays on the page.

- FX1, FX2 and MASTER's FX tab: the effect's extras, such as the delay's fine, width, wobble and smear, or the reverb's type and damp. With an effect that has none, the knobs stay as they are.
- MASTER's OUT tab: what the pump follows (source), its release and accent, and the master level.

**MASTER** has four tabs:

- EQ has low, mid and high (64 is flat) and **drive**. At 0, drive is off and the screen says "drive off". Turn it up to drive the whole mix, by up to +8 dB, into a soft clipper just before the limiter. Nothing changes up to about 6 dB under the ceiling. Above that, the peaks are rounded off smoothly, so the mix gets louder and denser, with the tips of the kick and snare shaved and a little grit added. The column at the right of the page rises from the bottom to show how hard you push, and a gray bar hanging from the top shows how deep the loudest peaks go into the clipper right now. With no bar, nothing is touched, and a short bar means the peaks are just being rounded. If the bar keeps reaching the bottom, the peaks are flattened against the ceiling, with several dB taken off them. You hear that as distortion, so push less.
- FX has one effect on the whole mix (see [Effects](#effects)).
- FILTER has DJ filters on the drums, on the synths and on the whole mix (below).
- OUT sets the drums' level, the melodic tracks' level, the compressor and the pump. Hold **GLO** for what the pump follows, its release and accent, and the master level.

### SETUP: the projects

<img src="img/screen-setup.png" width="240" alt="SETUP: three rows, one a project, each with its tempo and song length; the picked row offers OPEN, SAVE and NEW" title="The projects">

SETUP shows the three projects, one a row, with their tempo and the length of their song, or EMPTY. The open project has its number in a colored square.

Turn **SELECT** to pick a project and **ALGORITHM** to pick what to do with it (with CONTROL set to X-Y, the other way round), then press **HOME**:

- **OPEN** loads it.
- **SAVE** saves the project you have open into that row. It's then the open one.
- **NEW** wipes the row and opens a new project there, saved at once. It starts with plain sounds: T1 the kit, and T2 to T8 each engine's starting sound. The FM-1's settings stay as they are.

LOOM-8 asks before anything that loses work: OPEN with unsaved changes, SAVE over another project, and NEW on a row that holds one. **SEL** means yes and **HOME** means no.

**KNOB 3** (STOP) sends all notes off: every voice and held note goes quiet, and the transport carries on. **KNOB 4** (BPM) sets the tempo, a whole BPM a click. **KNOB 1** and **KNOB 2** do nothing.

The FM-1's settings are in the **SEL** list. It has LIGHTS (what the key lights show), THEME (b/w to start with, or tape deck or blueprint), AUTOSAVE, MOD VIEW (see [The synth pages](#the-synth-pages)), CPU and CORES, then ALL NOTES OFF and CONTROL. The version is the first line.

**This build leaves the Bluetooth and the USB and MIDI rows off that list**: BT MIDI, MIDI DEVICE, BT AUDIO, AUDIO DEVICE, the USB audio level, CLOCK, NOTES, CC IN and CC OUT. Nothing is switched off: each setting stays as it was last set. Where this manual mentions one of those rows, it describes the full list. How to put them back is in `docs/MENUS-REMOVED.md`.

CONTROL is the last row. It is "Y-X" to start with: **SELECT** goes up and down (tracks, rows) and **ALGORITHM** goes along (bars, steps). Set it to "X-Y" and the two knobs swap jobs everywhere, including with a page button held (**SEQ** + **SELECT** then moves a bar, **SEQ** + **ALGORITHM** a row), the tempo on **HOME** + **ALGORITHM**, and the **SEL** lists (**ALGORITHM** moves between rows, **SELECT** changes the value). The rest of this manual describes Y-X. Since the swap applies at once, turn the other knob to set it back. Like the other settings here, it belongs to the FM-1.

Use CPU to set the FM-1's processor speed. It comes set to 360 MHz, and 396 MHz gives about 10 % more room for voices and effects. The new speed starts the next time you turn the FM-1 on, and "(restart)" shows until then. 396 MHz is the top speed the chip's maker gives, but they don't use it for mass production, so it's off to start with. It uses a little more battery and makes the FM-1 a little warmer. If the FM-1 can't start at 396 MHz, it starts at 360 instead.

All of Setup's settings, including the theme, belong to the FM-1, not to the project. Every project you load or start keeps them as you left them. The count-in is COUNT-IN, on **KNOB 2** while you hold **REC**.

The **LFO** section holds the shared LFO. The project has one, and it moves the tracks you choose. Use it to open the filters of a few tracks together in one sweep, or to make a one-bar loop breathe across a 16-bar section.

- **KNOB 1** sets the shape: off, sine, triangle, saw up, saw down, square or random.
- **KNOB 2** sets the rate, from 16 bars to a sixteenth in time with the tempo, or 0.02 to 10 Hz free.
- **KNOB 3** sets how much, in either direction.
- **KNOB 4** sets what it moves: cutoff, resonance, pitch (up to 12 semitones), pan, volume, the FX1 or FX2
  send, or Insert 1's first knob ("insert 1").

Press black keys 1 to 8 to choose the tracks it moves, and their keys light up. The LFO starts again from the beginning when you press **PLAY**, so a long sweep lines up with the bars. On a kit, it moves every sound or just one. Press white keys 1 to 11 to choose one sound, such as a hat's pitch or the snare's send, and press white key 12 to go back to every sound. The "insert 1" destination always moves the whole kit's Insert 1.

**Master FX** puts one effect on the whole mix, after the EQ and before the compressor. You can choose any effect from the list the inserts and FX1 and FX2 use. For details, see [Master FX](#master-fx).

**Master filter** has three DJ filters, one knob each. **KNOB 1** filters the drums: every kit track, and what they send to FX1 and FX2. Their reverb and echoes follow the filter, while what is already ringing in FX1 and FX2 rings out. **KNOB 2** filters the melodic tracks and what they send, before the drums and the FX returns join them. **KNOB 3** filters the whole mix, returns and all, after the compressor and the pump and before Master EQ's drive and the limiter. Turn a knob left of the middle for a low-pass that closes from 20 kHz down to 60 Hz, or right of it for a high-pass that opens from 20 Hz up to 8 kHz. In the middle (62 to 66) the filter is off and the sound is exactly as it would be without it, and a new project starts there. **KNOB 4** sets the resonance of all three, up to a strong peak at the cutoff, and the level is made up for it so a resonant sweep doesn't jump. A filter glides as you turn it, by hand or over MIDI, and fades in when you leave the middle. To take the drums out for a breakdown, turn **KNOB 1** to the left and leave the bass and chords playing. To thin the synths under a full kick, turn **KNOB 2**. For a build, open the mix's high-pass, and drop it back to the middle on the one. The screen draws each filter's curve, and each knob's bar grows from the middle, to the left for a low-pass and to the right for a high-pass.

A kit's sends go through its own filter too, just as its sound does. That's the dynamic filter on the Filter page under **ENV**. A kit's inserts don't reach its sends, so a kit with drive on Insert 1 sends clean hits to FX1 and FX2.

**Pump** is **KNOB 4** on Master out. Each time the kick plays, it lowers the mix by up to 24 dB and lets it swell back up. That's the big-beat breathing of house and French touch. When a kit drives the pump, through its kick or as a kit track, it lowers the melodic tracks and leaves the drums alone, so the kick keeps its punch. When a melodic track or the metronome drives it, it lowers everything. Accented kicks pump harder. The pump works even with comp at 0, and even when the kick is muted. So a silent kick can drive it: write a kick on a track, mute it, and the mix breathes to a beat nobody hears. At 0 the pump is off, and a new project starts there. Its **SEL** list has these rows:

- **pump by** sets what drives the pump. **kick** means any kick of a kit: black key 1, or any key with the kick model. **T1** to **T8** means that track. On a kit track, that means its kicks, so one kit's kick drives the pump and another's doesn't. On a melodic track, it means any note, whether it's a bass, a chord or a muted ghost track. **metronome** means the click, on every beat while it sounds.
- **release** sets how fast the mix swells back, from 10 ms to 1.5 s. It starts at 107 ms. Long releases breathe
  across the beat, and short ones only nick the kick's tail.
- **accent**, when on, makes each hit pump by its velocity, so a soft hit pumps about half as deep as a full one.
  When it's off, every hit pumps fully.
- **master level** sets the output level, which is the drive into the limiter. 100 is unity.

This pump works on the whole mix. A track's own pump LFO (above) still ducks just that track. Use the track's pump LFO for a bass that gets out of the kick's way while the rest plays on.

<img src="img/screen-mix.png" width="240" alt="Mix: a row for each track with its level meter, fader and level in dB; knobs fx1, fx2 and pan" title="The mixer"> <img src="img/screen-sends.png" width="240" alt="FX&#x27;s Sends page: the track&#x27;s sends to FX1 (delay) and FX2 (reverb lush), its pan and level" title="The sends"> <img src="img/screen-master.png" width="240" alt="Master EQ: low, mid and high, flat at 64" title="Master EQ"> <img src="img/screen-master-filter.png" width="240" alt="Master filter: three curves, the drums' a resonant low-pass at 5.8 kHz, the melodic group's and the mix's high-passes at 73 Hz; knobs drums LP 5.8 kHz, mel HP 73 Hz, mix HP 73 Hz, res 90" title="Master filter"> <img src="img/screen-master-out.png" width="240" alt="Master out: bars for drums, melodic, comp and pump; knobs drums 100, melodic 100, comp 30, pump 4.0 dB" title="Master out">

### Bluetooth

*This build leaves the Bluetooth rows off Setup's list, and SETUP no longer shows their state (see `docs/MENUS-REMOVED.md`). Bluetooth MIDI stays on or off as you last set it.*

LOOM-8 can play through Bluetooth headphones or a Bluetooth speaker, and it can connect to a Bluetooth MIDI keyboard or controller. You set both up in Setup's **SEL** list. Its Bluetooth rows come in two pairs:

- **BT MIDI** turns Bluetooth MIDI on or off. To switch it, turn **ALGORITHM** or press **SEL**. When it's off, the FM-1 stops showing up as a Bluetooth MIDI device and lets go of any computer, phone or MIDI device connected. Bluetooth audio keeps working. BT MIDI is on to start with.
- **MIDI DEVICE** shows the MIDI device connected, "choose", or "BT MIDI off". Press **SEL** to choose one. If BT
  MIDI is off, turn it on first.
- **BT AUDIO** turns Bluetooth audio on or off. To switch it, turn **ALGORITHM** or press **SEL**. Turning it on connects the device you used last.
- **AUDIO DEVICE** shows the headphones or speaker playing, or "choose". Press **SEL** to choose one.

To connect headphones or a speaker, put them in pairing mode, then press **SEL** on AUDIO DEVICE. The list's first line tells you what to do. It says "looking for devices..." while LOOM-8 looks, "choose one and press SEL" once it has found some, or "none found. Turn on pairing". The devices you've used before come first, marked "paired", and the one in use shows "playing" or "connecting" instead. After them come the devices LOOM-8 found, marked "new". Turn **SELECT** to one and press **SEL** to connect. A new device is paired and remembered, and LOOM-8 remembers four. While Bluetooth audio plays, the FM-1's own speaker and headphone jack are silent. The sound reaches your ears 150 to 300 ms after you play, so use it for listening, not for playing in time.

- **LOOK AGAIN** looks for devices again. The sound stops for a moment while it looks, because the radio can't look
  and play at once.
- **FORGET** forgets a remembered device. Choose the device with **ALGORITHM** and press **SEL**. LOOM-8 asks first.

LOOM-8 keeps both settings when you restart. BT MIDI stays off if you switched it off. When BT AUDIO is on, LOOM-8 reconnects the device you used last. A new project, and every project you load, keeps these settings as they are.

To connect a MIDI keyboard or controller, switch it on, then press **SEL** on MIDI DEVICE. LOOM-8 looks for Bluetooth MIDI devices while the list is open, and the list's first line says so. The devices it finds are marked "found". Turn **SELECT** to one and press **SEL** to connect. Its notes and CCs play LOOM-8 just as a computer's would, and what LOOM-8 sends goes to it too. To disconnect it, press **SEL** on MIDI DEVICE again, then on DISCONNECT. LOOM-8 has one Bluetooth MIDI link at a time, so while a computer or phone is connected to the FM-1, LOOM-8 can't connect to a device.

In both lists, press **SAVE** or **SEL** to connect the device you've chosen, and press **HOME** to go back.

When a phone or an app asks for a code to pair with the FM-1, the header shows the code on every page ("PIN 042613"). Type it on the phone.

### MIDI

LOOM-8 speaks MIDI over USB and over Bluetooth, and it works the same on both. What comes in from either one plays,
and what LOOM-8 sends goes out on both.

While LOOM-8 runs, the FM-1 shows up as a Bluetooth MIDI device, unless BT MIDI is off. Its name is "FM-1" and four letters and digits of its own ("FM-1 5132"). The name stays the same every time, so you can tell two FM-1s apart. On a Mac, open Audio MIDI Setup, choose Window > Show MIDI Studio, click the Bluetooth button, and click Connect next to your FM-1. On an iPhone or iPad, connect from the app you play with. Most apps have a Bluetooth MIDI button in their MIDI settings. Bluetooth bunches messages together, so LOOM-8 plays a clock that comes over Bluetooth by the times the sender stamped on it. The tempo is as steady as over USB, but about 75 ms late. To line LOOM-8 up with your DAW, set the DAW's clock delay (or MIDI sync offset) to send the clock about 75 ms early. Notes and CCs play as they arrive.

Use CLOCK, in Setup's **SEL** list, to decide who keeps time:

- **receive** is the setting to start with. LOOM-8 follows a MIDI clock coming in, with its Start, Continue and
  Stop, and sends no clock. With no clock coming in, it plays at its own tempo. Half a second after a clock stops,
  it goes back to its own tempo.
- **send** has LOOM-8 keep time and send its clock, with Start, Continue and Stop, over USB and Bluetooth. It
  ignores any clock or Start and Stop coming in.
- **internal** has LOOM-8 keep time without following or sending a clock.

A project from 0.7 or older opens on send if it sent the clock, and on internal if it didn't.

Each track has its own channel. T1 to T8 start on channels 1 to 8. To put a track on another channel, use MIDI CHANNEL on the track's **SEL** list (**EDIT**). The track sends its notes and CCs on that channel, and notes and CCs that come in on it play the track. Several tracks can share a channel: they all send on it, and a note that comes in plays them all. FX1 is on 9, FX2 on 10, and the master on 11, as long as no track is set to that channel. Notes on any channel that no track is set to (12 to 16 to start with) play whichever instrument track is selected. Notes on 9 and 10 do nothing while FX1 and FX2 have them. Pitch bend on a track's channel (or on a channel no track is set to) bends that track up to 2 semitones either way.

You can also record LOOM-8 on a computer over USB, where it appears as an audio input with ten channels at 44.1 kHz. Channels 1 and 2 carry the master, as you hear it. Channels 3 to 10 carry tracks 1 to 8, one track each, so you can record every track on its own. Each track's channel has the track at its level, before its pan, with its own filter and inserts. The send effects and the master's EQ, Master FX, filters, compressor and pump are only on channels 1 and 2. A track muted at the mixer is silent on its channel. To set the level of all ten, use USB audio on Setup's **SEL** list. With **follows volume**, MASTER sets it. With **full level**, the speaker follows MASTER and the recording stays at full level. With **stereo**, the master is recorded at full level, as with **full level**, and channels 3 to 10 are silent. Use **stereo** when you only record the master, because sending the tracks takes some of LOOM-8's time, which a busy song may need.

On Windows, a DAW such as Reaper uses one audio driver at a time. With WASAPI or ASIO, LOOM-8 and the device you
listen on must run at the same rate. Most headphones and speakers are set to 48 kHz, so set yours to 44.1 kHz too:
open Windows' Sound settings, choose the output device, and set its format to 44100 Hz. If it has to stay at
48 kHz, choose DirectSound in your DAW instead, which converts between the two rates. A bridge such as ASIO4ALL also
converts, but what you hear through it can distort. The recording itself stays clean.

The TRS jack is a MIDI input. Notes, CCs, and MIDI clock with start and stop all work from it, just as over USB. Only SysEx doesn't. The FM-1 has no MIDI out jack, so LOOM-8 sends only over USB and Bluetooth.

Each track's **SEL** list on **EDIT** has MIDI OUT and MIDI CHANNEL. With MIDI OUT on, the track's notes go out on
its channel, as long as Setup's NOTES is on too. MIDI OUT is on in a new project. To play an outside synth that
listens on a fixed channel, set the track's MIDI CHANNEL to that channel. If a note is still sounding when you change
the channel, it ends on the old one.

Notes that come in play the track, and record, but LOOM-8 doesn't send them back out. It doesn't send the arp or
strum they start either, so a DAW that sends them back doesn't cause a loop. The keys you play on LOOM-8 and the
sequencer's notes do go out. A track's arp, strum or hold follows the last key that played it. So if a note from
your DAW joins an arp you're holding on LOOM-8, the arp stays off MIDI out until you play a key on LOOM-8 again.

A CC moves the matching knob or switch, scaled to its range. On a channel no track is set to, it moves the knob or
switch of the selected instrument track.

| CC | Synth track | Kit track |
| --- | --- | --- |
| 7 | level | level |
| 10 | pan | pan |
| 91 / 93 | send I / send II | every sound's send I / II, moved by the same amount |
| 9 | mute (64 and up: muted) | mute |
| 74 | cutoff | the bus's hi cut |
| 71 | resonance | the bus's low cut |
| 73 | attack | kit attack |
| 72 | release | kit length |
| 75 | decay | - |
| 5 | glide | - |
| 1 | LFO amount | - |
| 76 | LFO rate (on a pump, its source) | - |
| 94 / 95 | Insert 1 mix / Insert 2 mix | Insert 1 mix / Insert 2 mix |
| 16-26 | - | mute sound 1-11 (64 and up: muted) |
| 80-90 | - | pan of sound 1-11 |
| 102-112 | - | level of sound 1-11 |

| CC | FX1 / FX2 | Master |
| --- | --- | --- |
| 7 | return level | level |
| 16-18 / 19 | the effect's knobs 1-3 / the return | EQ low / mid / high / drive |
| 20-23 | - | Master FX: the effect / knob 1 / knob 2 / mix |
| 24-27 | - | drums level / melodic level / comp / pump |
| 28 | - | pump release |
| 29 | - | Master FX: knob 3 |
| 30 / 31 | - | Master filter: the drums' filter / the melodic filter |
| 74 / 75 | low-pass / high-pass | Master filter: the mix's filter (74) |
| 71 | - | Master filter: the resonance (all three) |
| 93 | feed into FX2 (channel 9 only) | - |

A mute CC (CC 9, or 16 to 26 on a kit) does what a tap on a mixer key on Mix does. While you record, a CC on a track's parameter records into that track's pattern lanes. Program Changes are ignored.


Use CC IN, in Setup's **SEL** list (**GLO**), to tell LOOM-8 what a controller's knobs send. **absolute** is the setting to start with, for pots and faders. A CC's value is where the parameter goes. **relative** is for endless encoders that send relative values. On a Launchkey, set its encoders to relative. Each message turns the parameter by its amount, in the knob's own steps, so nothing jumps when the FM-1's value and the encoder's disagree. Both of the usual relative codes work: values around 64 (65 is +1, 63 is -1) and signed values (1 is +1, 127 is -1). Mutes work the same in both settings, because a mute is a switch. A value of 64 or more mutes, and less unmutes, so a pad that sends 127 and 0 mutes and unmutes. Like CC OUT, CC IN belongs to the FM-1 and is kept across projects.

CC OUT is in Setup's **SEL** list (**GLO**) and is on to start with. With it on, when you turn a mapped knob or change a mapped **SEL** row by hand, LOOM-8 sends its CC on the track's channel, as long as the track's MIDI OUT is on. FX1, FX2 and the master always send. Apart from mutes, LOOM-8 never sends back what comes in. It never sends lanes or presets either. It doesn't send a kit's CC 91 / 93, because each sound's own send is a separate parameter, and that isn't mapped.

Mutes are the exception. With CC OUT on, whenever a track's mute changes, LOOM-8 sends CC 9 on the track's channel (127 muted, 0 playing), as long as the track's MIDI OUT is on, so a controller's mute pads follow LOOM-8. Solo sends nothing.

on LOOM-8 or when you load a project, LOOM-8 sends that scene's Program Change on channel 11. A scene change that
came in over MIDI isn't sent back.
## Saving

When you turn the FM-1 on, LOOM-8 opens the project you saved or loaded last. It saves by itself three seconds after your last change, once it is stopped and silent, because writing to the flash would cut the sound. Until then the header shows a small gray square and **SAVE** lights. Press **SAVE** to save at once.

To save to another slot, hold **SAVE** and press white key 1 to 3, or use SAVE on [SETUP](#setup-the-projects). If the slot holds another project, LOOM-8 asks first. To save only when you press **SAVE**, set AUTOSAVE to off on Setup's **SEL** list.

A new project (NEW on SETUP) starts with plain sounds: T1 the kit, and T2 to T8 each engine's starting sound. Projects have no names; SETUP shows the three of them with their tempo and song length, and which is open.

**This fork loads only its own projects.** A project saved by the original LOOM-8, or by an earlier version of this fork with a different format, says OLD FORMAT and opens as a new one. User presets and user kits carry over.

To keep a track's sound, go to a sound page, hold **SAVE** and press white key 1 to 16: it becomes user preset U1 to U16. For U17 to U64, use SAVE AS PRESET on the page's **SEL** list.

### The site's pages

The installer you build comes with pages for samples, presets and backups. To open them, serve the site folder and visit <http://localhost:8000> in Chrome or Edge, with the FM-1 connected by USB:

```
python3 -m http.server 8000 --directory app/build/site
```

- **Samples** loads your own samples and wavetables, and makes kits.
- **Presets** sends preset packs, or Juno-106 and Prophet-5 banks turned into knit sounds, to the 64 user presets and 8 user kits.
- **Backup** saves the projects, presets and samples to a file and puts them back. Putting one back replaces all three projects and the presets, and LOOM-8 asks first.

These pages are the original's and have not been tested with this fork. From a terminal, the same can be done with `python3 base/tools/fm1_backup.py backup FILE --magic LM8B` (and `restore FILE`), and `python3 tools/loom_samples.py backup FILE` (and `restore FILE`).

## Page by page

| Button | Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 | Keys |
| --- | --- | --- | --- | --- | --- | --- |
| SEQ | Song | MOD | | blocks | func | play |
| SEQ held | Song | pattern | bars | start | loop | white 1-8: tap mute, hold solo, twice: solo stays |
| SEQ | Piano roll | MOD | chance | notes | func | play; REC: write |
| SEQ held | Piano roll | pattern | length | start | loop | play without writing |
| SEQ | Piano roll, MOD on | MOD | shape | | value | play |
| SEQ (MD) | Lanes | MOD (the lane) | | zoom | value | the lane's track |
| SEQ held | Lanes | MOD pattern | length | | | |
| REC held | song, piano roll, Lanes | click | count-in | rec mode | +step (piano roll) | |
| EDIT | Engine | the engine's four | | | | play |
| EDIT again | Play | mode | porta | bend | octave | play |
| EDIT again | Play 2 | group | | low cut | volume | play |
| EDIT (slice, custom slices) | Slices | slice | start | fine | zoom | play |
| EDIT (rayon) | Sub, Ops | see [Rayon](#rayon) | | | | play |
| EDIT (acid) | Sub | drive | type | shaper | | play |
| EDIT (knit) | Osc 2, Mod, Levels | see [Knit](#knit) | | | | play |
| EDIT (sample, loop modes) | Loop | loop start | loop len | | | play |
| EDIT (tartan; tulle; lace; midi) | Voices, Morph; Sub, Grain; Exciter; Engine 2 | see the engine's section | | | | play |
| EDIT, drum track | Engine, Sound, Sends | the key's knobs; model, random, pan, volume; its fx1, fx2 | | | | black: the key; white: its steps |
| ENV | Envelope | attack | decay | sustain | release | play |
| ENV again | Filter | cutoff | reso | env | keytrack | play; PRESETS: the type |
| ENV again | Filter env (not on acid) | attack | decay | sustain | release | play |
| ENV again | Mod env 1, Mod env 2 | attack | decay | release | amount | play; SEL: target, sustain, loop |
| ENV, drum track | Envelope | attack | hold | decay | delay | black: the key |
| ENV again, drum track | Filter | cutoff | reso | env | drive | black: the key; PRESETS: the type |
| ENV again, drum track | Kit env | delay | attack | random | length | play |
| ENV again, drum track | Kit filter | low cut | comp | drive | hi cut | play; PRESETS: on or off |
| FX | Insert 1, then Insert 2 | the effect's first | second | third | mix | play; PRESETS: the effect |
| FX again | Sends | fx1 | fx2 | pan | level | play |
| LFO | LFO, then LFO 2 | type; the type's fourth | its first; fifth | second | third | play |
| ARP | Players | player | its first | its second | its third | play, through the player |
| ARP again | Players 2, Hold (arp), Players 3 (random), Random and Repeat (arp+) | see [Players](#players) | | | | play |
| GLO | Mix | fx1 | fx2 | pan | | ALGORITHM: level; white 1-8: tracks, black: a kit's sounds (tap mute, hold solo) |
| GLO again | FX: FX1, FX2 | the effect's first | second | third | return | ALGORITHM: the tab; play; PRESETS: the effect; hold GLO: its extras |
| | FX: SEND1, SEND2 | HP | LP | >FX2 (SEND1) | | PRESETS: the effect |
| GLO again | MASTER: EQ | low | mid | high | drive | ALGORITHM: the tab |
| | MASTER: FX | the effect's first | second | third | mix | PRESETS: the effect |
| | MASTER: FILTER | drums | melodic | mix | res | |
| | MASTER: OUT | drums | melodic | comp | pump | hold GLO: pump source, release, accent, level |
| GLO again | LFO | shape | rate | amount | dest | black: the tracks it moves; white 1-11: a kit's sound, 12 all |
| GLO again | Setup | | | STOP: notes off | BPM | SELECT: the project; ALGORITHM: OPEN, SAVE, NEW; HOME: do it; SEL: the settings |

## Questions

### Is there a chord mode?

The strum player builds a chord from one key, in C major, or plays a chord you held, moved along the scale. See [Players](#players). Tartan plays a chord from each note.

### Can it record knob movements?

Yes, into a pattern or onto the song's MD row. See [Recording](#recording) and [MOD](#mod). You can also draw them by hand.

### Does live recording quantize?

Yes. Set QUANT in the piano roll's **SEL** list: how far notes are pulled onto the steps, from 0 to 100 %.

### Is there sidechain?

Yes, the pump. Press **GLO** until you reach MASTER, turn **ALGORITHM** to OUT and turn **KNOB 4**. The whole mix ducks with the kick. To choose what drives it, hold **GLO** and turn **KNOB 1**.

### Can I use my own drum samples?

Yes. Use Make a kit on the site's Samples page to put your samples on a kit's black keys. You can also set any kit key's model to sample.

### Can I control LOOM-8 from a MIDI controller?

Yes. Notes and CCs come in over USB, Bluetooth and the TRS jack. T1 to T8 start on channels 1 to 8. See [MIDI](#midi).

### Where is the tempo?

Hold **SEL** and turn **SELECT** on any page (with CONTROL set to X-Y, turn **ALGORITHM**), or turn **KNOB 4** on SETUP, or use TEMPO in the song's **SEL** list.

### Can I export a song as audio?

Not from this fork yet: the original's export page is not built or tested here. Record the USB audio on a computer instead (see [MIDI](#midi)).

## Troubleshooting

To put the FM-1 in update mode, hold **REC** while you switch it on. If you installed m-bootloader with the web installer, the installer can reach the FM-1 in this mode, and you can hold **PLAY** instead to open m-bootloader's recovery menu. Without m-bootloader, **REC** starts the chip's own update mode, which only the rescue below can reach.

If LOOM-8 crashes, it shows a red CRASH screen and restarts by itself a few seconds later. If you report the
problem, include the numbers on that screen (a photo is easiest) and what you were doing.

If LOOM-8 crashes twice in a row while starting, it starts in SAFE MODE instead. There's no sound, but USB works,
so the web installer can reach it. Install LOOM-8 again, or put the stock firmware back from the same page. Press
**PLAY** to try starting LOOM-8 normally again. If even safe mode fails twice, the FM-1 drops into the chip's own
update mode, and only the rescue below can reach it.

### Recovering an FM-1 that won't start

An FM-1 in the chip's own update mode shows a blank screen, and neither the web installer nor M-VAVE's updater can see it. On a Mac, a script can put M-VAVE's firmware back using the USB cable you already have. M-VAVE's own M-FLASHER can do the same.

Open Terminal, paste this line and press Return:

```
bash -c "$(curl -fsSL https://raw.githubusercontent.com/hugelton/felucca-bsp/main/tools/fm1_rescue.sh)"
```

1. If a window asks to install the command line developer tools, click Install. When it's finished, paste the line
   again.
2. If it asks for a password, type your Mac password (nothing shows as you type) and press Return.
3. When it says it's waiting, plug the FM-1 in and switch it on. If it starts normally instead, switch it off, then
   hold **REC** while you switch it back on. The script catches it and checks the chip. It saves a backup of the
   FM-1's memory in the `fm1-rescue` folder in your home folder, and asks before it writes anything.
4. Type **yes** and press Return. Don't unplug anything until it says it's restarting the FM-1. The FM-1 then
   starts into its original firmware, and you can install LOOM-8 again from there.

The script downloads M-VAVE's FM-1 firmware (V16 and V15) and JieLi's flash loader, and checks them against known
fingerprints. It writes only the firmware area of the memory, never the bootloader or the FM-1's own settings, and
it checks everything it writes. Running it again is always safe. If it fails, copy everything in the Terminal
window and [open an issue](https://github.com/charlesvestal/fm1-loom/issues). If the FM-1 never shows up at all,
Felucca's [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) can still reach it. It's a small
RP2040 board wired to the USB lines.

## Credits

LOOM-8's way of working owes a great deal to teenage engineering's OP-XY. LOOM-8 is not affiliated with teenage
engineering. It is built on fm1-base and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), and it
borrows Polly's menus and X0X's sequencer discipline. The idea for the export page came from Bloomy, gfcalvi's
fork of LOOM-8.

Cane and voile are Mutable Instruments Braids by Émilie Gillet (MIT). Acid is X0X's 303, from Open303 by Robin Schmidt (MIT), with jc303's Devilfish ranges by midilab and dm-Rat's RAT drive by Dave Mollen (GPL-3.0). That makes LOOM-8 GPL-3.0 as a whole. The plate reverb is after 9W9 by athousanddetails, and its PlayStation modes are PSXVerb's. Lush and lush S follow Jon Dattorro's plate design, which Mutable Instruments' Clouds and Rings also use.

The factory breaks are free loops by u/FCTRYBEATS. The 909 kick, snare and clap are renders of 9W9 by
athousanddetails, and the hat is ER-99's, by Matthew Cieplak. The recorded instruments come from the Versilian
Studios Chamber Orchestra 2 Community Edition (CC0).

Bluetooth runs on Optimist's own stack by Henri David (MPL-2.0), with Android's SBC encoder (Apache-2.0), micro-ecc
by Kenneth MacKay (BSD-2-Clause), and the radio's set-up after JieLi's AC79 SDK (Apache-2.0).
