# Research: Semantic merge check (MG-745)

## R1 Which checker
- Decision: the MG-742 metric reading `checkVoiceLeadingMetric` on whole compositions.
- Rationale: it works on any song (the definitions reading needs a voiced passage), reuses metric_voice.cpp and
  carries located findings with tracks (clarification Q2).
- Alternatives: the definitions reading (needs declared voices and monophonic parts; most songs are not).

## R2 What counts as created by the merge
- Decision: a candidate finding whose key (kind, tick, stable track ids) is not a target finding.
- Rationale: only the merge changes the target; pre-existing clashes are not the merge's (spec story 1 scenario 5).

## R3 Chord fit
- Decision: the existing `melodyChordFitByTrack` chord-tone duration share, drop > 0.10.
- Rationale: one existing measure (adherence uses it); 0.10 is a documented reversible default.

## R4 Recording the approval
- Decision: revision record scope `merge; accept_semantic=<n>: <keys>`.
- Rationale: the record already stores scope text per version; no schema migration.
- Alternatives: a new store column (migration, out of proportion).
