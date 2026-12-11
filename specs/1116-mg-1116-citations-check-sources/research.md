# Research: MG-1116

## R1 Rule home
- Decision: `tools/evidence/sources.cpp` (MG-1017's native `mg_evidence sources`).
- Rationale: one maintained C++ home; the Round 8 direction moves Python tooling to C++.
- Alternatives: keep loading `integrate.py` by path (rejected: blocks the paper merge and imports research code).

## R2 Inputs after the merge
- Decision: topic files when present, else git objects at a pinned commit.
- Rationale: lets this feature land before MG-1121 without reading working-tree files research is about to merge.

## R3 Case-only rename
- Decision: two `git mv` steps through a temporary name.
- Rationale: Windows file systems are case-insensitive; a single `git mv` of `SOURCES.md` to `sources.md` can fail or
  leave the index inconsistent.

## R4 Proof of no early writes
- Decision: hash the 10 written paths before and after the parity test.
- Rationale: acceptance "integrate.py writes nothing before its 8 outputs merge".
