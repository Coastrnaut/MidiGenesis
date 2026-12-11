# Implementation Plan: Independent loss audit per wave (MG-1181)

**Branch**: `specs/r8-1171-1182` (implementation later on its own group branch) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1181-mg-1181-independent-loss-audit-per-wave/spec.md`

**Status**: PARKED. Planned now; implemented only after rc.2 and the owner's unpark, before the first signed
retirement wave. Predecessor MG-1180 (retirement catalog) must be passed first.

## Summary

Add `mg_repo_check wave-audit --root DIR` to the existing Qt-free repository checker. It finds every wave list
(MG-1125 documentation waves under `tests/fixtures/r8_waves/`, MG-1086 spec retirement waves, the wave 6 release
check), pairs each with `tests/fixtures/wave_audits/<wave-id>.tsv`, and fails on a missing audit, an unmapped or
mis-mapped obligation, a bad signature, an auditor who wrote the wave, or a wave list changed after signing. For
retired spec folders it reads every `- **FR-` and `- **SC-` line of spec.md (from the working tree before retirement or
through MG-1180's resolver after it) and requires each id in the audit. CTest `governance.wave_loss_audit` runs it on
the real tree; `governance.wave_loss_audit_negative` runs it over planted trees, one per failure kind. The check reads
only; it never touches the audited material.

## Technical Context

**Language/Version**: C++20, portable standard library only (tools/repo_check), CMake 3.28+ for registration.
**Primary Dependencies**: existing repo_check text and SHA-256 helpers; MG-1180 `mg_ledger spec-archive resolve` for
spec.md of folders already retired (called as a child process by the CTest driver, not linked).
**Storage**: plain TSV audit files under `tests/fixtures/wave_audits/` (machine inputs, not documents).
**Testing**: `governance.wave_loss_audit` (real tree) and `governance.wave_loss_audit_negative` (planted trees under
`tests/fixtures/wave_audits/planted/`), labels governance;repo_check.
**Target Platform**: Windows x64 of record; Linux and macOS through the same code.
**Project Type**: tooling (one checker subcommand).
**Performance Goals**: under 30 s for 25 waves of 50 paths each (FR-008).
**Constraints**: plain string steps (no regular expressions); exit 0/1/2; tracked files only; never `manual/` or
`out/r6-holdout`; no duplication of MG-1126's count.
**Scale/Scope**: 0 waves at delivery (passes with "0 waves"); up to about 25 waves over the restructure.

## Constitution Check

- Principle I (platforms): portable C++20; Windows output of existing checks unchanged. PASS.
- Qt-free core: tooling only; mg_core untouched. PASS.
- Tooling in C++/CMake, no new Python. PASS.
- Principle VI (honest, no unsupported claims) and VII (provenance): obligations mapped explicitly; negative results
  never withdrawn; audited material untouched. PASS.
- Principle V (test-first): each failure kind has a planted negative tree. PASS.
- Documentation rule: an engineering governance check over wave lists and spec folders; it does not read `manual/` and is
  not a docs CI step. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1181-mg-1181-independent-loss-audit-per-wave/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/wave_audit.cpp       # new subcommand
tools/repo_check/CMakeLists.txt              # source added (edited)
tests/fixtures/wave_audits/README-free       # (no README; folder holds only TSV audits and planted/)
tests/fixtures/wave_audits/planted/<case>/   # one planted tree per failure kind
tests/repo_check/wave_audit.cmake            # driver for the real tree and the planted trees
tests/repo_check/CMakeLists.txt              # two registrations (edited)
```

**Structure Decision**: the checker joins `mg_repo_check` beside `docs_count.cpp` and MG-1183's parked-plan check, which
already read wave lists and tracked files the same way.

## Complexity Tracking

None.
