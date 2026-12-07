# Quickstart / validation: RP-152

Run from C:/GIT/MidiGenesis with `SPECIFY_FEATURE_DIRECTORY=specs/rp-152-c15-redteam SPECIFY_FEATURE_NO_PERSIST=1`.

1. `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/redteam-C15.json',encoding='utf-8'))"` -> exits 0.
2. Validator script (scratch `redteam-c15/validate.py`) checks: schema keys; >=8 queries per reason in log; >=15 screened rows per query (or all hits); base_rate equals CSV counts; each evidence sha256 equals the file hash; quotes < 15 words; verdict values allowed. Expected: `OK`.
3. `git status --short` shows changes only in specs/rp-152-c15-redteam/ and the three lit red-team files (docs/pdf is ignored); lit/C15.json is untouched by this feature.

## Run record 2026-12-03

- Search: OpenAlex refused all calls (HTTP 429 daily_budget, no funds added); 37 preregistered queries on Crossref
  (Europe PMC for four R4 queries) plus DataCite; 17 supplementary queries (still-blind amendment) on Crossref;
  117 log lines including identity lookups and the refusal line.
- Screening: 953 rows, 11 included; preregistered base rate (screened/opposes/supports/mixed) R1 154/0/13/5,
  R2 166/3/6/15, R3 190/0/18/3, R4 243/0/7/16.
- Validator (scratch `redteam-c15/validate.py`): VALID; LF; base_rate pre+supplementary equals CSV counts; 11
  evidence sha256 match docs/pdf copies. Evidence records were assembled in scratch `redteam-c15/build.py`
  (in place of the planned evidence.json/audit.json scratch files).
- Verdicts: R1 stands, R2 narrow, R3 concede, R4 narrow; claim narrow.
- Scope: only specs/rp-152-c15-redteam/ and the three red-team lit files written; lit/C15.json untouched; no git writes.
