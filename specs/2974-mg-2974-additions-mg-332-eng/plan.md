# Implementation Plan: The workspace command line works end to end offline (MG-2974)

**Branch**: `feat/r7-g090-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2974-mg-2974-additions-mg-332-eng/spec.md`

## Summary

A CMake script test drives the real `midigenesis_ws` executable through the offline chain create, info, compose,
history, merge preview and apply, promote preview, export (twice), validate and command, parses every answer as JSON
and checks its fields, the main head before and after each step, provider calls 0, byte-identical exports, and two
planted misuses. No product change is planned; a defect the chain finds is fixed as a named change.

## Technical Context

**Language/Version**: CMake 3.25 script (`cmake -P`), the C++ product unchanged

**Primary Dependencies**: none new; `string(JSON ...)` of CMake for parsing

**Storage**: a workspace folder in the test's binary directory, removed first

**Testing**: CTest `cli.ws.mg2974_offline_chain` (exit code judged; TIMEOUT 600)

**Target Platform**: Windows x64 of record; Linux and macOS dev (no shell specifics in the script)

**Project Type**: CLI end-to-end test

**Performance Goals**: the chain finishes in under 300 s on the agent machine (small form, 0 rounds)

**Constraints**: no provider, network or person; no new verb or output field; stays out of the studio command family

**Scale/Scope**: one script (~150 lines), one CMake block

## Constitution Check

- I Native toolchains: CMake script, no Python. PASS
- II Offline: compose runs the offline route; provider_calls asserted 0. PASS
- V Proportionate: one targeted end-to-end test with two planted misuses. PASS
- Others: no product change. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/2974-mg-2974-additions-mg-332-eng/     plan, research, data-model, contracts/chain.md, quickstart, tasks
tests/cli/ws_mg2974_offline_chain.cmake      the chain (first line cmake_minimum_required(VERSION 3.25))
tests/cli/CMakeLists.txt                     registration, guarded by TARGET midigenesis_ws
```

**Structure Decision**: next to the other `midigenesis_ws` script tests in tests/cli.

## Complexity Tracking

None.
