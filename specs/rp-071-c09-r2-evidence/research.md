# Research decisions: RP-071 (C09-R2)

## D1 Candidate sweep
- **Decision**: list every file in `lit/candidates/scout-*/` (8 dirs: contra, eval, hci, llm, music, repro, sys,
  theory); match file names `C09*` and any item with `target_reason` or `claim_reason` C09-R2.
- **Rationale**: a recorded negative result is needed (spec US1). Expected: none (only R1/R4 files exist).
- **Alternatives**: trusting the directory listing in the spec (rejected: must be re-run at implement time).

## D2 Note check rule
- **Decision**: split the live note into sentences; check (a) <= 4; (b) supporting works are among the 5 counted links
  (Gray, Decibel, MOODS, SHARP, IteraSong); (c) SHARP not keeping trees between sessions is stated; (d) IteraSong
  restart behaviour stated as unknown; (e) a counterevidence item is conceded (Pillai et al. routed to R1; no measured
  fidelity).
- **Rationale**: mirrors the round-2 reviewer comment and FR-003.

## D3 Edit policy
- **Decision**: no edit if (a)-(e) pass; otherwise minimal edit within 4 sentences, logged in the search log with tag
  `RP-071 note-edit` (no query fields beyond date and notes).
- **Alternatives**: rewrite for style (rejected: churn without evidence change).

## D4 Counts
- **Decision**: report current matrix counts (5 counted, 3 direct) and flag the ledger baseline (2/0) as stale.
