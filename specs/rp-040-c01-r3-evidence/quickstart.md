# Quickstart: validate RP-040 (C01-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C01.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C01-R3'][0];print([(l['work_key'],l.get('directness')) for l in r['links']],'no_direct_search' in r)"`
   → expect Music Atelier `direct` and Yuan `indirect`; or 3 links, 0 direct and `True`.
2. Merged item: `revision` 3, `merged_from` `scout-music`, hash of `../../pdf/ijcai2026-music-atelier.pdf` equals its
   `cache_sha256`; limitations mention idea-level measurement and unstated sampling settings.
3. `python -I -c "import json;L=[json.loads(x) for x in open('lit/search-log-C01.jsonl',encoding='utf-8')];t=[x for x in L if 'RP-040 trail' in x.get('notes','')];print(len(t),sorted({x['source'] for x in t}))"`
   → at least 6 queries, at least 2 sources.
4. Note <= 4 sentences; states X1 as a system property, concedes FP32 local determinism.
5. `git status --short` shows changes only in the three lit files (plus spec directories).
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
