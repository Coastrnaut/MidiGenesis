# Quickstart: validate C14-R2

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C14.json',encoding='utf-8'))['reasons'][1];print(r['id'],len(r['links']),len(r['contrary']),[x.get('merged_from') for x in r['links']+r['contrary']])"`
   → `C14-R2 5 4` with two `scout-eval` and two `scout-contra` entries (fewer if dropped rows exist).
2. For each merged entry: `revision` 3, `music_domain` false; `sha256sum docs/pdf/<cache_file>` equals `cache_sha256`.
3. `argument_note` has <= 4 sentences and contains "8 of 10" and "0.68".
4. `grep -c RP-091 docs/lab/paper/evidence/literature/search-log-C14.jsonl` >= 1; screening has one row per screened candidate.
