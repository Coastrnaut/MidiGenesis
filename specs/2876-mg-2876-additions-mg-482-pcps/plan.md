# Implementation Plan: Failover requests pass the same destination and consent checks (MG-2876)

**Branch**: `feat/r7-g001-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Every provider request goes through the guarded transport (`guardedPostJson`, MG-139/MG-170), which judges the destination and
the resolved addresses on each call. The key-file account failover (`AccountFailoverProvider`, MG-172) re-sends through the same
adapter, so its request should be judged again; no test proved it. This feature adds that test and a proof table for AC-2..AC-5.

## Technical Context

**Language/Version**: C++20, Qt 6 (test only) | **Testing**: QtTest program `test_failover_destination` (tests/qt glob,
mg_studio_tests), `tests/support/mock_http_server.h` on 127.0.0.1 | **Constraints**: fake keys, planted resolver (no real name
lookup), no product code change | **Platform**: Windows x64 (Qt tests run offscreen)

## Constitution Check

- Offline default and consent: the test tightens proof; only loopback mock servers. PASS
- Qt-free core untouched. PASS
- No goldens changed; no new product interface. PASS

## Project Structure

```text
tests/qt/test_failover_destination.cpp   # new: three scenarios of spec User Story 1
```

**Structure Decision**: one test file, following the `Rig` of tests/qt/test_key_file.cpp (key file with three fake accounts,
account-aware credential source) and the counting resolver of tests/qt/test_allowlist_no_bypass.cpp.

## Complexity Tracking

None.
