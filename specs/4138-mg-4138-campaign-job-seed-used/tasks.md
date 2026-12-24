# Tasks: a campaign job's seed is named as having no effect, or refused (MG-4138)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/campaign-seed.md, quickstart.md
**Tests**: requested (each AC has a test on the command line with its planted fault).

## Phase 1: Setup

- [X] T001 Write the four synthetic campaign files inline in tests/cli/campaign_seed.cmake (population 4, generations 1, survivors 2, elites 1, stagnationLimit 1, form "a:4,b:4"): v1 with seed 5 and evolutionSeed 11; v2 shorthand seed; v2 request.seed; one job without seed as v1 and v2; v2 with 2 jobs

## Phase 2: Foundational

- [X] T002 Add `int version = kCampaignVersion;` and `std::vector<std::string> seedNotes;` to CampaignConfig and `std::vector<std::string> notes;` to CampaignReport in include/midigenesis/evolution/campaign.h, with comments: "seedNotes is never written to campaign.json, so it is not in the config hash"

## Phase 3: User Story 1 - version 1 names the silent seed (P1)

**Independent test**: cli.campaign_seed part v1_note.

- [X] T003 [US1] Test part v1_note and its checker in tests/cli/campaign_seed.cmake: exit 0, stderr has "campaign note: job 'one': seed 5 has no effect; evolutionSeed 11 sets this job's songs (campaign version 1)", report `notes` has the same sentence; planted: the same run's report with `notes` removed and stderr without the line must be rejected
- [X] T004 [US1] Register cli.campaign_seed in tests/cli/CMakeLists.txt beside the MG-129 campaign tests (cmake -P, -DEXE=$<TARGET_FILE:midigenesis>, -DWORK, PASS_REGULAR_EXPRESSION "campaign_seed: OK", TIMEOUT 600)
- [X] T005 [US1] In campaignFromJson (src/evolution/campaign.cpp): accept version 1 or 2 ("unsupported campaign version N" otherwise, as today); set cfg.version; per job detect a seed (shorthand key `seed`, or key `seed` in `request`); for version 1 push the note with the job id, the request seed and evolutionSeed
- [X] T006 [US1] In execute() copy cfg.seedNotes into rep.notes; in reportToJson write `notes` only when not empty (src/evolution/campaign.cpp)
- [X] T007 [US1] In cmdCampaign (src/cli/main.cpp) print each report note as "campaign note: <text>" on standard error after a successful run and after `--resume`

## Phase 4: User Story 2 - version 2 refuses the seed (P1)

**Independent test**: cli.campaign_seed parts v2_refuse and v2_resume.

- [X] T008 [US2] Test parts v2_refuse (shorthand seed beside evolutionSeed, and request.seed with no evolutionSeed: exit 5, "[campaign.seed_ignored]", names evolutionSeed, no campaign.json, checkpoint.json, jobs or campaign_report.json in --dir; planted: an answer with exit 0, no message and a campaign.json must be rejected) and v2_resume (--max-jobs 1, then --resume, both exit 0; the copy has "version": 2 and no "seed", and no jobs/*/result.json has a request "seed") in tests/cli/campaign_seed.cmake
- [X] T009 [US2] In campaignFromJson refuse a version 2 job seed with `campaign.seed_ignored`: "job 'ID': campaign version 2 has no job seed; remove 'seed' (or request.seed): evolutionSeed sets this job's songs" (src/evolution/campaign.cpp)
- [X] T010 [US2] In campaignToJson write `version` = cfg.version and, for version 2, drop `seed` from each job's request; in execute() drop `seed` from result.json `request` for version 2 (src/evolution/campaign.cpp)

## Phase 5: User Story 3 - same bytes without seed (P2)

- [X] T011 [US3] Test part same_bytes in tests/cli/campaign_seed.cmake: one job without seed run as v1 and as v2 gives equal best.mid SHA-256; the v1 run prints no "campaign note:" and its report has no `notes`

## Phase 6: User Story 4 - build.md (P2)

- [X] T012 [US4] docs/guides/build.md campaign file section: `evolutionSeed` sets a job's songs; `seed` has no effect in a campaign (version 1 says so in a note, version 2 refuses it with campaign.seed_ignored, exit 5); the example stays a version 1 file

## Phase 7: Polish

- [X] T013 Header comments naming MG-4138 in src/evolution/campaign.cpp and tests/cli/campaign_seed.cmake; the exit-code line in build.md lists campaign.seed_ignored under 5
- [x] T014 Build `midigenesis` and `mg_core_tests` through the integration drop (a77) and run `ctest -R "^cli\.campaign_seed$|^cli\.campaign_|^core\.r7_campaign_identity$|campaign"`; core.r7_campaign_identity must pass unchanged

## Dependencies

T001 → T003, T008, T011. T002 → T005-T010. US1 before US2 (same parser). T012-T013 any time. T014 last.

## Parallel

T012 [docs] beside T005-T010.

## Strategy

MVP = US1 (version 1 note). US2 adds version 2 in the same parser.

## Phase 5: Research reading B (2026-12-22, round2-read-research-B.md)

- [X] T015 One helper (storedRequest) writes the request of campaign.json and of both result paths, so a rejected version 2 job (MG-4180) holds no seed; a job's own `seed` counts also beside a `request` object (refused in version 2, named in version 1), in src/evolution/campaign.cpp; written, not yet compiled
- [X] T016 cli.campaign_seed gains the cases both, v1_resume, rejected and the report-keys check, each with a planted fault, and passes on its exit code (no output pattern), in tests/cli/campaign_seed.cmake and tests/cli/CMakeLists.txt; written, not yet run
- [X] T017 spec.md scenarios 3-5, edge cases and SC-001/SC-002/SC-004 after the reading; docs/guides/build.md wording (seed anywhere, the resume note, exit 0/6 with a rejected job, the report and result rows)

## Phase 8: Convergence

- [ ] T018 Turn cli.campaign_seed red with the code plants planted-4138-v2-accepts.patch and planted-4138-v1-silent.patch (outside the repository), beside its in-test answer plants, per SC-004, FR-007 and group brief rule 4 (missing)
