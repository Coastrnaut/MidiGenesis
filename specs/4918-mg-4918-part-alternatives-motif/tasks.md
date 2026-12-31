# Tasks: MG-4918 part alternatives can ask for motif continuity and a hard register

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/part-alternatives-options.md, quickstart.md
**Tests**: required (FR-007: a test and a plant per acceptance scenario). Plants live outside the repository in
C:/GIT/MidiGenesis-tmp/spec-handover/mg-4918/.

## Phase 1: Setup

- [ ] T001 Confirm the base: branch feat/mg-4918-part-alternatives-motif from integ/rolling c4f3744e99, and that edit::RegenSpec has motif, registerLow, registerHigh (include/midigenesis/generators/edit.h)

## Phase 2: Foundational

- [ ] T002 Add `bool motif = false;` and `std::optional<int> registerLow, registerHigh;` to arrange::AlternativesRequest in include/midigenesis/arrange/part_proposals.h ("unset = no register"; the library checks them)
- [ ] T003 Pass the three members to edit::RegenSpec in composeAlternatives in src/arrange/part_proposals.cpp

## Phase 3: User Story 1 - versions that carry on the hook and stay in range (P1)

**Goal**: the CLI reaches the library's motif and register choices. **Independent test**: equal event hash against the library.

- [ ] T004 [US1] Core oracle in tests/core_standalone/context_section_routes_check.cpp: composeAlternatives with motif, with register 60..67, and with both, equals edit::regenerateRegion on a copy with the same spec and seed (equal event hash); the register request differs from the context arm alone, and no new lead note in the region lies outside 60..67 (AS1, AS2)
- [ ] T005 [US1] Same file: composeAlternatives without --context but with motif or register gives regen.context_required; low above high and one bound only give regen.bad_register (AS3, AS4)
- [ ] T006 [US1] In src/cli/studio/studio_part.cpp cmdPartAlternatives: read `motif` (boolean), `register_low` and `register_high` (whole numbers via wholeNumber; otherwise studio.validation.part "--register-low and --register-high must be whole MIDI note numbers (0 to 127)")
- [ ] T007 [US1] In src/cli/studio/studio_part.cpp refusal(): keep regen.bad_register and regen.context_conflict with "; nothing was written" (FR-003)
- [ ] T008 [US1] In src/cli/studio/studio_part.cpp kAlternativesParams and the command description: add motif (boolean), register_low and register_high (string, minLength 1, maxLength 8) and `[--motif] [--register-low N --register-high N]` (FR-006)
- [ ] T009 [US1] New tests/cli/studio/part/motif_register_cli.cmake and its add_test cli.studio_part_motif_register in tests/cli/CMakeLists.txt (next to cli.studio_part_context_section): with --context and a register the version's hash differs from --context alone and repeats; --motif runs; the refusals keep their codes with exit 5 (regen.context_required without --context, regen.bad_register for 70..60 and for one bound, studio.validation.part for C4); a plain row has no new members, and the plain output equals the output of the same request run twice (AS1-AS4, AS6); one refusal runs without --dry-run on a project folder and leaves its proposal list empty (SC-003). In the core test, a default AlternativesRequest equals one with motif=false and no register (equal hash) (FR-005)
- [ ] T010 [US1] AS5 (regen.context_conflict) through the core in tests/core_standalone/context_section_routes_check.cpp: bars 1-3 after the bar-0 hook (pitches 60-72, 12 semitones) with motif and register 60..65 cannot hold the hook in any octave (src/generators/motif_context.cpp:89); composeAlternatives gives regen.context_conflict, as the library does; the same case through the CLI exits 5 with that code (tests/cli/studio/part/motif_register_cli.cmake, its song with a hook in bar 1)

- [ ] T014 [US1] The same bars and seed give the same notes as the comparison window's motif side (core.context_section_routes 1b; the ledger's AC-1; added 2026-12-31)

## Phase 4: Polish

- [ ] T011 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4918/: drop-register (composeAlternatives ignores the register: core.context_section_routes and cli.studio_part_motif_register red), drop-motif (motif not passed: core.context_section_routes red), codes-lost (refusal() without the two codes: cli.studio_part_motif_register red)
- [ ] T012 Build midigenesis_studio_core and mg_core_tests through the shared build; run `^(core\.context_section_routes|cli\.studio_part_motif_register|cli\.studio_part_context_section)$` and the CLI and studio suites; each plant turns its test red
- [ ] T013 Renew the generated lists (CLI reference, test-audit.tsv) in a separate last commit

## Implementation status (speckit-implement, 2026-12-25)

- T001: checked by reading include/midigenesis/generators/edit.h at c4f3744e99 (motif, registerLow, registerHigh present).
- T002-T010: written in a70b7fb540 (code), 47eca514ea (core test) and a813e6d25a (CLI test); not compiled or run yet, so
  left open until the shared build's logs show them.
- T011: the four plants are in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4918/ with README.txt; `git apply --check`
  passed for each on a813e6d25a. Whether each turns its test red is T012.
- T012, T013: wait for the shared build.
- The checklists/review.md items are left unticked for the outside judge.

## Dependencies

T001 → T002 → T003 → T004-T005; T006-T008 after T002; T009 after T006-T008; T011-T013 last.
Parallel: T004/T005 (core test) and T006-T008 (CLI) touch different files.

## Implementation strategy

One story; MVP is the whole story. The new visible wording (option descriptions, the usage message) is listed for the owner.
