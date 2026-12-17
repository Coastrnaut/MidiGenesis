# Data model: MG-3659

## record.json: mg.factory.song/1

Required: schema, run_id, cell (≥1), purpose (study|pilot|smoke|dev), mock (bool), build {version, commit}, brief {sha256, seed}, prompt (mg.factory.prompt/1), arm {label, route cli|api, model, effort, tools "none"}, consent, created {utc, est}, sha256.

Required by route:
- route `cli`: cli {version, flags[], argv_sha256, auth_mode};
- route `api`: api {model_id, key_label}.

## events.jsonl: mg.factory.event/1 (one per line)

| Field | Rule |
|-------|------|
| schema | `mg.factory.event/1` |
| seq | 1, 2, 3, ... with no gaps |
| kind | send, result, join, repair, revise, hand_edit, rebuild, rerender, step, override, decision, state |
| author | {kind person\|tool\|agent, name, version?, session?} |
| reason | string |
| time | {utc, est} |
| files | [{path, before, after}]: relative path; each hash is a sha256 or `absent` |
| data | an object; its fields depend on the kind (below) |
| prev | the previous event's sha256, or the header sha256 for event 1 |
| sha256 | over the event without this field |

### Data by kind

| Kind | Data |
|------|------|
| send | attempt (first\|revise-n\|repair-n\|join\|hand), parent (except first), critic_sha256 (revise-n), user_sha256, system_sha256 |
| result | outcome (ok\|refused\|failed\|timeout\|uncertain), reply_sha256 (ok); otherwise a failure digest {code, stream_sha256, partial_sha256, stderr_sha256} |
| override | rule |
| decision | rule, value |
| state | value (delivered\|held), reasons[] |
| step | input_sha256, output_sha256, name |

## State machine

planned → (send) → uncertain → (result ok) → replied → (state) → delivered or held.

uncertain → (result not ok) → failed → (send) → uncertain again, as attempt n+1.
