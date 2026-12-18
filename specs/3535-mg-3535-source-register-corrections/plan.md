# Implementation Plan: Six records of the engineering source register are corrected

**Branch**: `feat/mg-3532-3535` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Correct one field in each of six source records (S170, S171, S172, S431, S453, S971) so that it states the current
owner decision, names a registered check (or says none exists), or states an unstudied limit, and end the field
with a correction note giving MG-3535 and the reason. The same text goes into the Markdown view. Nothing else moves.

## Technical Context

**Language/Version**: none (data only): one JSON object per line in `register/sources.jsonl`, Markdown view
**Primary Dependencies**: mg_repo_check `research-register` and `source-register` (existing checks)
**Storage**: tools/repo_check/data/research/register/sources.jsonl; tools/repo_check/data/research/source-register.md
**Testing**: the register checks `mg_repo_check research-register` and `mg_repo_check source-register` (with its --self-test), whose CTest registrations governance.research_register and governance.source_register_duplicates were retired by phase 2 D3 (cf1b87619), plus the registered research.review_gate and research.review_gate_negative; a scratch field-by-field comparison
with the parent revision (recorded in quickstart.md)
**Target Platform**: repository data, all platforms
**Project Type**: data correction
**Performance Goals**: n/a
**Constraints**: each edited line keeps its key order and JSON style; only the named field of each record changes;
no product code, CMake or tests change
**Scale/Scope**: 6 records, 6 fields, 12 edited lines (6 JSON, 6 Markdown)

## Constitution Check

- Qt-free core: untouched (no code). Pass.
- C++/CMake tooling, Python only in scripts/experiments: the comparison helper is a scratch script outside the
  repository, run with `python -I`; nothing is added. Pass.
- Research provenance (source, claims, limitations): strengthened; claims and sources are unchanged. Pass.
- Historical freezes and fixture hashes: the register has no frozen hash consumer for these fields (checked in
  research.md). Pass.
- No owner decision is made: the text reports decisions recorded in packaging.md section 4. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/3535-mg-3535-source-register-corrections/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/
tools/repo_check/data/research/register/sources.jsonl   # 6 lines edited
tools/repo_check/data/research/source-register.md       # 6 lines edited
```

**Structure Decision**: edit the two existing files in place; no contracts (no interface changes).
