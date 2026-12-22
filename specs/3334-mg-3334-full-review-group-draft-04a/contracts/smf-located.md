# Contract: located SMF differences and export risks

## studio smf diff --what notes --events

Adds `events: [NoteEvent]` (data-model.md) to mg.smf.diff/1; every other key unchanged. Events are ordered by tick, then track name,
pitch and id (FR-001). Without --events no `events` key.
`--events` with --what events or maps: studio.usage.events (exit 2).

## studio smf risks [--project DIR] [--branch NAME] [--json]

Read only; exit 0, 1, 2, 3, 4, 5, 7. Result: {schema: "mg.smf.risks/1", writer_version: 3, risks: [ExportRisk],
counts: {overlap_shortened, overlap_moved, key_approximated, tuning_gap}, text}. Text: one line per risk,
`<id> track N 'name' pitch P bar B beat T: <detail>`.

## Core (Qt-free)

`Json mg::midi::doc::noteEventsJson(const Doc& a, const Doc& b)` and `Json mg::midi::exportRisksJson(const Composition&)`,
backed by `std::vector<NoteEvent> noteEvents(...)` and `std::vector<ExportRisk> exportRisks(...)`.
