# Implementation Plan: Cache the stable song context, never the changing tail (MG-1368)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

1. `StructuredRequest` (`include/midigenesis/ai/provider.h:76-107`) gains
   `std::optional<std::size_t> stableContextTurn;` ("the last turn whose content stays the same across the calls of one
   conversation; never serialised; hashed only when cachePrefix is true").
2. A Qt-free helper `std::vector<std::string> cacheBreakpoints(const StructuredRequest&)` (new
   `include/midigenesis/ai/cache_marks.h`, `src/ai/provider/cache_marks.cpp`): empty unless `cachePrefix`; then
   "system" when system is non-empty, "tools" when tools exist, "turn:<n>" when `stableContextTurn` is set and
   `n < turns.size()`. One source for the body and the record.
3. `buildMessagesBody` (`src/qt/claude.cpp:74-125`): when the list holds "turn:<n>", the last content block of message
   n (the text block, or the last tool_result block when it has no text) gets `cache_control {"type":"ephemeral"}`.
   No other message is touched. The batch route uses the same builder (`src/qt/claude_batch.cpp:79`), so it follows.
4. `runToolLoop` (`src/ai/provider/toolloop.cpp:37`) sets `req.stableContextTurn = req.turns.size() - 1` when the
   caller left it unset and turns are non-empty, before the first call (`:80`), so the appended assistant and
   tool-result turns (`:168`, `:246-247`) are after it.
5. `requestHash` (`src/ai/consent/audit.cpp:100-106`) adds `"stable_turn"` only when cachePrefix and the turn are set,
   so hashes of runs with caching off are unchanged.
6. `AuditRecord` gains optional `cache` (`kAuditRecordOptionalFields`, `include/midigenesis/ai/audit.h:50`): set in
   `RecordingProvider::send` (`src/ai/consent/audit.cpp:335-352`) only when `req.cachePrefix` and the provider kind is
   "claude": {prefix:true, kind:"ephemeral", marked: cacheBreakpoints(req)}; written by `auditToJson` near
   `requested_model` (:147) and read back near :226, absent = no cache settings.

Replay: journal answers replace the call (`toolloop.cpp:86-89`) and are not re-marked; stored audits without `cache`
read as before.

## Technical Context

**Language/Version**: C++20. **Dependencies**: mg_core (helper, tool loop, audit), mg_qt (Claude body).
**Testing**: new `tests/qt/test_mg1368_stable_context_body.cpp` (MG-1330's `tests/qt/test_cache_prefix_body.cpp` unchanged) with a 3-call conversation body set and
the planted tail marker; new Qt-free `tests/ai/privacy/mg1368_cache_record_check.cpp` for the audit field (a test-local
ModelProvider reporting kind Claude, isMock true). Registered in `tests/privacy_provider_r7.cmake`.
**Constraints**: at most 4 breakpoints (3 used); no change with caching off. **Scale**: about 1.5 h, no split.

## Constitution Check

- Qt-free core: helper, tool loop and audit changes in mg_core. PASS.
- Old records and bytes unchanged with caching off (FR-005). PASS.
- No provider call in tests; mocks labelled. PASS. No metric rows, no GUI. PASS.

Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/provider.h, cache_marks.h (new), audit.h
src/ai/provider/cache_marks.cpp (new), toolloop.cpp
src/ai/consent/audit.cpp
src/qt/claude.cpp
tests/qt/test_mg1368_stable_context_body.cpp, tests/ai/privacy/mg1368_cache_record_check.cpp
tests/privacy_provider_r7.cmake
```
