# Quickstart / validation: RP-139

Run from C:/GIT/MidiGenesis with `SPECIFY_FEATURE_DIRECTORY=specs/rp-139-c02-redteam SPECIFY_FEATURE_NO_PERSIST=1`.

1. `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/redteam-C02.json',encoding='utf-8'))"` -> exits 0.
2. Validator script (scratch `redteam-c02/validate.py`) checks: schema keys; >=8 queries per reason in log; >=15 screened rows per query (or all hits); base_rate equals CSV counts; each evidence sha256 equals the file hash; quotes < 15 words; verdict values allowed. Expected: `OK`.
3. `git status --short` shows changes only in specs/rp-139-c02-redteam/ and the three lit red-team files (docs/pdf is ignored).
4. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is optional (no governed files changed).

## Run record (2026-12-03)
- Validator: `OK 50 log lines; 481 screening rows; 15 evidence items` (37 OpenAlex queries x 15 screened, 13 identity lookups via Crossref/DataCite).
- Checklist gate at implement: requirements.md 16/16; redteam-rigor.md 0/20 (reviewer-owned, left for the lead); proceeded per brief.
- Files: docs/lab/paper/evidence/literature/redteam-C02.json, search-log-redteam-C02.jsonl, screening-redteam-C02.csv; new PDFs in docs/pdf (gitignored).
