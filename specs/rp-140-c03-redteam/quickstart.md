# Quickstart / validation: RP-140

Prerequisite: outputs written under docs/lab/paper/evidence/literature. Run from the repository root (Git Bash):

```bash
python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/redteam-C03.json',encoding='utf-8'));print(d['claim'],[r['verdict'] for r in d['reasons']])"
python -I -c "import json;[json.loads(l) for l in open('docs/lab/paper/evidence/literature/search-log-redteam-C03.jsonl',encoding='utf-8')];print('log ok')"
python -I -c "import csv;r=list(csv.DictReader(open('docs/lab/paper/evidence/literature/screening-redteam-C03.csv',encoding='utf-8')));print(len(r))"
```

Expected: claim C03 with four verdicts; the log parses; >= 15 screened rows per logged query (or all hits).
Also check: each evidence `pdf_path` sha256 matches `cache_sha256`; quotes have < 15 words; no file outside the
allowed paths changed (`git status --short` shows only the spec dir and the three red-team lit files).
