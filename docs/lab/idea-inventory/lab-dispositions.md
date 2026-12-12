# docs/lab dispositions: one decision per research-owned file

Research, 2026-12-12 (EST). Items RP-189, RP-223, RP-295, RP-484, RP-302, RP-290, RP-323, RP-757; spec
`specs/rp-189-lab-inventory/`. The table is [lab-dispositions.tsv](lab-dispositions.tsv). It was read from origin/main
at `6ffe60140` and research/paper at `130dbf97c`. Nothing was moved, merged or deleted on research/paper. Holdout
paths were filtered out of every listing, and `docs/lab/engineering/` is engineering's.

## How to read the table

- One row per research-owned path (2,939 rows: 1,597 on main, 1,342 only on research/paper).
- `readers` = code readers (src, tests, tools, cmake, scripts, .github, CMake files) + doc readers (other tracked
  files naming the full path, or linking it by a relative Markdown link). Bare file names are not counted, so the
  counts are a floor.
- A file whose own folder is named by code counts as "read through its folder" and is kept (RP-484). Code naming
  only `docs/lab` or `docs/lab/paper` does not count.
- `disposition` is the end state after X06. `main_action` is what main does now: `delete-from-main` (the bytes stay
  on research/paper and in git history), `trim` (merge into the target, then leave main), or `keep`.
- When a `delete-from-main` or `trim` row has readers that research may not edit (engineering docs, gated specs, a
  live ledger field), its reason says "readers outside research to fix first" (187 rows). Those rows wait for an
  engineering batch.

## Counts

| Disposition | Rows |
|---|---|
| keep-research-only | 1,334 |
| archive-after-X06 | 817 |
| keep-main | 713 |
| merge-into | 63 |
| ask-owner | 12 |

| Main action | Rows | MB on main |
|---|---|---|
| none (not on main) | 1,342 | 0 |
| keep | 888 | 35.65 |
| delete-from-main | 646 | 15.30 |
| trim | 63 | 1.62 |

Main holds 52.57 MB of research-owned docs/lab. The planned actions take 16.92 MB (32%) off main. Most of the 35.65
MB that stays is protected: `paper/evidence` (357 files, 16.22 MB), the paper data read by code (sources,
bibliography, registers, ledger: 7.89 MB), and the registered experiment folder `round6/` (2.52 MB plus its tools).

## MB per area (main)

| Area | delete-from-main (files / MB) | trim (files / MB) | keep (files / MB) |
|---|---|---|---|
| research-review-audit/agents-1210b | 275 / 5.72 | 0 | 59 / 0.87 |
| paper/archive | 101 / 3.70 | 0 | 2 / 0.18 |
| research-review-audit (top level) | 152 / 3.48 | 9 / 0.18 | 40 / 1.17 |
| eng-support (with theory-definitions) | 18 / 1.13 | 0 | 1 / 0.10 |
| process/cleanup-2026-12 | 2 / 0.07 | 2 / 0.62 | 0 |
| paper (top level) | 5 / 0.00 | 8 / 0.64 | 24 / 7.89 |
| other research-review-audit subfolders | 63 / 1.06 | 0 | 40 / 0.24 |
| design/orchestration, paper/argument-nodes, agents | 0 | 43 / 0.18 | 1 / 0.00 |
| `round7/` | 6 / 0.04 | 0 | 4 / 0.04 |

## Batches for main

1. **Batch 1, research-review-audit top level** (prepared, local branch `research/clean-research-b1` from
   `6ffe60140`): 94 files, 1.21 MB, deleted. 137 mentions were re-pointed to `research/paper:<path>` in 24 research
   docs. The other 58 eligible top-level files stayed on main: 32 have readers research may not edit (engineering
   backlog and plans, gated specs, live ledger fields), 16 are named by literature evidence files or the manuscript,
   and 10 are named by record files (rules, protocols, readiness, disclosure). The 49 top-level files kept by rule
   (code readers, records, the closeout checklist) were never candidates.
2. **Batch 2, research-review-audit/agents-1210b** (two batches of about 140): 275 files, 5.72 MB; 35 are read by
   code and stay.
3. **Batch 3, paper/archive**: 101 files, 3.70 MB.
4. **Batch 4, `eng-support/`, `round7/`, `steer13/`, `steer14/`, lanes and the rp-NNN folders**: about 100 files, 2.3 MB.
5. **Merge waves (trim)** after these batches. RP-223 runs them, one target per wave.

## Merge groups (63 files into 14 targets)

| Target | Files merged in |
|---|---|
| docs/lab/paper/argument-map.md | 20 argument-node pages, counterarguments.md |
| docs/lab/design/orchestration.md (new) | 19 role design pages from design/orchestration/ |
| docs/lab/agents/README.md | 4 session resume prompts |
| docs/lab/idea-inventory/lab-dispositions.md | lab-consolidation-map, consolidation-map-addendum, doc-count-40, doc-cut-decision-packet |
| docs/lab/idea-inventory/lab-dispositions.tsv | process/cleanup-2026-12/lab-inventory.csv, docs-inventory.md (RP-484) |
| docs/lab/paper/protocol.md | scope, search-design, seed-literature (researchquestions is already a one-line pointer) |
| docs/lab/paper/reviews.md | adversarial-review, redteam-register.md |
| docs/lab/songwriter-guide.md | songwriter-guide-review, songwriter-guide-edits |
| docs/lab/production-strategy.md | pipeline-map (ai-songwriting-agenda and mcp-trial are read by code and stay) |
| paper README, SOURCES.md, experiments.md, candidate-studies.md, technical-report.md | the readme, sources and experiments drafts, novelty-matrix, validation-report |

Lab guides that duplicate a public guide (`reference/guides/` with a twin in `docs/guides/`) are listed as
`merge-into:docs/guides/<name>` only when no code reads them. Today all 27 pages in `reference/guides/` are read by
code (the guide checks), directly or through their folder, so all are `keep` until engineering decides (RP-290,
RP-295).

## Living documents after the merges (22, research's share; goal fewer than 40)

docs/lab: README, songwriter-guide, engine-cookbook, production-strategy, literature-llm-composition,
research-review, macos (Mac channel), agents/README, history-words/README, process/speckit, design/orchestration
(new). Paper: README, manuscript, technical-report, experiments, reviews, findings-backlog, candidate-studies,
argument-map, protocol, SOURCES (generated view). Plus research-review-audit/x06-research-closeout-checklist until
X06.

Other files on main are not living documents: evidence, run and decision records, registered or frozen files, data
read by code, and generated views. They stay as they are and are counted apart, as the honest-count rule asks.

## Retired one-off studies (RP-302 index)

These finished studies leave main and stay on research/paper (`git show research/paper:<path>`):
docs/lab/eng-support/ claims-code-delta, cli-scriptability, gate-time-profile, golden-churn, opportunities (a-d and
the index), process-friction, python-check-profile, r5-traceability, source-register-validator-spec, rp167-data.json,
rp173-data.json, theory-definitions/ (README, definitions, fixture-cases). eng-support/bug-audit and eng-support/tools
are read by code and stay.

## This list wins: 22, not 19 or 17

Three lists of research's living documents exist. This one, of 2026-12-12, is the newest and replaces the others.

| List | Count | What it counts |
|---|---|---|
| doc-count-40.md (2026-12-09) | 17 | 11 topic files, 5 registered records, 1 new study protocol |
| rp-189/merge-map.md (2026-12-10) | 19 | 11 topic files (one, `deviations.md`, is also a record) and 8 records |
| this file (2026-12-12) | 22 | living documents only; records counted apart |

How 19 becomes 22:

- **Nine are in both:** the paper README, manuscript, technical report, experiments, SOURCES, reviews, candidate studies, findings
  backlog, and the songwriter guide.
- **Ten leave the count, not the repository:** `deviations.md` and the eight records are records, and `assertionoutline.md` is
  generated. All ten are `keep-main` in the table.
- **Seven the 19-list wanted to merge or retire stay for now:** engine cookbook, production strategy, literature review, research
  review, argument map, protocol and the X06 checklist.
- **Six were not research's to count in the 19-list, or are new:** the lab README, the Mac channel, the agents README, the
  Spec Kit note, orchestration (new) and the history-words README (new).

**Against the goal of fewer than 40.** With the planning figures of doc-count-40.md (9 engineering volumes, 6 root documents) the
living documents come to 22 + 9 + 6 = 37. If the nine records and the generated outline were counted too, the sum would be 47. So the
goal is met only because records and generated files are counted apart, and that must be said wherever the count is quoted. The
X06 checklist leaves after X06 (21 and 36).

**Pinned files in batch 3.** `rp-189/inventory.tsv` classes the 20 files `paper/archive/reread-audit/reread-C01..C20.json` as hash-pinned:
they retire only after X06 and an explicit amendment. The table here says `delete-from-main`. Batch 3 must leave them out until
that is settled.

**Rows added later.** 93 rows were added on 2026-12-12 for files tracked since the table was built. Their readers were not counted. The
counts and sizes above do not include them.

## Owner questions

1. Deleting from main before X06: the owner's rule was "no deletion before X06". The PM's reading (2026-12-12) is
   that a file deleted from main is not deleted, because its bytes stay on research/paper and in history. Does the
   owner confirm, before batch 1 merges?
2. `docs/lab/reference/` (12 pages with no code reader, moved from the public docs under RP-186): should they go to
   `docs/` or wait for the parked manual?
3. RP-757: replace the empty `neto2026.pdf` in MG-doc, or drop it (decide.md card 11).
4. RP-323: does the "bytes kept at a named commit" rule cover the five pinned protocols (decide.md card 12, option A
   recommended)?
