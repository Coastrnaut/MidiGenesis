# Implementation Plan: Studio sends leave a trace before they start

**Branch**: `feat/night-group-1` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

The trace exists (MG-5228). This feature records and says that a whole answer of Claude Code couldn't be saved.

## Technical Context

**Language/Version**: C++20; Qt 6 in src/qt and src/gui. **Testing**: QtTest with the stand-in tests/tools/fake_claude_cli.cpp. **Target Platform**: all three. **Storage**: one field in `calls.jsonl`.

## Design

| Requirement | Where | Change |
|---|---|---|
| FR-019, record | `keepCliReplyAndStream` in src/qt/cli_studio_route.cpp | after both files were tried: `reply_saved: false` when a whole text came (answer or kept reply), it wasn't denied and `replyPath` is empty |
| FR-019, panel | `runPreview` in src/gui/cli_verb_transport.cpp | `replyStoreFailed` for the same case, for a finished and a stopped send |
| FR-022 (waits) | `openCliCalls` and its text in src/qt/cli_studio_route.cpp; `answerKept` of the transport | in the branch's last commit set |

## Constitution Check

- No automatic resend, no new send: pass. Mocks only: pass. Qt-free core untouched: pass. No request or answer text in the record: pass.

## Project Structure

```text
src/qt/cli_studio_route.cpp, src/gui/cli_verb_transport.cpp
tests/qt/test_claude_cli_mg4067_reply_kept.cpp, tests/gui/test_verb_reply_kept.cpp
```

## Complexity Tracking

None.
