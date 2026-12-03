# Quickstart: validate RP-041 (C01-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C01.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C01-R4'][0];print([(l['work_key'],l.get('directness'),l.get('merged_from')) for l in r['links']])"`
   → the four existing links plus each verified candidate as `direct`, `scout-music`.
2. For each merged item the recomputed sha256 of its `docs/pdf/<cache_file>` equals `cache_sha256`, and limitations
   name the version read.
3. Note <= 4 sentences; names only C01-R4 links; concedes preservation-by-construction and below-original infills.
4. `grep -c -E "2301.12525|2202.05528" lit/screening-C01.csv lit/search-log-C01.jsonl` → at least 2 each.
5. `git status --short` shows changes only in the three lit files (plus spec directories).
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
