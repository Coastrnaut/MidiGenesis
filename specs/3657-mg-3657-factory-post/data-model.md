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

## Record events (MG-3659 `mg.factory.event/1`, through its API)

The song folder holds the MG-3659 record (`record.json`, `events.jsonl`); its event shape (seq, kind, author {kind, name,
version?, session?}, reason, time {utc, est}, files [{path, before, after}], data, prev, sha256) is MG-3659's. The
post-step appends per attempt: `step` (data.name chart, input reply sha256, output chart sha256; files reply.txt,
chart.mgchart) or the `join`/`repair`/`hand_edit`/`rebuild` event of the attempt kind; `step` midi (files song.mid);
`step` scores (files post.json, fingerprint.json and the rest); `state` held (data.reasons codes) when held. Every one of
these carries data.attempt, data.attempt_kind, data.parent_attempt and data.owner_order when given. Overrides are
`override` events with data.rule and data.attempt.

Author forms on the CLI: `person:NAME`, `tool:NAME@VERSION`, `agent:SESSION` (mapped to MG-3659 author kinds).

## Song state

Newest attempt with a `post.json` → its reasons minus the rules named by `override` events on that attempt (never
`factory.repair.no_owner_order`, never a riff likeness above 0.90); empty → `ready`; a `state delivered` event on that
attempt → `delivered` (MG-3658).

## Validation

- Checker: MG-3659 `checkRecord` (chain intact; each event file's after-hash equals the current file hash for the last
  event naming it; every file under the song folder except record.json and events.jsonl is named by an event).
