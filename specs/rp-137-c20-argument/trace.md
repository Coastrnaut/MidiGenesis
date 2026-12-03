# Trace: C20 argument node (RP-137)

Node: `docs/lab/paper/argument-nodes/C20.md`, written 2026-12-03 after RP-114..RP-117 were implemented. The six fields
total 271 words (heading and Check line excluded; limit 275).

## Statement trace

| # | Field | Statement | Source |
|---|---|---|---|
| 1 | Claim | Deterministic offline path, fixed build, inspectable; LLM outputs only recorded; one configuration is not robustness | lit/C20.json `revised_claim`; "hybrid" not used (FR-016) |
| 2 | Warrant | R1: pinning targets measured dependency failures | matrix C20-R1 counted: Trisovic2022a, Pimentel2021understanding, Samuel2024computational |
| 3 | Warrant | R2: a fixed interface isolates a swapped component | matrix C20-R2 counted: Raffel2014mireval, Musgrave2020a |
| 4 | Warrant | R3: negative findings delimit; Musgrave counted once | matrix C20-R3 counted: Dacrema2019are, Melis2018on, Musgrave2020a (shared with R2) |
| 5 | Warrant | R4: code with documented settings lets others inspect | matrix C20-R4 counted: Pineau2021improving, Raji2020closing, Raff2019a |
| 6 | Qualifiers | Library nondeterminism, data copies, seed variance outside | lit/C20.json C20-R1 contrary: doi:10.1145/3510003.3510163 (Chen; RP-114, provisional), doi:10.5281/zenodo.3527749 (mirdata; RP-114, provisional), arxiv:2103.03098 (Bouthillier) |
| 7 | Qualifiers | R2 has 2 counted links | claim-evidence-matrix.csv rows C20-R2 (2 supports, 2 partial) |
| 8 | Qualifiers | Music links provisional | lit/C20.json merged entries with `merged_from` and revision 3 (RP-114..RP-117) |
| 9 | Counterargument | Openness necessary, not sufficient | counterarguments.md, C20 lead entry |
| 10 | Counterargument | LLM outputs vary at deterministic settings | counterarguments.md C20-R1 contrary (Atil et al., preprint) |
| 11 | Counterargument | Code release did not predict reproduction | counterarguments.md C20-R4 contrary (Raff Sec 3.2) |
| 12 | Counterargument | Refuted results keep being cited | lit/C20.json C20-R3 contrary: doi:10.1126/sciadv.abd1705, doi:10.1177/17456916211072525 (RP-116, provisional) |
| 13 | Response | Conceded through scope; residual rebutted by X1 and R1 | experiments.md X1; matrix C20-R1 |
| 14 | Experiments | X1 72/72 and 60/60, scope | experiments.md X1 (Scope bullet) |
| 15 | Experiments | X7 composite top 3 at a random ranking's rate | experiments.md X7 Interpretation; deviations.md item 16 |
| 16 | Experiments | X5 loss explanation corrected from re-captured warnings with the pinned binary | experiments.md X5 post hoc; deviations.md item 14 |
| 17 | Experiments | X4 harness committed after the run; X6/X7 values from unlogged runs | deviations.md items 8 and 9 |
| 18 | Edges | C01 hands its repeatability statement to C20 | argument-nodes/C01.md ("Proposal for C20"; "X1 moves with repeatability") |
| 19 | Edges | C03 depends on C20 | argument-nodes/C03.md Edges |
| 20 | Edges | C09 supports C20 auditability, not repeatability | argument-nodes/C09.md Edges |
| 21 | Edges | C20 supports C11-R1 and qualifies C11 | argument-nodes/C11.md Edges |
| 22 | Edges | Related to C19 (provenance) | argument-nodes/C19.md Edges |
| 23 | Edges | Related to C14 via X7 | experiments.md X7; argument-nodes/C14.md (no reciprocal mention, so flagged) |
| 24 | Edges | P4 with C07, C08, C09 | argument-map.md P4 row; C07.md, C08.md Edges |

There are 0 untraced factual statements.

## Departures from the plan (research.md D5/D6)

- Edge to C01: planned as "depends on C01". C01's node instead hands its repeatability statement and X1 to C20, so the
  edge reads "takes over C01's repeatability statement".
- Edge to C11: planned as "qualifies C11". C11's node says C20 supports C11-R1 and qualifies C11, so both are stated.
- C14: no reciprocal mention exists, so the edge is flagged for the lead.
- C03: its relation is clear (C03 depends on C20), so it is confirmed rather than flagged.
- Counterargument: the register's lead entry is kept. Two newly merged contrary works (RP-116) are added to it as
  provisional.

## Red-team answer table (RP-157)

lit/redteam-C20.json does not exist (RP-157 not started; lead, 2026-12-03). Status: awaiting RP-157. Once it exists,
add one row per finding id: finding | answer type (rebut with evidence / narrow / concede / drop) | where applied.

| Finding id | Answer type | Applied in |
|---|---|---|
| awaiting RP-157 | - | - |
