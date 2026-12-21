# Tasks: MG-2965 FluidSynth additions: proofs and a render evidence report

**Input**: spec.md, plan.md, research.md (proof table R3), data-model.md, contracts/render-evidence.md

## Phase 1: Setup

- [ ] T001 Declare RenderFingerprint, RenderEvidence, renderFingerprintSha256 and renderEvidence in include/midigenesis/export/render_evidence.h per contracts/render-evidence.md

## Phase 2: Foundational

- [ ] T002 Implement renderFingerprintSha256 (each float's 4 bytes little-endian, sha256Hex over the buffer) in src/export/render_evidence.cpp

## Phase 3: User Story 1 - a render can be shown to be reproducible (P1)

Independent test: test_render_evidence slots freshSynthIsReproducible, carriedOverSynthIsNotReproducible, plantedBackendIsNotReproducible, oscillatorHasNoSoundFont, renderErrorPassesThrough.

- [ ] T003 [US1] Write the failing test tests/unit/test_render_evidence.cpp: stand-in table with a fresh newSynth (equal fingerprints, reproducible, SoundFont name/sha/licence), shared stand-in (phase carries over: not reproducible, reason text), planted backend changing one sample on its second render, oscillator (no SoundFont), unavailable backend (error code passed through), JSON schema and key order
- [ ] T004 [US1] Implement renderEvidence (two renders, nameFor, soundFont(), "reproducible == (first.sha256 == second.sha256 && first.frames == second.frames)", reason "the second render differs from the first") and RenderEvidence::toJson in src/export/render_evidence.cpp

## Phase 4: User Story 2 - every AC-1 promise is proved by a named test (P1)

- [ ] T005 [US2] Add the slot manifestRefusesApprovalWithoutLicence (empty and "unknown" licence: soundfont.bad_entry; with a licence: accepted) to tests/unit/test_render_evidence.cpp
- [ ] T006 [US2] Check each test slot named in research.md R3 exists in tests/unit/test_fluidsynth_backend.cpp and tests/qt/test_fluidsynth_loader.cpp

## Phase 5: Polish

- [ ] T007 Re-run `cmake --preset windows-msvc-ninja` (new files), build test_render_evidence, test_fluidsynth_backend, test_fluidsynth_loader, mg_core_tests and mg_repo_check through the token, and run the quickstart regex
- [ ] T008 Regenerate the interface index if mg.render_evidence/1 is indexed (MODE=write, then MODE=check prints "0 defects") and commit tests/resources/generated/reference/interfaces/interface-index.json
- [ ] T009 Confirm no golden or default output changed (diff limited to the files of plan.md); delete RESUME.md

## Dependencies

T001 -> T002 -> T003 -> T004; T005 after T003; T006 independent [can run any time]; T007 after T004/T005; T008 after T007; T009 last.
MVP: Phase 3.
