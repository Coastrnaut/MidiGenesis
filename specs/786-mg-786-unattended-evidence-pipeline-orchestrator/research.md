# Research: MG-786 evidence pipeline orchestrator

- Decision: Python stdlib orchestrator over the R6-002 runner. Rationale: clarification Q1; the runner already owns the
  freeze, provenance and song keeping. Alternatives: a C++ `studio pipeline` command (rejected: later alias only).
- Decision: Kahn topological sort with an id-sorted ready set. Rationale: deterministic, independent of file order
  (Sandve et al. 2013, rule 1 and 4). Alternative: DFS post-order (order depends on adjacency order).
- Decision: reuse only on an exact manifest match of the frozen reuse key (experiments-r6.md conventions); binary sha256
  never compared (MSVC binaries embed paths and link timestamps). Driving commit compared by ancestry (plan Assumptions).
- Decision: exit codes 0/2/3/5 of R6-061 with verdicts in `outcome` (conventions: no new codes).
- Decision: registry generated from the experiments Index, id-map.json and prompts.md, then committed; `check` compares
  it with the entry list, so a missing entry cannot be skipped silently. Alternative: hand-kept JSON only (drifts).
- Decision: `--jobs` waves over independent ready entries, max 4 (helper-process cap in CLAUDE.md).
