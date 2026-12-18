# Quickstart: verify MG-3614

1. tests/catalog/overlap.tsv has 292 data rows with unique IDs equal to the census (tests/catalog/metadata.json).
2. Counts: primary categories 220 / 48 / 14 / 10 / 0 suspected; recommendations keep 266, "consolidate: no (no
   differential proof)" 26; flags 11 filters, 3 direct-edit actions, 47 attack-motion profiles (all class profile).
3. Gaps: 13 rows "profile changes nothing on the four synthetic lanes", matching the F06 table's IDs with no changed run;
   "untested claim" on every ID whose F05 untested_claims value names a claim not covered by a later test.
4. Private twin and inputs (C:/GIT/MidiGenesis-tmp/f-programme/): F07/overlap.tsv
   d5c9964ff17237ae3818427522b3a5de5af4b995005db57218830ec0127ef1ae (equal to the committed table at 40cb389c5),
   F07/overlap.py c06ce18203a3981f4bfcd3d7d7636f74522a426b1a055f4ac989c12a18e7d515 (gated). After the 2026-12-17 gap
   fix: overlap.tsv 9d77c9246e58f861380267d1ad58809209294079d402cfac1995fcae7cecd8d2, overlap.py
   83327439face4e84805a3b09ef1407424957865fbf72ee74e991377776d56bcc.

## Re-verification (2026-12-18, slot-6, feat/mg-3612-3614)

Base: proto/1217 04e217e1b. `/speckit-converge` found no gaps, and tasks.md is unchanged (T001-T009 hold).

Results:
- tests/catalog/overlap.tsv equals the private twin F07/overlap.tsv byte for byte.
- It has 292 rows:
  - 220 distinct function, 48 shared code, 14 defect fixed, 10 claim corrected;
  - 13 no-change gaps and 103 untested-claim gaps;
  - 266 keep and 26 "consolidate: no (no differential proof)".
- No private input is tracked.

The live registry now has 293 ids. seq_recurrence (MG-3643) came after the F04 census and has no row. Adding it would
need its own independent review row, so it belongs to a later item, not this one.
