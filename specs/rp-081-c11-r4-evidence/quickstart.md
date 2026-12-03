# Quickstart: validate RP-081 (C11-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C11.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C11-R4'][0];print([(l['work_key'],l['directness'],l.get('directness_worker')) for l in r['links']])"`
   → `indirect (direct)`, `direct (None)`, `indirect (direct)`.
2. `grep "C11,C11-R4" claim-evidence-matrix.csv` → the same labels.
3. Recompute sha256 of `../../pdf/acl-2024.findings-acl.664.pdf`, `arxiv-2307.09009.pdf`, `arxiv-2408.02442.pdf` and
   compare with `cache_sha256`.
4. Note: <= 4 sentences; mentions Atil et al. and Cemri et al.; no Tam et al. effect size.
5. `grep -c RP-081 lit/search-log-C11.jsonl` → >= 1; `git status --short` shows only the three lit files changed.

Rules: [contracts/reason-check.md](contracts/reason-check.md).
