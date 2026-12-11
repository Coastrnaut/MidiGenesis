# Tasks: Release documentation build (wave 6) (MG-1182)

**Input**: `specs/1182-mg-1182-release-documentation-build-wave-6/` (spec, plan, research, data model,
contracts/docs-release.md, quickstart)
**Start condition**: PARKED until rc.2 and the owner's unpark, after the subsystem waves; MG-1172, MG-1173 and MG-1181
recorded pass. Tests are requested by the spec (planted fixtures, SC-002, SC-003). All work stays in the locked docs
environment; nothing here is a CMake target, CTest, preset or gate step.

## Phase 1: Setup

- [ ] T001 Create `manual/release-allowlist.tsv` with a header and the starting `blocked` rows: `out/r6-holdout`, `MidiGenesis-holdout-backup`, `.autonomy/evidence`, `MidiGenesis-out`, `.claude/`, the credential store locations named in the product's credential code, and `out/`
- [ ] T002 Create the fixture folder `manual/_env/fixtures/release/` with one sub-folder per case of T013

## Phase 2: Foundational

- [ ] T003 Add the `release` step and its options (`--version V`, `--pdf`; version form "`vMAJOR.MINOR.PATCH` with an optional `-rc.N`", otherwise `RELEASE_BAD_VERSION` and exit 2) to `manual/_env/docs.py`
- [ ] T004 Add release settings (warnings as errors, version and commit stamp on every page, build date = release commit time, sorted file order) in `manual/_env/conf_release.py`

## Phase 3: User Story 1 - A versioned HTML manual for one release (P1)

**Independent test**: the clean fixture builds with 0 warnings and 0 broken internal links; two builds are byte-identical.

- [ ] T005 [US1] Build HTML into a staging folder inside `build/manual/release/` and move it to `build/manual/release/<version>/html/` only with no findings (`RELEASE_WARNING`, `RELEASE_BROKEN_LINK`) in `manual/_env/docs.py`
- [ ] T006 [US1] Refuse to run without `tests/fixtures/wave_audits/release-<version>.tsv` carrying the statement `0 unmapped obligations` and a release record line naming the passing gate (`RELEASE_NO_AUDIT`), reading files only, in `manual/_env/docs.py`
- [ ] T007 [US1] List external links in `build/manual/release/<version>/report.txt` without following them, in `manual/_env/docs.py`

## Phase 4: User Story 2 - Nothing private leaves in the release documents (P1)

**Independent test**: each planted private-path fixture fails before any release output is written.

- [ ] T008 [US2] Read `manual/release-allowlist.tsv` (rows "`allow`", "`cleared`" with owner words, time (EST) and session, "`blocked`") and refuse pages outside the allowlist or linked excluded pages (`RELEASE_NOT_ALLOWED`) before writing output, in `manual/_env/docs.py`
- [ ] T009 [US2] Refuse any page whose source text or link targets contain a blocked path as plain text (`RELEASE_BLOCKED_PATH`), and research links not marked `cleared` (`RELEASE_UNCLEARED_RESEARCH`), in `manual/_env/docs.py`
- [ ] T010 [US2] Add a second pass over the built HTML for blocked path text before the staging folder is moved, in `manual/_env/docs.py`

## Phase 5: User Story 3 - PDF on demand and no publication (P2)

**Independent test**: no PDF without `--pdf`; one PDF per manual with it; no network connection and no write outside the build folder in either run.

- [ ] T011 [US3] Build one PDF per manual only with `--pdf`, title page with version and commit, into `build/manual/release/<version>/pdf/`, using the PDF builder pinned in MG-1172's lock, in `manual/_env/docs.py`
- [ ] T012 [US3] Add a manually started `release` step to `.github/workflows/docs-ci.yml` that runs the same command and keeps the output only as a job artifact; no publish, upload, tag or release step

## Phase 6: Polish

- [ ] T013 Plant fixtures in `manual/_env/fixtures/release/`: clean, page outside the allowlist, blocked path mention, uncleared research link, broken internal link, missing audit, bad version; add them to the docs CI job's fixture run in `.github/workflows/docs-ci.yml`, together with a run that builds the clean fixture twice and compares the two output trees byte for byte (FR-008, SC-003)
- [ ] T014 Time a cold release HTML build of 2,000 needs on the Windows machine of record (at most 120 s, at most 2 GiB) and record the numbers in the feature's evidence notes
- [ ] T015 Run one release build with networking disabled for the process (it must still pass, FR-006, SC-004); then show with `git status` and `git tag --list` that nothing under `build/` is tracked and no tag was created, and that no CMake file, test preset or gate step names the release step

## Dependencies

Setup, then Foundational, then US1 and US2 (US2's checks run before US1's build writes output), then US3, then Polish.

## Parallel examples

- T001 and T002 (different files).
- Fixture sub-folders of T013 can be written in parallel.

## Implementation strategy

MVP is US1 plus US2 together (a release build without redaction must never run); US3 adds PDF and the CI step.
