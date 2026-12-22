# Data model: MG-3348

**Alert set** (`mg.screen.alerts/1`): `schema`, `stage` (1..64 bytes), `reference_set` {`count`, `sources`
[{`label`, `provenance`}]}, `threshold` {`value`, `status`}, `statement` (the screen's own), `count`, `alerts` [Alert].

**Alert**: `source` (label), `song_passage` {`track`, `bars` [first, last], `start_tick`, `end_tick`} and
`reference_passage` {`source`, `track`, `bars`, `start_tick`, `end_tick`}, or both {`track`, `located`: false} with
`passage_reason`; `features` [{`name`: "top-line 6-note sequence overlap", `value`} | {`name`: "shared exact run",
`notes`, `beats`, `min_notes`, `min_beats`}] (at least one); `reference_set` [labels]; `threshold` {`value`,
`status`}; `stage`; `text`.

Validation (checkScreenAlert): both passages present with a track; located passages have bars and ticks; at least one
feature; a non-empty reference set; a threshold with value and status; a non-empty stage. Codes: `screen.alert.passage`,
`screen.alert.feature`, `screen.alert.reference_set`, `screen.alert.threshold`, `screen.alert.stage`.
