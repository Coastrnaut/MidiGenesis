# Data model: Crash-resumable pipeline journal

## Journal record (`journal.jsonl`, one per line)

| Field | Rule |
|---|---|
| seq | 1, 2, ... (continues across resumes) |
| event | `start` or `done` |
| stage | `plan`, an entry id (`E81`), `summary` or `bundle` |
| inputs_sha256 | hex64, stage inputs hash (plan.md Design) |
| outputs | `done` only: {run-folder path: sha256}, sorted |
| status | `done` only: the stage's status object (entries: the summary status row; others: `{}`) |
| resume | `start` only, optional: true when written by a resume |
| checksum | sha256 of the record's canonical JSON without `checksum` |

## Resume record (`resume.json`, schema `midigenesis.r6.resume.v1`)

| Field | Rule |
|---|---|
| records | number of verified journal records read |
| torn | null or `{line, reason}` (no line end, not JSON, checksum) |
| reused | stage names reused, in order |
| rerun | stage names re-run, in order |
| first_rerun | `{stage, reason}` (no done record, inputs differ, output missing, output sha256 differs: path, unlisted file: path) |
| removed | temporary files and partial entry folders removed |
| verify | true, or false under `--test-no-verify` |
| deviations | text lines (the torn record) |
