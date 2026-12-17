# Research: MG-3642 headroom report

## R1. Where the guard verdicts come from
- Decision: read accept.py's `mg.accept.verdict/1` per witness (supplied by the person); the report never runs accept.py.
- Rationale: accept.py is the acceptance of record for RG7, HD1, pcset30, bass_line, legato and held_ratio; re-implementing
  them in C++ would fork the rules (MG-3641 owns guard scoring in C++).
- Alternatives: port the guards (duplicates MG-3641, risk of drift); a Python wrapper that runs accept.py (more Python,
  needs MIDI files the report does not otherwise read). No new Python is needed.

## R2. Reading a guard from a verdict
- Decision: a guard fails when its recorded lanes are non-empty (`register.flagged`, `harmony_drift.rules.<name>.lanes`,
  `legato.rules.<name>.lanes`); a missing section is unknown.
- Rationale: `blocking` is false under report-only switches; "under the current guards" every rule blocks.

## R3. Binding a verdict to a witness
- Decision: `hashes.final.source` must equal the SHA-256 of the witness text.
- Rationale: accept.py hashes the final source file bytes; a stale or mismatched verdict must never prove a witness.

## R4. E1
- Decision: computed here from chart analyze's `melody.interval_entropy` (normalised, lead-isolated); fail when O minus
  witness > 0.2 (MG-3640 AC-1 wording "drops by more than 0.2").
- Alternatives: wait for MG-3640's accept.py field (not yet built); the report can read it later without a contract change.

## R5. Method for the ceiling
- Decision: per term, the best guard-passing witness value (each term may come from a different witness) and a mixed
  bound labelled as such; plus the best single witness CHART.
- Rationale: research's ceiling tables (private) separate "reproduced on one step" from "best per term across steps"; the
  report keeps the same distinction and never claims a mixed bound as a score.

## R6. Locating missing points
- Decision: slice diagnostics (term computed on one lane, one pitched lane pair, one bar of the current chart).
- Rationale: generic for every term, uses the same pipeline, and names exactly lanes, pairs and bars (AC-2).
- Alternatives: per-term hand-written decompositions (more code, one per metric, easy to get wrong).
