# Data model: MG-3524

## Take inputs (FR-001)
content_hash (version), format (`mid`), song_marks, exclude_muted, ai_mark (text or `-`), licence (text or `-`).
take_sha256 = sha256 of the R2 text, 64 lowercase hex.

## MIDI take text
Text meta event 0x01, tick 0, track 1, bytes `MidiGenesis take <take_sha256>`. Exactly one per file written by this feature.

## Report additions (song.mid.export_report.json)
| field | value |
|---|---|
| take_sha256 | the take hash |
| midi_sha256 | sha256 of the written song.mid bytes |

## Pair verdict
| verdict | condition | exit |
|---|---|---|
| same_take | one take text, report take equal, report midi_sha256 equal | 0 |
| no_report | no report file beside the MIDI | 0 |
| unmarked | the MIDI has no take text (report present or not) | 0 |
| unmarked_report | MIDI marked, report without take_sha256 | 0 |
| mixed (refused) | take differs / midi hash differs / two take texts | 5 `studio.validation.export_pair_mixed` |
