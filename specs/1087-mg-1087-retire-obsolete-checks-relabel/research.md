# Research: MG-1087

## R1 Where retired checks are recorded
- Decision: a separate typed table `tests/governance/retirement.json`, not new dispositions in the MG-1004 table.
- Rationale: the disposition table covers registered tests (STALE otherwise); a retired test is unregistered, so its
  record must live elsewhere, carrying its replacement and approval.
- Alternatives: a `retired` disposition value (breaks MG-1004's STALE rule; rejected); a Markdown page like
  round6/retired-checks.md (text police, the thing F03 retires; rejected).

## R2 What "no failure solely from removed historical path" means mechanically
- Decision: the policy never checks that a historical path exists; it requires the reader test to be unregistered
  (STILL-REGISTERED otherwise) and the protected invariant to stay covered by a registered keep/migrate replacement.
- Rationale: matches R8F03-AC01 and its negative (critical invariant still separately checked).

## R3 TL-009
- Decision: a CMake helper returns the recorded names; test_lists_per_area.cmake removes them from `_missing` before
  TL-009. A malformed table is a FATAL_ERROR (never an empty list that would hide removals).
- Rationale: the snapshot keeps protecting against lost names; only recorded, reviewed removals pass.

## R4 Stale references
- Decision: whole-word search of each retired/old name in CMakePresets.json, cmake/**, .github/workflows/**,
  tests/**/CMakeLists.txt and tests/**/*.cmake (tracked files), excluding the two tables.
- Rationale: these hold the gate/preset regexes and acceptance strings named by the plan scope.
- Alternatives: whole repository (would hit historical docs and specs that legitimately keep names; rejected).
