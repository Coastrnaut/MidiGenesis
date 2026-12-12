# Implementation Plan: Glossary and jargon check for maintained docs

**Branch**: `round8/specs` (spec folder `specs/1169-mg-1169-glossary-and-jargon-check-for-maintained-docs`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1169-mg-1169-glossary-and-jargon-check-for-maintained-docs/spec.md`

## Summary

Add `docs/glossary.md` (one `## Term` per entry), a maintained-doc list and an allow-list under `tests/docs/jargon/`,
and a Qt-free `mg_repo_check jargon` subcommand that finds capital-letter abbreviations in listed docs' prose (plain
string steps), resolves them against the glossary or a first-use definition, checks README opening sections, and fails
on missing listed paths. CTest `docs.jargon_check` (real tree) and `docs.jargon_check_negative` (planted cases).
Then edit the listed engineering docs and READMEs until the check passes.

## Technical Context

**Language/Version**: C++20 in `mg_repo_check` (standard library only, no regex)

**Primary Dependencies**: existing `mg_repo_check` dispatch and its subcommand list `tests/governance/repo_structure/repo_check_subcommands.txt`

**Storage**: `docs/glossary.md`; `tests/docs/jargon/maintained-docs.txt`, `allowed-words.txt`; planted fixtures `tests/docs/jargon/planted/`

**Testing**: CTest `docs.jargon_check`, `docs.jargon_check_negative` (docs suite, Release, build-independent label)

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: documentation check plus doc edits

**Performance Goals**: under 10 s for the listed docs

**Constraints**: no regex in the check (FR-012); research docs, CLAUDE.md, frozen/dated records and registration files untouched (FR-011)

**Scale/Scope**: about 54 READMEs outside specs/ and docs/lab plus engineering living docs (the list is fixed at implement time)

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++ subcommand, no Python added |
| V Test-first evidence | PASS | planted negative cases before the real-tree run |
| VI Honest claims | PASS | SC-004 is checked by the MG-1094 walkthrough, not claimed here |
| VII Provenance | PASS | records untouched |

## Project Structure

```text
specs/1169-mg-1169-glossary-and-jargon-check-for-maintained-docs/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/jargon-check.md
└── tasks.md

docs/glossary.md
tools/repo_check/checks/jargon.cpp
tests/docs/jargon/{maintained-docs.txt, allowed-words.txt, jargon.cmake, planted/}
tests/repo_check/CMakeLists.txt (one include line at its end, so no other registration line moves; implement-time change from tests/CMakeLists.txt)
tests/governance/repo_structure/repo_check_subcommands.txt (adds `jargon`)
```

**Structure Decision**: one subcommand file and one test folder; the glossary is public under docs/.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/jargon-check.md](contracts/jargon-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
