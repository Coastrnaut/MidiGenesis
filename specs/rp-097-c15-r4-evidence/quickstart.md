# Quickstart: validate RP-097 (C15-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C15.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C15-R4'][0];print([(l['work_key'],l.get('directness'),l.get('merged_from')) for l in r['links']])"`
   → three counted links unchanged plus `doi:10.1038/s41598-025-16404-8` (`scout-theory`), and Ragert either merged
   with an own-results locator or absent with a screening row giving the reason.
2. Recompute the hashes of `../../pdf/scirep2025-harmonicity-voices.pdf` (and Ragert's, if merged) and compare with
   `cache_sha256`.
3. The note has <= 4 sentences and still says no cited work shows range bounds reduce collisions in generated music.
4. `grep -c "RP-097" lit/search-log-C15.jsonl` >= 2 and two `C15-R4` screening rows for the candidates.
5. `git status --short` shows changes only in the three permitted lit files (and spec directories).
6. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
