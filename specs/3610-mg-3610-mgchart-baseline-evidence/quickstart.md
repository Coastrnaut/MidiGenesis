# Quickstart: verify MG-3610 (F03) records

Prerequisite: read access to the private folder `C:/GIT/MidiGenesis-tmp`. Nothing here writes to it.

1. Confirm the records are unchanged (SHA-256, taken 2026-12-17):

   | File | SHA-256 |
   |---|---|
   | f03/checks.json | a5977c1ac9673b4ab21586434bb381d9d24f79bfa4c42688a6c9ce6b6c201b92 |
   | f03/cohort.csv | 557a5aa73bdfb9d92b3ceedf5fab660788baa004d338f9d5bab2d1cd9534c2a0 |
   | f03/cohort.py | 9fdeb31e22fc19c24fd05c7c0a6d8a96909fd2b38b06d33a77e826b888ee530b |
   | f03/predeclare.md | ed8807d49c05a3308e4d3eaf135f0951fa536ec23ff7bf90b44b5663bf28c83c |
   | f03/rpp31.json | eab4f7edc1de9802ef31bbc6f786354e3c7651e8ddd629b7420492aea8bb8e58 |
   | f03/rpp31.py | 38f71ec3cce4a8c4c974cb8dbb27d80bda2a1bd1c35fe3d3afff9be9ade5051e |
   | f03b/v3-check.md | 6e700066d8ad0064df287a7d4dba5112d1adeeebb99862959d83e8c0fadf84db |
   | f03b/v3-check-128.md | e50629129194863a67f1ec1cd29a2cdeae0282747429170493ace90bb3f70006 |
   | f03b/suggest-raw.json | 6836a090e308184cde8af5b5874ac1898e142ee48a9a6c21a5e2e0e036975a5d |
   | f03b/midicmp.json | 42563fd47b1ab8765259532a22358956116b18bdd40a00af24620a8c0feaef9e |

2. Read `f03/checks.json`: expect rows 200, duplicates [], id_sets_equal true, 7 V3, v2 193, 14 study ids with
   study_inside_v2 true, beyond_study_v2 179, overlay4 of 4 ids, mismatches [], missing_files [].
3. Re-run the join into a scratch copy (`python -I cohort.py` after copying f03 elsewhere) and compare cohort.csv and
   checks.json with the originals: a replay adds nothing. Two replays on the same inputs are byte-identical; against the
   F03 records only the checkpoint 03 render columns may differ, because that private folder changed after F03
   (baseline correction, tasks.md T006 and T016).
4. Read `f03/predeclare.md` sections 5-7: 18 fault cases, the checkpoint 03/03.1 ruling, the unknowns.
5. Read `f03b/v3-check.md` ("Strict starting count") and `v3-check-128.md` ("Verdicts under decision 128").
6. Confirm nothing private is tracked: `git ls-files | grep -i -E "cohort|installed200|latest14|goldlatest"` prints
   nothing from this feature.
