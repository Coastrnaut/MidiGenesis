# Research: MG-1092b

## R1: How do other io.* refusals name paths?

- Decision: quote the path as given, `'<path>'`, inside the message: `cannot create backup of '<path>'; original preserved`.
- Rationale: the same function's `io.open` refusal is `cannot create temporary file for '<path>'` and the shared
  writer's `io.rename` text is `cannot replace '<path>': ...`; both use the caller's UTF-8 path unredacted.
- Alternatives: file name only (loses the folder, the case that failed in F40-19 is about which folder); passing the
  shared writer's own message through (changes wording of a stable message more than needed and differs per platform).

## R2: Is any test or document pinned to the old text?

- Decision: no update needed elsewhere. `git grep "cannot create backup"` finds only `src/core/project.cpp`, the
  reliability test comment and MG-1092's findings record (left as gated history).

## R3: Does the fault map checker accept the covered row?

- Decision: yes. `rel_fault_map.cpp` requires a covered row to name registered tests; `core.r8_reliability_write_real`
  is registered by `tests/reliability/CMakeLists.txt` (`MG_RELIABILITY_CASES`). The reason column may be empty only
  for covered rows.
