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
