# Implementation Plan: Explain each provider failure against a saved status feed (MG-1323)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later, after MG-1351) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One read-only command in the evidence tool, `mg_evidence outage-explain --wire FILE [--wire FILE ...] [--status-feed
FILE] [--mock yes|no] [--json]`. It reads the inputs through MG-1351's planned `mgevidence::outage::readWire` and
`readFeed` (tools/evidence/provider_outage.h, specs/1351-.../tasks.md T002..T006), attributes every failed request
(incident / ambiguous / unrelated with a reason, research R2), lists each feed incident with the failures it covers,
and prints the verdict from `outage::decide` on the same inputs unchanged. A consistency step (research R3) exits 5 on
a disagreement between rows and verdict. No rule of its own decides an outage.

**Operator only (never an agent)**: paid lanes, saving a real status feed, and every action taken from the view.
**Agent-doable (this plan)**: the command and planted-input tests.

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free, network-free)
**Primary Dependencies**: MG-1351's tools/evidence/provider_outage.h (`Sent`, `Incident`, `Verdict`, `parseUtc`,
`readWire`, `readFeed`, `decide`; exits and codes `evidence.outage.*`), tools/evidence `cli.h` (Command, Args,
EvidenceError, kExit*), `refusals.h` (`refusedPath`), `canonjson.h` (`dumps`); failure kind names of
include/midigenesis/ai/provider.h:136-142 (`failureKindName`, snake_case)
**Storage**: none (read-only)
**Testing**: `backlog.cap_0037.ac01_attribute_failures_to_status_feed` and `backlog.cap_0037.ac02_one_429_never_outage`,
cmake -P scripts tests/evidence/outage_explain/explain.cmake (MODE attribute | one429) over `$<TARGET_FILE:mg_evidence>`,
PASS_REGULAR_EXPRESSION "outage explain: OK", registered in tests/evidence/CMakeLists.txt (LABELS evidence, TIMEOUT 300)
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: research tool (CLI)
**Performance Goals**: a lane of 50 wire logs explained well inside the 300 s test timeout
**Constraints**: reads only named files; no program start, environment, credential or network; rows hold times,
kinds, positions, codes and incident ids only; zero outbound connections in tests
**Scale/Scope**: one source file (~200 lines), one test script with planted wire logs and feeds

## Constitution Check

- I/II Qt-free, offline: mg_evidence_lib; no fetch of any page. PASS
- III Safe optional integrations: the view never pauses, switches keys or resends; the 429 rule (never a key switch)
  is the shared rule's. PASS
- V Proportionate verification: one script, planted inputs, plus MG-1351's tests as the rule's regression. PASS
- One rule: the verdict is `outage::decide`'s; the view adds attribution only. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1323-mg-1323-privacy-provider-experiment-runner-mg-evidence-operator-inte/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/outage-explain.md
└── checklists/requirements.md, checklists/attribution.md
```

### Source Code (repository root)

```text
tools/evidence/outage_explain.cpp     # outageExplainCommand(): read (shared readers), attribute, incidents, decide, agree
tools/evidence/commands.h, commands.cpp   # Command outageExplainCommand(); // MG-1323 (shared lists, append only)
tools/evidence/CMakeLists.txt         # outage_explain.cpp (shared list, append only)
tests/evidence/outage_explain/explain.cmake   # planted wire logs + feeds, MODE attribute | one429
tests/evidence/CMakeLists.txt         # two add_test rows
tests/governance/gate_core_step/core-step-dropped-tests.tsv, tests/r6/end_user_paths/honesty-reasons.json
```

**Structure Decision**: one new command beside MG-1351's; no new header (the command is declared in commands.h as the
siblings do).

**Shared with**: MG-1351 owns tools/evidence/provider_outage.{h,cpp}, the `mg.evidence.status_feed/1` shape, the
failure counting and the `provider-outage` command; this feature only calls `readWire`, `readFeed`, `parseUtc` and
`decide` and must not change them (if a helper is missing, it is added to provider_outage.h with an MG-1323 comment,
append only). Sibling runner ids MG-1322/1324/1326/1341/1350/1352 add append-only lines to tools/evidence/commands.cpp,
commands.h, tools/evidence/CMakeLists.txt and tests/evidence/CMakeLists.txt. No sibling plans a function or test named
here (`outage-explain`, `tests/evidence/outage_explain/`).

**Dependency**: implement after MG-1351 is merged (its header and readers); before that this folder is spec-ahead only.

## Splits

None (no GUI; a studio display of the view would need a new id in the studio window slot, not proposed now).

## Complexity Tracking

None.
