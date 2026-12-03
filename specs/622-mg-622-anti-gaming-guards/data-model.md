# Data model: MG-622

## GuardBand (core constant table, version `mg.melody_guards.v1`)

| field | type | rule |
|---|---|---|
| id | string | unique: `interval_entropy_floor`, `range_ceiling`, `stepwise_ceiling`, `range_alarm`, `note_count_floor` |
| measure | enum | interval_entropy, stepwise_ratio, range_semitones, note_count_ratio |
| ceiling | bool | true: value must be <= bound; false: value must be >= bound |
| bound | double | finite |
| level | enum | Reject (hard) or Alarm (soft) |
| scopes | region, song or both | song scope only for entropy, stepwise and range (range via range_usage >= 1 alarm) |
| source | string | non-empty; register IDs and/or docs/lab file |

## GuardObjective

`analysis::Objective` (Target sense, low/high, weight 1) + `source`.

## GuardFinding

| field | type |
|---|---|
| band | string (GuardBand.id) |
| code | `evolve.guard.<measure>` (Reject) or `evolve.guard_alarm.<band id>` (Alarm) |
| level | Reject/Alarm |
| scope | label, e.g. `MELODY B2` or `song` |
| value, bound | double |
| message | text |

## GuardReport

`passed` (no Reject finding), `findings`, `measures` per scope (label, MelodyMeasures).

## MelodyMeasures

notes, intervals, moving intervals, stepwise, interval entropy, range semitones, known (intervals >= 8).

## State

No persistence. Guard settings are per request (`guards`, `require_gate`).
