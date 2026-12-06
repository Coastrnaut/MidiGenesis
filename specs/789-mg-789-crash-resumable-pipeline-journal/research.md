# Research: Crash-resumable pipeline journal

## R1 Record integrity

- Decision: one JSON object per line with a sha256 checksum over its canonical serialization; flush and fsync after
  each append.
- Rationale: write-ahead logging practice; a torn tail is detected by a missing line end, a parse error or a checksum
  mismatch; only the last record can be torn by a stop, so an earlier bad record means outside damage.
- Alternatives: SQLite (extra format in out/, not readable as text), one file per stage (more files, same checks).

## R2 Atomic replace on Windows

- Decision: `os.replace(tmp, target)` after `flush` and `os.fsync`; the temporary name is `.<name>.tmp` in the same
  folder.
- Rationale: `os.replace` is an atomic rename within one volume on Windows (MoveFileEx with replace); a reader sees the
  old or the new file, never a mix.

## R3 Kill method

- Decision: the test runs `taskkill /F /T /PID <pid>` on the orchestrator, which ends it and its runner and studio
  children at once, like a crash or a closed console.
- Alternatives: `Popen.kill` (leaves children running).

## R4 Determinism of a resumed run

- Decision: reused stages keep their recorded status; resume details go to resume.json and run.log (bundle environment
  files), so summary.json and the content root are unchanged.
- Rationale: a two-run probe showed entry content is byte-identical between runs except volatile fields (MG-791).
