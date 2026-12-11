# Handoff to engineering: Q10 inputs (RP-198)

From the research lead's RP-198 run, 2026-12-10 (EST). Input files for MG-1149 (B3 NE5') and MG-1134 (sidecar AC),
not a ledger edge (no cycle). Research implements nothing here. Folder `docs/lab/research-review-audit/agents-1210b/q9-q11/`:

| File | sha256 (LF bytes) |
|---|---|
| q10-rule.md | c9348eddadd706390a192686f0e6fc11d15bc1c8a4b0a2d61a78584b8fc1925f |
| q10-cases.md | 3c9e94a691afb6529eddb299581cf8233da70149719279ccb594a6dfa59fb955 |

## Asks

1. **MG-1149 (NE5' and classifier):** implement q10-rule §3-§7 independently of product code (own reader for accepted
   answers and the MGL subset, multiset comparison with multiplicity, the §6 decision order). Produce
   `q10-classifier-report.json` with, per fixture, origin per note, Q10, cause class and flags. Acceptance: every row
   of q10-cases.md (B01-B13, R7-1a..R7-7b, X03, X04) matches; the X02 label swap makes the comparison fail with 2
   mismatches; pilot dry runs P01-P04 give the stated go/no-go.
2. **MG-1134 (sidecar AC):** the sidecar fields of b98 §2.2 (stable note id, accepted answer id and response sha256,
   tool-result id and sha256 with handler digest and delivery time, transform chain, multiplicity index, supersession,
   export mapping, run label, binary identity) so that §5 can be checked; no new Note fields; old golden bytes
   unchanged. Acceptance: fixtures R7-2b, R7-4c, R7-4d, R7-5c, R7-6a, R7-6d, R7-7b each fail §5 as stated.
3. **Wire record:** each request's `result` record keeps success, response sha256, stop reason and usage, so that
   instrument-caused and ambiguous can be told apart (q10-rule §6 step 1; cases B13, R7-3e, R7-6c, R7-6h, X03).

## Design keep-note (for the RP-190 design writer, not engineering)

Design v6.5 §7 already lists the five origins (quoted in q10-rule §9). Keep that sentence and add the three cause
classes, the precedence and the no-go counting of q10-rule §6-§8 in the next revision, citing q10-rule.md's hash.
