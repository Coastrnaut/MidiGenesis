# Implementation Plan: Flag personal details in the free-text brief before sending

**Branch**: `feat/r7-g005-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3450-mg-3450-brief-personal-data-flag/spec.md`

## Summary

A Qt-free scanner (`mg::ai::personal`, `include/midigenesis/ai/brief_personal.h`) reads the Proof E sentence and returns
findings of four kinds (name, health, place, contact) with byte spans, words and a placeholder suggestion. Proof E's
`prepareBrief` and `prepareWrite` put the scan of the sentence on the `PreparedSend`; `sendOnce` refuses a flagged send
with `brief.personal_unreviewed` unless the run holds the person's Keep for that sentence sha256, before the sent event
and before any transport call. The Brief window (`ProofEPanel`) asks Keep / Sanitise / Edit / Cancel at prepare time
(runner seam for tests; default and Escape Cancel); Sanitise replaces only the flagged spans and prepares again from the
sanitised sentence. The step row records only the count per kind and the choice. A clean sentence takes no new branch.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)

**Primary Dependencies**: mg_core (Qt-free: `core/json`, `core/result`, `core/sha256`, `orchestration/sentence_song`);
Qt 6 Widgets only in `src/gui/brief_editor.cpp`

**Storage**: none new; the existing Proof E run record row gains an optional `personal` object

**Testing**: CTest. `core.brief_personal` (mg_core_tests runner, Qt-free; planted and clean fixtures in
`tests/fixtures/brief_personal/`, counting mock transport over a real workspace) and the offscreen GUI test
`test_brief_personal_gui` (mg_studio_tests glob, scripted mock transport)

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: one linear pass over a sentence of at most 16,000 bytes

**Constraints**: Qt-free core; no network; no silent change of the sentence; no resend; no new Alt shortcut; logs hold
counts and kinds only

**Scale/Scope**: 1 new core header and source, edits in sentence_song.{h,cpp} and brief_editor.{h,cpp}, 2 tests, 2
fixture files

## Constitution Check

- **I Native toolchains**: CMake only. PASS.
- **II Local-first, Qt-free core**: scanner and send check in mg_core, no Qt, no network, no file read. PASS.
- **III Safe optional integrations**: adds a refusal before transport calls; never a fallback or switch. PASS.
- **IV MIDI correctness**: no MIDI change. PASS.
- **V Proportionate verification**: core test with planted faults (check removed, other sha, overlapping spans) and an
  offscreen GUI test of the four choices. PASS.
- **VI Honest claims**: the window says the scan is a cue-based check that can miss details; the outbound text stays
  shown before every send. PASS.
- **VII Provenance, privacy**: records hold counts, kinds and the choice; never the words. PASS.
- **Studio 2.0 rules**: no auto resend, no silent fallback, the person approves. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3450-mg-3450-brief-personal-data-flag/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/brief-personal.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/brief_personal.h        # new: Kind, Finding, Review, Choice, scan, sanitise, checkSend, summary, question
src/ai/consent/brief_personal.cpp              # new (mg_core glob)
include/midigenesis/orchestration/sentence_song.h  # PreparedSend.personal, Run.personalKept
src/orchestration/sentence_song.cpp            # scan in prepareBrief/prepareWrite; check and row in sendOnce
src/gui/brief_editor.{h,cpp}                   # the question at prepare (runner seam setPersonalChoice)
tests/ai/brief_personal_check.cpp              # new core test (core.brief_personal)
tests/core/CMakeLists.txt                      # registration
tests/fixtures/brief_personal/{planted,clean}.txt  # made-up planted details; musical briefs
tests/gui/test_brief_personal_gui.cpp          # new offscreen GUI test (glob-registered)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row if the core filter drops core.brief_personal
```

**Structure Decision**: the rule sits beside MG-3449 in `src/ai/consent/`; the run check sits in the one send path of
Proof E (`sendOnce`), so both the brief and the write send are covered.

## Complexity Tracking

None.

## Results (2026-12-22, slot-2, Release Ninja build)

- core.brief_personal, test_brief_personal_gui, test_proof_e_gui, core.proof_e_flow: pass. Planted faults caught: nocheck (send without the review check), noscan (prepare without the scan). Goldens unchanged. governance.interface_index and r6_test_honesty pass.
