# Data Model: MG-3327

- **PreviewInput**: name, kind (`plan` or `midi`), song or refusal, engines, and for a MIDI file its texts and system exclusive
  messages (the song does not keep them).
- **EngineRow**: track, declared (null when the plan names none), swaps: section, from_bar, to_bar, asked, played (null when
  silent), silent, code, reason. No swap means that the declared engine played throughout.
- **Preview (report row)**: name, kind, label (`reference`, `identical`, `changed`, `silent`, `unavailable`), refusal {code,
  message} or null, notes (heard notes; null when unavailable), group (from 1, or null when silent or unavailable),
  changed_in (list of `notes`, `tempo`, `programs`, `controllers`), metadata_differs (bool), engines.
- **OutcomeReport**: schema `mg.preview.outcomes/1`, seed, reference (number of the preview from 1, or null: two inputs may have
  one file name), previews, summary {reference, identical, changed, silent, unavailable, distinct_outputs, insufficient}, text
  (one line per preview for a person).

Rules: exactly one label per preview. `reference` is used at most once. `insufficient` is true when fewer than two previews are
neither unavailable nor silent; the reference is then the only such preview, or null (FR-005). `changed_in` is empty exactly when
the label is not `changed`.
