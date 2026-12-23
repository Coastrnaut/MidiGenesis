# Data model: MG-2546

## candidate.preference payload (mg.candidate.preference/1)
| field | rule |
|---|---|
| schema, first, second, choice, reason, actor | unchanged (MG-504) |
| section | optional; present only for a section choice; 1..64 bytes, no line break, a label of a section in both takes |

## PreferenceInput / PreferenceRecord
- `section` (string, "" = whole take).

## Readers
- `activePreferences(song, task)`: whole-take active choices (records without `section`).
- `activeSectionPreferences(song, task, section)`: that section's active choices.
- `preferenceSummary(song, task, options, section = "")`: whole take when empty, else that section.
