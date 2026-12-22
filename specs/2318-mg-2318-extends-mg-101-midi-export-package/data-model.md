# Data model: MG-2318

## ai_disclosure.json

| Field | Type | Meaning |
|---|---|---|
| schema | "midigenesis.ai_disclosure" | |
| version | 1 | |
| ai_involvement | "ai_assisted" or "none_recorded" | |
| mark | string or null | AiProvenanceMark::text() |
| models, roles | arrays of strings | empty with no mark |
| app, revision | string or null | from the mark |
| licence | string | "" when none |
| files | array of {file, sha256, carries_mark} | every written MIDI file, package-relative, written order |

## DawWarning

| Field | Type | Meaning |
|---|---|---|
| code | "tempo_map_outlasts_notes" | |
| text | string | the line of spec User Story 3 |
