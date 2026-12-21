# Implementation Plan: Proposals never change the song, fixed role tools (MG-2588)

**Branch**: `feat/g-critique-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`RoleToolSession` remembers the tool definitions of its first `clientTools` call. The role's budget guard, the last core
layer before the provider, asks the session before every send whether the request still carries that list; a different
list is refused with `orch.role.tools_changed` and nothing is sent. The strict tool loop already refuses calls outside
the list (`tool.unknown`). A new check program walks the studio registration table for commands with the side effect
"propose", runs each until it stores a proposal and compares the main branch before and after.

## Technical Context

**Language/Version**: C++20, no Qt | **Dependencies**: MG-611 role tool session, MG-174 tool loop, MG-684 catalogue,
MG-688 role run, MG-3596 chart patch and repair | **Storage**: none new | **Testing**: `backlog.r8_315.ac01` and
`backlog.r8_315.ac02` (mg_core_tests) | **Constraints**: scripted models only, no network, no new tool | **Performance**:
one comparison of at most 16 definitions per request

## Constitution Check

- II Qt-free core: the change is in the core and the check program. PASS.
- V Honest verification: every propose command must reach a stored proposal; a planted command proves the check can fail. PASS.
- Human control: proposals wait for the person; no table, class or limit changes. PASS.
- Provider safety: refusals happen before sending; no resend, no switch. PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_tool_session.h, src/orchestration/roles/role_tool_session.cpp
src/orchestration/roles/role.cpp
tests/cli/studio/roles/propose_only_check.cpp, tests/cli/studio/roles/roles.cmake
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```
