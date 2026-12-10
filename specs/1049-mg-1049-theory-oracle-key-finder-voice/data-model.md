# Data model: MG-1049

## Input: mg.theory.notes/1 (unchanged; as the Python reference validates it)

`schema`, `ppq` = 480, `meter` = [4, 4], `voices` [{name (unique), range [low, high], notes [{tick >= 0, dur > 0,
pitch 0..127}] sorted (v1: no overlap)}], `key` (required, null or {tonic_pc, mode major|minor}), `chords`
[{tick, dur, roman, root_pc, pcs, seventh_pc}] sorted, non-overlapping, `phrase_ends` [ticks, each a chord onset],
optional `passage_id`. Violations: exit 5 with `validation error: <field>: <reason>`.

## Output: mg.theory.reference_result/1

`schema`, `passage_id`, `definitions_sha256`, `profile`, `findings` [mg.theory.finding/1: rule_id, subtype,
definitions_sha256, tracks, voices, bar, beat, tick, severity, evidence, label_source], `not_applicable`
[{rule_id, tick, reason}]; version 2 adds `definitions_version`, `preprocessing` (with --performed), `diagnostics`.
Sort: findings by (tick, rule_id, tracks, subtype or ""), not_applicable by (rule_id, tick or -1).

## Contract case (contract/cases.txt)

`case | notes/<file> | definitions 1|2 | profile kk|temperley | expected/<file> | plant (optional)`.

## Expected file (contract/expected/<case>.json)

`{"working": text or "definitions <section> worked example <id>", "findings": [{rule_id, tick, voices, subtype?,
severity?, evidence?: {selected fields}}], "absent": [rule ids with no finding], "not_applicable": [{rule_id,
reason}], "key"?: {key, tied, tied_keys?, score?, runner_up?, margin?}, "tol": {"score": "abs:0.00005", ...}}`.
Every listed field is compared; fields not listed are not compared (whole-document parity is MG-1050).

## Planted expectation (contract/planted/<name>.json)

An expected file with one field changed and `"planted_field"`; must be rejected.

## Protocol file (tests/oracles/theory/PROTOCOL.md)

`Author:`, `Date:`, `Sources read:`, `Not read:`, R2 table per rule (with the `key.estimate` R2 exception), shared
derivations (profile table shared with product and Python reference; checks are rotation, correlation, ties, argmax;
fixture-generator passages), retired profile `as` with research's reason, "Not in the oracle" table, Divergence
section, guard-limit note, build and data paths.
