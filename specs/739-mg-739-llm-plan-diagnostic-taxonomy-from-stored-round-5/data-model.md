# Data model: MG-739

## Attempt (internal)
- record_id (loader id or `p1:<run>`), source (loader source id or `p1-results`), kind, provider (`claude`, `local`,
  or `unrecorded`), label (`recorded <model> <date>`), grade (`bindable` or `unbindable:<reason>`), stage, turn
  (`first` or `repair`), diagnostics [Occurrence], class (`with_diagnostics`, `without_diagnostics`, `unreadable`).

## Occurrence
- code, locator (`line:col`, `lines a-b` or null), turn, provider, disposition (`removed`, `kept`, `no_next_turn`).

## Taxonomy JSON (schema `midigenesis.r6.mgl_error_taxonomy.v1`)
- `basis`, `inputs` {sources: {sid: {path, files_sha256}}, registry: {path, sha256}, p1: {path, sha256} | null}
- `records` {total, by_class, by_source: {sid: {class: n}}, by_grade: {grade: {class: n}}, unreadable: [record ids],
  uncoded_error_strings: n}
- `codes`: [{code, stage, production, severity, family, first: {provider: n}, repair: {provider: n}, removed, kept,
  no_next_turn, removal_rate (null when removed+kept = 0), n_removal, attempts: n}]
- `unregistered`: [{code, first, repair, removed, kept, no_next_turn}]
- `families`: {family: {codes: [code], occurrences: n}}
- Validation: by_class sums to total; every `codes` entry has a registry entry; `unregistered` entries have no stage,
  production, severity or family.
