# Tasks: The final documents (manual volumes)

**Input**: `specs/1100-mg-1100-14-final-documents/` (plan, spec, research, data-model, contracts/docs-commands.md, quickstart)
**Tests**: the command check self-test (planted negatives) is written before the volumes.
**Start rule**: parked; implement only after the next release candidate, the X06 closeout, MG-1097 qualification and
MG-1099's dispositions. Never delete or archive the parked plan or this folder (MG-1099 amendment 002).

## Phase 1: Setup

- [ ] T001 Confirm the parked plan and this spec folder are untouched by any wave (FR-012); record the qualified candidate SHA and the MG-1099 count record in use; confirm the new-file budget (at most 9) in specs/1100-mg-1100-14-final-documents/plan.md divergence note (no FR/SC change)

## Phase 2: Foundational (command check)

- [ ] T002 Write the `-DSELF_TEST=ON` mode of cmake/docs_commands.cmake: it writes its planted inputs into OUT (stale command, invented MCP tool, unbacked "verified" label, publication claim, digest mismatch) and requires each to fail
- [ ] T003 Implement cmake/docs_commands.cmake per contracts/docs-commands.md: run `sh`/`powershell` blocks under `offline-probe watch --deny-loopback` on a clean temporary profile, validate `mgl` blocks, look up MCP tool names in the registry, recompute composer digests, refuse labels "verified", "qualified", "tested with" without a MG-1097 area id; print `docs commands: ok=<n> failed=<n> sha=<sha>`; never add it to any CMakeLists.txt, test preset or gate step (FR-004, FR-011)
- [ ] T004 If a separate docs CI job exists on the base, add one step running the self-test and the check; otherwise run both by hand on the candidate and keep the output with the MG-1098 documentation evidence (never a product CI, test-preset or gate step)

## Phase 3: User Story 1 - First song (P1) MVP

- [ ] T005 [US1] Rewrite the first-song section of README.md (install, offline first song, listen, export MIDI) with `sh`/`powershell` blocks and `text` output blocks
- [ ] T006 [US1] Write docs/user-guide.md (Compose, Listen, Explore, Shape, Export; offline default, consent and announced fallback; real DAW steps; troubleshooting) with a `## Sources` section from MG-1099's merge rows
- [ ] T007 [US1] Run the check over README.md and docs/user-guide.md on the candidate; fix until failed=0

## Phase 4: User Story 2 - Composer volume (P2)

- [ ] T008 [US2] Write docs/composer-guide.md (recipes, scope controls, theory, engines, song and album strategy), each example with version, seed, steps and printed MIDI sha256; quality labels only with a MG-1097 area id (FR-005)
- [ ] T009 [US2] Run the check over docs/composer-guide.md; fix until failed=0

## Phase 5: User Story 3 - Reference (P2)

- [ ] T010 [US3] Write docs/reference.md (MGL, CLI, MCP, file formats in prose; generated catalogs stay build outputs) (FR-006)
- [ ] T011 [US3] Run the check over docs/reference.md; fix until failed=0

## Phase 6: User Story 4 - Engineering and testing (P2)

- [ ] T012 [P] [US4] Write docs/engineering.md (architecture, build, platforms, experiment kit, release and packaging, security)
- [ ] T013 [P] [US4] Write docs/testing.md and fold the prose of the test, script and example READMEs into it; leave fixtures read by tests as data (FR-008)
- [ ] T014 [US4] Run the engineering build/test blocks in MG-1052's disposable clean checkout through the build and test tokens; run MG-1052's docs-absent candidate to show no product read (FR-007, SC-004)
- [ ] T015 [US4] Delete the folded READMEs only after their readers are gone and MG-1099's wave approves each path

## Phase 7: User Story 5 - Research guide and remaining volumes (P3)

- [ ] T016 [P] [US5] Write docs/research-guide.md pointing to research's files (paper, AssertionOutline, study protocol, evidence register) with internal status and the owner-authorization rule; edit no research file (FR-010)
- [ ] T017 [P] [US5] Write docs/history.md (one section per round with commit SHAs and ledger id ranges) and docs/samples.md (shipped samples and how to open them)
- [ ] T018 [US5] Check all links in the research guide offline with MG-1053's link check

## Phase 8: Polish

- [ ] T019 Confirm each new volume ends with a `## Sources` section listing its MG-1099 merge rows (FR-009); run MG-1053's count check: total at most 39 and at most 9 new files from MG-1100 (SC-002); record the reserve slot as unused or the lead's reason
- [ ] T020 Hand the documentation check result to MG-1098 for the documentation `docs_check` row

## Dependencies

Phase 2 before all stories; stories are independent of each other; T015 waits for MG-1099 waves; T020 last.

## Parallel examples

T012, T013, T016 and T017 (different files).

## Implementation strategy

MVP: the command check plus README and user guide (US1). Then the other volumes. Commit after each task.
