# Implementation Plan: The key shape is checked at every write of a Claude key

**Branch**: `fix/mg-4060-key-shape` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4060-mg-4060-key-shape-checked-at-every-write/spec.md`

## Summary

The full check of MG-1300 (`keyShapeIssue`) exists in the Qt-free core, but only the connect dialog uses it. Three weaker
copies (Qt layer, key file, key ring) check length and characters only. The three copies are joined to the full check, and
the Qt credential layer gets one write step and one read step for Claude keys. Every route calls them.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; Qt 6 Core and Widgets for the studio routes

**Storage**: the credential store of the platform through its existing seam; no format change

**Testing**: CTest: one Qt-free check program, one Qt test without windows, one offscreen studio test, one in-process
command test; stores in memory, synthetic values

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application with command line

**Performance Goals**: none; the check reads at most 512 characters

**Constraints**: mg_core stays Qt-free; no network in any test; no key text in messages, logs or test output

**Scale/Scope**: 5 store writers, 2 key file routes, 2 commands, 4 readers

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | pass: plain C++; the macOS and Linux stores are not changed |
| II Local-first core | pass: the check is in mg_core and sends nothing |
| III Safe integrations | pass: a foreign secret no longer reaches a provider |
| IV MIDI | not touched |
| V Honest verification | pass: one test per route, planted fault, by-hand plants named in tasks |
| VI No unsupported claims | pass: the check is about shape; validity stays with "Test key" |
| VII Privacy | pass: messages are fixed sentences without the value |

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4060-mg-4060-key-shape-checked-at-every-write/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/key-shape.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_connect.h      validateClaudeKey (reason codes cred.*), new hosts in the comment
src/ai/provider/claude_connect.cpp           the check and the host list
src/ai/keys/key_ring.cpp, keyfile.cpp        their validators call validateClaudeKey
include/midigenesis/qt/credentials.h         validateClaudeApiKey, writeClaudeKey, readClaudeKey
src/qt/credentials.cpp                       the two steps; makeCredentialSource reads through readClaudeKey
src/qt/ai_account.cpp, key_ring_vault.cpp, claude_connect_service.cpp, providersettings.cpp
src/gui/panels.cpp, ai_connection.cpp        Save key; the reason for a stored value that is not usable
tests/support/wrong_claude_keys.h            the 16 values, one list for all tests
tests/core_standalone/claude_key_shape_check.cpp
tests/qt/claude_key_writes_check.cpp
tests/gui/claude_key_routes_check.cpp
tests/cli/studio/keys/key_shape_commands_check.cpp
```

**Structure Decision**: no new module. The rule lives in the core beside the connect check; the store access lives in the
Qt credential file that all studio routes already use.

## Results

Batch P, integration tree `integ/w1-batch-p` (gated as fb5dd0b012); full logs in C:/GIT/MidiGenesis-tmp/batch-p-logs/.

- Build: two test corrections in batch P (cde1d2b82e/1decc452e2: the first refused entry read with `.asArray().at(0)`, the
  connection looked at with a fresh configuration; 7ee6378540: the gate's allowlist first, the old-settings check filters the
  'did not move' line). Then mg_core_tests, mg_qt_tests and mg_studio_tests built with rc 0.
- Clean run (pt1.log): the 12 tests of `^backlog\.mg_4060\.` passed; again with the neighbours (T015, evidence/after.log):
  28 of 28, and backlog.cap_0014.ac01..ac03 3 of 3.
- Planted faults in the product (all-plants.patch, one variable at a time; plant-k4060A..F.log). `us1_no_write_around` reads
  the sources and fails whenever any plant is applied (control too), as designed; the others:
  - A `MG_PLANT_4060_A` (`validateClaudeKey` keeps the length rule only; T014 a): 11 of 12 fail.
  - B `MG_PLANT_4060_B` (the account service's Replace with `validateApiKey`; T014 b): us1_write_routes, us1_settings_page.
  - C `MG_PLANT_4060_C` (Models panel saveApiKey straight to the store; T014 c): us1_models_panel.
  - D `MG_PLANT_4060_D` (the vault with `validateApiKey`; T014 d): us1_write_routes, us1_keys_panel.
  - E `MG_PLANT_4060_E` (`readClaudeKey` with `validateApiKey`, so `makeCredentialSource` hands the value out; T014 e):
    us2_stored_value_never_sent, tokens_and_rollback, us2_stored_value_named.
  - F `MG_PLANT_4060_F` (the claude.com hosts left out of the address rule; US3): 11 of 12 fail.
- The plants were taken back and `git diff` was empty before the final tip.

## Complexity Tracking

None.
