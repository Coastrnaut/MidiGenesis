# Research: Evidence C11-R4 (RP-081)

No NEEDS CLARIFICATION remained after clarify. Decisions:

## D1 Label source
- **Decision**: The matrix row label (latest reviewer): StableToolBench indirect (independent-review-1), Chen et al.
  direct and Tam et al. indirect (independent-rereview-a).
- **Rationale**: Lead's standing decision (review labels win); the matrix is the counted record.
- **Alternatives**: Re-assess under the C10-C12 definition (rejected for this task; StableToolBench flagged to the lead
  as a possible "direct").

## D2 Field change
- **Decision**: `directness` ← review label; `directness_worker` ← previous value; `change` notes "directness set to
  review label (standing lead decision, RP-081)"; `revision` unchanged on the link (content unchanged).

## D3 Hash check
- **Decision**: Recompute the three sha256 values; Tam et al. is cached as `docs/pdf/arxiv-2408.02442.pdf` (record has
  no `cache_file`); record the file name in a new `cache_file` field only if the hash matches.

## D4 Argument note
- **Decision**: The current note follows (round-2 verdict). Check that "Tam et al. separate parsing errors from accuracy
  effects" matches its locator (Sec 5.3, Table 3) and that no effect size is cited; leave unchanged if so.
- **Alternatives**: Add the non-scholarly rebuttals (rejected: not countable, not citable in the note).

## D5 Candidate set
- **Decision**: Log 0 scout candidates for C11-R4 after listing all scout folders.
