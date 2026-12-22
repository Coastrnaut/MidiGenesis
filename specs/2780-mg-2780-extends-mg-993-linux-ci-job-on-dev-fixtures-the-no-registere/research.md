# Research: MG-2780

## R1 Reading YAML without a library
- Decision: line-based reading of the shapes the three files use: `name:` at column 0, `jobs:` at column 0, job keys
  at two spaces (`  <id>:`), `runs-on:` at four spaces, steps below.
- Rationale: FR-006 (no YAML library); the files are hand-written with fixed indentation.
- Alternatives: a C++ YAML reader in mg_repo_check (rejected: new parser for two checks).

## R2 Control jobs
- Decision: a job is a build job when a non-comment line contains `cmake` or `ctest` as a word followed by a space or
  line end.
- Rationale: `qt-retry` (ubuntu-latest) only calls `gh api` to dispatch a new run; it must stay allowed.

## R3 Deferred AC-2/AC-4
- Decision: not built; spec Scope names the split.
- Rationale: an AGL-free Qt is a different release than the shared 6.8.3 pin, so a CI download change and an owner
  choice; the group brief forbids CI edits adding downloads.

## R4 Names
- Decision: tests `backlog.r8_507.ac01`, `backlog.r8_507.ac03` (ledger names), label governance, timeout 120.
