# Quickstart: validate RP-096 (C15-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C15.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C15-R3'][0];print(r['revised_text']);print([(l['work_key'],l.get('directness'),l.get('merged_from')) for l in r['links']])"`
   → `revised_text` names the studied generator family (no "tend to lack") and `wording_log` has the RP-096 entry; three counted direct links unchanged plus `doi:10.30535/mto.22.1.3` and
   `doi:10.5281/zenodo.1415623` (indirect, `scout-theory`), or screening rows explaining drops.
2. Recompute the hashes of `../../pdf/richards2016-mto-film-themes.pdf` and `../../pdf/vanbalen2013-ismir-chorus.pdf`
   and compare with the merged `cache_sha256` values.
3. The note has <= 4 sentences, says "one unconstrained generator" (not generators in general) and keeps the
   structure-token concession; merged items named only "(pending re-review)".
4. `grep -c "RP-096" lit/search-log-C15.jsonl` >= 2 and two `C15-R3` screening rows for the candidates.
5. `git status --short` shows changes only in the three permitted lit files (and spec directories).
6. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
