# Research: MG-687 all-voices fingerprints and inner-voice motif search

## R1 Voice separation
- Decision: pitch rank per onset (`top1..top8`, `bottom1..bottom8`), identical lines listed once, duplicate pitch at one onset counted once.
- Rationale: deterministic, explainable, makes `top1` equal to the existing skyline (top results unchanged by construction), and finds a motif kept in a fixed rank of a chordal texture (middle voice of a triad, bass note). Rank-from-bottom catches the bass and lower inner voices when the voice count changes over time.
- Alternatives: stream segregation / voice-leading separation (Cambouropoulos 2008 VISA; Chew & Wu 2004 contig mapping) is more accurate for crossing voices but adds parameters and non-trivial tie rules; deferred to E04 findings. All-subsequence search (any note per onset) explodes combinatorially and inflates chance matches.

## R2 Reuse of the detector
- Decision: run the unchanged MG-680 `detectDevelopments` on a one-track view per voice line.
- Rationale: one detector library (the plan's later features MG-703, MG-743, MG-746 require it); no second matcher; FR-004 equality follows from the view for `top1` of the detector's track (same notes, same chord map, same time map).
- Alternatives: refactor the detector to take a line directly. Rejected for now: changes MG-680 code paths and its passed evidence.

## R3 Fingerprint voice mode
- Decision: an opt-in `FingerprintVoices::All`, `Top` default; batch diversity takes the same option.
- Rationale: variant ranking and existing goldens use the default; "top-voice results unchanged".

## R4 Oracle
- Decision: MG-675 golden planted set (`inner_voice` plantings; octave-shifted motif placed in another pitched track) plus hand-built true inner and bottom voices.
- Rationale: labels come from construction, never from this search.
