# Implementation Plan: Operator guide for research sessions (written contract, no enforcement)

**Branch**: `feat/mg-693-operator-guide` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/693-mg-693-operator-guide-for-research-sessions-written-con/spec.md`

## Summary

Write one short operator guide, docs/lab/engineering/rounds/round6/operator/operator-contract.md, telling a research
Claude Code session how to produce results that count as evidence (offline mock/replay providers, docs/lab/** only,
recording client, new-experiment -> fill 23 fields -> freeze -> plan -> run -> verify chain -> agent-free replay ->
report as written, stop rule, no guard). End it with a command table. Add the docs test
`docs.r6_operator_guide_commands`: a `cmake -P` script under tests/r6/operator/guide/ that checks every command the
guide names against its source (op-cli.md, the committed R6-062 catalog page, `.claude/skills/`, the repository tree),
the required topics, the no-guard statement, and a planted negative self-test.

## Technical Context

**Language/Version**: Markdown; CMake script mode (CMake >= 3.25 as used by the presets)
**Primary Dependencies**: none (committed files only)
**Storage**: files in the repository
**Testing**: CTest, `docs.r6_operator_guide_commands` (Release suite, docs prefix)
**Target Platform**: Windows x64 (CMake runs anywhere)
**Project Type**: documentation plus a docs check
**Performance Goals**: test finishes in under 10 s (TIMEOUT 60)
**Constraints**: offline, read-only, no built binary, no Python (owner C++/CMake tooling rule 2026-12-04), no src/
change, no `.claude/` settings change
**Scale/Scope**: one guide (~120 lines), one test script, one registration include

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: CMake script mode only; no new toolchain. |
| II Local-first, offline, deterministic | Pass: guide prescribes offline mock/replay providers; the test reads committed files, zero connections. |
| III Modular engines, safe integrations | Pass: no provider path touched; no silent fallback; consent/budget untouched. |
| IV MIDI correctness | N/A: no MIDI change. |
| V Test-first evidence | Pass: the docs test is written first with planted negatives; evidence is the ctest log. |
| VI Honest quality, no unsupported claims | Pass: planned commands are marked planned with their MG id; nothing is claimed to exist that does not. |
| VII Provenance, privacy, license | Pass: no credentials, no copied material; MIT preserved. |
| Qt-free core | Pass: no mg_core change. |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/693-mg-693-operator-guide-for-research-sessions-written-con/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── guide-command-table.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
docs/lab/engineering/rounds/round6/operator/operator-contract.md   # the guide (deliverable)
tests/r6/operator/guide/check_operator_guide.cmake                 # cmake -P check with planted self-test
tests/r6/operator/guide/operator_guide.cmake                       # add_test registration
tests/governance/CMakeLists.txt                                    # one include line
```

**Structure Decision**: follow the existing tests/r6/<area>/<name>.cmake registration pattern (claims_docs), included
from tests/governance/CMakeLists.txt outside the Python3 guard because the check needs no Python.

## Divergence notes

- D1: the plan text names a `python -I` docs test; the owner's 2026-12-04 rule (repository tooling is C++ and CMake,
  Python only in scripts/experiments/) takes precedence, so the test is a `cmake -P` script. Same name, same checks.
- D2: op.py, op-cli.md, scripts/experiments/studio.py, `studio provider select`, `studio replay` and the r6-* skills do
  not exist on main yet (MG-685, MG-697, MG-729, MG-737, MG-740, MG-752, MG-810 depend on or follow this feature). The
  guide names them as the plan states and marks each `planned: MG-NNN`; the test fails as soon as a planned row's source
  lists it, so the guide is updated when they land.
- D3: the R6-062 catalog is read from its committed generated page docs/lab/reference/cli/command-catalog.md (moved there
  by RP-186) instead of `studio --help --json`, so no binary is needed; `governance.r6_studio_catalog_docs` keeps that
  page equal to the registration table.

## Complexity Tracking

None.
