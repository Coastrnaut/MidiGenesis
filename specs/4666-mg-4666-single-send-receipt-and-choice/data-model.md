# Data model: MG-4666

## The `decision` line (new)

In `claude-api/projects/<project key>/calls.jsonl`, schema `mg.studio_api_call/1`:

| Field | Value |
|---|---|
| `schema` | `mg.studio_api_call/1` |
| `event` | `decision` |
| `call`, `id` | number and id of the request, as in its open line |
| `decision` | `closed` |
| `at` | time in ms |

No other field. At most one for each request.

## State of a request, read from its lines

| Lines | Listed | Named at opening | Ask again | Close |
|---|---|---|---|---|
| open; amount held, or no known outcome | yes | yes | yes, with a key | yes |
| open; not in the spending record, or its entry can't be read | yes | yes | as the route decides today | yes |
| open; the spending record can't be read | yes | yes | no: nothing can be sent | yes |
| open; booked, or no charge | yes | yes | no: its outcome is known | yes |
| open; link line, but no new open line | yes | yes | no: its key is used | yes |
| closed as failed or cancelled, no answer arrived, no known outcome | yes | no | yes, with a key | yes |
| closed otherwise | no | no | no | no |
| `answer` line | no | no | no | no |
| `decision` line | no | no | no | no |
| named by `resend_of` of a new open line | no | no | no | no |
| of a new song that was never stored | yes | yes | no: no song to ask for | yes |

## Entry of the list

project key, id, time, model, key label, amount held or "unknown", stand-in or not, state (above), `askAgain` with the reason when it is no.

## The panel's pending request

call id, key, time of the old request; for one send. It is never stored: after a restart the person chooses again.
