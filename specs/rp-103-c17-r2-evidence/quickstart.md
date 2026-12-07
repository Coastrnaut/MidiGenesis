# Quickstart: validate RP-103 (C17-R2)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. JSON parses: `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C17.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C17-R2'][0];print(len(r['links']),len(r.get('dropped_links',[])))"`
   Expected: links 3 + merged (up to 6), dropped_links 1.
2. No link has a title starting "Hooked".
3. Merged items carry `revision` 3, `merged_from`, `music_domain`, `verification`, `review_status` "awaiting re-review".
4. sha256 of each merged item's `docs/pdf/` file equals `cache_sha256`.
5. Argument note: <= 4 sentences; says "fifty recorded works", the vocal exclusion and the selection effect; concedes
   the non-monotonic preference; states Van Balen 2013/2015 are one group.
6. `lit/screening-C17.csv`: 5 rows with `claim_reason` C17-R2 (2 Hooked excludes).
7. `trace.md` lists every changed field; `git status --short` shows only the C17 lit files and the C17 spec dirs.
