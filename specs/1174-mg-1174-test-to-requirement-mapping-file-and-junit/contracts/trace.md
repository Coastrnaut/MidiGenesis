# Contract: fetch-results and trace steps

`python -I manual/_env/docs.py fetch-results` (docs CI only)
- Reads the run id from `manual/trace/run.txt`; downloads only that run's JUnit and manifest artifacts from this
  repository's CI into `build/docs-inputs/run-<id>/`. Never runs or schedules a test.

`python -I manual/_env/docs.py trace [--results DIR] [--map FILE]`
- Results folder default `build/docs-inputs/run-<id>/`.
- Refuses a file over 50 MiB or with a document type or entity declaration (finding `refused-file`).
- Copies kept files to `build/docs-inputs/derived/` and reads only the copies.
- Writes coverage statuses for the manual under `build/manual/`.
- Findings: `trace: <map line or result file>: <kind>: <plain message>`.
- Exit codes: 0 no findings; 1 findings; 2 bad option or unreadable map. Unavailable and stale are statuses, not
  findings, and never shown as passed.
- Never writes the ledgers, the original result files or any product file.
