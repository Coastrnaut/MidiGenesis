# Research: Proposal guard (MG-2166)

- Decision: put both rules in `checkNotePatch`. Rationale: it is the single semantic check used at ingestion (preview)
  and by rebase, merge, instruction and parallel-role paths (apply), so "refused in preview and apply" holds by
  construction. Alternative: a separate guard called at each site; rejected (easy to miss a site).
- Decision: range only from `RangeSource::Program`. Rationale: MG-3712 found role-default fallbacks gave false faults.
  Alternative: role default too; rejected.
- Decision: only proposed pitches are range-checked. Rationale: the proposal is refused for what it chose, not for the base.
- Decision: duplicate = same track, start and pitch, at least one side touched by the patch. Rationale: matches MG-0529's
  same-pitch overlap notion at its strictest (identical onset); base duplicates are not the proposal's fault.
- AC-1: MG-365 `mergeWithReads` already defers only write overlap, shared id and read dependency (both directions).
