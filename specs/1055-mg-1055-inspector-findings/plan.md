# Implementation Plan: Inspector findings and opt-in findings JSON

**Branch**: `round8/mg-1054-1058-findings` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1055-mg-1055-inspector-findings/spec.md`

## Summary

Add two inspector checks (hanging note from the SMF import report, measured register clash) and a selection filter to
the Qt-free shell inspector, build them on the MG-1054 finding record, and expose the combined findings through an
opt-in `--findings` flag on `midigenesis adherence` and an opt-in boolean `findings` parameter on `studio adherence`.
The existing `inspect()` description and both adherence outputs stay byte-identical without the flag.

## Technical Context

**Language/Version**: C++20 (MSVC record platform; GCC/Clang/Apple Clang dev)

**Primary Dependencies**: mg_core shell (inspector), analysis (MG-1054 findings, brief adherence), midi
(`ImportReport` warnings `import.dangling_note_on`), core (time, score, json); CLI `midigenesis` and the studio
command registry (`studio_adherence.cpp`)

**Storage**: N/A (read-only)

**Testing**: new `core.inspector_findings` (tests/core_standalone/inspector_findings_check.cpp) with the AC01 golden
under tests/fixtures/inspector_findings/; `cli.adherence` (tests/scripts/adherence_cli_check.cpp) extended with
`--findings` cases and a byte-identity case without it; `cli.r6_studio_adherence` extended with one `--findings` case;
existing `core.shell_inspector` unchanged as the parity guard

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64 (dev)

**Project Type**: library + CLI

**Performance Goals**: register clash is O(tracks^2 x notes) per section; songs have < 32 tracks

**Constraints**: Qt-free; inspection never mutates the song; outputs unchanged without the flag; studio catalogue
entry updated in the same change (the catalog docs check reads it)

**Scale/Scope**: 2 edited sources (inspector.cpp/.h, adherence_cli.cpp, studio_adherence.cpp), 1 new test, 2 extended
tests, 1 golden, docs/cli/README.md adherence section (one flag line)

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | portable C++ only | PASS |
| II Offline deterministic core | read-only, deterministic; no network | PASS |
| III Modular engines | shell reads analysis/midi (existing direction inside mg_core); CLI reads mg_core | PASS |
| IV Verified MIDI correctness | hanging note from the product reader's own report on a hand-made byte fixture | PASS |
| V Test-first evidence | golden and hand values first; ctest logs | PASS |
| VI Honest quality | register clash advisory, measured, no dissonance claim (FR-004) | PASS |
| VII Provenance | synthetic fixtures only | PASS |
| Studio durable composition | repair preview never applied (FR-002); commit stays with MG-1057/StudioDocument | PASS |

## Project Structure

```text
specs/1055-mg-1055-inspector-findings/ plan.md research.md data-model.md quickstart.md contracts/inspector-findings.md tasks.md
include/midigenesis/shell/inspector.h   # + inspectorFindings, findingsForSelection, InspectorFindings
src/shell/inspector.cpp                 # + hanging note, register clash, selection filter
src/cli/adherence_cli.cpp               # + --findings
src/cli/studio_adherence.cpp            # + findings param, catalogue schema
tests/core_standalone/inspector_findings_check.cpp, tests/inspector_findings.cmake (new)
tests/fixtures/inspector_findings/hanging_note.findings.json (golden)
tests/scripts/adherence_cli_check.cpp, tests/cli/studio/adherence/r6_studio_adherence.cmake (extended)
docs/cli/README.md (one line for --findings)
```

**Structure Decision**: inspector checks live with the inspector (S19) so the studio panel and the CLI share them; the
CLI composes MG-1054 brief findings and inspector findings into one document.

## Complexity Tracking

None.
