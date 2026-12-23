# Research: MG-3359

## R1 Combining parts
- Decision: preview each part with MG-508's previewSelection against one head, then fold the part results with the three-way mergeEnvelopes, head as base.
- Rationale: reuses every MG-508 dependency check per part; disjoint parts merge cleanly, and a clash shows as a merge conflict.
- Alternatives: one merge scope spanning two candidates (rejected: a merge scope has one incoming side).

## R2 Decision record
- Decision: one Approve decision with a rationale naming every part; refused instead of truncated past 2000 bytes.
- Alternatives: one decision per part (rejected: AC-1 says together, one acceptance).

## R3 Home
- Decision: selective acceptance (MG-508) rather than MG-1060's edit proposals; MG-1060 contributes only the exact-undo check.
