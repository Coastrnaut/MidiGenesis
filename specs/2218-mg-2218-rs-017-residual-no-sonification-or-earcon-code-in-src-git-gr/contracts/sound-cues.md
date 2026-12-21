# Contract: sound cues of the layered roll

- `N`: one step forward. `Shift+N`: one step back. A step is a grid step with snapping on, else a beat.
- The first press starts at the note cursor, or at the left edge of the view when there is no cursor note. The position is that place;
  the next press moves on.
- Status and accessible text: `Bar 2 beat 1: note C4 (60).`, `Bar 2 beat 2: rest.`, `Bar 5 beat 1: locked.` Refusals:
  `Already at the start of the song.`, `Already at the end of the song.`, `No active track.`
- When an editable note starts in the place, the note cursor goes to it; the selection stays as it was.
- `Ctrl+arrows` (note cursor) report their place in the same way.
- Command `actionRollSoundCues`, View > "Piano roll sound c&ues", checkable, off at first.
- A cue is left out while the shared transport is playing.
