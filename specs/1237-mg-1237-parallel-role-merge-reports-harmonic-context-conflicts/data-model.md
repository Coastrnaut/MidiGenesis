# Data model: MG-1237

- RoleJob.harmonicContext: optional bool. Unset = derived from role (`harmony_specialist`, `form_specialist` = true).
- JobReport.conflictKind: string, empty unless outcome is conflict; one of `overlap`, `context_stale`, `merged_draft`.
- JobReport.contextBars: sorted unique 1-based bars, context_stale only.
- JobReport.conflictWith: key of the earlier merged job (overlap, context_stale) or `merged-draft`.
- ParallelOptions.contextCheck: bool, default true.

Rule (single writer, plan order), for a generation result R that passed the overlap rule and each earlier merged
result M: shared = bars(R) intersect bars(M); stale when shared is non-empty and (harmonic(M) and not percussionOnly(R))
or (harmonic(R) and not percussionOnly(M)). The first such M in merge order is named.
bars(F) = {bar of every cell} union chordBars. percussionOnly(F): every track named in F's cells and tracks is on
channel 10 (index 9) in the base song.
