# Implementation Plan: The connect test reads its practice key back first

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Two checks between the store and the preflight in `preflightProbeStopsBeforeDispatch`, tests/qt/test_real_validation_connect.cpp.

## Technical Context

Qt test, offscreen, practice key and store in memory, no network, no product change.

## Constitution Check

No real key, no sending, no key text in a message. Pass, also after the design.

## How to check

`ctest --preset agent-ninja-release -R "^test_real_validation_connect$"`. Fault patch (not run): `5221-store-gives-nothing.patch` must end the test with the sentence about the store.
