# Piano roll tools

These tools belong to the layered piano roll of the Edit page. They change what you see or help with one edit at a time.
Nothing is written to the song until a note is changed, and every change is one undo step. The buttons stand at the right
end of the tab row above the roll.

## Only the drums you use

More, Only used drum rows, folds a drum track: the roll shows one row for each drum that has a note, the highest key on
top, with its number and name ("36 Bass Drum 1"). More, Add a drum row, adds the row of a drum that has no note yet, so you
can draw on it. Notes of other tracks whose row is not shown cannot be selected in this view, so no command changes them
unseen; a selected one is let go when folding starts. Switching it off, or making another instrument active, shows all rows at the place where you were.

## A time range

Hold Alt and drag over an empty place to set a time range. Ctrl+Alt+Shift+Right and Ctrl+Alt+Shift+Left move its end by one
grid step, also through empty bars (by one beat when snapping is off). Without a range they start from the selected notes.
The notes that start in the range are selected. L plays the range in a loop, or the selected notes when there is no
range; Shift+L ends the loop. (Ctrl+L switches the loop of the transport, and Ctrl+Shift+L the Professional level.) Escape
removes the range. Jumping to another place and moving the playhead never change it.

## Moving notes to the grid, with swing

More, Move notes to the grid, works on the selected notes, and only on those that start in the time range when there is one.
Straight moves each note to the nearest grid line. The swing entries put every second grid position later: 50 % is straight,
66 % is close to a triplet feel. The new places are shown first, with a list that says for each moving note how far it moves
and why. Enter applies it, Escape drops it. Notes that stay are only counted.

The grid is the one of the roll. The Snap button switches snapping on or off for drawing, moving and resizing; holding Alt
does the opposite for one drag.

## Velocity

- More, Set velocity, gives all selected notes one value from 1 to 127.
- In the velocity lane, R makes a straight ramp from the first to the last selected note by time, so the notes of a chord are
  equally loud. Shift+R goes by the order of the notes, the lower note of a chord first, so a chord rises too.
- E and Shift+E show the same two ramps without applying them. The old and the new value stand beside each note that
  changes. Enter applies exactly these values, Escape drops them. A new selection drops them too.

## New and moved notes

- A new note gets the length of the note you moved or resized last. Before that it is one grid step long. Dragging still
  sets the length by hand.
- More, Hear notes while dragging them, plays a note with the sound of the active track each time it reaches another key.
  It is off at the start.

## Going back

- U goes back one zoom step, up to 50 steps.
- Shift+U brings back the earlier selection, up to 50 steps. It does not touch the song; Ctrl+Z still undoes edits. Notes
  that are gone or locked are left out.

## All tracks for a moment

The roll normally edits the active track only. Hold the All tracks button to edit the notes of every visible track until you
let go, or click it to do so for one edit. Locked and hidden tracks stay out. Afterwards the tracks you could edit before
are back. An edit that changes several tracks at once still asks you to confirm with Enter.
