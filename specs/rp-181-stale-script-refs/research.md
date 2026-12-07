# Research: RP-181

## D1 Classification rule
- Decision: a line is an instruction when it tells a future reader to run something (imperative "run", "use",
  "invoke"; a command inside a how-to, quickstart, usage, reproduce or check block; a printed usage line of a research
  tool). Everything else naming a deleted script is history: past-tense records, inventories, survey and profile tables,
  plans and specs describing the port, logs, evidence and audit data.
- Rationale: engineering's request and the owner's preserve-history rule; rewriting a record falsifies it.
- Alternatives: rewrite every name (rejected: falsifies history); leave all (rejected: broken instructions).

## D2 Successor sources
- Decision: `docs/lab/process/cpp-tooling-renames.md` (feature, merge, deleted files, replacement), the parity records
  `tests/repo_check/parity/*.json` and the specs they name; MG-869 (157ad8dca) for the gate/slot scripts:
  `cmake -P cmake/gate.cmake` (or `cmake --workflow --preset gate`) for `run-gates.ps1`, `cmake -P cmake/agent_slot.cmake`
  for `agent_slot.ps1`; owner scripts under `docs/lab/engineering/owner-tools/`.
- Rationale: these are the records engineering points to.
- Alternatives: guessing successors from names (rejected).

## D3 Drop-in vs note
- Decision: drop-in only when a single current command does the same job for the reader (for example a CTest name run
  through the preset, an `mg_repo_check` subcommand, a `cmake -P` script). Otherwise a dated note
  "(2026-12-05: `X` was replaced by `Y` in MG-NNN)" or "(2026-12-05: `X` was retired in MG-867)".
- Rationale: wrong drop-in commands are worse than a note.

## D4 Protected set
- Decision: `docs/lab/paper/manuscript.md`, `docs/lab/paper/evidence/literature/**`, `docs/lab/paper/exp/**` results, any `*.json`,
  `*.jsonl`, `*.csv` data, fixtures, `docs/lab/engineering/**`; research tools' code (not their docstrings/usage).
- Rationale: FR-005.

## D5 Work split
- Decision: a pre-classifier marks protected, JSON/data and clear history (tables, past tense, inventory files); the
  remaining candidates are reviewed by agents in disjoint file groups (round6, process, eng-support and other).
