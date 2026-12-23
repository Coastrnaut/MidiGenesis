# Research: MG-1605

- Decision: treat AC-7 and AC-8 as equal to CAP-0220 AC-3. Rationale: the ledger gives both "Merged into AC3: no separate acceptance" and the fail
  text "Same as AC3."; MG-1602 passed AC-3. Alternatives: add new checks for each line (rejected: nothing beyond AC-3 is stated).
- Decision: planted fault in `estimateSections` (src/analysis/import_estimate.cpp:219): set the parts to one part `{0, 0}` after the same-music block (line 224), so one section A1 covers all bars.
  Rationale: it breaks exactly the sections half of AC-3 while leaving chords intact, so a pass/fail swing proves the sections checks bite.
  Alternatives: break the chord estimate (rejected: that is CAP-0220's chord half, not part 6).
- Decision: record coverage in data-model.md; the ledger note is the lead's. Rationale: agents never write .autonomy/ledger.json.
