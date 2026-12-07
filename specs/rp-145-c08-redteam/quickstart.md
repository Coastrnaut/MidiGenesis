# Quickstart validation: RP-145

From repo root (Git Bash):

1. `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/redteam-C08.json',encoding='utf-8'))"` exits 0.
2. Validation script in the scratch dir (`validate.py`) checks: >=8 logged queries per reason, screened>=15 per call, CSV header and stances, base-rate counts match CSV, quotes <15 words, sha256 of each pdf_path matches.
3. `git status --short` shows changes only in the allowed paths (plus other agents' files).
