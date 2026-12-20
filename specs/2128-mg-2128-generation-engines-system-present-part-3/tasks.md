# Tasks: Engine rule report (MG-2128)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/engine-rules.md, quickstart.md
**Tests**: requested by the acceptance criterion (`backlog.cap_0509b.ac01_rule_labels_and_violation_rates`).

## Phase 1: Setup

- [X] T001 Register `engine_rules_check` (links mg_core) and the CTest `backlog.cap_0509b.ac01_rule_labels_and_violation_rates` (pass text `engine_rules_check: OK`, TIMEOUT 600) in tests/generators/CMakeLists.txt
- [X] T002 Add the dropped-list row for the new test, sorted, in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T003 Declare `RuleLevel` (Hard, Soft; names "hard", "soft"), `EngineRule`, `RuleMeasure`, `RuleReport`, `engineRules`, `measureRules`, `renderRuleReport`, `validateRuleReport`, `formatRuleReport` in include/midigenesis/generators/engine_rules.h

## Phase 3: User Story 1 - the rule list (P1)

**Independent test**: every built-in engine lists labelled rules; register guarantee follows the 11-semitone rule; drum engines have no pitch rules.

- [X] T004 [US1] Implement `engineRules` in src/generators/engine_rules.cpp in the order span, positive_duration, velocity_range, register, scale, strong_beat_chord_tone, no_unison_overlap ("register, scale and strong_beat_chord_tone omitted for drum and percussion roles"; register guaranteed iff pitched and high - low >= 11)
- [X] T005 [US1] Rule-list cases in tests/core_standalone/engine_rules_check.cpp: every built-in engine on its catalogue fixture input; narrow register (not guaranteed); drum engine

## Phase 4: User Story 2 - per-render measurement (P1)

**Independent test**: planted list gives exact counts; every guaranteed rule shows 0 violations and checked > 0 on every non-empty catalogue render; bad reports refused.

- [X] T006 [US2] Implement `measureRules`, `renderRuleReport`, `validateRuleReport` (`rules.no_rules`, `rules.unlabelled`, `rules.unmeasured`, `rules.bad_rate`) and `formatRuleReport` in src/generators/engine_rules.cpp
- [X] T007 [US2] Measurement cases in tests/core_standalone/engine_rules_check.cpp: planted 8-note list (2 off-scale, 1 off-register), empty render, chordless context, catalogue sweep with guaranteed 0 violations, three planted bad reports refused, catalogue fingerprints unchanged for a sample engine before and after a report

## Phase 5: Polish

- [X] T008 Build `mg_core_tests`; run `^backlog\.cap_0509b\.ac01_`
- [X] T009 Interface index and test-honesty checks (no new schema literal, CLI command or MCP tool)

## Dependencies

T001-T003 first; T004 before T006; T005 and T007 share one file (sequential).

## Implementation strategy

MVP = US1 (labelled list); US2 adds measurement and validation.
