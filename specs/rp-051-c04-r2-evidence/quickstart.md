# Quickstart: validate RP-051 (C04-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C04.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C04-R2'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),len(r.get('no_direct_search',{}).get('queries',[])))"`
   → links >= 3; if direct is 0, the third number is >= 6 and the queries span >= 2 sources.
2. Each `revision` 3 item has `merged_from: scout-llm`, `limitations` naming who wrote the plan (and MapCoder's call
   count); recomputed PDF hash equals `cache_sha256`.
3. Note: <= 4 sentences; contains "by analogy" for Whole-Song; names MAST or Tran and Kiela as conceded.
4. If HMAS merged, `revised_text` mentions parallel music tracks as untested; `text` unchanged.
5. `git status --short` shows changes only in the 3 lit files and this spec directory.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
