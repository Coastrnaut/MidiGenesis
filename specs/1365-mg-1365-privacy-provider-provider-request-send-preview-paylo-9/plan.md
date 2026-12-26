# Implementation Plan: No proxy bypass, local reading of the sentence, budgeted role calls (MG-1365)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

- **AC-1 (Qt transport, `src/qt`)**: no product change (lead ruling 2026-12-24 for research R161, spec FR-001). The passed rule
  is `requestGoesDirect` (`src/qt/netpolicy.cpp`), read by `guardedPostJson` (`src/qt/llm.cpp`): this computer and an approved
  LAN server go direct; an approved remote host keeps this computer's proxy settings. This feature adds the tests, with
  HTTPS_PROXY and HTTP_PROXY pointing at a stand-in proxy on this computer. Redirects are still never followed. A per-provider
  proxy option is not built; it is parked for the owner.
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
new log line kind. **Testing**: Qt test `test_redirect_allowlist` family
(`tests/qt/CMakeLists.txt:680-686`) gains a proxy case with a fake proxy on 127.0.0.1; `proof_e_flow_check`
(`tests/core/test_proof_e_flow.cpp`, `tests/core/CMakeLists.txt:2347-2351`); `final_turn_check` for the budget
(`tests/core_standalone/final_turn_check.cpp`). **Constraints**: loopback fakes only; `MG_NO_LIVE_CALLS` stays on.
**Scale/Scope**: about 3 h.

## Constitution Check

- Qt-free core: AC-2/AC-3 in mg_core; AC-1 in the Qt transport only. PASS.
- Offline and egress: egress unchanged; no new host. PASS.
- Replay: interpreter text unchanged; no settings change; budget off by default. PASS.
- No metric rows; no GUI part. PASS.

Post-design: PASS.

## Project Structure

```text
tests/qt/test_local_compatible.cpp                                                                       (AC-1, tests only)
src/orchestration/sentence_song.cpp (+ its header)                                                       (AC-2)
src/mcp/studio/studio_roles.cpp                                                                          (AC-3)
tests/qt/..., tests/core/test_proof_e_flow.cpp, tests/core_standalone/final_turn_check.cpp
```

## Complexity Tracking

None. A per-provider proxy option and its settings control are parked for the owner.
