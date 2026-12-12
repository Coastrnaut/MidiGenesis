# Research: MG-1102 lock and edit-cost oracle

## R1 Reuse of MG-1037's tuple layer
- Decision: compile `tests/oracles/fileformat/smf.cpp` and `tuples.cpp` into `mg_oracle_lock` as sources.
- Rationale: handoff S-2 asks for the S-1 tuple layer; it is itself an independent oracle source (standard library,
  guarded), so sharing it between two oracles is not product contamination. A second tuple reader would add a second
  place for pairing and PPQ bugs without independence gain (both sides would be written by oracle authors from the
  same S-6 rules).
- Alternatives: copy the layer (drift risk); call `mg_oracle_smf --tuples` and parse its JSON (an extra process and
  format per case, no gain).

## R2 Counting method
- Decision: sort L and O by the full tuple (track, program, pitch, onset, duration, velocity), then one merge pass
  that counts equal runs: both = Σ min(l, o), lost = Σ max(0, l - o), added = Σ max(0, o - l).
- Rationale: handoff S-2 names sorted merge for the oracle (R2); exact integers (R6). The product's method is named by
  MG-1045.
- Alternatives: hash-map counts (same result, less direct to review against the S-6 formula).

## R3 Track matching and program change
- Decision: match by track name. A locked track whose output program differs from the base program is flagged
  `locked_program_changed` and contributes no tuples to O (ruling 2 with second-pass A1). A locked track absent in the
  output contributes nothing to O. The output track's chunk index is never used (`--plant index` uses it, to prove G11
  catches it).
- Rationale: S-6 rulings 1 and 2, second pass A1 (D_lock = 4 for G12b).

## R4 Lock entries and region locks
- Decision: a lock entry is `{"track": name}`, `{"start": a, "end": b}` or both; a base tuple is in L when it matches
  any entry (track name equal when given, onset in [start, end) when given); O uses the same entries on the output.
- Rationale: S-6 LK-A (track locks) and LK-R (region on all tracks, G15); R-R1 onset-only membership.

## R5 Scope checks
- Decision: compute `program`, `pitch_range`, `notes_per_bar` and `bar_count` from the output scope track's tuples in
  the scope range; bars = (end - start) / bar length from the base's first time signature at 480 PPQ (refuse a
  non-integral count); `notes_per_bar` compares n × 10^k against bound × bars × 10^k with the bound's decimal digits,
  exactly. A `key` check produces pitch-class counts and a theory-notes file; the label comes from `mg_oracle_theory`.
- Rationale: S-6 SC1-SC3 and the closed list after S-12; one key method (MG-1049).

## R6 Fixtures
- Decision: hand-typed hex listings in MG-1037's format, `.mid` derived with `mg_oracle_smf --hex2mid` and re-derived
  by the test; G09, G10a-c and G14 come from `tests/oracles/fileformat/contract/mid`, G17 from
  `tests/oracles/fileformat/planted`.
- Rationale: reviewable bytes; MG-1037 already proved the converter; placements put the SMF-level cases in MG-1037.

## R7 Planted values and defect switches
- Decision: each case lists one planted wrong value (S-6 mutation log; G11b, G11c, G22 from the rulings section);
  the driver substitutes it for the expected value and requires the compare to fail naming that field. Defect
  switches: `lifo` (pairing order, G14), `overlap` (region membership by overlap, G15), `set` (set semantics, G08),
  `reduce` (P reduced, G16), `index` (match by chunk index, G11).
- Rationale: S-7 mutation log; switches show the goldens catch the error classes S-6 names. The `lifo` switch needs a
  pairing change inside MG-1037's layer, which this feature does not edit; it is realised in the lock oracle by
  re-pairing the parsed events itself when the switch is on (test-only path).

## R8 Product leg
- Decision: `-DPRODUCT=<command>` optional; absent, the log says `product: not run (MG-1045)`.
- Rationale: S-3 is placed in MG-1045; never count an absent side as passed.
