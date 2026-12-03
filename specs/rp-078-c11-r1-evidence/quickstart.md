# Quickstart: validate RP-078 (C11-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C11.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C11-R1'][0];print([(l['work_key'],l.get('merged_from'),l.get('directness')) for l in r['links']]);print([c['work_key'] for c in r['contrary']])"`
   → links include `arxiv:2510.11977` and `doi:10.52202/085713-5547` with `merged_from` `scout-llm`, contrary includes
   `arxiv:2504.04715` (or a screening row explains each drop).
2. Each merged item has `revision` 3 and `music_domain` false; recompute
   `python -I -c "import hashlib,sys;print(hashlib.sha256(open(sys.argv[1],'rb').read()).hexdigest())" ../../pdf/arxiv-2510.11977.pdf`
   (and the other two) and compare with `cache_sha256`.
3. Count the note's sentences (<= 4); every work it names is a C11-R1 link or contrary item.
4. `grep -c RP-078 lit/screening-C11.csv lit/search-log-C11.jsonl` → at least 3 and at least 1.
5. `git status --short` shows changes only in the three lit files (and this spec directory).
6. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.

Merge rules: [contracts/merge-record.md](contracts/merge-record.md).
