# Data model: MG-3676

## Matcher descriptor (mg.match/1)
`{"schema": "mg.match/1", "mode": "identity" | "edit-2tick" | "hook-legacy-ppq8", "version": 1, ...parameters}`
- identity: `tolerance_ticks` 0. edit-2tick: `tolerance_ticks` 2. hook-legacy-ppq8: `window` "ppq/8".
- `tolerance_override: true` is added when `events pair --tolerance N` sets N other than 2 (edit-2tick only).
- An unknown mode or a version other than 1 is refused (usage).

## Match result (events pair --match)
mg.events.pair/1 as today (a_sha256, b_sha256, tolerance, pairs, unresolved_a, unresolved_b) plus
`matcher` (descriptor) and `groups`: [{track, first_onset, last_onset, a: [ids], b: [ids], ambiguous: bool}] sorted by
track, then first_onset; `counts.ambiguous_a`, `counts.ambiguous_b`.

## Hook survival (events hook)
Same fields as review_evidence.hook_survival: id, status, lead_track, occurrences, exact, transposed, lost, lost_at
(first five), survival (number or null), label (string or null), reason (when not measured) plus `matcher`.

## Comparison (events compare)
`{"schema": "mg.match.compare/1", "old": descriptor, "new": descriptor, "steps": [row], "summary": {compared, changed,
failed}}`; row = {step, final_sha256, parent_sha256, original_sha256|null, keymap_sha256|null, old: numbers, new:
numbers, changed: [field]} or {step, failed: reason}. numbers = {pairs, unresolved_a, unresolved_b, ambiguous,
changed_gross, silent_new?, unknown_new?, unresolved_new?}.

## Edit trace
mg.edit.trace/1's top-level `matcher` (field introduced by slot-7's MG-3649 amendment, schema stays /1): the mg.match/1
edit-2tick descriptor for event-paired chart-write/replace (replacing the interim `{"schema": "mg.edit.pair/1", "mode":
"events-pair"}`); chart-morph keeps `{"schema": "mg.edit.pair/1", "mode": "index"}`. The descriptor's `version` and
`tolerance_ticks` are additive to slot-7's {schema, mode}. `id_scheme` belongs to MG-3677 and is not touched here.
