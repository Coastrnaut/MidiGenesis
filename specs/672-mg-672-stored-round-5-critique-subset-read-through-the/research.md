# Research: Stored Round 5 critique subset (MG-672, R6-160)

## R1 Which census records hold a critique text with its fact list?

- Decision: MG-642 real-song stages S5a (Qwen first critique, `text` = JSON `findings[]`, each citing fact ids) and S5b
  (Claude critique as an MGL diff, `changes[]`, each citing `evidence` fact ids); fact list = S4 `facts[]` as F1..F8.
- Rationale: read through the loader (`records --kind stage`): 14 MG-642 stage records; only S5a and S5b are critiques
  (stage titles "First critique (Qwen, tool facts)" and "Final critique as an MGL diff (Claude)"). The runner builds
  both requests from `factsFromS4(S4)` (tests/tools/real_validation.cpp), so S4's facts are exactly what was given.
- Alternatives considered: S7a/S7b judge verdicts (one `decisive_fact` sentence each, written against a candidate
  pair summary built at request time, not a stored id'd fact list) - not selected, listed with that reason.

## R2 Do MG-375 result files hold critique text?

- Decision: no; listed as not selected.
- Rationale: their `result.json` files carry `critique_rounds`, `report.critique_stop`, stage counters, metrics and
  wire usage; the `wire.jsonl` files carry dispatch/result usage events with no reply text. MG-286 cells and calls and
  the MG-201 session likewise carry plans, usage and status only.

## R3 Copy the critique text or reference it?

- Decision: reference by source path, pointer and item sha256; copy only the offline guard facts.
- Rationale: conservative under the privacy rule ("no raw transcript beyond what is already stored"); the loader's own
  contract copies no reply text into its outputs. E48 reads the text from the loader-given path and verifies the hash.

## R4 Item granularity

- Decision: one item per S5a finding and per S5b change (n = 6), each with its stage's census row.
- Rationale: E48 counts statements per finding against the facts that finding cites; per-stage items would hide the
  citation structure.

## R5 Where does the builder live?

- Decision: `tests/r6/critique/stored/stored_subset.py`, importing the loader.
- Rationale: file scope of the prompt; the single-reader rule (MG-664) forbids any other `scripts/r6/` file naming the
  evidence directory, and this builder names none: it opens only paths that loader records and metadata hand out.
