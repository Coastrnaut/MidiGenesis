# Research: MG-1231

## R1 Explain or change the archive rule
- Decision: explain only (keep rule unchanged).
- Rationale: MG-274 goldens, E11 and every caller (discovery lab, MCP evolution tools, revision specialist) rely on the
  current archive; the PG-07 finding is that the merge reason is invisible, so the explanation is the fix asked for.
- Alternatives: musical-distance archive (changes results; separate feature if research asks).

## R2 Which similarity
- Decision: MG-270 `invariantFingerprint` (top voice, unit 4) Jaccard; near copy at >= 0.8 (MG-270 default).
- Rationale: transposition- and tempo-invariant by construction, so a transposed copy scores 1.0 while an inversion
  (negated intervals) shares few units. Jitter and re-voicing land in between and are reported as measured.
- Alternatives: MG-085 screening fingerprint (not transposition-invariant); all-voices mode (optional later).

## R3 Where decisions come from
- Decision: record them in the archive loop of `rankCandidates` (first kept candidate closer than the minimum distance).
- Rationale: replaying the loop elsewhere would duplicate the RMS rule and drift.
