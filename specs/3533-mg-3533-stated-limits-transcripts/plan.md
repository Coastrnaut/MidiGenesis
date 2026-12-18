# Implementation Plan: Product limits are stated, and deleted transcripts are gone (MG-3533)

**Branch**: `feat/mg-3529-3533-docs` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

(1) Apply rows E2 and E3 to `docs/guides/privacy-security.md` ("Nothing before you accept" item; the list of what
MidiGenesis cannot see) and E4 and E5 to `docs/guides/professional.md` (introduction; "Recover song" choices), and
record the reason for E7 in [research.md](research.md). (2) Add one test case `deletedTextIsInNoWorkspaceFile` to
`tests/gui/test_transcript_controls.cpp` (CTest `test_transcript_controls`): a SQLite workspace on disk in a temporary
folder, two versions of a song, transcripts saved through the file's test cipher (`CountingCipher`, stored form
`"TEST" + reversed text`) holding a planted phrase; every file of the folder is read and searched for the stored and
plain forms before deletion (at least one hit) and, after "delete all" through the dialog and closing the store, again
(no hit); the reopened workspace has the same head version, history length and stored score.

## Technical Context

**Language/Version**: Markdown; C++20 test code only (Qt Test, offscreen)
**Primary Dependencies**: existing `test_transcript_controls` target (links `mg_workspace_qt`, Qt Sql)
**Storage**: a `QTemporaryDir` workspace folder (database plus the files SQLite creates beside it)
**Testing**: `test_transcript_controls`, `docs.jargon_check`, `docs.guide_privacy_security`, `docs.guide_ai_composer`
**Target Platform**: all three platforms (the test cipher needs no Windows protection)
**Project Type**: documentation plus a test case
**Performance Goals**: the case adds well under a second
**Constraints**: no product code change; a hit after deletion is reported to the lead, not fixed here
**Scale/Scope**: 4 guide sentences, 1 test case (~60 lines)

## Constitution Check

- VII (privacy): the test proves deletion leaves no copy in the workspace files. Pass.
- V (honest verification): the search is shown to work by a hit before deletion; the guide sentences state what was
  not tested (power cut, short connections, person checks). Pass.
- Qt-free core: test is in the Qt GUI tests; `mg_core` untouched. Pass.
- Docs cap: no new docs file. Pass.

## Project Structure

```text
docs/guides/privacy-security.md          # E2, E3
docs/guides/professional.md              # E4, E5
tests/gui/test_transcript_controls.cpp   # new case deletedTextIsInNoWorkspaceFile
```

No data model or contracts.

## Phase 0 and 1

See [research.md](research.md) and [quickstart.md](quickstart.md).
