# Implementation Plan: MG-572 Workspace format guide

**Branch**: `572-mg-572-workspace-format-guide` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Write `docs/guides/workspace-format.md`: the song workspace folder, the database schema by migration, the commit path
(transactions, locks, stale refusal), recovery and checkpoints, backups, the portable archive, schema migration safety
and a numbered restore procedure. Command-line examples are `mg-verify` blocks executed by `docs.check` (which gains the
`midigenesis_ws` tool). A new standard-library checker `scripts/round3_guides_check.py` verifies the guide's other facts
(schema tables and migration numbers against `src/workspace/schema/*.sql`, menu names against the UX inventory and
keyboard map, cited CTest names against the registered tests, links) and is shared with MG-573/MG-574. Documentation and
Python only; no C++ change.

## Technical Context

**Language/Version**: Markdown; Python 3 standard library (checker, run with `python -I`); CMake (test registration only)
**Primary Dependencies**: built `midigenesis_ws` (Release) for verified examples; `ctest --show-only=json-v1` for test names
**Storage**: none (reads schema files, inventory JSON, keyboard map, guides)
**Testing**: CTest `docs.check` (examples), `docs.round3_guide_mg572`, `docs.round3_guides_negative`
**Target Platform**: Windows x64 (native build tree)
**Project Type**: documentation plus checker
**Performance Goals**: checker under 30 s (one `ctest -N` call)
**Constraints**: no network, no key files, offline; core untouched (Qt-free by construction)
**Scale/Scope**: one guide (~300 lines), one checker, one self-test

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: CMake/CTest registration only, no new toolchain |
| II Local-first, offline, deterministic core | Pass: no core change; checker offline |
| III Modular engines | Pass: n/a |
| IV Verified MIDI correctness | Pass: examples export through the tested path |
| V Test-first, evidence-backed | Pass: red-phase log before the guide; checker and negative self-test in CTest |
| VI Honest claims | Pass: FR-012; every behaviour cites a test; limits stated (no power cut, no second machine) |
| VII Provenance, privacy, license | Pass: no copied content; states what is never stored |
| Studio 2.0 durable composition | Pass: documents the single workspace service; changes nothing |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/572-mg-572-workspace-format-guide/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/guide-check.md
└── checklists/requirements.md, checklists/guide.md
```

### Source Code (repository root)

```text
docs/guides/workspace-format.md        # new guide
docs/guides/workspace-cli.md           # link to the format guide
scripts/docs_check.py                  # --ws EXE: midigenesis_ws allowed in mg-verify blocks
scripts/round3_guides_check.py         # new checker (MG-572..MG-574)
tests/scripts/test_round3_guides_check.py  # negative self-test
tests/CMakeLists.txt                   # docs.check --ws; docs.round3_guide_mg572; docs.round3_guides_negative
.autonomy/evidence/MG-572/             # red and green logs
```

**Structure Decision**: guide in docs/guides next to the command reference; checker in scripts/ following docs_check.py
conventions (`<CLASS> <file>:<line> <detail>` defects, one summary line, exit 0/1/2).

## Complexity Tracking

None.
