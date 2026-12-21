# Implementation Plan: Sent effort and served model joined per call

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2620-mg-2620-sent-effort-served-model-per-call/spec.md`

## Summary

`mg::ai::StructuredResponse` gains `sentEffort` (never serialised to a provider). The Claude Messages adapter
(src/qt/claude.cpp) sets it to its configured effort on every result after `guardedPostJson` (the body was handed to
the transport); the OpenAI-compatible local adapter (src/qt/llm.cpp) sets it to `req.reasoning` on every result after
its body was handed over. `AuditRecord` gains `effortSent`, written by `RecordingProvider` from the answer (bounded to
16 printable characters) and serialised as `effort_sent` (string, or null) in `auditToJson`, read back by the audit
reader (absent = null), and listed in `kAuditRecordFields` and docs/guides/privacy-security.md ("Recorded fields").
The backlog test `backlog.r8_347.ac01` is a Qt-free check through `RecordingProvider` with a scripted provider; the
adapters get one new Qt test each case in a new test program.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (audit, response type); mg_qtsupport (adapters)

**Storage**: the audit JSON (new field)

**Testing**: `backlog.r8_347.ac01` (mg_core_tests `sent_effort_audit_check`); `test_sent_effort_adapters` (mg_qt_tests,
loopback MockHttpServer); existing `core.provider_ops`, `docs.audit_fields`, `core.r6_pin_model`, `test_claude_messages`,
`test_local_compatible`, `test_audit_replay`

**Target Platform**: Windows x64 record; Linux/macOS development

**Project Type**: desktop studio, CLI and audit tooling with a Qt-free core

**Performance Goals**: n/a

**Constraints**: request hash unchanged; no request text added; mg_core Qt-free; loopback mocks only

**Scale/Scope**: 5 product files, 1 doc file, 2 tests

## Constitution Check

I PASS (C++). II PASS (core change is data only). III PASS (no new contact; adapters only report). IV n/a. V PASS
(scripted provider and loopback mocks). VI PASS. VII PASS (no prompt or key text; bounded value). Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/provider.h        # StructuredResponse::sentEffort
include/midigenesis/ai/audit.h           # AuditRecord::effortSent, kAuditRecordFields += effort_sent
src/ai/consent/audit.cpp                 # write, read, stamp
src/qt/claude.cpp                        # report configured effort after hand-over
src/qt/llm.cpp, include/midigenesis/qt/llm.h   # report request reasoning after hand-over
docs/guides/privacy-security.md          # Recorded fields list
tests/core_standalone/sent_effort_audit_check.cpp
tests/qt/test_sent_effort_adapters.cpp
tests/privacy_provider.cmake
```

**Structure Decision**: existing audit and adapter files.

## Complexity Tracking

None.
