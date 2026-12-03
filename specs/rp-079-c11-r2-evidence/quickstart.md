# Quickstart: validate RP-079 (C11-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C11.json',encoding='utf-8'));R={x['id']:x for x in d['reasons']};print([(l['work_key'],l.get('merged_from'),l.get('directness')) for l in R['C11-R2']['links']]);print([c['work_key'] for c in R['C11-R2']['contrary']]);print([c['work_key'] for c in R['C11-R3']['contrary']])"`
   → C11-R2 links include `arxiv:2610.33949` (and ReasonIF if kept); C11-R2 contrary includes
   `doi:10.18653/v1/2024.emnlp-main.637`; C11-R3 contrary includes CoIn; or screening rows explain drops.
2. Recompute sha256 of the four cached PDFs and compare with `cache_sha256`.
3. Note: <= 4 sentences; contains "documented" for budget controls; names no work outside C11-R2's lists.
4. `grep -c RP-079 lit/screening-C11.csv` → 4; `grep -c RP-079 lit/search-log-C11.jsonl` → >= 4.
5. `git status --short` shows changes only in the three lit files (and this spec directory).
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.

Merge rules: [contracts/merge-record.md](contracts/merge-record.md).
