# Implementation Plan: A call that was never sent costs nothing in the audit export

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

The export asks `failedBeforeSending`, the rule of the spending limits, with the kind, code and status number of the audit record. `cliEndedAfterStart` excludes Claude Code when its program may have run. The code of FR-001 to FR-004 exists (commit bdfd47e30d); FR-005 and FR-006 are still to be built.

## Technical Context

**Language/Version**: C++20, Qt-free core library

**Primary Dependencies**: none new

**Storage**: reads a session audit file; the record format isn't changed

**Testing**: CTest, `backlog.mg5035.not_sent_costs_nothing` in `tests/ai/audit/audit_export_identity_check.cpp`

**Target Platform**: Windows x64 (record); Linux and macOS build the same source

**Project Type**: desktop app with a command line

**Performance Goals**: none; one lookup for each record

**Constraints**: same audit, same bytes; an export without such a call keeps its bytes

**Scale/Scope**: one rule, two output entries; later one more reader of the same rule

## Research (Phase 0; kept here, the feature is small)

- **Decision**: reuse `failedBeforeSending`. **Why**: the limits already free the reserved money by it. **Alternative**: a list of codes in the export; it would drift.
- **Decision**: ask `cliEndedAfterStart` first. **Why**: whether the request had left is kept in memory only, and an audit record holds just the code. **Alternative**: a new field in the record; it doesn't help older audits.
- **Decision**: of the stops, only `budget.cancelled` counts as not sent. **Why**: the other proof, "before request", stands in a message that the audit doesn't store.

## Design (Phase 1; kept here)

Output of `studio audit export`, lines and result alike:

| Place | Entry | Value | Written |
|---|---|---|---|
| line of a call | `not_sent` | true | only for a call that was never sent; `usd` is then 0 |
| line of a group | `not_sent_calls` | whole number above 0 | only when the group has such a call |
| `cost` (session total) | `basis` of the call | `known`, `usd` 0 | always (FR-005, not built) |

The tokens of such a call stay "unreported" in `tokens.unreported_calls` and `unavailable`: no usage was reported, which is true.

FR-005: `auditCostReview` in `audit_cost.cpp` has its own copy of the cost rule. The shared question must be asked there too, best by one function for both, so that they can't differ again.

FR-006: the row of `audit export` in `docs/cli/README.md` and the output description in `studio_audit.cpp` say today when `usd` is 0 or null and don't name this case. A sentence about money needs the owner's yes first.

## Constitution Check

II: no network, no Qt in the core, same bytes for the same input. V: an ordinary test, and fault patches because it is about money. VII: no content in the export. Pass before and after the design; no exception needed.

## Project Structure

```text
src/ai/consent/audit.cpp                            neverSent, the call and the group (done)
src/ai/consent/audit_cost.cpp                       the session total (open)
src/cli/studio/studio_audit.cpp, docs/cli/README.md the description (open)
tests/ai/audit/audit_export_identity_check.cpp      part not_sent
tests/core_standalone/mg3080_audit_cost_check.cpp   the session total (open)
tests/privacy_provider.cmake                        registration
```

## How to check

`ctest --preset agent-ninja-release -R "mg5035|r8_37[34]|audit"`; expected: all green. Fault patches, not run, in `MidiGenesis-tmp/closeout/plants-small/`: `5035-unknown-again.patch` and `5035-doubt-is-free.patch`; each must turn `backlog.mg5035.not_sent_costs_nothing` red.
