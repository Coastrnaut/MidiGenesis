# Quickstart: validate RP-050 (C04-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C04.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C04-R1'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[c['work_key'] for c in r['contrary']])"`
   → at least `4 1`; contrary includes `arxiv:2512.08296`, `arxiv:2505.18286`, `doi:10.18653/v1/2024.findings-emnlp.888`
   (or screening rows explaining drops).
2. Every item with `revision` 3 has `merged_from`; recompute its PDF hash in `../../pdf/` and compare with `cache_sha256`.
3. No `work_key` appears in both lists of C04-R1.
4. Count the note's sentences (<= 4); it contains "without extra agents or calls" and names only C04-R1 items.
5. `grep -c "C04-R1" lit/screening-C04.csv` rises by 7 rows (one per distinct work) and the search log has the
   verification calls.
6. `git status --short` shows changes only in `lit/C04.json`, `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`
   and this spec directory.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes (no product change).
