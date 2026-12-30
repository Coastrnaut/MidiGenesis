# Contract: `mg_evidence run-all --resume DIR --bin-root B`

| DIR | Outcome | Exit |
|---|---|---|
| a check of today's preflight fails | as before | as before |
| holds a development mark | refused, `evidence.refused.resume_mode`, nothing changed | 7 |
| holds none | as before | as before |

Messages (proposed; the owner approves the wording):

- development: `refused: this run folder belongs to a development run (<file>). Resuming it with --bin-root would count its
  results as registered ones. Nothing was changed. Resume it with --dev-bin, or start a new run folder.`
- mixed, for `--bin-root` and `--dev-bin`: `refused: this run folder holds results of a registered run (<file>) and of a
  development run (<file>), so it can't be resumed. Nothing was changed. Start a new run folder.`

## Test ids

| Id | What it proves |
|---|---|
| RRR-001, RRR-002 | development folder (stopped, older, older without a summary, finished): refused and named; unchanged |
| RRR-003, RRR-004 | mixed folder, both resumes: refused, both files named; unchanged |
| RRR-020 | stopped registered run, new and older: goes on, first entry kept, summary registered |
| RRR-021 | older registered run whose unfinished entry left only a log: goes on |
| RRR-022 | registered run whose self-check result says development: goes on |
