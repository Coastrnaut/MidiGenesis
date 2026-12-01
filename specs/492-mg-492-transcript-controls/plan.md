# Implementation Plan: MG-492 Transcript controls

**Branch**: `worktree-agent-afb2dbbf6867cc385` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/workspace/transcripts.h`): a `TranscriptPort` interface (settings, configure, list,
remove, removeAll, purgeExpired - no decrypt), `DirectTranscriptPort` (store) and `QueuedTranscriptPort` (MG-324
writer queue), and `workspaceExportExclusions()` = {`provider_transcripts`, `transcript_settings`} with the reason.
GUI (`src/gui/transcript_controls.{h,cpp}`): `TranscriptControlsDialog` (QDialog) with a keep checkbox, retention spin
box (1..365, initial 30), Apply, a read-only metadata table, Delete selected / Delete all / Delete expired behind a
replaceable confirmer (default modal question, "No" default), an explanation label (encryption for this Windows
account and computer, roaming-profile exception, export exclusion, prior copies in backups/exports, what deletion
keeps), and a status line. Every control has an object name, accessible name and description, mnemonic buddy labels
and a defined tab order. Studio wiring: a "Transcripts..." action in the existing Tools menu opens the dialog when a
workspace port is available (the workspace is not yet the studio's document - MG-327), otherwise it states that.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets, MSVC /W4 /WX
**Primary Dependencies**: MG-491 vault, MG-490 audit, MG-324 writer queue; mg_gui
**Testing**: `test_transcript_controls` (QtTest offscreen: default off, apply, list metadata without decrypt, delete
one/all/expired with confirm yes/no, keyboard reachability and accessible names, export exclusion text; SQLite
workspace with versions, a candidate, audit rows and DPAPI transcripts - after deletion all music, history, candidate
and audit rows remain); `core.transcript_vault_standalone` extended for the ports and exclusion list
**Constraints**: GUI never touches the database (governance.workspace_access); no decryption in the dialog

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: ports and exclusion list in core; dialog in mg_gui |
| V Test-first | Pass: red build |
| VI Honest | Pass: portability text matches S454 (roaming exception), residual copies stated |
| VII Privacy | Pass: metadata only; delete keeps provenance |
| Accessibility (section 4) | Pass: names, keyboard, focus (S337) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/transcripts.h, src/workspace/transcripts.cpp   (ports, exclusions)
src/gui/transcript_controls.h, src/gui/transcript_controls.cpp                 (dialog)
src/gui/mainwindow.cpp / mainwindow.h                                          (Tools action)
tests/gui/test_transcript_controls.cpp, tests/core_standalone/transcript_vault_check.cpp, tests/CMakeLists.txt
docs/round3/ux/capability-map.md, docs/guides/provider-operations.md, docs/round3/research/mg-492-transcript-controls.md
```
