# Implementation Plan: A call that was never sent costs nothing in the audit export

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

`exportAudit` asks `failedBeforeSending`, the rule of the spending limits, with the kind, code and status of the record. `cliEndedAfterStart` excludes Claude Code when it may have run.

## Technical Context

C++20, Qt-free. Output: two optional members of the export, `not_sent` for a call and `not_sent_calls` for a group.

## Decisions

- The record isn't extended with "the request had left": that mark is in memory only, and the code of Claude Code already says it for the cases in doubt.
- A stop "before request" is known only from a message that the audit doesn't store. Only `budget.cancelled` counts as not sent.

## Constitution Check

No network, no Qt in the core, no content in the export. Pass, also after the design.

## Project Structure

```text
src/ai/consent/audit.cpp                            neverSent, the call and the group
tests/ai/audit/audit_export_identity_check.cpp      part not_sent
tests/privacy_provider.cmake                        registration
```

## How to check

`ctest --preset agent-ninja-release -R "mg5035|r8_37[34]|audit"`. Fault patches (not run): `5035-unknown-again.patch`, `5035-doubt-is-free.patch` must turn `backlog.mg5035.not_sent_costs_nothing` red.
