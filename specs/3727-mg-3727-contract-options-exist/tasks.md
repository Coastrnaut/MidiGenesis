# Tasks: Every contract option exists in the tool (MG-3727)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md

## Phase 1: Foundational

- [X] T001 Add `contract_options_commands.cpp` to mg_evidence_lib sources in tools/evidence/CMakeLists.txt and register `contractOptionsCommands()` in tools/evidence/commands.cpp

## Phase 2: User Story 1 - a contract cannot name a missing option (P1)

- [X] T002 [US1] Implement `contract-options --specs DIR [--known FILE]`: read `DIR/*/contracts/*.md` sorted, fenced blocks (``` or ~~~), `mg_evidence` lines plus indented continuations, longest command match (two words first), skip lines whose first word starts with `--`, options against value/list/flag options plus `json` and `help`, raw commands counted only, in tools/evidence/contract_options_commands.cpp
- [X] T003 [US1] Findings (contract relative to DIR, `mg_evidence`, command, option or `-` for an unknown command, line), result `mg.evidence.contract_options/1`, text lines, exit 5 `evidence.validation.contract_option`, exit 2 without `--specs`, exit 3 for an unreadable folder or list, in tools/evidence/contract_options_commands.cpp
- [X] T004 [US1] Planted test: good line passes; missing option fails naming the tool and option; unknown command fails; a known entry turns a finding into known; an unused entry is stale, in tests/evidence/contract_options/test_contract_options.cpp

## Phase 3: User Story 2 - the current tree passes (P1)

- [X] T005 [US2] Known list (format `contract<TAB>command<TAB>option<TAB>reason`, `#` comments) in tools/evidence/contract_options_known.txt, holding only gated folders' historical drift
- [X] T006 [US2] Tree test on `${PROJECT_SOURCE_DIR}/specs` with the known list, exit 0; register `evidence.contract_options_planted` and `evidence.contract_options_tree` in tests/evidence/CMakeLists.txt
- [X] T007 [US2] Run the check on the tree; fix drift of ungated contracts in code; list gated drift with reasons

## Phase 4: Polish

- [X] T008 Build mg_evidence and the test; run `evidence.contract_options_*`; the midigenesis follow-up is reported to the lead for the ledger notes at record time

## Dependencies

T001 before T002; T002-T003 before T004-T007.
