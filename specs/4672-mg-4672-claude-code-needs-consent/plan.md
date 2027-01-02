# Implementation Plan: Claude Code can't go online before its consent

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Eight rows in the address table of the network test, and a consent check inside the usage reading (ruling 660). The rest is built: this plan names where each rule stands and which test shows it.

## Technical Context

**Language**: C++20, Qt Test, no window | **Dependencies**: none new
**Storage**: none
**Testing**: `test_netpolicy` (the rows), `core.cli_send_guard` (the decision), and two existing tests with a stand-in for Claude Code
**Platform**: the same on Windows, Linux and macOS | **Project type**: tests and a small change of the usage reading
**Constraints**: no network, no real Claude Code, no consent file of the person
**Scale**: 8 rows; one small class and its four uses

## Research and design (kept here, the feature is small)

Where a call is refused without a consent:

| Rule | Place | Test |
|---|---|---|
| FR-001, the decision | src/ai/cli_send_guard.cpp, `decideSend`, first two refusals | core.cli_send_guard |
| FR-001, the send: asked at Send and again right before the start | src/qt/cli_studio_route.cpp, `send`, and src/qt/claude_cli_provider.cpp, `send` | test_claude_cli_studio_route, consentPerProjectVersionAndModel |
| FR-002, the batch | src/ai/factory/factory_run.cpp, `runFactory`, before the first usage reading | see the tasks |
| FR-003, the usage reading of the window | src/gui/cli_send_preview.cpp, `showEvent` and `pressSend` | test_cli_send_preview, nothingIsReadBeforeTheConsent |
| FR-005, a batch | src/ai/factory/factory_run.cpp, `askUsage`, the only place there that asks for a reading | core.factory_reset_wait, `approvals` |
| FR-005, the start itself | src/qt/cli_studio_route.cpp, `readUsage`, the last look before the start, asks `UsageConsent` | test_claude_cli_usage_reader, noConsentStartsNothing and noQuestionStartsNothing; core.cli_send_guard |
| FR-005, the window | src/gui/cli_send_preview.cpp, `readUsage` | test_cli_send_preview, aConsentTakenBackBeforeTheReadingStartsNothing |
| FR-004 | src/qt/netpolicy.cpp, `isNonPublicLiteral` | test_netpolicy, the 8 new rows |

- 172.16/12 is refused by two conditions that say the same (Qt's own question and the program's range). A planted fault has to take away both, otherwise nothing turns red.
- The send of a batch tells the lower part "there is a consent", because the batch checked its approval before (src/qt/factory_cli_route.cpp). So FR-002 rests on `runFactory` alone.
- `UsageConsent` (include/midigenesis/ai/cli_send_guard.h) holds the question of the thread that reads. The reader asks it itself, so its own waits and tries are covered too and no signature changes. Each caller sets the question; one that forgets it, or sets an empty one, gets a refusal (`consent.required`, the sentence of `decideSend`), so nothing is started (ruling 666). A test that reads the usage itself sets its yes with `ConsentGiven` (tests/qt/claude_cli_test_util.h). Rejected: a check in each caller, which the next caller can forget.
- No data model and no contract with the outside.

## Constitution Check

Offline by default and consent before the first call: unchanged, now with more rows. No Qt in the core. No attribution lines. Pass, also after the design.

## Project Structure

```text
tests/qt/test_netpolicy.cpp    endpointTable_data, the lines marked MG-4672
```

## How to check

The rows were written for rules that existed, so they were green from the start; they were never seen red. `test_netpolicy` and `core.cli_send_guard` passed in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. `test_claude_cli_studio_route` and `test_cli_send_preview` were not in that run.

`ctest --preset agent-ninja-release -R "^test_netpolicy$|^core.cli_send_guard$|^test_claude_cli_studio_route$|^test_cli_send_preview$"`. Fault patches (not run): `4672-no-172.patch` and `4672-no-multicast.patch` must turn new rows red, `4672-no-consent.patch` must turn `core.cli_send_guard` red.
