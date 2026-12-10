# Implementation Plan: Finding type, location format and actual-event checks

**Branch**: `round8/mg-1054-1058-findings` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1054-mg-1054-finding-type-location-format-actual/spec.md`

## Summary

Add one finding record and one location format to the Qt-free analysis module, plus six actual-event checks (key,
tempo, metre, register/role, form, pitch) that read the realised notes and event maps of a `Composition` against the
normalised brief. The checks reuse the existing brief parser (`adherenceBriefFromJson`, extended with three additive
fields), the notes-only key estimate (`estimateKeyWith`, `KeyMode::NotesOnly`, which already exposes `defined`,
`reason`, `tied`, `tiedKeys`, `margin`), the MG-271 structure request, the MG-513 position format and the arrangement
role windows. One shared key-verdict rule (`keyVerdictNotesOnly`) lives in brief_adherence.cpp and is used by both the
new key finding and the instrument's `score_vs_plan.key` field (FR-006), so the REV-12/P06 fix is in one place.

## Technical Context

**Language/Version**: C++20 (MSVC on the Windows platform of record; GCC/Clang/Apple Clang on the dev platforms)

**Primary Dependencies**: existing mg_core modules only: core (score, time, json, hash), analysis (brief_adherence,
structure_adherence, key_estimate), arrange (register_planner role windows), theory (spelling)

**Storage**: N/A (read-only checks; JSON returned to callers)

**Testing**: one new CTest program `findings_check` in the `mg_core_tests` runner (`core.findings`), hand-written
expectations from P06 §6, R12 §3.1 and the spec's fixtures; existing `core.brief_adherence`, `core.r6_adherence*`
and CLI adherence tests as the parity guard for FR-014

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (dev); no platform-specific code

**Project Type**: library (mg_core analysis module)

**Performance Goals**: linear in the number of notes; a 5-minute song (about 10k notes) checks in well under a second
(not measured in the paid window)

**Constraints**: Qt-free and network-free; deterministic; additive brief fields; `midigenesis.adherence/1` and the
lab attribute ports byte-identical except the FR-006 key field

**Scale/Scope**: 1 new header, 1 new source, 2 edited sources (brief_adherence.cpp, structure_adherence.h one field),
1 edited header (brief_adherence.h), 1 new test, 1 new test cmake fragment

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20 in mg_core; no platform code | PASS |
| II Offline deterministic core | No I/O, no network, no Qt; fixed ordering and caps (FR-004) | PASS |
| III Modular engines | Lives in analysis; reads arrange role windows (existing mg_core dependency direction) | PASS |
| IV Verified MIDI correctness | Tempo/metre checks use the realised map; SMF variant fixture round-trips the product writer/reader | PASS |
| V Test-first evidence | findings_check written with hand values before the code; evidence = ctest log | PASS |
| VI Honest measurable quality | No universal score (FR-001); ambiguity and not_estimable reported, never pass (FR-005) | PASS |
| VII Provenance | Hand values copied verbatim from research sources, cited in the test | PASS |
| Studio durable composition | Read-only; no song mutation | PASS |

## Project Structure

### Documentation (this feature)

```text
specs/1054-mg-1054-finding-type-location-format-actual/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/findings.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/findings.h        # new: Finding, FindingLocation, FindingRequest, checks, JSON
include/midigenesis/analysis/brief_adherence.h # + RoleRange, AdherenceBrief fields, KeyVerdict/keyVerdictNotesOnly
include/midigenesis/analysis/structure_adherence.h # + SectionRequest::silent (default false)
src/analysis/findings.cpp                      # new: the six checks, location builder, JSON
src/analysis/brief_adherence.cpp               # parser fields; shared key verdict; instrument key field (FR-006)
tests/core_standalone/findings_check.cpp       # new
tests/findings.cmake                           # new; included from tests/CMakeLists.txt
```

**Structure Decision**: one new analysis source picked up by the existing module glob (reconfigure after adding it);
the instrument and the finding share one key-verdict function so the fold fixes are not duplicated.

## Complexity Tracking

No constitution violation; nothing to justify.
