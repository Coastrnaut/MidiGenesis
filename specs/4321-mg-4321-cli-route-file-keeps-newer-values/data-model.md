# Data model: MG-4321

The form of the file (`mg.studio_cli_route/1`) does not change. How each part is brought together:

| Part | Changed by | What is stored |
|---|---|---|
| chosen | turning on or off | this field |
| program_path | a program found or given | this field |
| model, effort, pause_limit_percent, personal_call_cap, size_limit_bytes, proof_run | Apply | only the touched ones |
| consents of one song | Allow | this one entry, for the version and model that the question named |
| a withdrawal | Withdraw | MG-4365: a file of its own; whatever that feature marks in this file is changed the same way: hold, read, change, store |
| personal_calls_started | a start | the larger of the file's and this window's count, plus 1 |
| settings_log | each logged change | one line added at the end of the file's list |

**In memory only**

- *Last read state*: what the file held at the last look; for showing.
- *Not stored here*: a turning off that could not be stored. It is laid over every later look until it is stored, or the person turns Claude Code on again in this window.

**A start**: network mode → usage hold → hold the file → read → model, effort and proof run as in the preview → choice, consent, limits, cap (`decideSend`) → row of a proof run → count and store → let go → start.

| Refusal | Code | Counted? |
|---|---|---|
| turned off elsewhere | `route.not_chosen` as today | no |
| withdrawn elsewhere | `consent.required`, by MG-4365's check | no |
| model, effort or proof run changed | `cli.settings.changed` (new) | no |
| limit or cap | `cli.usage.five_hour_pause`, `cli.calls.cap`, `cli.request_too_large` as today | no |
| usage hold | its own code as today | no |
| file unreadable | `cli.settings.unreadable` (the code of the loader) | no |
| file held or not storable | `cli.settings.busy` (new), `cli.settings.write` as today | no |
