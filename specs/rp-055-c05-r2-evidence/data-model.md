# Data model: Evidence C05-R2

Base schema: `specs/rp-001-evidence-round2/data-model.md`. Additions for this feature:

- **Merged link (Diff-XYZ)**: all candidate fields kept, plus `revision: 3`, `merged_from: "scout-llm"`; `directness:
  "indirect"`; `entailment` limited to applicability and format dependence.
- **Existing contrary (Cheng et al.)**: gains `arxiv: "2604.27296"` only; no other field changes.
- **no_direct_search** (on reason C05-R2): list of `{date, source, query, returned, examined, direct_found}` objects
  mirroring lines in `search-log-C05.jsonl`; at least 6 entries over at least 2 sources.
- **Screening rows**: Diff-XYZ (include/exclude with reason), Cheng et al. (exclude: duplicate of published contrary),
  plus any lead-candidate rows (`decision: exclude`, reason "lead candidate, not merged in RP-055").

State: candidate → verified → merged (unreviewed); duplicate → skipped; search hit → lead candidate.
