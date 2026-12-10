# Implementation Plan: Feature lifecycle and specs/ folder deletion (MG-1086)

**Branch**: `round8/mg-1086-1087-lifecycle` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1086-mg-1086-feature-lifecycle-specs-folder-deletion/spec.md`

## Summary

Add `mg_ledger spec-lifecycle status|plan|dry-run|apply` on top of MG-1003's citation file and history reader. Status
classifies each ledger feature with a spec_path as active, cited, retired or blocked. Plan builds a staged deletion
path list (`mg.r8.spec_deletion_plan/1`) only from cited, reachable, byte-identical, reader-free, clean folders; any
unknown, drifted, dirty or still-read file blocks. Dry-run compares the plan with `git rm --dry-run` of exactly those
paths. Apply checks a committed authorization record (`mg.r8.spec_retirement_authorization/1`) first and refuses with
exit 3 before any Git write when it is absent or does not name the exact plan; with it, apply re-checks everything and
removes exactly the listed files with one `git rm` per file, then proves the staged change equals the plan. Nothing is
committed by the tool. Three CMake drivers exercise the lifecycle (AC04), the staged deletion (AC06) and the refusal
(owner rule) on disposable repositories under the build tree; the refusal driver also proves that apply refuses on
this repository's real tree and leaves it unchanged. No real spec folder or record is touched.

## Technical Context

**Language/Version**: C++20 (portable standard library only; mg_ledger_lib), CMake 3.28+ scripts for the drivers.
**Primary Dependencies**: MG-1003 `spec_history.h` (citation parse, `citeSpecFolder`), `runGit` (platform seam),
`sha256.h`, `json.h`, `text.h`/`output.h`.
**Storage**: plan file JSON (written only where `--out` points); authorization record JSON tracked in the repository
being changed (none in this repository).
**Testing**: CTest `governance.r8_spec_lifecycle_merge`, `governance.r8_spec_lifecycle_delete`,
`governance.r8_spec_lifecycle_refusal` (cmake -P drivers, labels governance;ledger_cpp).
**Target Platform**: Windows x64 primary; Linux and macOS through the same portable code (no platform branch).
**Project Type**: tooling (CLI subcommands).
**Performance Goals**: one `git grep` per planned feature for the reader search; no timing target.
**Constraints**: `-c protocol.allow=never` on every Git call; status/plan/dry-run read-only; apply writes only the
index and working tree of the given repository, never refs or commits; authorization checked first; owner rule
(FR-008): no real specs/ change and no authorization record added here.
**Scale/Scope**: disposable repositories with 1-3 features; the real tree is touched only by the read-only refusal
case.

## Constitution Check

- Principle I (platforms): portable C++20 and CMake; Windows output of existing commands unchanged. PASS.
- Qt-free core: tooling only, mg_core untouched. PASS.
- Tooling in C++/CMake, no new Python. PASS.
- Offline default: no network; protocols disabled on every Git call. PASS.
- Provenance and record preservation (Principle VII): no gated spec folder, ledger record or frozen record is edited
  or deleted; deletion refused without an owner authorization record; tests only on disposable repositories. PASS.
- Test-first, evidence-backed (Principle V): every refusal and block code has a planted negative case. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1086-mg-1086-feature-lifecycle-specs-folder-deletion/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/ledger/spec_lifecycle.h, spec_lifecycle.cpp   # status, plan, dry-run, apply (new)
tools/ledger/CMakeLists.txt                          # add spec_lifecycle.cpp to mg_ledger_lib
tools/ledger/main.cpp                                # dispatch `spec-lifecycle`
tests/ledger_cpp/spec_lifecycle/common.cmake         # helpers (includes ../spec_history/common.cmake)
tests/ledger_cpp/spec_lifecycle/merge.cmake          # AC04 lifecycle through ordinary merge (+ squash negative)
tests/ledger_cpp/spec_lifecycle/delete.cmake         # AC06 plan, dry-run, authorized apply, block codes
tests/ledger_cpp/spec_lifecycle/refusal.cmake        # owner rule: unauthorized apply refused, real tree unchanged
tests/ledger_cpp/CMakeLists.txt                      # register the three tests
tests/governance/r8/spec_readers.json                # declare the new sources (MG-1003 census)
```

**Structure Decision**: a sibling of spec_history in mg_ledger_lib (shared file S2), reusing its citation parser and
Git wrapper; drivers next to MG-1003's.

## Complexity Tracking

None.
