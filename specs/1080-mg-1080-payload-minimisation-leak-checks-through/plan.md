# Implementation Plan: Payload minimisation and leak checks through the F10 scanner

**Branch**: `round8/mg-1078-1101-paidroute` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1080-mg-1080-payload-minimisation-leak-checks-through/spec.md`

## Summary

1. **`boundedRedacted(text, maxBytes, secrets)`** (Qt-free, `include/midigenesis/ai/privacy.h` neighbour
   `include/midigenesis/ai/record_text.h`, `src/ai/record_text.cpp`): `redactText` with the session secrets, then a cut at
   `maxBytes` on a UTF-8 boundary (`text.h` helpers), withheld marker passed through. Used by every record writer of the
   paid route instead of `redactText(...).substr(0, n)` (today's cut can split a character).
2. **Developer tool record writers** (`tests/tools/real_validation.cpp`): one `recordText()` helper wrapping (1) with
   the run's session secrets (the key-ring session's masked key list is not available as text; the registered
   `registerSessionSecret` list is used) for wire result `failure_message` (400), `request_id` (128), `result.json`
   error and message fields, checkpoint answer text, stage evidence and refusal reasons (2000), console messages that
   echo provider text.
3. **Requests**: the brief text and tool-result text of the developer tool pass `redactText` before they enter a request
   (the composition context already does through `context_scope.cpp`); `WindowContextProvider` and the production stage
   builders get the same rule. No machine metadata is added (checked by the recorder).
4. **Spy request recorder** (extends MG-1078's spy): in tests, every request reaching a mock adapter is copied (system,
   turns, tool results) to an in-memory list readable via `mgrv::recordedRequests()`.
5. **Leak-check helper** (`include/midigenesis/ai/leak_check.h`, `src/ai/leak_check.cpp`, Qt-free): `scanText(text)` ->
   list of {line, kind} using `secretscan::redactPatterns`' report counts per line (secrets, e-mails, paths) plus the
   listed session secrets; `scanTree(dir)` in the Qt test walks files of the out/work folders only.
6. **Audit and adapters**: `src/ai/audit.cpp` and `src/workspace/provider_audit.cpp` already redact; their bounded
   fields move to (1); `src/qt/claude.cpp`/`src/qt/llm.cpp` failure messages get `redactText` after `redactSecrets`
   (paths and e-mails too), tested offline.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core scanner (MG-1031), Qt Core in the tool/adapters
**Storage**: none new | **Testing**: core `leak_check_check` (CTest `core.record_text_bounds`, `core.leak_check`);
Qt mock `test_real_validation_leaks` (cases requests, records, long, adapters); regression `core.secret_scan_*`,
`unit.test_privacy`, `test_real_song_production`
**Target Platform**: Windows x64 (record), Linux, macOS | **Project Type**: core library + developer tool
**Performance Goals**: 1 MB message redacted and bounded < 2 s Release | **Constraints**: scanner grammar unchanged;
fake values built by concatenation; no network objects; no source literal shaped like a key (the `test_credentials`
source guard)
**Scale/Scope**: ~150 lines core, ~120 lines tool, ~500 lines tests (~4 h)

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Offline core (helpers Qt-free, no I/O in core helpers) | PASS |
| V Test-first (planted values in every field, negative long inputs) | PASS |
| VII Privacy (minimised requests, redacted bounded records) | PASS |

Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/record_text.h, src/ai/record_text.cpp   (new)
include/midigenesis/ai/leak_check.h, src/ai/leak_check.cpp     (new)
src/ai/audit.cpp, src/workspace/provider_audit.cpp, src/qt/claude.cpp, src/qt/llm.cpp (bounded/redacted fields)
tests/tools/real_validation.{h,cpp}                            (recordText, request redaction, recorder)
tests/core_standalone/leak_check_check.cpp, tests/qt/test_real_validation_leaks.cpp (new)
```

## Complexity Tracking

None.
