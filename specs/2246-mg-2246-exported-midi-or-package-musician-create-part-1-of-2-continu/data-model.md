# Data model: Chord symbols, no sound changes, and production MIDI from the studio command

| Item | Rule |
|---|---|
| Chord symbol | root step and alter, kind, kind text, bass if it differs from the root, degrees, offset |
| `options.program_changes` in `stems.json` | `false` when the option is used; otherwise the key is absent |
| `chord_symbol` in the export report | disposition `dropped`, with the chord's text and position |
