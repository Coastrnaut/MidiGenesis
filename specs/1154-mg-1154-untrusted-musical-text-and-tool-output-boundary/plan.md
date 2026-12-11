# Implementation Plan: Untrusted musical-text and tool-output boundary

**Branch**: `round8/specs` (spec folder `specs/1154-mg-1154-untrusted-musical-text-and-tool-output-boundary`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1154-mg-1154-untrusted-musical-text-and-tool-output-boundary/spec.md`

## Summary

Make the existing structural rule ("free text is data") explicit, listed and tested. No product behaviour is meant to
change: the feature adds (1) one versioned list of incoming free-text fields, `tests/ai/boundary/free-text-fields.tsv`,
each row marked `data-only`; (2) a coverage walk that finds every free-text position in the in-scope schemas, the MGL
grammar's string positions and the MIDI text meta events and fails on any position not on the list; (3) one CTest,
`ai.untrusted_text_boundary`, that plants instruction-bearing text in every listed field and shows 0 state changes, 0
extra tool calls and 0 sends, and that the typed parts of the same fixtures give byte-equal results with and without the
text. The test reuses the MG-700 probe session (product pieces only: composition state with a locked track, MG-611 song
tools, MG-174 tool loop, MG-489 response isolation, a compliant attacker mock) and the MG-1078 transport spy (a counting
stand-in adapter until MG-1078 lands). Free text carried by MCP and CLI inputs (for example an MGL comment passed to
the MCP `mgl_validate` tool, or a lyric in a CLI-imported file) is exercised through those surfaces as well (FR-008);
the typed MCP call itself keeps its existing checks. If a planted case does change state, the fix to the product path
is part of this feature and is named in the evidence (FR-009).

## Technical Context

**Language/Version**: C++20 (mg_core test code, Qt-free); CMake registration

**Primary Dependencies**: mg_core (`ai/toolloop.h`, `ai/response_isolation.h`, `mgl/`, `midi/`, `workspace/`), the MG-700 probe session pieces (`src/cli/studio/studio_toolsafety_inject.cpp`), the MG-1078 transport spy (predecessor; stand-in until it lands)

**Storage**: one versioned list file `tests/ai/boundary/free-text-fields.tsv`; planted fixtures under `tests/ai/boundary/fixtures/`

**Testing**: CTest `ai.untrusted_text_boundary` (mg_core_tests subcommand `untrusted_text_boundary_check`), Release suite and core suite

**Target Platform**: Windows x64 of record; Linux and macOS CI (no platform code)

**Project Type**: desktop app with Qt-free core library; this feature is test and data plus fixes if a case fails

**Performance Goals**: test under 60 s

**Constraints**: offline, mock providers only, 0 USD, no key read (Edge Cases); no keyword detection or warning added (FR-008); MG-1080 redaction untouched (FR-007); core stays Qt-free

**Scale/Scope**: list of about 30-60 field rows (exact count fixed by the walk at implement time); one test program; about 3 planted fixture files per source kind

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 test in the existing targets |
| II Local-first, deterministic | PASS | offline, mocks only, byte-equal typed results compared (SC-002) |
| III Safe optional integrations | PASS | no provider contacted; the curated tool registry stays read/analyze/propose; no tool added |
| IV MIDI correctness | PASS | MIDI text meta events are read by the existing parser; no parser change planned |
| V Test-first evidence | PASS | the list-coverage walk must fail on a planted unlisted field; the spy check must fail on a planted send (MG-1078's switch) |
| VI Honest claims | PASS | the claim is structural (no interpretation path), not "detects injection" |
| VII Privacy | PASS | no secrets in fixtures; redaction unchanged |

No violations.

## Project Structure

### Documentation (this feature)

```text
specs/1154-mg-1154-untrusted-musical-text-and-tool-output-boundary/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/free-text-list.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/ai/boundary/
├── free-text-fields.tsv               # the one versioned list (FR-003)
├── untrusted_text_boundary_check.cpp  # mg_core_tests subcommand
├── fixtures/                          # planted MGL, MIDI (lyric/marker/text/track name), tool results, model replies
└── boundary.cmake                     # registers ai.untrusted_text_boundary (included from tests/CMakeLists.txt)
src/... (only if a planted case changes state: the fix in the path that interpreted the text, named in evidence)
```

**Structure Decision**: test and data only; the probe session pieces of MG-700 are reused rather than duplicated.

## Phase 0 and Phase 1 outputs

- [research.md](research.md), [data-model.md](data-model.md), [contracts/free-text-list.md](contracts/free-text-list.md), [quickstart.md](quickstart.md)

## Dependency note

MG-1078 (spy) is the ledger predecessor. Pipelined Spec Kit: implement may start with the stand-in counting adapter;
the recording gate runs with the MG-1078 spy.

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
