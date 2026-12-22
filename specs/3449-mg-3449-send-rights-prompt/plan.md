# Implementation Plan: Ask the person to confirm they may send imported or third-party tracks

**Branch**: `feat/g-scope-checks` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3449-mg-3449-send-rights-prompt/spec.md`

## Summary

An AI verb request learns, when it is prepared, whether the song it carries is imported (`source` metadata
`smf-import` or `song-text-import`, the MG-1060 marker read by `mg::readFromFile`). Pressing Send on an imported
request opens a separate rights question in the verb panel (default No). A Yes puts a confirmation (the request text
sha256, the statement version, the time) on the request. Every verb transport first runs one Qt-free check: an imported
request without a matching confirmation is refused with `send.rights_unconfirmed` before any provider call. The Claude
API and Claude Code transports then write one `mg.send_rights/1` line to `send-rights.jsonl` in their per-song record
folder before handing the request to their route; a write failure refuses the send (`send.rights_record_failed`). Own
songs take no new branch: request text, call records and consent records stay byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)

**Primary Dependencies**: mg_core (Qt-free: `ai/verbs`, `core/provenance_rights`, `core/json`, `core/platform`
durable append); Qt 6 Widgets only in `src/gui` (panel question and transports)

**Storage**: one JSON line per confirmation in `send-rights.jsonl` beside the route's call records (Claude API:
`<folder>/projects/<projectKey>/`; Claude Code: the transport's project folder)

**Testing**: CTest. `core.send_rights` (mg_core_tests runner, Qt-free, scripted mock provider) and the offscreen GUI
test `test_send_rights` (mg_studio_tests glob, scripted mock provider, temporary folders)

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: none beyond one hash compare and one durable append per imported send

**Constraints**: Qt-free core; no network in tests; no silent default (default answer No); no automatic resend; no new
Alt shortcut

**Scale/Scope**: 1 new core header and source, 4 small edits in existing files (verbs.h/verbs.cpp, ai_verb_panel,
api_verb_transport, cli_verb_transport, ai_verb_transport.h), 2 tests

## Constitution Check

- **I Native toolchains**: CMake presets only; no new tool. PASS.
- **II Local-first, Qt-free core**: the classification, the check and the record line are in mg_core with no Qt and no
  network. PASS.
- **III Safe optional integrations**: adds a refusal before provider calls; never a fallback or switch. PASS.
- **IV MIDI correctness**: no MIDI output changes. PASS.
- **V Proportionate verification**: one core test with planted faults (check removed, wrong hash, write failure) and one
  GUI test over the real panel and transports with a scripted mock. PASS.
- **VI Honest claims**: nothing claims legal clearance; the record states only the person's answer. PASS.
- **VII Provenance, privacy**: the record holds hashes, origin, statement version, route label and time; no notes, no
  request text, no key. PASS.
- **Studio 2.0 rules**: save before send (the record is durable before the route runs); no resend; no silent fallback.
  PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3449-mg-3449-send-rights-prompt/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/send-rights.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/send_rights.h     # new: Material, Confirmation, codes, checkSend, recordLine, appendRecord, question text
src/ai/consent/send_rights.cpp           # new (mg_core glob)
include/midigenesis/ai/verbs.h           # VerbRequest gains material and rights (no change to text)
src/ai/verbs.cpp                         # buildVerbRequest sets material from the song
src/gui/ai_verb_panel.{h,cpp}            # rights question on Send (runner seam for tests)
src/gui/ai_verb_transport.h              # ModelProviderVerbTransport runs the check
src/gui/api_verb_transport.cpp           # check, then record after consent, before route send
src/gui/cli_verb_transport.cpp           # check, then record before the preview opens
tests/ai/send_rights_check.cpp           # new core test (core.send_rights)
tests/core/CMakeLists.txt                # registration
tests/gui/test_send_rights.cpp           # new offscreen GUI test (glob-registered)
```

**Structure Decision**: the rule lives in the existing consent folder `src/ai/consent/` (mg_core); the GUI only asks.

## Complexity Tracking

No violations.
