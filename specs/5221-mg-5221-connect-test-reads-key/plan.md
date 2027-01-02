# Implementation Plan: The connect test reads its practice key back first

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Two checks between storing the practice key and the first preflight in `preflightProbeStopsBeforeDispatch`: the store gives something back, and it is the same text. Each has its own sentence that names the store.

## Technical Context

**Language**: C++20, Qt Test, no window | **Dependencies**: none new
**Storage**: the practice store of the test tool, in memory only since MG-4831; the made-up key has the prefix MidiGenesis/test/
**Testing**: the changed test itself, `test_real_validation_connect`
**Platform**: the same test on Windows, Linux and macOS, no platform code | **Project type**: test only
**Performance**: one read from memory
**Constraints**: no real key, nothing sent, no key text in a message
**Scale**: 5 lines in one file

## Research and design (kept here, the feature is small)

- The comparison is a yes or no check with a fixed sentence, not the comparison that prints both texts: that one would show the key in the log (FR-003).
- The cleaning up is set before the key is stored, so a failure of the new check also removes it.
- Test and preflight use the same store as long as no other store was put in place for the tool (`setCredentialStore`); this test file never does that. So reading back asks the store that the preflight asks.
- Alternative considered: try again when the key isn't there. Rejected, see the clarifications.
- Alternative considered: a clearer message in the preflight itself. Rejected, it would change program code (FR-005).
- No data model and no contract with the outside: nothing is stored or shown to a person.

## Constitution Check

Offline by default: nothing is sent. Keys: only a made-up one, in memory, never in a message. No Qt in the core: no core file is touched. No attribution lines. Pass, also after the design.

## Project Structure

```text
tests/qt/test_real_validation_connect.cpp    preflightProbeStopsBeforeDispatch, the block marked MG-5221
```

## How to check

The check was written without a red run before it. `test_real_validation_connect` passed in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. That shows the good case (scenario 1) only; scenarios 2 and 3 have no run yet.

`ctest --preset agent-ninja-release -R "^test_real_validation_connect$"`. Fault patch (not run): `5221-store-gives-nothing.patch` must end the test with the sentence "did not give back the mock key". There is no patch for "another text".
