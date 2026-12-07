# Paper folder moves, 2026-12-07: path map

Owner decision, relayed by the PM on 2026-12-07: "move the folder and edit the sealed records". The owner then decided two points in the research session on 2026-12-07:
- `paper/v2/decision-rules.md` is left unedited ("Leave unedited");
- the six early notes at the top of `docs/lab` stay where they are ("Keep them in place").

| Old path | New path | Files |
|---|---|---|
| `docs/lab/paper/lit/` | `docs/lab/paper/evidence/literature/` | 356 |
| `docs/lab/paper/peer-review/` | `docs/lab/paper/archive/review-wave1/` | 26 |
| `docs/lab/paper/review2/` | `docs/lab/paper/archive/review-wave2/` | 32 |
| `docs/lab/paper/audit/` | `docs/lab/paper/archive/reread-audit/` | 45 |

File names inside each folder are unchanged. The counts include each folder's README. Git keeps the history of every file (`git log --follow`).

## How references were changed

- Every tracked reference to the old paths was changed to the new path. This includes research-owned gated specs (`specs/rp-*`), the research ledger, the paper tools, the Round 6 plan generator and its outputs, and the pinned manuscript text. Each edit changes a path only.
- In the same merge, engineering changed its own files: `tools/repo_check/checks/style_band_sources.cpp`, `scripts/experiments/citations.py` and its test, the MG-663 citation-integrity evidence, `docs/lab/engineering` documents, `.autonomy/ledger.json`, and the MG specs that name these folders. The MG spec edits were recorded with `mg_ledger wording` notes.

## Left unedited on purpose, still naming an old path

| File | Old path named | Why |
|---|---|---|
| `docs/lab/paper/v2/decision-rules.md` line 12 | `docs/lab/paper/peer-review/claim-strength.md` | registered grading rules; sha256 pinned in the research ledger and in `specs/rp-184-*` and `specs/rp-187-*`; the owner chose to leave it unedited. Read it as `docs/lab/paper/archive/review-wave1/claim-strength.md` |
| `docs/lab/clean.md` sections 12 and 12.1 | the old folder names | a dated record of the cleanup as it was done |
| `docs/lab/process/cleanup-2026-12/lab-inventory.csv` | regenerated after the move | inventory |

## What did not change

- Inside the moved folders, 59 files changed, and only in their path text:
  - 35 in `evidence/literature`;
  - 22 in `archive/reread-audit`;
  - the relative links of the four folder READMEs (two of them, the review-wave READMEs, are counted in neither number above).

  Each record that named its own old absolute path now names the new one. Short relative forms inside records (for example `lit/C01.json` in a search-log query) are record text and stay as written. Read `lit/` there as `evidence/literature/`.
- One changed record is pinned by the MG-663 citation-integrity evidence: `review-round14-C05.json`. Engineering regenerates that evidence in the same merge. Its other 132 pinned records change path only.
- No registered hash changed: `scripts/experiments/frozen.json` and the steering-3B set, the deviation-log sha rows, `tests/fixtures/r6/manifest.json`, `sealed.sha256`.
- The frozen Round 6 entries in `docs/lab/round6/experiments-r6.md` never named these folders.
- `tools/integrate.py` and `tools/build_sources.py` give the same output before and after the move, apart from paths. The 13 regenerated views differ from the pre-move ones in 4 lines, and every one of those is the old-to-new path mapping (`docs/lab/clean.md` section 12.2).
