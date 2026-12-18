# Data model: MG-3686

Field-level JSON shapes are in [contracts/provenance.md](contracts/provenance.md); this file names the entities,
their rules and states.

## Anchor (pool cell, FR-001)
- title id of an existing title; optional parent chart and MIDI sha256 (64 hex digits each).
- Malformed: refused `factory.pool`. Carried unchanged in the run's attempt record; `none` when absent.

## Forward record `mg.provenance.forward/1` (FR-002, FR-003)
- Written as `provenance.json` in every attempt the post-step makes; never inside post.json; registered as a
  `provenance` step event in the song's MG-3659 record.
- Cohort `factory`: title, anchor, send (brief, request, arm label and hash, route, CLI version, reply, runner record
  hashes), transformations in order (reply->chart, chart->midi; each before and after sha256), credited pair and credit
  text, flags (`anchor_mismatch`, `reply_mismatch`), `unknown` list, `sha256` seal.
- Rule: a field that cannot be read from a file is `unknown` and listed in `unknown`; nothing is defaulted.

## Step record (FR-004)
- A forward record with cohort `step`, `send` null, `parent_record_sha256` naming the parent record's seal, the
  operation name, the before and after pairs as transformations; the after pair becomes the credited pair.
- Relationship: parent record -> step record -> later step records (a chain checked by `provenance_chain`).

## Record check (FR-005)
Result: `ok` | `provenance_changed` (seal wrong) | `provenance_mismatch` (pair is not the credited pair) |
`provenance_chain` (named parent record's seal differs).

## Historical record `mg.provenance.historical/1` (FR-008)
- Header: fixed makers statement, inventory sha256, counts (titles, known, unknown), seal.
- Per title in inventory order: V1 and V2 chart and MIDI sha256 or `unknown`, submission sha256 or `unknown`/`none`,
  transform `music_b_submission_installed_unchanged` (only when submission sha256 equals the V2 chart's) or `unknown`
  with the fixed note.
- Deterministic: two builds of the same inventory are byte-identical.

## Inventory (TSV)
One row per title: title, v1_chart, v1_midi, v2_chart, v2_midi, submission. Empty cells become `unknown`; paths are
relative to the inventory's folder; holdout paths refused.

## Accept provenance section (FR-006)
- Classes: `historical` (parent pair equals original), `forward` (record checked by FR-005), `legacy_step_record`
  (a step id, not cohort factory), `missing`.
- Codes: `provenance_mismatch` always refused; `provenance_missing` refused for cohort factory or with
  `--require-provenance`; otherwise null. Refusals come before any verdict; scores and guards unchanged.

## Reprove entry (FR-007)
- Per item `provenance`: `absent` | `ok` | `reprove.parent_provenance` | `reprove.provenance_mismatch` (the last two
  quarantine). `absent` never quarantines.

## Privacy (FR-011)
The historical record over the real 200 titles stays private (MidiGenesis-tmp or -out); the repository holds code,
schema and synthetic fixtures only.
