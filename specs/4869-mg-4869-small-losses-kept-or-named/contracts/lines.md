# Contract: lines and refusals of MG-4869

All wording is a default for the owner.

| Where | Text |
|---|---|
| `import.pedal_at_note_end`, loss | `at 2 places the pedal goes down just as a note ends; an exported file has the pedal first, so these notes sound on` (`at 1 place ... this note sounds on`) |
| `import.silence_at_end`, loss | `2 bars of silence at the end of the file are not kept` (`1 bar ... is not kept`) |
| `import.text_unreadable`, loss | `2 texts (names, markers or the copyright line) seem to be in the Japanese encoding Shift JIS, which is not read; their letters are wrong` |
| `import.copyright_kept_here`, note | `the copyright line "(c) A" is not written into an exported MIDI file` |
| `import.key_respelled`, note | `the key signature with 7 flats is written with 5 sharps in an exported file; it sounds the same` |
| chart-import, error output | `warning: chart.import.names_changed: 2 name(s) changed to fit a chart; the report lists them` |
| chart-import, error output | `warning: chart.import.text_unreadable: 1 name(s) seem to be in the Japanese encoding Shift JIS, which is not read` |
| chart reader | `a number above 1000000 is too large for a chart: 4294967300` |
| chart reader | `more than 1000000 steps in one line` |
| restore (`ws.restore.target`, exit 3), create and import (`ws.cli.name`, exit 7) | `a folder name can't end with a blank or a point here: 'song '; choose another name; nothing was created` |

1. The import lines appear for `midigenesis_ws import` and `reimport`, the studio window's import and `midigenesis export`. No other reader gives them.
2. Silence is counted from the first bar line at or after the last event that the song keeps (note, control, tempo, metre, key or section).
3. The pedal is controller 64: down is 64 or more. A place counts when the pedal was up before and a note of the same track and channel ends at the same tick, earlier in the file.
4. A key line stands once for each signature and tick.
5. Long gaps: steps of 268,435,455 ticks, each closed by an empty text event, then the rest.
