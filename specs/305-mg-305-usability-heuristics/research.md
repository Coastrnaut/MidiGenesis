# Research: MG-305

## Decision 1: heuristic sets
- Decision: H1-H10 (S313, read with S314) plus C1-C8 (S315).
- Rationale: AutoCreator names both NN/g pages; the studio is a complex multi-dock application.
- Alternatives: Shneiderman's rules, ISO 9241-110 (not named; would not change findings materially).

## Decision 2: severity
- Decision: NN/g 0-4 scale (S316), findings 1-4 with frequency/impact/persistence; single rater disclosed.
- Alternatives: high/medium/low (coarser).

## Decision 3: inspection mode
- Decision: source inspection of src/gui at the reviewed revision, reasoning about Qt default behaviour; no interactive session or screenshots (MG-302 owns actual screenshots).
- Rationale: offline agent; evidence must be verifiable by a checker.
- Alternatives: run the GUI under automation and capture screenshots (belongs to MG-302; automation is not user research anyway).

## Decision 4: evidence format
- Decision: backticked `path:line` plus backticked identifiers; checker verifies file, line range and identifier presence in cited files.
- Alternatives: free-text locations (unverifiable).
