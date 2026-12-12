# Implementation Plan: Regex outside src: plain helpers or documented

**Branch**: `round8/specs` (spec folder `specs/1166-mg-1166-regex-outside-src-plain-helpers-or-documented`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1166-mg-1166-regex-outside-src-plain-helpers-or-documented/spec.md`

## Summary

Add one Qt-free set of named plain text steps (`include/midigenesis/core/plain_text.h`, `src/core/plain_text.cpp`,
beside MG-1032's `simple_id`), convert pattern uses in tools/, tests/ and cmake/ to those steps (CMake uses plain
`string(FIND)`, `string(SUBSTRING)` and `list` operations), keep the few that must stay on
`tools/repo_check/regex-allowlist.tsv` with a comment and an example, convert the docs/lab-reading eng-support Python
tools to plain string methods, and add `mg_repo_check regex-budget` (`governance.regex_budget`) that counts uses,
enforces the allowlist and its size, and requires an English row in `tools/repo_check/docs-lab-readers.md` for every
docs/lab reader from MG-1006's trace. Every conversion is proven by byte-identical output on planted inputs.

## Technical Context

**Language/Version**: C++20, CMake, Python 3 (`python -I`, eng-support tools only, edits only)

**Primary Dependencies**: MG-1032 (src rules and `simple_id`), MG-1028 (dead checks removed first), MG-1006 (docs-read trace), RP-227 per-site table (research/paper `docs/lab/research-review-audit/rp-227/`)

**Storage**: `tools/repo_check/regex-allowlist.tsv`, `tools/repo_check/docs-lab-readers.md`, planted fixtures `tests/governance/regex_budget/planted/`, conversion records in the feature's `evidence/`

**Testing**: `governance.regex_budget`, `governance.regex_budget_negative`, unit tests `core.plain_text`, each converted check's own tests plus planted before/after runs

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: refactor plus governance check

**Performance Goals**: check under 30 s over src, tools, tests, cmake and eng-support tools

**Constraints**: 23 registration paths and repath.cpp list untouched; frozen scripts untouched; mg_core stays Qt-free; no new Python file

**Scale/Scope**: baseline 2,658 lines on round8/integ (src, tools, tests, cmake); 109 Python sites in 10 eng-support files; the exact baseline count is re-taken at implement start with the FR-011 counting rule

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++ helpers and check |
| II Qt-free core | PASS | plain_text in mg_core, standard library only |
| V Test-first evidence | PASS | planted before/after outputs per conversion |
| VII Provenance | PASS | registration paths and frozen scripts untouched |

## Project Structure

```text
specs/1166-mg-1166-regex-outside-src-plain-helpers-or-documented/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/{plain-text-steps.md, regex-budget-check.md}
├── evidence/ (baseline, conversion records)
└── tasks.md

include/midigenesis/core/plain_text.h, src/core/plain_text.cpp, tests/core/plain_text_test.cpp
tools/repo_check/checks/regex_budget.cpp, tools/repo_check/regex-allowlist.tsv, tools/repo_check/docs-lab-readers.md
tools/**, tests/**, cmake/** (conversions)
docs/lab/eng-support/tools/*.py (docs/lab readers only)
tests/governance/regex_budget/{planted/, regex_budget.cmake}
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/plain-text-steps.md](contracts/plain-text-steps.md), [contracts/regex-budget-check.md](contracts/regex-budget-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
