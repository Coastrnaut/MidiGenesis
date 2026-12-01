# Data model: MG-417 Grid and snap

View state unless applied through the EditSink.

- **GridDivision**: kind Bar | Beat | Note; denominator in {1,2,4,8,16,32,64} (Note); tupletActual, tupletNormal in 1..15, both 1 or both > 1; dotted (Note, not with a tuplet). Label "Bar", "Beat", "1/16", "1/8 triplet", "1/16 5:4", "1/4 dotted".
- **TickStep**: reduced rational num/den ticks; Note: 4*ppq*normal*(dotted?3:1) / (denominator*actual*(dotted?2:1)); Beat: ticksPerBeat(bar); Bar: ticksPerBar(bar).
- **SnapSettings**: enabled (default true), division (default 1/16). Override held inverts enabled for one gesture.
- **QuantizeOptions**: division, starts (default true), ends (default false), strengthPercent 1..100 (default 100; movement rounded toward the grid).
- **QuantizeChange**: noteId, trackId, oldStart, newStart, oldDuration, newDuration. **QuantizePreview**: changes (ascending note ID, changed only), unchanged count, summary.
- **NoteTiming** (edit): noteId, start, duration. NoteEdit Timing: targets[i].noteId == timings[i].noteId.
