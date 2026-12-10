# Implementation Plan: MG-1113 Reader migration and resource moves (F43-B)

**Branch**: `round8/specs-wave5` (design); implementation on Round 8 wave branches after the experiments end | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Move the non-protected machine-read rows of count record 1 out of `docs/`, repointing every reader in the same
commit, in area waves (largest first, each at most 3 h), and queue the human text of code-read prose for MG-1100.

1. Inventory per wave ([data-model.md](data-model.md)): rows of the area from `disposition-list.tsv` (R16, R17a,
   R17b, R18 data), re-checked on the implementation base; readers from `git grep` plus the MG-1018 read trace
   (`reads.tsv`, dynamic-only reads included); rows without a reader get `no-reader` (FR-001a).
2. Waves (research R1):
   - W1a..W1n engineering research register `docs/lab/engineering/research/**` (about 1,134 rows) -> `tools/repo_check/data/research/`
     for the `research_register`, `research_review`, `song_craft_register`, `quality_gate`, `provider_privacy`,
     `evaluation_protocol`, `onboarding_research`, `human_factors_notes`, `active_scope` checks; product readers
     (`src/analysis/metric_registry.cpp`, `src/generators/genre_profiles.cpp`) only if they open files at run time
     (otherwise their comments are updated as links); split by sub-folder so each sub-wave is at most 3 h.
   - W2 engineering rounds data (about 138 rows) -> the reading check's `tests/fixtures/` or `tools/<tool>/data/`.
   - W3 lab reference and catalogs (`docs/lab/reference/**`, catalogs) -> reader-side resources; prose -> manual queue.
   - W4 songs, cycles and tool data (`docs/lab/songs*/midi`, `docs/lab/cycles/**`, `docs/lab/eng-support/tools/**`) -> `tests/fixtures/<area>/`.
   - W5 public `docs/cli`, `docs/mgl`, `docs/mcp`: machine-read parts -> `tests/resources/public/`; full pages -> manual queue (MG-1100 reference volume).
3. Each wave: one commit of `git mv` + reader repoints + move table; then `governance.r8_moved_paths_unread`,
   targeted tests, recount entry; batch gate per wave (lead).
4. New check `moved-paths-unread` in `tools/repo_check/checks/moved_paths_unread.cpp`: reads every
   `specs/1113-*/waves/*.tsv`; for each row: old path absent, new path present, sha256 equal to `git show <base>:<old>`,
   no hit of the old path in src, include, tools, tests, cmake, scripts, .github (comments that are links are listed
   as `link`, not failures), no dynamic read in the read trace.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake 3.25 | **Primary Dependencies**: mg_repo_check, the MG-1018 read
trace, MG-1053 `docs-count` | **Storage**: tracked files | **Testing**: new `governance.r8_moved_paths_unread`,
`governance.r8_docs_count_selftest`, the touched area suites, the batch gate goldens | **Target Platform**: Windows
x64 record; Linux, macOS CI | **Constraints**: product outputs byte-identical; no content edit in a move; protected
rows untouched; no `out/`, holdout, frozen bin-root | **Scale/Scope**: about 1,520 rows over 5+ waves, each at most 3 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++ check, portable CMake) | PASS |
| II Deterministic core (product run-time data paths change only with byte-identical outputs) | PASS |
| V Test-first evidence (check before first move; move tables) | PASS |
| VI Honest counting (recount per wave; `no-reader` rows not hidden) | PASS |
| VII Provenance (git mv; records unchanged, resolvable from git objects) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/moved_paths_unread.cpp (new), tests/governance/CMakeLists.txt
tools/repo_check/data/research/** (W1), tests/fixtures/** and tools/*/data/** (W2-W4), tests/resources/public/** (W5)
readers in tools/repo_check/checks/*, tests/**, src/analysis, src/generators (only real run-time reads)
specs/1113-mg-1113-reader-migration-resource-moves/waves/<wave>.tsv, manual-queue.tsv (evidence)
```

## Complexity Tracking

Many waves by design (cycle-time rule 7); each is independent and gated alone.
