# Implementation Plan: Proof E, one sentence to a kept song through an editable brief

**Branch**: `feat/mg-3602-proof-e` | **Date**: 2026-12-15 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3602-mg-3602-proof-e-sentence-to-song-core/spec.md`

## Summary

Add the brief between the main text box's sentence and the AI's notes. A Qt-free brief module (mg_core) holds Brief v1,
two genre profiles as data (funk, industrial metal), the local reading of a sentence, the interpreter request and the
strict `mg.brief/1` reply reader, the writer request (MG-3589's Create request plus a BRIEF block) and the brief-to-song
comparison. A Qt-free run (orchestration) drives one run on a draft branch of the new project: interpreter send
(optional), writer send, chart import as AI-written notes, chart check (F1), the F2 repair loop on errors, and the kept
chart. Every send goes through one injected transport, after the window's preview and the person's confirm, with
sent/outcome events written before and after it; an open send blocks the next step until the person closes it. Apply
commits the kept chart to main as the person (MG-3589's Create Apply path); Cancel adds nothing to main. With no
consented backend, Write composes with the local engines from the brief and labels it offline. The main text box gets a
brief editor (Band, Feel, Form, Sound) and Brief / Write buttons; the AI verb panel shows each send's preview as today.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets), Qt 6 Widgets for the window only
**Primary Dependencies**: mg_core (MG Chart reader/builder MG-3570..3573, chart check MG-3593, chart patch and repair loop
MG-3596/3597, candidate flow MG-3590, AI verbs MG-3589), workspace service, generators (offline fallback)
**Storage**: the project's workspace store (draft branch `brief/<run>`, events and versions); no new files
**Testing**: CTest; Qt-free core test `core.proof_e_flow` (captured replies through a scripted transport); offscreen
window test `test_proof_e_gui` (QT_QPA_PLATFORM=offscreen, captured transport)
**Target Platform**: Windows x64 (record), Linux and macOS development builds
**Project Type**: desktop application plus Qt-free core library
**Performance Goals**: brief, check and comparison on a 300-bar chart under 1 s (no network in tests)
**Constraints**: offline default, consent and preview before each send, no resend of uncertain sends, no silent backend
switch, one backend per run, person-only apply, mg_core Qt-free, no paid or CLI calls in tests
**Scale/Scope**: 2 profiles, 1 run per Write, at most 4 sends per run (1 interpreter, 1 writer, 2 repairs)

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20/Qt 6, no platform code | Pass |
| II Offline deterministic core | Brief, run and comparison in mg_core, no Qt or network; the local brief and offline Write are deterministic; AI output labelled nondeterministic | Pass |
| III Optional integrations, AI first with announced fallback | No send without consent; offline fallback announced; no silent switch; no resend | Pass |
| IV MIDI correctness, locks | Chart import and repairs go through MG-3573 and MG-3596 checks; Apply rechecks base | Pass |
| V Proportionate verification | Focused core and offscreen tests on captured replies; live sends are the lead's (steer: E 4 sends) | Pass |
| VI No unsupported claims | Mocks never reported as real models; tuning shown "not checked"; offline stand-in preset shown | Pass |
| VII Provenance, privacy | Profile text and request hashes recorded; no credentials read; send records name hashes and sizes | Pass |

Post-design re-check: unchanged (Pass). No complexity exceptions.

## Project Structure

### Documentation (this feature)

```text
specs/3602-mg-3602-proof-e-sentence-to-song-core/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/proof-e.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/brief.h            # Brief v1, profiles, local brief, interpreter/writer text, reply reader, compare
src/ai/brief.cpp
src/ai/brief_profiles.cpp                 # the two profiles as JSON text (data), hashed
include/midigenesis/ai/verbs.h            # + VerbInput::brief (Create only): the BRIEF block of the writer request
src/ai/verbs.cpp
include/midigenesis/orchestration/sentence_song.h   # the run: draft branch, sends, import, check, repair, keep, apply
src/orchestration/sentence_song.cpp
src/gui/brief_editor.h/.cpp               # Band, Feel, Form, Sound editor with marks and cost
src/gui/simple_compose_page.cpp           # Brief and Write in the main text box; offline Write from the brief
src/gui/ai_verb_panel.cpp                 # preview/confirm of the run's sends, Apply/Cancel of the kept chart
tests/core/test_proof_e_flow.cpp          # core.proof_e_flow
tests/gui/test_proof_e_gui.cpp            # test_proof_e_gui
tests/fixtures/proof-e/                   # captured replies (brief JSON, charts clean and with errors, repairs)
```

**Structure Decision**: core logic in mg_core (`ai/brief`, `orchestration/sentence_song`), window code only in `src/gui`;
CMake lists and test-audit rows follow the existing pattern (core tests in tests/core, offscreen GUI tests in tests/gui).

## Complexity Tracking

None.
