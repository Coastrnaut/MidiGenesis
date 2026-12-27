# Implementation Plan: Classify content refusals by the provider's stop reason (MG-1352)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1352-mg-1352-privacy-provider-experiment-runner-mg-evidence-system-measur/spec.md`

## Summary

A new read-only command `mg_evidence refusal-classes --wire FILE [--wire FILE ...] [--mock yes|no] [--json]` reads one
paid-run wire log per song (tests/tools/real_validation.cpp: `refused` lines 1086..1094, `dispatch` 1208..1224,
`result` 1255..1293) and sorts every request into `content_refusal`, `output_problem`, `provider_failure`, `not_sent`,
`uncertain` or `answered` (research R1..R3), then gives each song one outcome and checks that nothing was dispatched
after a content refusal (the client's halt rule, real_validation.cpp:1297..1304). Exit 0, 5 on a send after a refusal,
7 refused input, 3 unreadable, 2 usage. The client, the provider layer and the product are not changed.

**Operator boundary**: paid runs are owner- or operator-run; no agent task runs one or reads MidiGenesis-out. Tests use
planted wire logs.

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free, network-free)

**Primary Dependencies**: tools/evidence `cli.h`, `files.h`, `refusals.h` (`refusedPath`), `canonjson.h`; mg_core
`midigenesis/core/json.h`. The stop-reason and failure-kind names are the strings the client writes (from
src/ai/provider/provider.cpp `stopReasonName`/`failureKindName` and the raw provider text); the command compares
strings and does not link mg_ai.

**Storage**: none (read-only)

**Testing**: `backlog.cap_0066.ac01_classify_content_refusal_api_stop_re` — cmake -P script
tests/evidence/refusal_classes/refusal_classes.cmake over `$<TARGET_FILE:mg_evidence>` (PASS_REGULAR_EXPRESSION
"refusal classes: OK"), registered in tests/evidence/CMakeLists.txt

**Target Platform**: Windows x64 of record; Linux/macOS development builds

**Project Type**: CLI tooling (research evidence tool)

**Performance Goals**: 400 song logs classified well inside the test TIMEOUT (300 s)

**Constraints**: reads only named files; no program, environment, credential or network; report holds codes, counts and
positions only (the bounded stop-reason code of an unknown value, never answer text); zero outbound connections in tests

**Scale/Scope**: one source file (~230 lines), one test script, append-only list edits

**Shared with**: sibling experiment-runner ids MG-1322/1323/1324/1326/1341/1350/1351 add commands to
tools/evidence/commands.cpp and commands.h, sources to tools/evidence/CMakeLists.txt and tests to
tests/evidence/CMakeLists.txt (append-only lines). This feature owns `tools/evidence/refusal_classes.cpp`, the
`refusal-classes` command, schema `mg.evidence.refusal_classes/1` and `tests/evidence/refusal_classes/`. MG-1351 reads
the same wire logs with its own reader (`outage::readWire`); this feature keeps its own small reader so neither waits
on the other (a later refactor may share one). MG-1370 owns the product-side stop without repair; nothing here acts.

## Constitution Check

- I Native toolchains: C++/CMake. PASS
- II Local-first, offline, deterministic: no network, no program start, no clock; mg_evidence links no Qt or network
  library (`governance.r7_evidence_no_qt`). PASS
- III Safe optional integrations: classification only; nothing is resent, rephrased or repaired by this tool. PASS
- V Proportionate verification: one planted-log script covering every class, every outcome and the planted fault. PASS
- VI Honest claims: refusals counted only from the model's own stop reason; mock label declared; never real evidence. PASS
- VII Privacy: no answer text, prompt, request id, key label or path in the report. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1352-mg-1352-privacy-provider-experiment-runner-mg-evidence-system-measur/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/refusal-classes.md
└── checklists/requirements.md, checklists/refusal-classes.md
```

### Source Code (repository root)

```text
tools/evidence/refusal_classes.cpp   # refusalClassesCommand(): read, classify, outcome, report
tools/evidence/commands.h, commands.cpp, CMakeLists.txt   # shared lists, append only
tests/evidence/refusal_classes/refusal_classes.cmake      # planted wire logs, every case
tests/evidence/CMakeLists.txt                             # backlog.cap_0066.ac01_classify_content_refusal_api_stop_re
```

**Structure Decision**: one command file. New CLI name `mg_evidence refusal-classes`, new schema literal
`mg.evidence.refusal_classes/1` (the interface index lists no mg_evidence commands or `mg.evidence.*` schemas, so no
regeneration; the build agent re-runs its check).

## Splits

- None. The product-side stop is MG-1370; whether the paid client sends a repair turn after an unreadable answer (it
  halts today) is a behaviour question for research, recorded in research.md R4, not planned here.

## Complexity Tracking

None.
