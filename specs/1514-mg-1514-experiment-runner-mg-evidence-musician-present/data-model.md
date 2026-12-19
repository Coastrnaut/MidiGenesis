# Data model: Song report section source and deltas (MG-1514)

### Song report `mg.evidence.song_report/1`

| Field | Type | Rule |
|---|---|---|
| sections[] | list | chart order |
| .name, .occurrence | text, number | occurrence counts sections of the same name from 1 |
| .bars | number | from the chart |
| .source | text | authored, engine, mixed, empty |
| .authored_notes, .engine_notes | number | add up to the section's notes |
| .deltas | object or null (notes compared as lane, position, pitch, length on the written grid) | {notes_added, notes_removed, bars_before, bars_after}; null when unknown |
| .unknowns | list of text | no_earlier_version, new_section |
| unplaced_notes | number | notes with no section in their trace |
| removed_sections | list | earlier sections with no match |
