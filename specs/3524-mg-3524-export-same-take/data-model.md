# Data model: MG-3524

## Take (FR-001)
take_sha256 = sha256 of the song.mid bytes as written, 64 lowercase hex. The MIDI file is not changed.

## Report addition (song.mid.export_report.json)
| field | value |
|---|---|
| take_sha256 | the take hash of the song.mid written in the same export |

## Pair verdict
| verdict | condition | exit |
|---|---|---|
| same_take | report take_sha256 equals the sha256 of the MIDI | 0 |
| no_report | no report file beside the MIDI | 0 |
| unmarked_report | report without take_sha256 (made before this feature) | 0 |
| mixed (refused) | report take_sha256 differs from the sha256 of the MIDI (reason take_differs) | 5 `studio.validation.export_pair_mixed` |
