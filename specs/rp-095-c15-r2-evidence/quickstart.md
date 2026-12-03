# Quickstart: validate RP-095 (C15-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C15.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C15-R2'][0];print([(l['work_key'],l.get('directness'),l.get('merged_from'),l.get('music_domain')) for l in r['links']])"`
   → three counted direct links unchanged plus `doi:10.30535/mto.22.1.3` (indirect, `scout-theory`, true), or a
   screening row explaining its drop.
2. Recompute the hash of `../../pdf/richards2016-mto-film-themes.pdf` and compare with the merged `cache_sha256`.
3. The note has <= 4 sentences, keeps "recurrence, not development" and the false-positive concession, and names
   Richards (if at all) only as "(pending re-review)".
4. `grep -c "RP-095" lit/search-log-C15.jsonl` >= 1 and a `C15-R2` screening row for `doi:10.30535/mto.22.1.3`.
5. `git status --short` shows changes only in the three permitted lit files (and spec directories).
6. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
