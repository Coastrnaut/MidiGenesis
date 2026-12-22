# Implementation Plan: Outbound request guards (MG-1364)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

All mg_core, Qt-free, except one Qt test name alias for AC-6.

- **AC-1 keyed resend** (`src/ai/api_verb_route.cpp`, `include/midigenesis/ai/api_verb_route.h`): the open line written at
  `api_verb_route.cpp:242-262` gains `resend_key` (random 128-bit hex, written before the send). New
  `ApiVerbRoute::resend(projectId, callId, resendKey, text)` reads `openCalls(folder)` (`api_verb_route.h:81-83`),
  refuses `route.api.resend_not_uncertain` when the call has a closing line, `route.api.resend_no_key` when the key is
  missing or differs, `route.api.resend_used` when a line with `event` `resend` already names that key; otherwise writes
  a `resend` line (key, original call) and sends through the existing `send` path as a new call linked by
  `resend_of`. `send` keeps its behaviour; old open lines without `resend_key` are never resendable.
- **AC-2 payload declaration** (new `include/midigenesis/ai/payload_policy.h`, `src/ai/consent/payload_policy.cpp`):
  `PayloadDeclaration { std::set<PayloadField> fields; }` with fields System, Turns, Tools, OutputSchema, MaxTokens,
  Reasoning, Grammar (the serialised members of `StructuredRequest`, `provider.h:76-100`). `defaultPayloadDeclaration()`
  = all of them (today's behaviour). `declaredPayloadFor(role)` returns the default unless a table entry for that
  `RoleProfile::id` (`orchestration/role.h:24`) narrows it. `auditPayload(req, decl)` returns the set fields missing from
  the declaration. `PrivacyFilteredProvider::send` (`privacy.h:82`, `src/ai/consent/privacy.cpp`) runs it after
  `sanitizeRequest` and refuses with `privacy.payload_undeclared` naming the fields, before `inner_.send`. This covers every chain the provider factory builds (`src/qt/provider_factory.cpp:418`); a route that is handed a provider without that layer is a follow-up.
- **AC-3**: tool results are already redacted and capped by `sanitizeRequest` (`privacy.h:72-77`); a new test case plants a
  path, an e-mail and a key-like string in a tool result. Loopback guard: a Qt-free source scan test lists every
  `listen(` call under src/ (there are none today) and fails on any that does not pass a loopback address.
- **AC-4**: new `include/midigenesis/ai/intent_words.h` + `src/ai/consent/intent_words.cpp`: a fixed reviewed list of
  tempo and mood words and `intentConflicts(policy)` counting personal terms that are also on it. `RedactionReport`
  (`privacy.h:31-37`) gains `intentConflicts` (not part of `total()`, so existing counts are unchanged).
- **AC-5**: test of `decideFailover` (`failover_policy.h:42`) for 429, 402, 529, 500 with a key-file account active:
  `accountSwitchAllowed` false; 401/403 keep KeyFailover (MG-493).
- **AC-6**: alias test name for the existing Qt test `test_redirect_allowlist` (`tests/qt/CMakeLists.txt:680-683`).

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core; Qt only in the existing AC-6 test. **Storage**: calls.jsonl
gains optional `resend_key` and a `resend` event (additive). **Testing**: `api_verb_route_check`
(`tests/ai/budget/api_verb_route_check.cpp`, `tests/core/CMakeLists.txt:2137`), a new `payload_guard_check`
(`tests/ai/privacy/`), `failover_policy_check` (`tests/core_standalone/failover_policy_check.cpp`,
`tests/workspace/CMakeLists.txt:171-175`). **Constraints**: no provider calls; scripted providers. **Scale/Scope**:
about 6.5 h total; split proposed in spec.md.

## Constitution Check

- Qt-free core: all new code in mg_core. PASS.
- No silent resend: resend only on the person's request, with the key, once. PASS.
- Stored data replays unchanged: additive fields; old lines take the old route; default declaration = today. PASS.
- Mocks never count as real models; no metric rows; no GUI. PASS.

Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp       (AC-1)
include/midigenesis/ai/payload_policy.h, src/ai/consent/payload_policy.cpp (AC-2, new)
include/midigenesis/ai/privacy.h, src/ai/consent/privacy.cpp             (audit hook, intentConflicts)
include/midigenesis/ai/intent_words.h, src/ai/consent/intent_words.cpp   (AC-4, new)
tests/ai/budget/api_verb_route_check.cpp                                  (AC-1)
tests/ai/privacy/payload_guard_check.cpp                                  (AC-2, AC-3, AC-4, new)
tests/core_standalone/failover_policy_check.cpp                           (AC-5)
tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt                        (registrations)
```

## Complexity Tracking

Over 3 h: split into MG-1364a (AC-1), MG-1364b (AC-2, AC-3), MG-1364c (AC-4..6), as proposed in spec.md.
