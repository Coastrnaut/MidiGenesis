# Research: MG-1082

## R1 Census home and runner
- Decision: `mg_repo_check python-census` with data under tests/governance/r8/.
- Rationale: repo_check already owns read-only tree checks with planted self-tests and receives the git file list from
  the CTest driver (no git call inside the check); a per-group batch file avoids shared-list edits.
- Alternatives: extend `no-python-tooling` (rejected: MG-1084 owns that policy change; mixing both would make MG-1084's
  retirement diff unreadable); a cmake -P script (rejected: sha256 and the consumer scan over ~8k files are slow and
  awkward in CMake).

## R2 Consumer definition
- Decision: tracked text files outside specs/, .autonomy/, docs/lab/ and the census files, containing `import M`,
  `from M import` or `M.py` as a whole word (M = module base name).
- Rationale: matches how the experiment scripts are reached (imports and command lines); historical specs and research
  notes mention names without running them.
- Alternatives: full call-graph analysis (rejected: not needed to block a deletion; any textual consumer blocks).

## R3 Hash in the reconciliation record
- Decision: sha256 of the file bytes as stored in the working tree with CRLF normalised to LF (the repository's
  checkout uses autocrlf on Windows), so the record is the same on every platform.
- Alternatives: git blob id (rejected: needs git inside the check).

## R4 Paper v1 statistics
- Decision: not active (no CMake, CTest, CI or runbook caller of docs/lab/paper/exp; tests/cmake/x1_census.cmake runs the
  C++ command). One-off comparison of the 9 functions of docs/lab/paper/exp/stats.py against `studio stats` on hand
  inputs; differences listed as findings; research decides retirement.
- Alternatives: port to C++ (rejected by R8F35: "only if active").

## R5 Retention list cross-check
- Decision: each whole-file residual reason in thin_wrappers_retained.txt ends with `[census: pending MG-xxxx]`; the
  check requires the census row for that path (or every census row under a glob) to be pending with the same successor.
  The thin-wrapper test ignores reason text, so it keeps passing unchanged.
