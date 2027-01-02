# Implementation Plan: Claude Code can't go online before its consent

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Eight rows in the address table of tests/qt/test_netpolicy.cpp. The rules are in src/qt/netpolicy.cpp (`isNonPublicLiteral`), the consent before the start in src/ai/cli_send_guard.cpp (`consent.required`).

## Technical Context

Qt test without a network. No product change.

## Constitution Check

Offline by default and consent before the first call: unchanged, now with more rows. Pass, also after the design.

## How to check

`ctest --preset agent-ninja-release -R "^test_netpolicy$|cli_send_guard|consent_asked_once"`. Fault patches (not run): `4672-no-172.patch` (the private-use question and the 172.16/12 term together), `4672-no-multicast.patch` must turn the new rows red, `4672-no-consent.patch` the consent test.
