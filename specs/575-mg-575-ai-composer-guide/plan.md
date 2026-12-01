# Implementation Plan: MG-575 AI composer guide

**Branch**: `575-mg-575-ai-composer-guide` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/575-mg-575-ai-composer-guide/spec.md`

## Summary

Write the user guide `docs/guides/ai-composer.md` for the Round 3 AI composer: local versus cloud, guided /
collaborative / autonomous modes and run policy, per-role routing and curated role tools, the task map, consent,
cost, what is saved when, and interrupted work. Every checkable fact sits in a `## Source facts` table that names a
file, a symbol, a test and (where relevant) an error code. A new standard-library checker
`scripts/guide_facts_check.py` verifies the table, backticked repository paths, relative links, ADR references and
forbidden claims; it is registered in CTest (`docs.guide_ai_composer`) with a negative self-test
(`docs.guide_facts_negative`). No product code changes.

## Technical Context

**Language/Version**: Markdown guide; Python 3.10+ standard library checker (development tool, `python -I`); CMake
test registration.
**Primary Dependencies**: none beyond the Python interpreter already used by the governance tests.
**Storage**: none (checker reads files only, writes nothing).
**Testing**: CTest `docs.guide_ai_composer` (live guide) and `docs.guide_facts_negative` (seeded defects in memory).
**Target Platform**: Windows x64 developer host; the checker is platform-neutral.
**Project Type**: documentation + governance checker.
**Performance Goals**: checker under 10 s (it scans `src/` and `include/` once for string literals).
**Constraints**: offline, no subprocess, no writes; no product code change; no blanket retention promises; no
e-mail addresses, profile paths or key-shaped text; research source range S960..S969 only if any source is cited.
**Scale/Scope**: one guide (~300 lines), ~40 source facts, one checker shared later by MG-576 and MG-577.

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchain | pass | No build change except one CTest include file; native Release build reused. |
| II Offline deterministic core | pass | No core change; the guide states provider output is nondeterministic. |
| III Modular engines | pass | Guide describes existing boundaries; no new dependency. |
| IV MIDI correctness | n/a | No MIDI change. |
| V Test-first evidence | pass | Red phase: checker run before the guide exists must fail; logs in `.autonomy/evidence/MG-575/`. |
| VI Honest claims | pass | Real runs described only from recorded evidence with limits; mocks labelled. |
| VII Privacy | pass | Forbidden-claim and secret-shape rules in the checker. |
| Studio 2.0 rules | pass | Guide documents the single workspace authority, consent, budget and resume semantics as implemented. |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/575-mg-575-ai-composer-guide/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/guide-facts-check.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
docs/guides/ai-composer.md            # new guide
docs/guides/composer-session.md       # one link line to the new guide
docs/guides/provider-operations.md    # one link line to the new guide
scripts/guide_facts_check.py          # new checker (+ --self-test)
tests/round3_guides.cmake             # new CTest registrations
tests/CMakeLists.txt                  # include of round3_guides.cmake
.autonomy/evidence/MG-575/            # red/green logs, source revision
```

**Structure Decision**: A single checker with a per-guide configuration table, so MG-576 and MG-577 add their guide
and guide-specific rules without a second tool.

## Phase 0 and Phase 1 outputs

- [research.md](research.md): decisions on placement, fact format, test-reference forms, code lookup, link and ADR
  resolution, forbidden-claim list reuse.
- [data-model.md](data-model.md): guide sections, source-fact row, checker findings.
- [contracts/guide-facts-check.md](contracts/guide-facts-check.md): CLI, exit codes, output lines, rules, self-test.
- [quickstart.md](quickstart.md): commands to validate.

## Complexity Tracking

None.
