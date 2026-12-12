# Research: MG-1122

## R1 Placeholder scope
- Decision: fix procedure and rules now; rows by wording note.
- Rationale: plan entry says "a wording note then, no new id".
- Alternatives: leave spec empty until the map (rejected: the brief asks for a testable spec).

## R2 Guard home
- Decision: `mg_repo_check research-map-readers` (C++), CTest `governance.r8_research_map_readers`.
- Rationale: C++-first tooling; same home as other docs guards.

## R3 Pinned sources
- Decision: fixture copy or `git show <commit>:<path>` with sha256, as in D1-D6.
- Rationale: one rule across F43-D.
