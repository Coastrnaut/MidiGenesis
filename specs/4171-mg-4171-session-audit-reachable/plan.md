# Implementation Plan: The session audit redacts tool calls and says when it redacted anything (MG-4171 part A)

**Branch**: `fix/mg-4171-session-audit` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`RecordingProvider::send` (src/ai/consent/audit.cpp:384-394) keeps `r.toolCalls` as received and sets
`redactionAltered = responseText != r.text`. The fix redacts every string value of each kept tool call input with
`redactSurfaceText` (the MG-3474 shared redaction), adds the request's tool calls and tool results to the kept request
text in the clarified line form, and sets the flag when the answer text or any tool call input changed under redaction
(what a replay serves; analysis A1). Hashes, field lists and the format version stay as they are.

**Change of 2026-12-23** (branch `fix/mg-4170-4171-together`): the recorder had its own walk over a tool input. It checked
each string without its name, so `{"password": "..."}` stayed in clear and the flag false. The send path's walk
(MG-660, src/ai/consent/privacy.cpp) knows the credential names. It becomes the public `redactJson` (privacy.h) and the
recorder's copy is deleted, so the kept tool call, the kept request line and the sent request use one rule.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core only (`mg::Json`, `redactSurfaceText`); no Qt in the change
**Storage**: none new (the in-memory `SessionAudit`; files only through the existing MG-180 serialiser)
**Testing**: Qt Test harness over the core library: `test_audit` (tests/unit, globbed by tests/qt/CMakeLists.txt:17-23)
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library (composition core)
**Performance Goals**: one extra pass over each tool input (bounded by the provider's answer size); not measured
**Constraints**: Qt-free core; no network; `kAuditTranscriptFields` and `kAuditFormatVersion` unchanged
**Scale/Scope**: at most kMaxAuditRecords (1000) records per session

## Reachability (lead working practice "user's way")

No person can reach the audit transcript today (spec, AC-1 decision): no product code sets `auditTranscript` or a
persistent audit port. A test the person's way therefore does not exist for this part; part B (AC-2) brings the way and
its test. This part's proof is the core recorder test.

## Constitution Check

- II Local-first, Qt-free core: change stays in mg_core. Pass.
- V Proportionate verification: core tests for every FR; no build or run now (lead instruction, machine at 100%); the
  run is owed to the combined build (tasks T007). Pass with that note.
- VII Privacy: the change removes private text from a kept surface. Pass.
Post-design: unchanged.

## Project Structure

```text
specs/4171-mg-4171-session-audit-reachable/  spec, plan, research, data-model, contracts/, quickstart, checklists/, tasks
include/midigenesis/ai/privacy.h             redactJson: the one rule for a tool call input (sent and kept)
src/ai/consent/privacy.cpp                   redactJson (was private to sanitizeRequest), used by sanitizeRequest
src/ai/consent/audit.cpp                     redacted tool calls, request text lines, flag (no walk of its own)
include/midigenesis/ai/audit.h               AuditTranscript comments (flag meaning, tool calls redacted)
docs/guides/ai-composer.md                   "Transcripts and replay": a password field in a tool call counts as redacted
tests/unit/test_audit.cpp                    test cases (US1-US3), every credential name, equality with the send path
tests/qt/test_audit_replay.cpp               the saved file, read back byte for byte
tests/cli/studio/roles/replay_tool_results_check.cpp  the written file of a recorded role session (step 4)
```

## Test regex

`^(test_audit|test_audit_replay|test_privacy|test_mg3474_redaction_parity|core\.r6_tool_result_redaction|core\.r6_studio_(provider_select|consent_flag|no_fallback)|core\.mg4170_replay_tool_results)$`

Planted fault: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4171-names-not-checked.patch (the recorder's old walk) turns
`test_audit`, `test_audit_replay` and `core.mg4170_replay_tool_results` red.

## Complexity Tracking

None.
