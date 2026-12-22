# Data Model: MG-3327

- **PreviewInput**: name, kind (`plan` or `midi`), song or refusal, engines.
- **EngineRow**: track, declared, played (equal when no fallback happened; lists each section that fell back).
- **Preview (report row)**: name, kind, label (`reference`, `identical`, `changed`, `silent`, `unavailable`), refusal {code,
  message} or null, notes (count), group (int, or null when silent or unavailable), metadata_differs (bool),
  other_sounding_differs (list of `programs`, `controllers`, `tempo`, `metre`), engines.
- **OutcomeReport**: schema `mg.preview.outcomes/1`, seed, resolution (the LCM), reference (name or null), previews,
  summary {reference, identical, changed, silent, unavailable, distinct_outputs, insufficient}.

Rules: exactly one label per preview. `reference` is used at most once. A preview is available when it is not `unavailable`.
A silent preview is available. `insufficient` is true when fewer than 2 previews are available (FR-005).
