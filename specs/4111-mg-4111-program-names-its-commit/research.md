# Research: MG-4111

## R1. When the commit is taken
- Decision: at every build, by a custom target whose byproduct header is rewritten only when its bytes change.
- Rationale: builds never configure again (CMAKE_SUPPRESS_REGENERATION), which is the fault. A byproduct that keeps its bytes (and its time) makes nothing depend on it again; Ninja marks custom-target byproducts restat.
- Alternatives: configure on every build (slow, against the preset rule); a compile definition on build_provenance.cpp (needs configure).

## R2. Short or full
- Decision: text forms 10 characters; JSON keeps 40 with `-dirty`.
- Rationale: readers of `sourceCommit` (scripts/experiments run_experiment.py, validity.py, review/arm.py; r6_version_json_check.cpp:265) expect the MG-645 form.

## R3. The metrics digest
- Decision: unchanged; described in the spec's Assumptions (lead, 2026-12-22, research asked).

## R4. Where the drop check lives
- Decision: cmake/drop_commit.cmake beside cmake/drop_match.cmake.
- Rationale: `merge_drops.cmake` is an MG-4159 song-merge test (tests/cli/studio/branch/), not a drop tool; drop_match.cmake already reads drop folders by the same name rule.
