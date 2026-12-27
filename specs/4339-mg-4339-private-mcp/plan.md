# Implementation Plan: Connected assistants get nothing of a marked song (MG-4339)

**Branch**: `spec/mg-4303-private-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4339-mg-4339-private-mcp/spec.md`

Shared documents, not repeated here: [research](../4303-mg-4303-private-marks/research.md), [data model](../4303-mg-4303-private-marks/data-model.md),
[marks](../4303-mg-4303-private-marks/contracts/private-marks.md), [send gate](../4303-mg-4303-private-marks/contracts/send-gate.md),
[tests and planted faults](../4303-mg-4303-private-marks/contracts/route-tests.md), [the person's way](../4303-mg-4303-private-marks/quickstart.md).

## Summary

The song server checks once, in the common entry for tools and resources, before any other check. Tools without song content are on a short list; every other tool
counts as one with song content. The file server looks for the fixed line whenever it lists, opens or uses a plan file.

## Technical Context

As in the [plan of MG-4303](../4303-mg-4303-private-marks/plan.md): C++20, Qt 6 for window and provider chain, CTest, no new dependency, no database table. The marks are read again at every call, so no new start of the server is needed.

## Constitution Check

Checked before and after the design; no violation. I and II: no new toolchain, core parts without Qt or network. III and VII: less leaves the program, and a
refusal starts nothing else. IV: MIDI bytes don't change. V: each test has a planted fault with a named log, stand-in providers only. VI: public texts change with
MG-4342 in the same batch.

## Project Structure

| File | Change |
|---|---|
| `src/mcp/protocol/server.cpp`, `include/midigenesis/mcp/server.h` | one question before each tool and resource |
| `src/mcp/resources.cpp` | the same for resources and their list |
| `src/cli_ws/mcp_main.cpp` | gives the server the source of the bound song's marks |
| `src/mcp/workspace.cpp`, `src/mcp/tools/workspace_tools.cpp` | the fixed line in plan files: not listed, not opened, session refused |
| `tests/mcp/private_marks_mcp_check.cpp` | every tool and resource of the running list, over stdio |

## Complexity Tracking

Nothing to justify.
