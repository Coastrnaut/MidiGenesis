# Data model: Evidence C11-R4 (RP-081)

Reuses `specs/rp-001-evidence-round2/data-model.md`.

## Link (relabelled)
Added fields: `directness_worker` (previous value), `change` (reason for relabel); `cache_file` added for Tam et al.
if its hash matches `docs/pdf/arxiv-2408.02442.pdf`. All other fields unchanged.

## Reason C11-R4 (after)
- `links`: StableToolBench (indirect), Chen et al. (direct), Tam et al. (indirect).
- `contrary`: Atil et al., Cemri et al. (unchanged).
- `argument_note`: unchanged unless the check fails; <= 4 sentences.

## Check records
Search-log line tagged `RP-081` for the empty candidate set; one line for the label reconciliation.

## State
labels mismatched → reconciled (unreviewed until re-review); note verified | revised.
