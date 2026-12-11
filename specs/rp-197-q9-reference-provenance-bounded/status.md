# Status: RP-197 Q9 reference provenance, bounded domain and uniform fallback

Date: 2026-12-10 (EST). Base: research/paper 28f76ee28. Writer: research agent (doc-only). Not committed by the writer
(the research lead commits). Outcome-blind: no run output, cells file, MidiGenesis-out folder or rulings file read;
holdout never touched; nothing built, run, sent or spent.

## Files and hashes (sha256 of the LF bytes)

| File | sha256 |
|---|---|
| docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule.md | c222abda05aa008c514d1ae4ecd4e6a8101bae85e24ba7354ea27367368f3d95 |
| docs/lab/research-review-audit/agents-1210b/q9-q11/q9-cases.md | 3bdcf1c033cd68ebb4eebf4d744903637559d8c83908fc3e91db3c616683cf6c |
| docs/lab/research-review-audit/agents-1210b/q9-q11/q9-fallback-record.md | 4b333c203c42b7b4e04fbcd168ac369d5e69f6737e4372873794c494c2666332 |

## Counts

- q9-rule.md: 14 sections; 6 departures from b98 listed (§13).
- q9-cases.md: 52 song cases + 12 list/record cases = 64. Primary Q9: 25 pass, 27 fail. Fallback Q9: 46 pass, 6 fail.
  Every row satisfies Q9 primary = min(9a, 9b, 9c) and fallback = min(9a, 9b) (scripted consistency check, 0
  mismatches). All 12 FR-006 branches have >= 1 pass and >= 1 fail case.

## Hand recomputation sample (writer)

| Case | Working | Result |
|---|---|---|
| C14 | 64 equal events, IOIs equal, filter passes on every 8-window | exact 64 >= 16: 9c = 0 |
| C21 | alterations at 8, 16, ...; each changes the top-interval into and out of the event; run [9..16] has event 9 at offset 0 (top-interval not compared) and one mismatch at 16; runs [1..8], [9..16], ... valid length 8 | coverage 64/64: 9c = 0 |
| C26 | runs 12 + 12 (4 shared) + 12 + 9 + 8: union 20 + 12 + 9 + 8 = 49 of 100 | 49% < 50%: 9c = 1 |
| C27 | as C26 with 9 instead of 8: union 50 | 9c = 0 |
| C33 | q(24k+12) = floor((192k + 96 + 96) / 192) = k + 1, so every second event moves one step; IOI mismatch at every offset >= 1 | no run >= 2: 9c = 1 |
| C35 | IOI mismatches at 10 and 15 (5 apart, one 12-window): near 24 invalid; [1..14] and [10..24] valid; union 24 of 100 | 9c = 1 |

## Checks (quickstart)

1. Three files exist: yes. 2. Hashes above re-computed: match. 3. `grep -c "^## " q9-rule.md` = 14. 4. Branch table:
12/12. 5. `grep -c "TBD\|TODO"` = 0 in each file. 6. "original"/"copied material" occur only in the §1 ban sentence.
7. Checklists: requirements.md 0 unchecked, review.md 0 unchecked.

## Blocked (stay unticked)

- T009: census receipt check, waits on the MG-1145 census receipt (engineering).
- T011: fallback record branch, waits on owner words or a Q9R PASS, before registration.
- T014: Q9R PASS (non-writer, blind to arm outcomes), waits on the engineering reference list, emittability and
  calibration reports.
- SC-004 depends on the research lead committing these files before the H1 hash (outside this feature).

## Finding for the reviewer

Under the b98 rule with the offset-0 comparison stated in q9-rule §4, b85r6's near-miss "one note in 8 altered" fails
by coverage (C21); b85r6 expected a pass. Listed in q9-rule §13 item 4 and in the handoff note.
