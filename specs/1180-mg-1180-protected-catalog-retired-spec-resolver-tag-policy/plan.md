# Implementation Plan: Protected catalog, retired-spec resolver, tag policy (MG-1180)

**Branch**: `specs/r8-1171-1182` (implementation later on its own group branch) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1180-mg-1180-protected-catalog-retired-spec-resolver-tag-policy/spec.md`

**Status**: PARKED. Planned now; implemented only after rc.2, the owner's unpark, X06 and the owner's retirement
amendment (steer 11.10 Q6). Predecessors MG-1003 and MG-1086 must be passed first.

## Summary

Add `mg_ledger spec-archive catalog-check|protected-check|resolve|tag-check` on top of MG-1003's history reader
(`spec-history show`) and MG-1086's lifecycle plan. Two plain tab-separated catalogs under `tools/ledger/data/` record
what was retired (one row per retired file, keyed by MG id and file) and what is protected (one row per path).
`catalog-check` proves both catalogs are append-only against a base revision, complete per row, free of duplicate keys,
and that no retirement row names a protected path. `resolve` returns a retired record's bytes from the recorded commit
and old path only when SHA-256 and size match, and fails closed otherwise; it never reads the working tree for a retired
record, never fetches and never uses a tag. The ledger validators gain an archived mode that calls the same resolver
when a ledger record's `spec_path` is listed as retired. `tag-check` fails on any `archive/` tag without a matching row in
`tools/ledger/data/tag-authorizations.tsv`. CMake drivers exercise success, migration and the 7 negative cases on
disposable repositories. No real spec folder, frozen record, registration path or tag is touched.

## Technical Context

**Language/Version**: C++20 (portable standard library only; mg_ledger_lib), CMake 3.28+ scripts for the drivers.
**Primary Dependencies**: MG-1003 history reader (`spec-history show`, citation parse), MG-1086 lifecycle plan and
authorization record (`mg.r8.spec_retirement_authorization/1`), existing `runGit` platform seam, `sha256.h`, `text.h`,
`output.h`; `mg_ledger registration-unchanged` for FR-009.
**Storage**: three plain TSV files under `tools/ledger/data/` (retirement catalog, protected catalog, tag
authorizations), each with a header row; machine inputs, not documents.
**Testing**: CTest `governance.spec_archive_resolve`, `governance.spec_archive_negative`,
`governance.spec_archive_migration`, `governance.spec_archive_tag_policy` (cmake -P drivers on disposable repositories,
labels governance;ledger_cpp; names follow MG-1165's plain-name rule, no round prefix).
**Target Platform**: Windows x64 of record; Linux and macOS through the same portable code.
**Project Type**: tooling (CLI subcommands plus a validator mode).
**Performance Goals**: resolve one record and check a 1,000-row catalog in under 10 s each (FR-013).
**Constraints**: `-c protocol.allow=never` on every Git call; all commands read-only; plain string steps (no regular
expressions); exit 0/1/2; no tag creation; registration paths byte-identical.
**Scale/Scope**: disposable repositories with 1-3 planted folders; the real catalogs start with the protected rows and
zero retirement rows.

## Constitution Check

- Principle I (platforms): portable C++20 and CMake; existing command output on Windows unchanged. PASS.
- Qt-free core: tooling only; mg_core untouched. PASS.
- Tooling in C++/CMake, no new Python. PASS.
- Offline default: protocols disabled on every Git call; no fetch. PASS.
- Principle VII (provenance, record preservation): append-only catalogs; frozen records never rewritten; resolution
  byte-exact; no deletion by this feature. PASS.
- Principle V (test-first, evidence): every finding code has a planted negative case; CTest logs are the evidence. PASS.
- Documentation rule (CLAUDE.md): this is a gated engineering change to the ledger tool, not docs work; nothing reads
  `manual/`. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1180-mg-1180-protected-catalog-retired-spec-resolver-tag-policy/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/ledger/
├── spec_archive.h / spec_archive.cpp     # catalogs, checks, resolver (new)
├── commands.cpp                          # dispatch of spec-archive subcommands (edited)
├── ledger.cpp                            # archived mode in the validators (edited)
└── data/
    ├── retirement-catalog.tsv            # header only at delivery
    ├── protected-catalog.tsv             # protected rows at delivery
    └── tag-authorizations.tsv            # header only at delivery
tests/ledger_cpp/
├── spec_archive_resolve.cmake
├── spec_archive_negative.cmake
├── spec_archive_migration.cmake
├── spec_archive_tag_policy.cmake
└── CMakeLists.txt                        # four registrations (edited)
```

**Structure Decision**: the code joins the existing ledger tool beside MG-1003's history reader and MG-1086's lifecycle,
so the resolver and the validators share one library and one Git seam.

## Complexity Tracking

None.
