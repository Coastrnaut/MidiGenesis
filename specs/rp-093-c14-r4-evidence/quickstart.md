# Quickstart: validate C14-R4

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C14.json',encoding='utf-8'))['reasons'][3];print(r['id'],len(r['links']),[l.get('merged_from') for l in r['links']],r.get('no_direct_search'))"`
   → `C14-R4 5` or `6` (Emmanuel et al. may be dropped as redundant), and a one-line `no_direct_search`.
2. For each merged link: `revision` 3, `music_domain` false; `sha256sum docs/pdf/<cache_file>` equals `cache_sha256`.
3. Count RP-093 lines in `lit/search-log-C14.jsonl` (>= 6, >= 2 sources, >= 1 contrary query).
4. `argument_note` has <= 4 sentences and states the limits.
