# Research: MG-3316

- MG-1054 (src/analysis/findings.cpp) compares the brief with the notes in one step: key via keyVerdictNotesOnly, tempo within 0.5 BPM per event, metre exact per event; an unstated value is not_stated with the estimate shown. Decision: reuse actualEventFindings with the plan header as the request for the realisation stage, so the rules stay the same and MG-1054 is not edited.
- Decision: the parse stage compares brief and plan values directly (keys on tonic pitch class and scale name; tempo within 0.5; metre exact).
- Decision: the plan header is passed as a FindingRequest holding only key, tempo and metre; callers fill it from SongPlan.
- Rejected: a stage field on MG-1054's Finding (changes its JSON and goldens).
