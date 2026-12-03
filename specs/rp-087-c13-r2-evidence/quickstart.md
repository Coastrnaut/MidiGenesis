# Quickstart: validate RP-087 (C13-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C13.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C13-R2'][0];print(len(r['links']),[(l['work_key'],l.get('directness')) for l in r['links']],[x['work_key'] for x in r.get('removed_links',[])])"`
   → at least 3 links; `ismir:2004-000240` is `indirect`; `arxiv:2304.08953` present (or a screening row explains a
   drop); `doi:10.1145/3394171.3413671` only in `removed_links`.
2. The merged item has `revision` 3, `merged_from`, `music_domain`; its recomputed PDF hash equals `cache_sha256`.
3. The note has <= 4 sentences, says McKay and Fujinaga show joint (not per-metric) differences, and concedes the
   encoding gap.
4. `lit/screening-C13.csv` has 2 new C13-R2 rows (Kumar include, Pop Music Transformer exclude); search-log lines'
   `notes` start with `RP-087`.
5. `git status --short` shows changes only in the 3 lit files and this spec directory.
6. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
