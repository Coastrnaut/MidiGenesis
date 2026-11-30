# Data Model: MG-255 Generator discovery lab

## Research brief (`midigenesis.lab.brief`, version 1)

| Field | Rule |
|---|---|
| id | `[a-z0-9_]{1,32}` |
| question, hypothesis | non-empty strings (<= 400 chars) |
| author | non-empty string (how the brief was drafted) |
| seed | non-negative integer (parameter sampling) |
| bars | 1..16 (default 8) |
| targets | 1..6 entries: `{metric, low, high, weight?}` with 0 <= low <= high <= 1, weight > 0 (default 1); or `{calibratedStyle, metrics[]}` expanded to sufficient MG-273 bands (insufficient -> `lab.insufficient_calibration`) |
| space.strategies | explicit ids (optional) |
| space.category / space.role | filters (optional; at least one selection mechanism) |
| space.maxStrategies | 1..32 (default 32; first N by id after filtering) |
| space.samples | 1..8 parameter samples per strategy (default 1 = defaults only) |
| space.seeds | 1..8 non-negative integers |
| budget | 1..256 evaluations |

Closed key set; unknown keys -> `lab.unknown_key`; code-like keys -> `lab.code_field`.

## Candidate

`id (<brief>-NNN), strategy, version, role, params (resolved), seed, status (valid | refused | invalid | unstable),
reason, fingerprint, notes, metrics (target metric values or unknown), objectives (0..1 or unknown), front, rank,
crowding, insideAll`.

## Cycle report (`midigenesis.lab.report`, version 1)

`brief, evaluated, notEvaluated, valid, refused, invalid, unstable, successful, candidates[], shortlist[],
disclaimer, objectives[]`.

## Review (`midigenesis.lab.review`, version 1)

`cycle, reviewer, decisions[{candidate, decision: promote|reject, note}]`.

## Promoted preset (`docs/lab/promoted.json`, schema `midigenesis.lab.promoted`)

`cycle, candidate, strategy, version, role, params, seed, bars, fingerprint, reviewer, note`.

## Lifecycle

brief -> batch (enumerate, check) -> measure -> rank -> shortlist -> report -> review -> promote (successful cycles,
shortlisted, reviewed `promote` only) -> reproduce.
