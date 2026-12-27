# Implementation Plan: A denied answer is never kept

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

Two changes, both needed: (1) the factory pushes validation before the two record layers, so they see the denial; (2) the shared
transcript builder keeps no answer text, part text or tool-call arguments when the response was denied by isolation, because
validation moves the denied text into `refusedText`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `ValidatingProvider` and the chain builder (src/qt/provider_factory.cpp:25-55, :464-503); `keptTranscript`
(src/ai/consent/audit.cpp:457), the one builder used by the chain audit (:615) and by the song's transcript hook
(src/gui/mainwindow.cpp:320); `StructuredResponse` (include/midigenesis/ai/structured.h)

**Storage**: none new; less is written

**Testing**: QtTest with scripted mock adapters only: tests/qt/test_response_isolation_chain.cpp (new transcripts-on cases),
test_provider_factory.cpp, test_claude_cli_provider.cpp, test_pairwise_judge_chain.cpp (layer order)

**Target Platform**: all three; the song transcript part runs where a cipher exists

**Constraints**: Qt-free core for the builder change (src/ai is core); clean answers byte-identical

**Scale/Scope**: about 15 source lines, 4 test files, 1 guide paragraph

## Design (read at the copy's commit)

- **Layer order**: in the chain builder, push `validation` right after the layers below the records and before `persistent_audit`
  (:477) and `audit` (:500). The reported list becomes `audit, persistent_audit?, validation, private_gate, ...`. The budget layers stay
  below validation, so a denied call's usage is still booked (MG-489).
- **Denial mark**: validation sets a new response field, `isolationDenied = true`, on the response it builds (:41-50). A field is used
  rather than matching code prefixes, because `provider.malformed` is also used by other layers.
- **Pre-send refusal** (spec FR-008): validation also marks a refusal from `validateRequest` (:34), for example `refusedBeforeSend =
  true`; both record layers then write the failure fields and no transcript.
- **Builder**: `keptTranscript` leaves `responseText`, `partText` and `toolCalls` empty when `isolationDenied` is set; the request side,
  stop reason and usage stay. `redactionAltered` stays false for it.
- **Audit record**: with the record layer outside, a denial arrives as `r.ok == false`, so the record takes the failure fields
  (audit.cpp:604-608) and no response hash; no other change.
- **Guide**: docs/guides/ai-composer.md:1236 "The outermost layer of every provider chain checks each response" becomes "A layer just
  inside the audit checks each response"; :1246 keeps "A denied response's content is not used, sent on or recorded".

## Constitution Check

- II Qt-free core: the builder change is in src/ai with no Qt. Pass.
- VII Privacy: less kept; nothing new sent. Pass.
- Mocks never count as real models: tests use scripted adapters only. Pass.

## Project Structure

```text
include/midigenesis/ai/structured.h          # isolationDenied field
src/qt/provider_factory.cpp                  # layer order; set the mark
src/ai/consent/audit.cpp                     # builder keeps no denied text
tests/qt/test_response_isolation_chain.cpp   # transcripts-on cases
tests/qt/test_provider_factory.cpp, test_claude_cli_provider.cpp, test_pairwise_judge_chain.cpp   # order
docs/guides/ai-composer.md                   # MG-489 paragraph
```

## Complexity Tracking

None.
