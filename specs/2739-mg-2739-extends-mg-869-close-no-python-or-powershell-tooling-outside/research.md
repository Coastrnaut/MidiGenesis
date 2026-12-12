# Research: MG-2739

- **Decision**: separate returned-names table rather than extending `deletedScripts()`. **Rationale**: the docs rule
  uses that list; adding `source_register_replay.py` there would start failing docs that are not guarded today only
  if they are guarded docs, and keeps MG-869's docs rule byte-for-byte in behaviour. **Alternative**: one list
  (rejected: mixes two rules' scopes).
- **Decision**: match the file name, case-insensitive, whole name. **Rationale**: Windows file names are
  case-insensitive; look-alikes (`my_ledger.py`) must not hit.
- **Facts**: `git ls-files` finds no tracked file with any of the 15 names (2026-12-12). register_layout_measure.py
  deleted at 74b1f78b6 (MG-869 T016/T017); source_register_replay.py at 174efe44e (MG-854). Portability guard:
  `governance.r6_tooling_portable` (+ `_selftest`, tests/repo_check/batches/r6-292.cmake).
