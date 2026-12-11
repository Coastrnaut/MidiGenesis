# Implementation Plan: Docs metamodel

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1171-mg-1171-docs-metamodel`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1171-mg-1171-docs-metamodel/spec.md`

**Parked**: starts only after rc.2 and the owner's unpark (CLAUDE.md, owner 2026-12-10 18:11 EST). Nothing here is
implemented before then.

## Summary

Write the one versioned docs metamodel `manual/metamodel/metamodel.toml` (7 record types, 6 typed links with count and
cycle rules, 3 mandatory and 2 optional levels, 4 verification categories, `req` lifecycle words, id and alias forms,
owner role and manual chapter per type, DOCMOD/steer reconciliation note) and a small standard-library rule check
`manual/_env/rules.py` that reads the metamodel and a folder of records and reports findings. Planted fixtures under
`manual/metamodel/fixtures/` prove each rule. The MG-1172 docs command calls the rule check as its `rules` step and
derives the Sphinx-Needs settings from the same file; the MG-1173 docs job runs that step. No CMake, CTest, compiler,
provider, ledger or `specs/` file is touched.

## Technical Context

**Language/Version**: Python 3.12 standard library only (`tomllib`, `json`, `pathlib`), run with `python -I`, inside
the CLAUDE.md docs Python exception

**Primary Dependencies**: none for the rule check; MG-1172 (docs command `rules` step, `manual/conf.py`) and MG-1173
(docs job) consume it

**Storage**: `manual/metamodel/metamodel.toml`; record fixtures as one TOML file per record set under
`manual/metamodel/fixtures/<case>/records.toml` with `expected.txt` naming the expected outcome

**Testing**: the rule check over every fixture folder (`--fixtures`); each negative folder must fail with the finding
named in its `expected.txt`, the positive folder must pass with 0 findings. Never registered in CTest.

**Target Platform**: any platform with Python 3.12 (Windows of record, Linux docs CI runner, macOS authors)

**Project Type**: documentation data model plus a read-only checker

**Performance Goals**: the rule check over all fixtures in under 5 s; over 10,000 records in under 30 s (measured by
MG-1173's synthetic fixture)

**Constraints**: FR-001 (one file defines the model); FR-009 (plain-word findings); FR-011 (never a CMake target,
build, test-preset or gate step; no product reader); FR-013 (no `specs/`, ledger, test-registration or product edits);
no regular expressions (CLAUDE.md readability rule)

**Scale/Scope**: about 150 lines of TOML, about 250 plain lines of Python, 8 fixture folders

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | docs Python exception of CLAUDE.md (owner 2026-12-09); nothing in the product moves to Python |
| II Local-first, offline, deterministic | PASS | reads local files only; same input gives the same findings in the same order |
| III Safe optional integrations | PASS | docs lane only; no product dependency |
| V Test-first evidence | PASS | planted fixtures written first, each with its expected finding |
| VI Honest quality | PASS | `exploratory`-only verification reported as unverified, never as verified |
| VII Provenance and licence | PASS | standard library only; no new licence |

## Project Structure

```text
specs/1171-mg-1171-docs-metamodel/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/rules-check.md
└── tasks.md

manual/metamodel/metamodel.toml
manual/metamodel/fixtures/positive/{records.toml, expected.txt}
manual/metamodel/fixtures/missing-field/{records.toml, expected.txt}
manual/metamodel/fixtures/bad-link/{records.toml, expected.txt}
manual/metamodel/fixtures/cycle/{records.toml, expected.txt}
manual/metamodel/fixtures/duplicate-alias/{records.toml, expected.txt}
manual/metamodel/fixtures/bad-id/{records.toml, expected.txt}
manual/metamodel/fixtures/ledger-word/{records.toml, expected.txt}
manual/metamodel/fixtures/more-rules/{records.toml, expected.txt}
manual/_env/rules.py
```

**Structure Decision**: the metamodel sits in the manual source tree, read in place; the checker sits beside the
MG-1172 docs command in `manual/_env/`.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/rules-check.md](contracts/rules-check.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
