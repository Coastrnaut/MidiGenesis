# Research decisions: RP-245 (RP-372..RP-375)

## D1. Which version of each source is read

- Decision: current main (origin/main) for code, specs and the ledger; research/rp-245 (= research/paper base) for
  paper text; recorded results in MidiGenesis-out read-only.
- Rationale: the children were split on main; claims about shipped code must match main, not the f91f77541 pin.
- Alternatives: read only the pin f91f77541 (rejected: it predates MG-669 and MG-1110, which change two findings).

## D2. E04 counting rule (RP-372)

- Decision: count `screen.flag` per transform and level over `cases`, and per source over `negatives`, in
  `E04-r2/E-04/cases.json`; a case with a null screen result is "no result", never a miss. Read
  `scripts/experiments/e04/analysis.py` to see what each screen call compares.
- Rationale: the registered result reports only the motif finder's recall; the screen's flags are in the same file.
- Alternatives: rerun E04 (rejected: binary run, outside this feature).

## D3. Owner boundary

- Decision: a finding that needs a download (GM1 document, corpus fetch for a new purpose) or a new sample
  (regenerated X8 plans in place of the lost 137) is `owner`; one that needs a product change is `proposed`; a defect
  in a research-owned rule found by reading is recorded with a worked case and carried to the next rule version.
- Rationale: brief hard rules; the corpus approval of 2026-12-09 names the 400 USD study brief check only.

## D4. Child status

- Decision: `done` only if every part of the acceptance line is met; otherwise `pending` with blocker (clarify Q1).
