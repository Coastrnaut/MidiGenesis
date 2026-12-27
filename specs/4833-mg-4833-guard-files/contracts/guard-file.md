# Contract: guarded files

## Refusal codes

| Code | Where | Meaning |
|---|---|---|
| `cli.settings.unreadable` | Claude Code in the studio | the settings file is unreadable or gone (MG-4793 for unreadable) |
| `cli.settings.read_again` | "Start with new settings" | the file can be read again; nothing was changed |
| `route.api.cost_record` | Claude API, send and resend | this song's cost record is unreadable or gone |
| `route.api.limit_unreadable` | Claude API, send and resend | another song's cost record, or the shared one, is unreadable or gone |
| `journal.amount_unknown` | any user of a cost record of this format | a damaged line has no readable amount; no reservation |
| `factory.cap_unreadable` | `factory run`, `factory consent` | the plan's cost cap is no amount above 0, or is gone |
| `factory.record_unreadable` | `factory run` | an attempt has no readable record, or `events.log` is lost, and the approval doesn't list it; while another runner is at work the answer is `factory.runner_busy` |
| `factory.request_changed` | `factory run`, `factory rerun` | the planned request or system text of a song that would be sent was changed |
| `factory.safety_stop_unknown` | `factory rerun` | it is not known whether a safety check stopped the song, `events.log` names a start without its song, or the record of the song is lost |
| `factory.mixed` | `factory run` | the folder shows an earlier start, and its `run.json` is missing or can't be read (FR-021) |
| `factory.release_unreadable` | `factory run` after the pilot | the release doesn't say who and when |
| `guard.not_kept`, `guard.decision_unsaved` | a decision | nothing was changed |

## Promises

1. A refusal comes before any request, any started program and any write to the guarded file.
2. Its message holds the full path, the reason and at least one way out.
3. The reader changes nothing. `keepAside` never replaces or deletes a file.
4. A decision is on the disk before the old file is moved and before a new one is written.
5. A new cost record changes no other cost record.
6. `lookAtJournal` is pure. It never reports less than the sum of the amounts that can be read, each request once.
7. The formats `mg.budget_journal/1`, `mg.studio_api_call/1`, `mg.studio_cli_route/1` and those of the batch are unchanged.
