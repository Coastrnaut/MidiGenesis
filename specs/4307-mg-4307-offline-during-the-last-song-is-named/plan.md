# Implementation Plan: Offline chosen during the last song of a batch is named as the reason (MG-4307)

**Branch**: `feat/mg-4307-offline-last-song-named` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4307-mg-4307-offline-during-the-last-song-is-named/spec.md`

## Summary

The end of a song asks the network mode whether or not a further song waits, and the text depends on how many songs are left. The budget layer of a connection gets a question of its own, "does the network mode refuse this address now?",
and asks it when a wait was ended by a cancel. A test of `s5a` closes the gap that MG-4227 wrote down.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6

**Primary Dependencies**: none new

**Storage**: none new; the status file of a run gets another code and text in this case

**Testing**: CTest: tests/gui/test_factory_ask.cpp, tests/core_standalone/factory_run_check.cpp, tests/core_standalone/provider_budget_check.cpp, tests/gui/test_studio_chain_live_network.cpp,
tests/cli/studio/critique/critique_s5a_ws_check.cpp, tests/cli/factory/test_factory_auto_usage.cpp (kept)

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop studio and command line over a Qt-free core

**Performance Goals**: none; one more look at the stored mode per missing reading and per ended wait

**Constraints**: mg_core stays Qt-free; command-line batches unchanged; 0 automatic repeats

**Scale/Scope**: 4 source files, 5 test files, 1 guide page

## Constitution Check

- II, offline core: both rules live in the core; the mode is asked through a function that the Qt side gives. PASS.
- III, safe integrations: nothing more is sent than today; no repeat is added. PASS.
- V, honest verification: stand-ins only; what cannot happen in the studio today is said in the spec. PASS.
- VI, backward compatibility: records and codes stay; `factory.usage_unsettled` stays for a reading that is missing for another reason. PASS.
- VII, privacy: no new data. PASS.
- Studio 2.0: the song is stored before the ending is formed, as today. PASS.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4307-mg-4307-offline-during-the-last-song-is-named/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/endings.md
└── checklists/requirements.md, reasons.md
```

### Source Code (repository root)

```text
src/ai/factory/factory_run.cpp                              the look at the mode after a song; the text by the number of songs left
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp     the question about the network mode; asked when a wait ends by a cancel
src/qt/provider_factory.cpp                                 answers this question from the current network settings of the chain
docs/guides/ai-composer.md                                  one sentence
```

**Structure Decision**: no new module.

## Complexity Tracking

None.
