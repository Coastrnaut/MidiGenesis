# Implementation Plan: No proxy bypass, local reading of the sentence, budgeted role calls (MG-1365)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

- **AC-1 (Qt transport, `src/qt`)**: `AllowlistEntry` (`include/midigenesis/qt/netpolicy.h:23-28`) gains
  `bool useSystemProxy = false`, saved by `src/qt/netpolicy.cpp:205-215` as `"use_system_proxy"` only when true (old
  settings unchanged, missing = false). `PolicyDecision` (`netpolicy.h:44`) gains `useSystemProxy`, set when the
  admitted entry has it. In `guardedPostJson` (`src/qt/llm.cpp:310-350`) the line at :348 becomes: NoProxy unless
  `decision.useSystemProxy` (loopback always NoProxy). `GuardedHttpResult` (`include/midigenesis/qt/llm.h:80`) gains
  `viaSystemProxy`; `StructuredResponse` (`include/midigenesis/ai/provider.h:157`) gains `viaSystemProxy` (not
  serialised to providers), copied by the Claude and compatible adapters, and `AuditRecord`
  (`include/midigenesis/ai/audit.h:91`) writes `"via_system_proxy": true` only when set. The redirect rule
  (`ManualRedirectPolicy`, llm.cpp:345) is unchanged. `plainHttpGet` (llm.cpp:200-213) is already NoProxy.
- **AC-2 (mg_core)**: `prepareBrief` (`src/orchestration/sentence_song.cpp:155-167`) calls `br::localBrief(sentence)`
  (`include/midigenesis/ai/brief.h:129`) first and fills a new `PreparedSend::localShare` {explicit fields, total
  fields = `briefFields().size()`, sentence chars}. `sendBrief` (sentence_song.cpp:169) refuses `proof_e.no_local_read`
  when `localShare` is absent, and writes one `mg.local_share/1` line (counts only) beside the run's send records before
  `sendOnce`. The interpreter text is unchanged.
- **AC-3 (mg_core, MCP studio)**: `studio_roles.cpp:170-235` reads a new `output_budget` parameter (tokens, 0 = off,
  1..65536) and `min_tool_tokens` (default 128) and sets `opts.outputBudgetTokens` / `opts.minToolCallTokens`
  (`include/midigenesis/ai/toolloop.h:82-87`, MG-1954). Off = today's bytes.

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core (AC-2, AC-3); mg_qt transport (AC-1). **Storage**: one
optional settings key; one new log line kind. **Testing**: Qt test `test_redirect_allowlist` family
(`tests/qt/CMakeLists.txt:680-686`) gains a proxy case with a fake proxy on 127.0.0.1; `proof_e_flow_check`
(`tests/core/test_proof_e_flow.cpp`, `tests/core/CMakeLists.txt:2347-2351`); `final_turn_check` for the budget
(`tests/core_standalone/final_turn_check.cpp`). **Constraints**: loopback fakes only; `MG_NO_LIVE_CALLS` stays on.
**Scale/Scope**: about 3 h.

## Constitution Check

- Qt-free core: AC-2/AC-3 in mg_core; AC-1 in the Qt transport only. PASS.
- Offline and egress: tightens egress (fewer paths); no new host. PASS.
- Replay: interpreter text unchanged; old settings read as off; budget off by default. PASS.
- No metric rows; GUI toggle is a split. PASS.

Post-design: PASS.

## Project Structure

```text
include/midigenesis/qt/netpolicy.h, src/qt/netpolicy.cpp, include/midigenesis/qt/llm.h, src/qt/llm.cpp   (AC-1)
include/midigenesis/ai/provider.h, include/midigenesis/ai/audit.h, src/ai/... audit writer                (AC-1 record)
src/orchestration/sentence_song.cpp (+ its header)                                                       (AC-2)
src/mcp/studio/studio_roles.cpp                                                                          (AC-3)
tests/qt/..., tests/core/test_proof_e_flow.cpp, tests/core_standalone/final_turn_check.cpp
```

## Complexity Tracking

GUI split: the "use this computer's proxy" checkbox on the AI settings page (`src/gui/ai_settings_page.h`) goes to the
studio window slot.
