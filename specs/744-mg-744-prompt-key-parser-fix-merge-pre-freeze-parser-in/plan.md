# Implementation Plan: Prompt key-parser fix merge (pre-freeze parser input)

**Branch**: group branch `feat/mg-669-originality-screen` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

## Summary

The MG-064 key fix (4effd7d0) and the tempo fix (red phase e0ccb5c0, implementation 68d69280) were both merged into
main by 1fe09d72 on 2026-12-03, before this feature started. The feature therefore makes no product change: it
confirms the ancestry, writes the freeze input record docs/lab/engineering/rounds/round6/parser-inputs.json from
`git rev-parse` output, and runs the four named tests plus the prompt and benchmark suites.

## Technical Context

**Language/Version**: none new (JSON record, git checks); C++20 code of the merged fix is unchanged.
**Primary Dependencies**: git (local), the built `midigenesis` and `mg_core_tests`.
**Storage**: one committed JSON file. **Testing**: `core.prompt_key`, `cli.prompt_key_bare`, `cli.prompt_key_default`,
`cli.prompt_key_flat` (existing, from the branch); regression prefixes `core.prompt_`, `cli.prompt_`, `benchmark.`.
**Target Platform**: Windows x64. **Project Type**: record + verification.
**Constraints**: offline; no change to src/, include/ or CMake (no build input change); mg_core stays Qt-free.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | no build change. PASS |
| II Offline core | no network; parser unchanged. PASS |
| V Test-first, evidence | named tests exist from the branch (written red-first there); evidence log under `.autonomy/evidence/MG-744/`. PASS |
| VI Honest claims | the record states the facts found, including the divergence from the prompt premise. PASS |
| VII Provenance | commits named by full sha. PASS |

## Project Structure

```text
specs/744-.../ spec.md plan.md research.md data-model.md quickstart.md contracts/parser-inputs.md tasks.md checklists/
docs/lab/engineering/rounds/round6/parser-inputs.json   new record (R6-230 copies it)
```

## Traceability

| Spec item | Check | Evidence |
|---|---|---|
| US1 AC1, FR-001 | `git merge-base --is-ancestor 4effd7d0 HEAD` | prompt-key-merge.log |
| US1 AC2-4, FR-002, SC-001 | the four named tests | prompt-key-merge.log |
| US1 AC5, SC-003 | `benchmark.` and `core.prompt_`/`cli.prompt_` suites; `git diff` of src/evolution/comparative_benchmark.cpp empty against main | prompt-key-merge.log |
| US2, FR-003/004, SC-002 | ancestry checks of every commit in the record | prompt-key-merge.log |

## Assumptions

- A1 No new merge commit: 4effd7d0 is already an ancestor (a merge would be a no-op). Reversible.
- A2 Tempo decision `merged` (1fe09d72) replaces the prompt's `excluded`: the implementation is on main (documented
  divergence, reversible lead decision; R6-230 accepts either value).
- A3 No CTest is added for the record: the acceptance regex names only the four key tests, and an ancestry check in
  CTest would fail on shallow CI clones; the freeze (R6-230) performs the ancestry check itself.

## Known issues

- None at plan time.
