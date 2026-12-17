# Data Model: Supplied comparison protocol (MG-3625)

## Plan additions (`mg.experiment/1`)
- `groups` (optional): list (<= 64) of {id (ID pattern, unique), primary (choice id), members (choice ids, not the primary), required (subset of members)}; no other keys.

## Row states and transitions
- pending -> completed | failed | invalid | skipped | alias.
- New: pending with reason "unresolved: <dep> is <state>" when a dependency is pending, failed or invalid; stays pending to the end of the run.

## Result additions (`mg.experiment.result/1`)
- `outstanding`: ids still pending.
- `groups`: list of {id, primary, state, strict, delta, members {id: {state, delta}}, qualified, unresolved_required, attribution: complete|unknown|unresolved}.
- per eligible row with `original`: `ten_a` {records: [vs step, vs original], reasons[], pass}; record {parent: parent|original, final {source_sha256, midi_sha256}, delta {chart, midi}, checks {terms, lead}, strict}.
- `stop` values added: "required control unresolved".

## Rules
- Strict record: chart > 0.90, all deltas > floor (`minimum_gain`, default 1e-9), checks all true, comparable, hard_gate; vs step also needs row strict.
- `useful = useful and ten_a.pass`; shortlist takes strict and useful rows; unqualified group primaries leave the shortlist.
