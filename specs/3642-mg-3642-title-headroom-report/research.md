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
- Decision: computed here from chart analyze's `melody.interval_entropy` (normalised, lead-isolated) for every chart, as
  signed slack 0.2 - (O - x); fail when slack < 0 (MG-3640 rule "drops by more than 0.2"). MG-3640 (now merged into this
  branch's base) records an `e1` block in the verdict; the report carries it beside its own value and flags a lead
  mismatch, because accept.py's lead is the scorer track while the report's lead is its option.
- Alternatives: read only the verdict's E1 (no value for the current chart or witnesses without a verdict).

## R5. Method for the ceiling (revision 2)
- Decision: the only title score is the best single fully checked passing witness. Per-term best values are shown per
  row with their witness, never summed. Upper estimates are conditional ceilings with listed assumptions: per term
  `alone`, and `ceil_frozen5` (Music's a50 ceiling method, private tool, frozen stepwise, velocity range, microtiming,
  meter coherence and syncopation). `proven_bound: none`: a proven bound must cover every authorised route, including
  decision-171 population changes, and none is computed.
- Rationale: Codex round 6 (eae4da950 P3): combining maxima of different witnesses is neither a witness nor a bound, and
  failing to find a witness bounds nothing. Lead ruling: delete the mixed bound; `no_passing_witness` replaces
  `infeasible`.
- Alternatives: a joint-witness search (out of scope: the report never edits charts); renaming the mixed bound
  `heuristic_term_maxima` (rejected: it still invites a sum against 0.90).

## R7. 140/141, stamp, acceptance and term population as guards
- Decision: judged from the verdict (silent block, lengths block, rules_stamp and rule_hashes, verdict string and causes)
  and, for terms, from the charts. A `pending` or `inconclusive` verdict never passes.
- Rationale: Codex d5073ddfb P1: credit needs the receipts, the current stamp and the full known-term set equal to O.

## R8. Decision-171 population
- Decision: counted from the chart notes (onset, key) per lane, with the label fixed / in_place / changed and the era
  text; accept.py's `lane_counts` is carried when present.
- Rationale: chart analysis already holds the notes; a verdict may be absent.

## R6. Locating missing points
- Decision: slice diagnostics (term computed on one lane, one pitched lane pair, one bar of the current chart).
- Rationale: generic for every term, uses the same pipeline, and names exactly lanes, pairs and bars (AC-2).
- Alternatives: per-term hand-written decompositions (more code, one per metric, easy to get wrong).
