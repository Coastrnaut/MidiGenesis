# Data model: MG-853 (R6-277)

## Job (protocol between mg_repo_check and tests/repo_check/drivers/r6-277-jobs.cmake)

| Field | Meaning |
|---|---|
| id | deterministic key, `[A-Za-z0-9_.-]+`, unique per run |
| cwd | absolute working folder (prepared by the program before it queues the job) |
| argv | program path then arguments |
| stdin | file whose bytes are the standard input, or empty (an empty file is used) |
| timeout | seconds |

Jobs file: `<work>/round-<N>/jobs.json` = `{"jobs": [Job, ...]}`, run in order.

## Job result

`<work>/results/<id>.rc` (integer exit code, or CMake's text for a timeout or a start failure), `<id>.out`
(stdout bytes), `<id>.err` (stderr bytes). Files written by the program stay in its cwd.

## Planted case

A temporary tree (or a copy under the work folder) with one defect; name, expected rule/class and verdict.

## Parity record (tests/repo_check/parity/r6-277.json)

Per check: tests, replaced files, and per case `old`/`new` = exit code, defect count, first 16 hex digits of the
sha256 of the sorted defect lines. Full lines in `.autonomy/evidence/MG-853/parity.md`.
