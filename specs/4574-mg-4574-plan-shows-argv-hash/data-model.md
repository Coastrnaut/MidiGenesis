# Data model: MG-4574

- `run.json` cells[]: new `argv_sha256` (64 hex chars, or `-` for a mock arm); cells[0] also `argv` (array of strings, the command line after the program).
- Plan hash: covers both fields.
- Codes: `factory.argv_mismatch` (pause, nothing started), `factory.plan_without_argv` (refused before any program).
- Cell record: `argv_sha256` as today; equal to the planned one on a send.
