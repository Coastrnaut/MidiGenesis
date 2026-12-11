# RP-223 wave 2 record (2026-12-10)

Wave list: [wave-2.txt](wave-2.txt). Spec: `specs/rp-223-consolidation-waves/`. Rules: the same as
[wave 1](wave-1-record.md). Done by a doc-only research agent in the research/paper worktree; not committed (the
research lead commits). No file was deleted, built, run or tested. No wave-1 source and none of its three dropped
files is in this wave.

## What each source became

Each source's full text was appended to its target under one heading "Merged from <source path> (RP-223 wave 2,
2026-12-10)", with one plain sentence saying so. Its headings moved two levels down and its relative links were
rewritten for the target's folder. The source file now holds one pointer line to that heading. Line counts are
`wc -l` before and after.

| Source | Lines before | Lines after | Target | Target lines before | Target lines after |
|---|---:|---:|---|---:|---:|
| docs/lab/mg621-sentence/README.md | 287 | 1 | docs/lab/paper/technical-report.md | 2124 | 2898 (all three sources) |
| docs/lab/paper/baseline.md | 248 | 1 | docs/lab/paper/technical-report.md | | |
| docs/lab/paper/v2/regrade-worksheet.md | 224 | 1 | docs/lab/paper/technical-report.md | | |
| docs/lab/clean.md | 337 | 1 | docs/lab/paper/reviews.md | 568 | 1439 (all five sources) |
| docs/lab/paper/final-audit.md | 296 | 1 | docs/lab/paper/reviews.md | | |
| docs/lab/paper/manuscript-node-audit.md | 98 | 1 | docs/lab/paper/reviews.md | | |
| docs/lab/paper/v2/factcheck-brief.md | 49 | 1 | docs/lab/paper/reviews.md | | |
| docs/lab/paper/v2/redteam-brief.md | 66 | 1 | docs/lab/paper/reviews.md | | |
| docs/lab/paper/handoff.md | 140 | 1 | docs/lab/paper/findings-backlog.md | 803 | 948 |
| docs/lab/paper/v2/README.md | 96 | 1 | docs/lab/paper/README.md | 123 | 224 |

Each source follows the rp-189 merge map (T3, T8, T10, T1). 10 sources, 4 targets.

Verbatim check: every non-heading line without a link in each source (as at HEAD f79fc20c6) appears unchanged in its
target: 0 missing lines in all ten. Numbers, dates, commit ids and hashes are therefore unchanged. Targets lost no
line: 0 removed lines in the diffs of technical-report.md, reviews.md and README.md; findings-backlog.md has one
changed line (below).

File names written as code (for example `decision-rules.md` in the v2 README and the regrade worksheet) are copied as
written. They still name files in `docs/lab/paper/v2/`, as the section's heading says.

## Readers updated (markdown links re-pointed to the merged section)

| Reader | Links changed | Old link | New target |
|---|---:|---|---|
| docs/lab/paper/scope.md | 1 | baseline.md | technical-report.md section |
| docs/lab/paper/findings-backlog.md | 1 | handoff.md | in-page link to its merged section |

Inside the merged text, links between wave-2 sources now point to the merged sections (the handoff's links to
final-audit.md and manuscript-node-audit.md now point to reviews.md sections). The five relative links in clean.md
were rewritten for the paper folder.

## Mentions not updated (each still reaches the content through the pointer line)

- docs/lab/README.md (owner shared, lab-wide index; engineering decides): links to `paper/v2/README.md` and
  `clean.md`.
- docs/lab/paper/experiments.md (has code readers): two links to `baseline.md`.
- docs/lab/process/documentation-modernization.md (parked, protected) and docs/lab/research-review.md (allow-list
  dated record): one and two links to `clean.md`.
- Plain-text mentions that are not links, left as written: baseline.md in adversarial-review.md, novelty-matrix.md,
  v2/equivalence-checklist.md, process/stale-script-refs-rp181.md and manuscript.md (final-audit.md); the v2 README
  folder in agents/readiness/mg-769-readiness.md; redteam-brief.md in v2/decision-rules.md (hash-pinned, never
  edited).
- Data files that name a source as text: docs/lab/paper/ledger.json (evidence paths of RP-001 and others; the pointer
  file keeps each path valid) and docs/lab/eng-support/rp173-data.json (quoted text).
- docs/lab/round6/inventory.md (gated-spec name in the rp-233 allow-list) and every folder kept by the allow-list
  (research-review-audit/, paper/archive/, paper/evidence/literature/, process/cleanup-2026-12/, round7/, round8/),
  never edited. Engineering-owned files under docs/lab/engineering/ and spec folders under specs/, never edited.

## Checks

- Code readers: a fixed-string search of every tracked file (holdout paths excluded) for each source path and file
  name found 0 code readers. Hits were other files with the same name (tests/evidence/runner/runner.cmake names a
  planted `md/clean.md`; tools/repo_check names the engineering round handoff.md files; the ledger tests name the
  engineering baseline.md). The four targets also have 0 code readers. Two candidates were dropped:
  paper/novelty-matrix.md (read by docs/lab/paper/tools/build_sources.py) and paper/validation-report.md (written by
  docs/lab/paper/tools/integrate.py). paper/experiments.md and paper/manuscript.md were not used as targets (code
  readers).
- Hash pins: none of the ten sources is pinned (specs/rp-184-paper-v2-prebuild/status.md pins only
  decision-rules.md).
- Protected files: 0 changed files are in rp-189/registration-paths.txt, carry a protected reason in inventory.tsv,
  or are in the rp-233 allow-list kept set or kept folders. Every changed file is research-owned, class living, with
  0 code readers. 0 files deleted.
- Broken links: an offline check of every relative link (file exists, and the heading exists for links with a
  section) in all 15 changed files: 78 links, 0 broken.
- Still owed by the research lead: the governance/docs ctest run through the build token, then commit and ledger
  evidence.

## Historical citation not updated (from the non-writer review, N2)

- specs/rp-181-stale-script-refs/tasks.md:50 cites docs/lab/paper/baseline.md:22. That line now sits in paper/technical-report.md, in the section "Merged from paper/baseline.md". The spec is a dated record and is left unedited. The cited file still exists as a pointer to the merged section.
