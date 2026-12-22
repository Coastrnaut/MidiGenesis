# Data model: MG-3350

- TurnRequest: property (pitch, tempo, dynamics, structure, timing); role; fromBar, toBar (1-based, inclusive); direction (+1 up/louder, -1 down/softer); value (BPM for tempo, bar count for structure).
- TurnResult: status (met, not met, unknown); evidence; notesChanged; changedFromBar/changedToBar (0 when none).
- Text: `<status>: <evidence>; notes changed: yes|no; changed region: bars a-b|none`.
