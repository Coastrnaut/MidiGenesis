# Quickstart: validate RP-080 (C11-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `ls lit/candidates/*/ | grep -c "C11-R3"` → 0.
2. `python -I -c "import json;d=json.load(open('lit/C11.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C11-R3'][0];print([(l['work_key'],l['directness']) for l in r['links']]);print([c['work_key'] for c in r['contrary']]);print(r['argument_note'])"`
   → labels direct, direct, indirect; contrary includes CoIn if RP-079 merged it; note has no latency claim attributed
   to a counted link and <= 4 sentences.
3. Recompute sha256 of `../../pdf/arxiv-2305.05176.pdf`, `arxiv-2407.01502.pdf`, `arxiv-2404.14618.pdf` and compare.
4. `grep -c RP-080 lit/search-log-C11.jsonl` → >= 1.
5. `git status --short` shows changes only in the three lit files (and this spec directory).

Rules: [contracts/reason-check.md](contracts/reason-check.md).
