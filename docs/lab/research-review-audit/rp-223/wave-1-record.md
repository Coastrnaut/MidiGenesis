# RP-223 wave 1 record (2026-12-10)

Wave list: [wave-1.txt](wave-1.txt). Spec: `specs/rp-223-consolidation-waves/`. Done by a doc-only research agent in
the research/paper worktree; not committed (the research lead commits). No file was deleted, built, run or tested.

## What each source became

Each source's full text was appended to its target under one heading "Merged from <source path> (RP-223 wave 1,
2026-12-10)". Its headings moved two levels down and its relative links were rewritten for the target's folder.
The source file now holds one pointer line to that heading. Line counts are `wc -l` before and after.

| Source | Lines before | Lines after | Target | Target lines before | Target lines after |
|---|---:|---:|---|---:|---:|
| docs/lab/prompt-kit/README.md | 47 | 1 | docs/lab/songwriter-guide.md | 126 | 284 (all three sources) |
| docs/lab/prompt-kit/test-protocol.md | 44 | 1 | docs/lab/songwriter-guide.md | | |
| docs/lab/songs/TRIAL.md | 52 | 1 | docs/lab/songwriter-guide.md | | |
| docs/lab/paper/researchquestions.md | 146 | 1 | docs/lab/paper/candidate-studies.md | 967 | 1118 |
| docs/lab/p1/PLAN.md | 39 | 1 | docs/lab/paper/experiments.md | 839 | 1022 (both sources) |
| docs/lab/paper/v2/reproduction-C.md | 134 | 1 | docs/lab/paper/experiments.md | | |

Verbatim check: every non-heading line without a link in each source (as at HEAD b5f1fae94) appears unchanged in its
target: 0 missing lines in all six. Numbers, dates, commit ids and hashes are therefore unchanged. Targets lost no
line (0 removed lines in their diffs); experiments.md section X6 and every other existing section are untouched.

Link fix while copying: the prompt-kit README linked `../../round4/role-toolsets.md`, a path that no longer exists;
the copy links the file where it now lives, `engineering/rounds/round4/role-toolsets.md`.

## Readers updated (markdown links re-pointed to the merged section)

| Reader | Links changed | Old link | New target |
|---|---:|---|---|
| docs/lab/engineering-plan.md | 3 | songs/TRIAL.md, prompt-kit/README.md, prompt-kit/test-protocol.md | songwriter-guide.md sections |
| docs/lab/production-strategy.md | 2 | songs/TRIAL.md, prompt-kit/README.md | songwriter-guide.md sections |
| docs/lab/paper/scope.md | 1 | researchquestions.md | candidate-studies.md section |
| docs/lab/p1/RESULTS.md | 1 | PLAN.md | paper/experiments.md section |

Inside the merged text, links between wave-1 sources now point to the merged sections (README to TRIAL and to the
test protocol).

## Mentions not updated (each still reaches the content through the pointer line)

- Plain-text mentions that are not links (left as written): songs/TRIAL.md in ep-pilot/REPORT.md, paper/baseline.md
  and prompt-kit/01, 02, 04 and 05; researchquestions.md in paper/manuscript.md (in code quotes); reproduction-C.md in
  paper/reviews.md and paper/technical-report.md (dated review text tied to commit 32c168faf).
- Dated records in the allow-list kept folders, never edited: docs/lab/research-review-audit/ (many files, including
  rp-189/inventory.tsv and merge-map.md), docs/lab/process/cleanup-2026-12/lab-inventory.csv,
  docs/lab/paper/archive/review-wave2/fact-audit-C.json.
- docs/lab/round6/inventory.md (gated-spec name in the rp-233 allow-list), never edited.
- Engineering-owned files under docs/lab/engineering/ and spec folders under specs/ (other features), never edited.
- Code comments that cite the folders (src/orchestration/prompt_kit.cpp, tests/cmake/x1_census.cmake): they name
  prompt files and .mgl folders, not the six sources.

## Checks

- Code readers: a fixed-string search of every tracked file (holdout paths excluded) found 0 code readers for the six
  sources. Three first-draft sources were dropped for readers the inventory missed: docs/lab/songs2/NOTES.md (named
  in include/midigenesis/arrange/register_planner.h), docs/lab/round6/power-recheck.md (reproduced by
  docs/lab/round6/tools/power_recheck.py) and docs/lab/paper/v2/reproduction-plan.md (named by the hash-pinned
  reproduction-rules.md and the registration file deviations.md; live reproduction lane).
- Protected files: 0 changed files are in rp-189/registration-paths.txt, carry a protected reason in inventory.tsv,
  or are in the rp-233 allow-list kept set or kept folders. 0 PARKED sources. 0 files deleted.
- Broken links: an offline check of every relative link (file exists, and the heading exists for links with a
  section) in all changed files: 0 broken.
- Still owed by the research lead: the governance/docs ctest run through the build token, then commit and ledger
  evidence.
