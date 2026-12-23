# Implementation Plan: The brief part says where it saved a reply that was not used

**Branch**: `feat/locks-follow-up` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4046-mg-4046-brief-refused-reply-location/spec.md`

## Summary

Both routes already return the path of the saved reply to the window. The brief part drops it, because the core only takes the text. The panel now
notes path and text state of each reply of one press on "Send once", and adds the last one to the message when nothing can be applied. A button opens
its folder.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (the brief part, the adapter of the Claude Code route)

**Storage**: none new; the files are those of MG-3588, MG-3939 and MG-4067

**Testing**: CTest: `test_verb_reply_kept` (both routes, stand-ins for the AI), `test_proof_e_gui` (offscreen)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: one check per reply whether its file is there

**Constraints**: no change to requests, to the record of the run or to the core; the path is on the screen only

**Scale/Scope**: 2 source files with one header, 2 test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: nothing is sent; the button opens a local folder. PASS
- III. Modular engines: the core is not touched. PASS
- IV. MIDI correctness: no note, controller or time is changed. PASS
- V. Proportionate verification: both routes, every kind of failure, one planted fault per criterion. PASS
- VI. No unsupported claims: a path is shown only when the file is there. PASS
- VII. Provenance, privacy: the path is not written to any record; the reply is not shown or copied. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4046-mg-4046-brief-refused-reply-location/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/saved-reply-message.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/brief_editor.{h,cpp}           # notes the replies of a send, message, button
src/gui/cli_verb_transport.cpp         # the path also for a stopped send
tests/gui/test_verb_reply_kept.cpp     # both routes
tests/gui/test_proof_e_gui.cpp         # failures, repairs, missing files, button
```

**Structure Decision**: existing files; no new target.

## Complexity Tracking

None.
