# Quickstart: validate RP-105 (C17-R4)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. JSON parses: `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C17.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C17-R4'][0];print(len(r['links']),len(r['contrary']))"`
   Expected: links 4 if MusIAC merged (3 otherwise), contrary 3.
2. The MusIAC item carries `revision` 3, `merged_from` "scout-music", `music_domain` true, `verification`,
   `review_status` "awaiting re-review", `directness` "indirect".
3. sha256 of `docs/pdf/arxiv-2202.05528.pdf` equals its `cache_sha256`.
4. Argument note: <= 4 sentences; contains 0.88, 0.62, 0.85 and "16 bars"; names the Herremans group dependence.
5. Reason `note` ends with a "Revision 3" sentence.
6. `lit/screening-C17.csv`: 1 row with `claim_reason` C17-R4 from this feature.
7. `trace.md` complete; `git status --short` shows only the C17 lit files and the C17 spec dirs.
