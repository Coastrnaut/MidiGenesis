# Quickstart: validate RP-088 (C13-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C13.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C13-R3'][0];print([l['work_key'] for l in r['links']]);print([c['work_key'] for c in r['contrary']])"`
   → links include `arxiv:2511.17879`, `arxiv:2406.03460`, `arxiv:2401.01879`; contrary includes `arxiv:2503.21878`
   and `doi:10.24963/ijcai.2025/1134` (or screening rows explain drops).
2. Every merged item has `revision` 3, `merged_from`, `music_domain`; recomputed PDF hashes equal `cache_sha256`.
3. No `work_key` appears in both lists.
4. The note has <= 4 sentences, keeps the strong-pressure qualifier and names NotaGen as conceded.
5. `lit/screening-C13.csv` has 5 new C13-R3 rows; search-log lines' `notes` start with `RP-088`.
6. `git status --short` shows changes only in the 3 lit files and this spec directory.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
