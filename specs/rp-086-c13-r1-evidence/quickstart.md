# Quickstart: validate RP-086 (C13-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C13.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C13-R1'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[l['work_key'] for l in r['links'] if l.get('merged_from')])"`
   → at least `3 2`; merged keys include `arxiv:2503.16669`, `doi:10.1007/s10994-023-06309-w`,
   `doi:10.1007/s10844-013-0249-4` (or screening rows explaining drops).
2. Every item with `merged_from` has `revision` 3 and `music_domain`; recompute its PDF hash in `../../pdf/` and
   compare with `cache_sha256`.
3. No `work_key` appears in both lists of C13-R1.
4. Count the note's sentences (<= 4); it names the Jazz Transformer or Sequence Tutor concession and only C13-R1 items.
5. `lit/screening-C13.csv` has one new row per candidate with `claim_reason` C13-R1; the search log has lines whose
   `notes` start with `RP-086`.
6. `git status --short` shows changes only in `lit/C13.json`, `lit/search-log-C13.jsonl`, `lit/screening-C13.csv`
   and this spec directory.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes (no product change).
