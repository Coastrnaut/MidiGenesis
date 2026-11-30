# Data model: MG-205 Melody specialist

## MelodyRequest

key (tonic 0..11, scale known to the theory library), meter (numerator 1..32, denominator 1/2/4/8/16/32), low/high (0..127, span 12..48), bars (hooks 1..2, arcs and contrasts and revisions 1..4; arcs need at least 2), candidates (1..16).

## MelodyCandidate

id (`hook-1`, `arc-2`, `contrast-1`, `revision-3`, or `hook-mock-1` for provider ideas), kind (hook | phrase_arc | contrast | revision), notes (MIDI pitch or rest, rational length), pitchNames, rhythm (MGL durations), identity (`mot1-...`), expectancy (0..1), leapRecovery (0..1), apexIndex, range (semitones), score (0..1, 4 decimals), rationale, source (offline | mock | model).

## RevisionConstraints

lockedPositions (indices < theme length), preserveHead (<= theme length), endOnTonic, maxLeap (3..24), raiseApexBy (0..4 scale steps).

## Errors

`orch.melody.bad_request`, `orch.melody.bad_theme`, `orch.melody.infeasible` (message names the blocking constraint).
