# Implementation Plan: factory plan takes the unsent songs of an old run folder itself

**Branch**: `feat/mg-5386`, on top of `feat/mg-5375` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

`factory plan` gets the option `--unsent-from OLD`. It asks MG-5375's rule for the surely unsent songs of OLD and pins only these, with the old folder, in the new plan (`taken_from`). Every later command on the new folder uses only the pinned songs of the same song list.
The approval first writes a note into OLD (`taken-over.json`), under the claim that every run needs before it can start there, and only then stores itself. A run looks for the note before it starts anything and again right before each start.

## Technical Context

**Language/Version**: C++20; the factory core without Qt

**Primary Dependencies**: MG-5375 (`songGroups`), the runner's claim (`runner.lock.claim`), the approval (`writeConsent`)

**Storage**: a new optional key `taken_from` in `run.json` and `consent.json`; a new file `taken-over.json` in the old folder. Folders without them stay byte for byte as they are

**Testing**: the stand-in program, a planted route, and a child process that ends itself between the steps; no real send

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: command lines; the studio's Run page uses the same approval and run

**Performance Goals**: one more small file is read before each start

**Constraints**: no path that sends is added; no check sum of an existing plan changes; plain error texts

**Scale/Scope**: six source files, one guide section, two test programs

## Constitution Check

| Rule | Result |
|---|---|
| The core stays free of Qt and of the network | Pass: the plan, the note and the approval are core code |
| No silent resend, no send without approval | Pass: the new plan needs its own approval; the old folder loses the right to send |
| Durable before visible | Pass: the note is stored before the approval, each file in one step |
| Money: a doubt falls to the safe side | Pass: an unreadable note sends nothing; uncertain songs are never taken |
| Every feature with an id has a spec folder, tests first | Pass: red log at the test commit |
| New texts need the owner's yes | Open: listed in [contracts/command.md](contracts/command.md); the feature waits |

After the design: no change.

## Project Structure

```text
include/midigenesis/ai/factory.h        TakenOver, takenOver, takeOver, onlyPlanned; planRun and RunOptions: takenFrom
src/ai/factory/factory_guards.cpp       reading the note; groups and texts of MG-5375
src/ai/factory/factory_watch.cpp        writing the note under the claim
src/ai/factory/factory_run.cpp          the pin, the approval, the refusal, the last look
src/ai/factory/factory_interleave.cpp   every run is asked before the first start
src/cli/factory_batch_cli.cpp           --unsent-from, output of plan and status
docs/cli/README.md                      the guide
tests/core_standalone/factory_unsent_check.cpp      groups and texts with a note
tests/core_standalone/factory_take_over_check.cpp   plan, note, approval, stops, run, rerun (planted route)
tests/cli/factory/test_factory_way_on.cpp           the whole way with the stand-in program
```

## Order of work

Tests first (red), then the note and its reading, the plan, the approval, the refusals, the command, the texts, the guide.
