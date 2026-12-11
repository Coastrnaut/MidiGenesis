# RP-223 waves 1 and 2: independent review (2026-12-10)

Reviewer: a doc-only, non-writer research agent that did none of the merge work. Its scripts ran outside the repository
with `python -I` and git only. They compared each commit with its parent:

- wave 1: `781a01667` (parent `b5f1fae94`), 6 sources
- wave 2: `0e72a728d` (parent `b3a560b02`), 10 sources

Pairs are from [wave-1.txt](wave-1.txt) and [wave-2.txt](wave-2.txt). Uncommitted wave-3 work was not looked at.
Nothing was built, run or tested.

**Verdict: PASS.** All six checks pass. There are two minor notes (N1, N2) and no blocker.

## 1. Content kept (16 of 16 sources)

The check took every non-empty line of each source from the parent blob. It looked for each line in the text added to
the target, counting repeated lines and ignoring two allowed changes: the heading level and the targets of markdown
links.

- **Lines lost or changed:** 0 in every source.
- **Lines without links or headings:** a second, exact check found every one of them byte-identical in its target.
  So dates, numbers, hashes and ids are unchanged.
- **Target text:** every target lost 0 of its own lines. Six of the seven targets are append-only: the old file is a
  byte prefix of the new one. In findings-backlog.md the only other change is one reader link to `handoff.md`, which
  now points to the merged section.

Five links in the copied text now lead somewhere new. Each one was checked:

- 4 point from one source to another source in the same wave, and now lead to that source's merged section:
  - README to TRIAL and to test-protocol
  - handoff to final-audit and to manuscript-node-audit
- 1 is the documented fix: the dead link `docs/round4/role-toolsets.md` now goes to
  `docs/lab/engineering/rounds/round4/role-toolsets.md`.

## 2. Pointer lines (16 of 16)

Each source is now exactly one line. That line links to the target named in the wave list, and its anchor matches the
target's "Merged from" heading. Each target also matches the T-number of its source in rp-189 `inventory.tsv` (T1, T3,
T5, T8, T9, T10, T11), and every source row there is research / living / merge, with code_readers 0 and no
protected_reason.

## 3. Links

All relative markdown links in the changed `.md` files were checked at each commit, outside code fences and inline
code. Each link's file (or folder) and its `#anchor` were checked against GitHub-style heading slugs.

| Commit | Links checked | Unresolved |
|---|---:|---:|
| 781a01667 | 123 | 0 |
| 0e72a728d | 80 | 0 |

The links changed in the reader files (engineering-plan.md, production-strategy.md, scope.md, p1/RESULTS.md, and
scope.md again in wave 2) changed only their link targets.

## 4. Code readers

A fixed-string search ran at both commits over `tools/`, `scripts/`, `src/`, `tests/`, `cmake/`, `include/`,
`docs/lab/**/*.py` and the top-level CMake files. It looked for each full path and the path without `docs/lab/`. It
also looked for each file name, except generic ones such as README.md.

- **Sources:** 0 code readers. The only hit was `clean.md` in `tests/evidence/runner/runner.cmake:361-363`. That is
  `${SRC}/md/clean.md`, an unrelated test fixture.
- **Wave-2 targets** (technical-report.md, reviews.md, findings-backlog.md, paper/README.md): 0 code readers.
- **Wave-1 targets:** named by code, but not read. This has no effect, as shown below:
  - `songwriter-guide.md` is named only as the constant `kLabGuide`, a labSource label in
    `src/orchestration/prompt_kit.cpp:303`. The prompt text is compiled in, and `songwriter_guide_check.cpp:161,191`
    compares only that label string. `register_planner.h:29` names it in a comment.
  - `paper/experiments.md` is cited as the text "experiments.md X6". This is in `metric_registry.cpp`, the
    metrics_card.json fixtures, `r6_metric_validity_check.cpp` (a substring check on the citation) and
    `metric_validity_table.cpp` (a planted fixture string). Other mentions are comments in `x1_census.cmake` and the
    `power_recheck.py` docstring. Nothing opens the file: `stats power` reads `docs/lab/round6/experiments-r6.md` by
    default. X6 and every line before the append are unchanged, so a citation that uses line numbers (for example
    rev08-toulmin.json "lines 135-151") still points to the same lines.

## 5. Protected lists

Checked: the 40 files changed across the two commits.

| List | Hits among the 40 changed files |
|---|---|
| rp-233 allow-list.tsv, file and folder rows | 4 |
| rp-189 inventory: rows with protected_reason, keep-protected or retire-after-X06 (this includes the parked rows) | 0 |
| rp-189 registration-paths.txt | 0 |

The 4 allow-list hits are the new wave records under `docs/lab/research-review-audit/`, a dated-record folder. They
were added, and no existing record was edited. The allow-list `name` rows (gated-spec and frozen-name paths) contain
no changed file.

## 6. Spec and ledger citations

Specs (except rp-223's own), `.autonomy/ledger.json` and `docs/lab/paper/ledger.json` cite 9 of the 16 sources, in 1
to 10 files each. These include gated MG-615/616/620/621/623/638 specs, and rp-165/181/184/187. All 16 source paths
still exist at `0e72a728d`, as pointer files, so every citation of a path still resolves.

## Notes

- **N1 (minor, spec):** FR-001 allows at most 3 targets per wave. Wave 2 used 4 targets (technical-report, reviews,
  findings-backlog, paper/README). The T013 tick says "the lead's brief allowed 4", but spec.md was not amended. The
  research lead should give this a disposition (an amendment, or a note in the record).
- **N2 (minor, citation):** `specs/rp-181-stale-script-refs/tasks.md:50` cites `docs/lab/paper/baseline.md:22`. The
  path still resolves, but line 22 is now in the merged baseline section of technical-report.md. The wave-2 record does
  not list this mention. It is a historical count in a spec's tasks file, so it should stay unedited. List it in the
  record as "not updated: line-anchored historical citation".
