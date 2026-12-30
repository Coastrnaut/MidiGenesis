# Implementation Plan: The bridge's parent ends the bridge after refusing an over-long line

**Branch**: `feat/g18-small-faults-2` (MG-5342) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

The parent's server gets one more state: refused. In it, it reads and drops what arrives, and closes the connection when the bridge has left or
one second has passed.

## Technical Context

C++20, Qt 6 Network (a local socket, no network). Test tree only: library `mg_cli_bridge`. No new dependency, nothing stored. Testing: Qt Test.

## Constitution Check

Principles I to V: pass (offline; core untouched; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002 | `tests/tools/cli_bridge/bridge_host.cpp` (`BridgeHostServer::poll`) | a line over the bound, whole or not yet ended, is answered once; the buffer is emptied and the refused state begins |
| FR-002 | the same | in the refused state: drop what arrives, close after one second or when the bridge has left; then `poll` returns false |
| FR-003 | the same | the other paths stay |

## Project Structure

`specs/5342-mg-5342-bridge-parent-ends-on-long-line/` (spec, plan, research, contracts/long-line.md, quickstart, tasks, checklists);
`tests/tools/cli_bridge/bridge_host.{h,cpp}`; `tests/qt/test_cli_bridge_host.cpp`. There is no data-model.md: nothing is stored.
