# RP-184 status

## Freeze of the Paper v2 decision rules

- File: `docs/lab/paper/v2/decision-rules.md`, committed in `0422d85c8` on 2026-12-05 (18:32 UTC).
- sha256 of the committed blob (binding, LF as stored): `0167073dc26c1ef423de0ee4e58a86adcf638d8fa4daf4c8d3d44017880babcd`
- sha256 of the working copy at freeze (information): `0167073dc26c1ef423de0ee4e58a86adcf638d8fa4daf4c8d3d44017880babcd`
- At the freeze no R6-090 output existed: on this branch and on origin/main (3b82e7898) there was no
  `release-manifest.json`, `family-table.json`, `claim-table.md` or any `results/E-NN/` directory under
  `docs/lab/engineering/rounds/round6/`. Present and unrelated to experiment outcomes: `results/corpus-census.json`
  (recorded-plan source census) and `evidence-release/citation-integrity.{json,md}` (citation check). The frozen
  claim-table rules (`claim-table-rules.md`, MG-666) existed and are a source of the decision rules.

## Implementation (2026-12-05)

- Deliverables in `docs/lab/paper/v2/`: decision-rules.md (frozen above), deviation-log.md (empty), regrade-worksheet.md
  and .csv (80 reasons: 16 family, 49 listing-only, 15 unmoved by Round 6), sections-5-7-draft.md (17 contrast entries
  with six branches each, 25 other entries with three), placeholders.md (486 tokens, equal to the draft's set),
  redteam-brief.md, factcheck-brief.md, README.md (order of use, tail effort, rulings R-1..R-11).
- Checks (gitignored helpers in out/rp184/): 42/42 frozen entry hashes match the Index; grade rules reproduce 20/20
  round 2 claim grades; reachable by rule: only C04 can rise (B to A); worst case nine claims to C, none to D;
  `check_v2.py` OK (ids, placeholder equality, branch counts, no unexplained decimals, no quote over 15 words,
  decision-rules.md unchanged since the freeze commit).
- Spec Kit: specify, clarify (10 decisions), plan, checklist (requirements 16/16, review 26/26), tasks (15/15; T015 from converge),
  analyze (0 critical, 0 high), implement, converge.
- Analyze notes: FR-001..FR-010 and SC-001..SC-005 each covered by at least one task; one low note (deviation-log.md
  named in Clarifications, not in an FR).
- Converge: one partial finding (FR-008, red-team pass criterion) appended as T015 and implemented; second converge pass clean.
