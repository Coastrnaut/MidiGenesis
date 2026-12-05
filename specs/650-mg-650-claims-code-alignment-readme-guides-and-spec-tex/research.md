# Research: MG-650 Claims-code alignment

All facts checked on the feature branch base 529200f6 (main), 2026-12-04.

## R1 README status source

- Decision: compare marked values (`<!--status:round-->`, `<!--status:records-->`) and the per-round breakdown with
  `.autonomy/ledger.json` (643 records; keys round2..round5; every Round 2-5 record pass; Round 1 134 pass, 2 blocked).
- Rationale: markers follow the existing `<!--count:KIND-->N` convention checked by `docs.check`; comparing only the
  round name and count avoids churn on every recorded feature.
- Alternatives: parse free prose (fragile); compare pass counts (breaks on every ledger record).

## R2 Loopback trigger policy

- Facts: `src/qt/local_detect.cpp` `probeAllowed`: PlainLaunch -> false, AiSettingsOpened -> true, AiAccepted ->
  `accepted && accepted()`. The privacy guide already says "outbound"; RP-168 N8 proposes "no outbound connection;
  opening AI settings checks only this computer".
- Decision: classify each case by its return expression (never / always / after_acceptance) and map each trigger to a
  required README phrase.
- Alternatives: run the studio and observe sockets (needs Qt build and a GUI; out of scope for research-only).

## R3 Determinism scope

- Facts: 7 generator files call `std::sin/exp/pow/log` (catalog.cpp 9, dynamical_systems.cpp 6, math_engines.cpp 3,
  melodic_expectation.cpp 2, melody.cpp, rhythm_arrangement.cpp, spectral_mappings.cpp 1 each). Mismatch item 16
  (docs/lab/round6/paper-code-mismatches.md) and E01 (docs/lab/round6/experiments-r6.md) cover the cross-compiler
  question.
- Decision (Clarification Q1): scope the claim to the same build; no cross-compiler test here.

## R4 Spec 215 soft ranges

- Facts: commit a7b6f391 (merge, 2026-12-03) made ranges soft: `gen::rangeDeviation`, `gen::softRangePenalty`
  = min(1, deviation / `kSoftRangeFullDeviation` 0.25), warning beyond `kSoftRangeWarnDeviation` 0.10
  (include/midigenesis/generators/song.h:41-47); docs/orchestration/genre-specialist.md "Soft ranges".
- Decision: amendment file `specs/215-mg-215-genre-specialist/amendments/001.md` (Round 6 rule: gated spec.md stays
  byte-identical); the check reads the constants from song.h so a later constant change fails the check.
