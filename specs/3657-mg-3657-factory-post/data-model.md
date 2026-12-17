# Data model: Song factory post-step (MG-3657)

## Song folder

`SONG_DIR/` — `events.jsonl`, `attempt-1/`, `attempt-2/`, ... Number: `--number`, else the folder name.

## Attempt folder `attempt-N/`

| File | Content |
|------|---------|
| reply.txt | the reply bytes, unchanged |
| chart.mgchart | the chart text checked (the whole reply, or the lines between BEGIN CHART and END CHART) |
| song.mid | the MIDI, when built |
| fingerprint.json | `{number, riffs, hook}` when built |
| post.json | `mg.factory.post/1` |

## mg.factory.post/1

`schema, number, title, dialect, attempt, kind (first|join|repair|hand|rebuild), parent (number or null), first_pass,
owner_order?, credit ("none"), inputs {name: sha256}, outputs {name: sha256}, files {name: sha256}, judge_constants_sha256, check {accepted, errors, warnings, first_error, rules}, timing_rules, built (bool), judge {profile, rules
("mg.factory.judge/1"), guards [{code, verdict (pass|hold|remark|not_applicable), value, message}], readback [{code,
verdict (pass|inspect|not_measured), message}], facts {bars, seconds, lanes, own, doubles}}, likeness {compared,
verdict, matches [{kind, number, value}]}, accept {state (not_applicable|missing|mismatch|not_strict|strict_pass),
binding_sha256?}, coverage {state (not_applicable|missing|recorded), receipt_sha256?, summary?}, state (ready|held),
reasons [{code, message}]`.

## mg.factory.event/1 (one line of events.jsonl)

`schema, seq (from 1), kind (post|join|repair|hand|rebuild|override|render|deliver), attempt, attempt_kind and parent (post
only), author, reason, files
[{path (relative to the song folder), before (sha256 or ""), after (sha256 or "" when removed)}], rule (override only), owner_order (repair, required), from_version and to_version (rebuild),
time_utc, time_est, prev_sha256`.

Author forms: `person:NAME`, `tool:NAME@VERSION`, `agent:SESSION`.

## Song state

Last `post` event's attempt → its `post.json` reasons minus the rules named by `override` events on that attempt; empty →
`ready`; a later `deliver` event on that attempt → `delivered` (MG-3658).

## Validation

- Checker: chain intact; each event file's after-hash equals the current file hash for the last event naming it; every
  file under the song folder (except events.jsonl) is named by an event.
