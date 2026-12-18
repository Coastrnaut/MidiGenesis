# Data model: mg.arm.envelope/1

| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.arm.envelope/1` |
| driver | string | `factory` or `experiment_arm` |
| treatment | string | `gen`, `morph` or `conformance` |
| purpose | string | study, pilot, smoke, dev, conformance, exploratory |
| study | object | `{protocol_sha256, pin_lock_sha256}` (64 hex each) or null; required for study |
| study_eligible | bool | true only for study with both hashes, no `controls.*` reason and a known dialect |
| label | object | the nine fields: dialect, route, model, cli_version, effort, flags, format_version, judge_version, brief_pool_sha256 |
| state | string | `complete` (every cell has a final outcome) or `open` (some `pending`) |
| cells | array | `{cell (string id), title, parent_sha256 ("" if none)}`, unique ids |
| outcomes | array | `{cell, state, code, reason, attempt, output_sha256 [], alias_of}`; one per cell |
| scope | object | free, no override keys |
| parameters | object | free, no override keys |
| builds | object | `{made: {id, program_sha256}, scored: {id, program_sha256}}` |
| controls | array | `{kind (unchanged, same_seed, repeat), fixture, build, repeat (1..), output_sha256}` |
| coverage | object | `{state (COMPLETE, INCOMPLETE, none), receipt_sha256}` |
| verdict | object | `{value, reasons []}`; reasons include `controls.disagreement`, `controls.incomplete` |
| written_at | int | seconds since the epoch |
| envelope_sha256 | string | sha256 of the canonical JSON without this field |

Outcome states: delivered, refused, failed, alias, omitted, pending. `alias_of` names a delivered cell (alias only).
`code` is required for refused and failed, `reason` for omitted.

State transitions: `open` -> `complete` when no outcome is `pending`; a rerun replaces the envelope (`complete` may
return to `open` only if a driver adds cells, which neither driver does).
