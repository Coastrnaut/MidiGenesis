# Data model: MG-1534

## WrittenFile (one per MIDI file of the bundle, written order)
| Field | Type | Rule |
|---|---|---|
| target | string | `full_composition.mid` or `tracks/<file>.mid` |
| format | int | SMF format read from the header |
| firstTempoBpm | number or null | first 0x51 meta, 60,000,000 / microseconds per quarter, 3 decimals; null when none |
| tempoEvents | int | count of 0x51 metas in all tracks |
| tracks | WrittenTrack[] | file order; absent when readbackError is set |
| readbackError | string | present only when readSmf fails: `<code>: <message>` |

## WrittenTrack
| Field | Type | Rule |
|---|---|---|
| index | int | 1-based track number in the file |
| name | string | first track-name meta, "" when none |
| channel | int or null | 1-based channel of the first channel event |
| firstProgram | int or null | data of the first program change (0..127) |
| programChanges | int | count |
| notes | int | note-on events with velocity > 0 |

No value is copied from the song. No stored state.
