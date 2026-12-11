# Implementation Plan: MG-1114 Test and tool README fold (F43-C)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after the experiments end (fold) and after X06 (removal) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Source list: apply the prose/test-input rule (spec Clarifications) to every `README*`/`SOURCE*`/`NOTES*` under
   `tests/`, `scripts/`, `examples/` on the implementation base; write `fold-table.tsv` ([data-model.md](data-model.md)).
2. Readers: search tests, tools, cmake, scripts, .github for each prose path. At design time the README reads found
   are of `docs/cli/README.md` (MG-1113's scope) and planted READMEs written by tests (test input), so no prose
   reader is expected; any found is switched to a resource file.
3. Fold: write one section per source into the manual testing volume (MG-1100; Wave 0 page if MG-1100 has not
   landed): heading `<path> @ <commit>`, body copied, heading levels shifted, relative links rewritten to
   repository-root paths (each rewrite recorded in the fold table).
4. Checks: CTest `governance.r8_readme_fold` (new, `tools/repo_check/checks/readme_fold.cpp`): reads the tracked
   tree outside `manual/` and `specs/1114-*/fold-table.tsv`; fails on a prose source without a fold row, on any
   reader, and (once `removed=yes` is set in the table header) on any prose source still present. Provenance of
   section bodies: the docs CI read-only adapter (Sphinx environment, steer 11.10) compares each section with
   `git show <commit>:<path>`.
5. Removal (after X06, owner wave approval recorded in the table header): `git rm` all prose sources in one commit;
   recount.

## Technical Context

**Language/Version**: C++20 (mg_repo_check); docs adapter in the locked docs environment | **Primary
Dependencies**: mg_repo_check, MG-1053 `docs-count`, MG-1100 manual | **Testing**: `governance.r8_readme_fold`,
`governance.r8_docs_count_selftest`, docs CI provenance adapter, touched suites | **Target Platform**: Windows x64
record; Linux, macOS CI | **Constraints**: no CTest or build step reads `manual/`; sources unchanged until X06; no
`out/` or holdout | **Scale/Scope**: about 48 files, about 3 h for the fold, under 1 h for removal

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++ check) | PASS |
| V Evidence (fold table, provenance adapter) | PASS |
| VI Honest counting (test-input READMEs listed, not hidden) | PASS |
| VII Provenance and licence (SOURCE facts verbatim; licence notices checked) | PASS |
| CLAUDE.md docs rule (no product build or test reads `manual/`) | PASS by the split check |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/readme_fold.cpp (new), tests/governance/CMakeLists.txt
manual testing volume (MG-1100 path, or the Wave 0 page)
docs CI adapter (read-only, docs environment)
specs/1114-mg-1114-test-tool-readme-fold/fold-table.tsv (evidence)
tests/**/README*, SOURCE*, NOTES*; scripts/README.md; scripts/experiments/README.md; examples/README.md (removed after X06)
```

## Complexity Tracking

None.
