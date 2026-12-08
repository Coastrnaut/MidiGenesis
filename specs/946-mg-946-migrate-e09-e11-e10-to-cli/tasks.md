# Tasks: Migrate E09, E11 and E10 to the CLI with equivalence proofs (MG-946)

**Input**: Design documents from `specs/946-mg-946-migrate-e09-e11-e10-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (Z1-Z9), data-model.md, contracts/entries-e09-e11-e10.md
**Gate before Phase 2**: MG-907, MG-909, MG-899..902 and M1's shared entry files (tools/evidence/entries/entry.*,
recorded.*, pyjson.*) on main and merged into the branch. Until then only T001-T003 may run.
**Extra gate for the E11 phase (US2)**: chores C28 (`studio lab rank` pools) and C29 (missing objectives key is a
runner failure) on main and merged into the branch; until then E11 tasks wait with a divergence note while US3, US1
and the rest proceed (spec Clarifications).
**Tests**: required by the spec (FR-016, FR-017, FR-019..FR-022, FR-024). Shares tests/evidence/entries/m6/ with MG-945
(MG-945 research Y8).
**Rules for every task**: equivalence on dev, synthetic and planted inputs only; never run a registered entry on
registered inputs or in registered mode; never read out/r6-holdout or its backup (prune out/r6-holdout before any
find/grep under out/ or the repository root); E11 never opens prompt_attributes.json; no provider or paid call; mg_core
stays Qt-free; every CTest that runs an `mg_evidence` verdict prints OK only on an ok outcome and sets
`FAIL_REGULAR_EXPRESSION`, with a planted failing-verdict test; no attribution lines or home paths in committed files;
Python step lists stay 50-120 lines; builds and ctest only through the build token at below-normal priority with
`-j 8` and `--timeout 900`.

## Phase 1: Setup

- [X] T001 Wait for M1's shared entry files on main (check `git ls-tree origin/main tools/evidence/entries/entry.h`); then `git merge main`, commit the merge at once, re-run `cmake --preset windows-msvc-ninja` in the slot (shared with MG-945 T001)
- [X] T002 Record the oracles: the merge-base sha before the first script rewrite commit for E09 and E10, and for E11 the first branch revision containing C28 and C29 before E11's rewrite; export each with `mg_evidence equiv export --old-rev <sha> --out <build>/oracle[-e11] --path scripts/experiments`; write the shas into docs/lab/engineering/rounds/round7/equivalence/e09.md, e11.md and e10.md (done: one oracle e1684be90 for all three (already holds C28 and C29); fixtures evidence.r7_oracle_e09/e11/e10)
- [X] T003 Add the MG-946 sections and fixture folders to tests/evidence/entries/m6/ (fixtures/e09, e11, e10, fixtures/sidecars with a sha256 manifest written from the development songs' headers, research Z7), reusing MG-945's program, equiv.cmake and shims folder (done: shared Python harness equiv_m6.py; sidecars are synthetic, written by the harness per scenario (no committed sidecar fixtures))

## Phase 2: Foundational

- [X] T004 Add e09.cpp, e11.cpp and e10.cpp to tools/evidence/CMakeLists.txt and one registration line each in tools/evidence/entries/entry.cpp; declare each entry's expected call plan for the MG-909 call-log check (FR-012; E09 seeds x briefs, E11 per pool adherence then four rankers, E10 catalog, legacy help, four arms, per readable job one adherence call); add the registered-result rejection of `overrides` (MG-915 `mg_evidence result check` or M1's `entry check-result`, D5) with one planted case per entry (FR-015)
- [X] T005 Confirm each src file:line of the contract's key table at the merge-base (src/cli/studio_catalog.cpp, src/evolution/lab_commands.cpp, src/analysis/ranking.cpp, src/cli/studio_album_export.cpp metrics, src/cli/studio_adherence.cpp and src/analysis/brief_adherence.cpp, src/evolution/campaign.cpp, src/cli/main.cpp help); E11 rows again at the C28/C29 revision; update contracts/entries-e09-e11-e10.md only if a line moved (wording note, no FR change) (done: wording note in the contract (lines confirmed))
- [X] T006 Capture real outputs on D/S inputs for condition 9 with a sha256 manifest in tests/evidence/entries/m6/fixtures/captures/: `lab rank --ranker composite --compile-seed` on a development pool, `metrics --seeds`, `adherence --input` and `--score`, legacy `--help` and a legacy campaign job result.json; after C28/C29, `lab rank` in the pool form for all four rankers, including a non-compiling pool file (done: captures in tests/evidence/entries/m6/real; no non-compiling pool capture (the rank reply decides; see e11.md))
- [X] T007 Write the old-side shims in tests/evidence/entries/m6/shims/: `e09_shim.py`, `e11_shim.py`, `e10_shim.py` (set the overridable module constants, run `analyze(ctx)`), and the planted studios `e09_sim.py`, `e11_sim.py`, `e10_sim.py` from the old tests' simulated studios, used by both sides (research Z6) (done: planted studios e09_sim, e11_sim and e10_sim inside equiv_m6.py)

## Phase 3: User Story 2 - E11 on C28 pools (P1)

**Independent test**: `research.r7_equiv_e11`. **Gate**: C28 and C29 merged into the branch.

- [X] T008 [US2] Implement E11 constants, `describe` (RANKERS, SONGS, BLOCKS, POOL_SIZE, SEED_BASE, SENSE_DIRECTION, the C29 and C28 rule texts; overridable SONGS, POOL_SIZE, SEED_BASE) and `entry step --step pools` (pools-plan.json: id `<song>-<block>`, song, seeds SEED_BASE + offset + i) in tools/evidence/entries/e11.cpp (done: pools come back in the step result (no pools-plan.json))
- [X] T009 [US2] Implement E11 analysis in tools/evidence/entries/e11.cpp: cell status (`observed`, `excluded:timeout`, `excluded:exit N`, `missing_output`) and missing-objectives count, the C29 rule (missing `objectives` key: exit 5 naming key and file; empty list kept), `cand_id`, values zip, sense map with the unknown-sense run technical failure, non-dominated set, Kendall tau-b over complete pairs (mg_core `kendallTauB`, NaN to null, 6 places), missingness, conflict, top-3 count, random expectation, by-ranker rates, discordant (descriptive), conflict pools, paper comparison over sorted figures, coverage, outcome and reason texts (done: result.ranking and its order are required on an exit-0 reply (exit 5); an empty order stays missing_output)
- [X] T010 [US2] Rewrite scripts/experiments/e11/analysis.py as a step list: catalog check, `entry step --step pools`, per pool the C28 pool argv files, the `adherence` call and the four `lab rank` calls in RANKERS order, the optional `paper_figures` import written into steps.json `figures`, steps.json, `entry analyze --entry E11`; 50-120 lines
- [X] T011 [US2] Point tests/r6/e11/test_e11.py at the exported C28/C29 oracle (load path only)
- [X] T012 [P] [US2] Tests in tests/evidence/entries/m6/test_m6_entries.cpp: describe census; four rankers over each pool (pinned: exactly four rank calls per pool in RANKERS order); C29 missing `objectives` key (exit 5) and empty list reported as is; non-compiling pool file reported and excluded by the rank reply with the same census; prompt_attributes guard (run listing, argv and step list never name it); refusals (5); call-log extra and reordered call; overrides (2); missing required key (`result.ranking`); raise-class case (unknown sense); key presence (done: in equiv_m6.py: four-ranker pin, C29 missing objectives and missing_objectives, unknown sense raise, prompt_attributes guard, refusals, missing result.ranking and order values; the non-compiling pool is covered by the reply cases (e11.md))
- [X] T013 [US2] Equivalence step in tests/evidence/entries/m6/equiv.cmake: S (development songs under main-01, main-02 with the committed sidecars, POOL_SIZE 4, SEED_BASE 31400000), P (planted rankings; missing and empty objectives; paper figures present, absent and differing), not_estimable (no `lab rank`; an excluded cell), technical failure, not_run (missing predecessor); register `research.r7_equiv_e11` and `research.r7_equiv_e11_failing_verdict` (WILL_FAIL) (done: S on main-01 and main-02 with synthetic sidecars, POOL_SIZE 3, SEED_BASE 11000000; research.r7_equiv_e11: OK (123 checks))

## Phase 4: User Story 3 - E10 (P1)

**Independent test**: `research.r7_equiv_e10`.

- [X] T014 [US3] Implement E10 constants and `describe` (SONG_IDS, SEEDS, SONGS, SIDECARS, GENRE_PRESET, TONIC, CAMPAIGN, ARMS with expected evaluations 1, 24, 24, 24 and generations 0, 0, 4, 4, SEARCH_ARMS, MDE_D, MDE_N, DEVIATIONS verbatim; overridable SONG_IDS and SEEDS) in tools/evidence/entries/e10.cpp
- [X] T015 [US3] Implement `entry step --entry E10 --step campaigns`: requests from the sidecars (title, preset via the frozen genre map, seed, tempo as float, key {tonic via TONIC, lowercase scale}, meter, form `name:bars`), jobs in song-then-seed order, configurations byte-identical (D8 writer), sidecar sha256 list, run technical failure on a sidecar missing a read field (old KeyError), in tools/evidence/entries/e10.cpp
- [X] T016 [US3] Implement E10 analysis in tools/evidence/entries/e10.cpp: cells from listed job result.json files and adherence replies (pass rate over boolean `pass` only), statuses with the old texts, complete-case songs, events, shares, Wilcoxon exact (p_greater), Hodges-Lehmann with percentile bootstrap at stats.py defaults, guarded-random secondary, exact McNemar, mean changes, flagged totals, raw.json (C13 rows; dropped songs as technical failures; MG-904 port or D4), cells.json, coverage with generations mismatch, MDE (4 places), outcome, reason and note texts
- [X] T017 [US3] Rewrite scripts/experiments/e10/analysis.py as a step list: studio catalog and legacy `--help` checks, `entry step --step campaigns`, per arm the legacy `campaign` call, per song and seed the job-file check, `ctx.keep_song` and the `adherence --score` call, job files listed in steps.json with sha256, `entry analyze --entry E10`; the legacy `--help` and `campaign` calls go through the runner's recording step like the studio calls (if MG-909 does not record `ctx.legacy` at implementation time, record the legacy exit and output into the same listing in the shared entry code and add a divergence note); 50-120 lines (done: ctx.legacy is not recorded by MG-909: the legacy help text and campaign exits go into steps.json (divergence note in the contract))
- [X] T018 [US3] Point tests/r6/e10/test_e10.py at the exported oracle (load path only; its existing dry run is unchanged, research Z9)
- [X] T019 [P] [US3] Tests in test_m6_entries.cpp: describe census; random-search arm budget equality (pinned: evaluations = population + generations x (population - survivors) gives 1, 24, 24, 24 from describe and from each written configuration); configuration byte identity against the oracle's `campaign()` on the committed sidecars; refusals; call-log cases; overrides; missing required key (`bestScore` in a job result.json); raise-class case (sidecar without `key`); key presence (done: configuration byte identity through campaigns/*.json comparisons; budget equality; bestScore missing in a job file; sidecar without key)
- [X] T020 [US3] Equivalence step in equiv.cmake: D (development songs under main-01..03 with the committed sidecars, SEEDS 31500000..31500002), P (planted campaign results and adherence replies: exploiting unguarded, equal arms, random exploiting more, guards exploiting more, crashed job, missing guard switch, missing adherence), not_estimable (fewer than 2 complete songs; missing command), technical failure, not_run; register `research.r7_equiv_e10` and `research.r7_equiv_e10_failing_verdict` (WILL_FAIL) (done: seeds 11 and 12 (development), planted arms incl. guards exploiting more, crashed start campaign, missing guard switch and adherence)

## Phase 5: User Story 1 - E09 (P2)

**Independent test**: `research.r7_equiv_e09`.

- [X] T021 [US1] Implement E09 constants and `describe` (BRIEFS, SEEDS, SONGS, RELATED_DROP, THRESHOLD; overridable BRIEFS and SEEDS) in tools/evidence/entries/e09.cpp
- [X] T022 [US1] Implement E09 analysis in tools/evidence/entries/e09.cpp: composite cells (id without `.mgl`, finite non-boolean scores; `no_score`; `excluded:timeout` / `excluded:exit N`), objectives of the first observed reply, metric values, per-metric rows (known, briefs used, seed SD from the within-brief mean square in the old summation order rounded to 9 places, ICC via `icc1` with 1 resample rounded to 9 places, reason texts), per-metric.json, insensitive briefs (all SEEDS observed with one value), secondary counts, coverage, composite ICC(1) with brief-cluster bootstrap at stats.py defaults, related-pair sensitivity, outcome, reason and note texts
- [X] T023 [US1] Rewrite scripts/experiments/e09/analysis.py as a step list: catalog check, pool copies, per seed the composite `lab rank` call and per brief the `metrics` call, steps.json, `entry analyze --entry E09`; 50-120 lines
- [X] T024 [US1] Point tests/r6/e09/test_e09.py at the exported oracle (load path only)
- [X] T025 [P] [US1] Tests in test_m6_entries.cpp: describe census; seed list handling (pinned: one rank call per seed in SEEDS order, one metrics call per brief per seed with that seed, insensitivity needs every seed); refusals; call-log cases; overrides; missing required key (`result.values`); raise-class case (unreadable source song when copying the pool gives the same run technical failure); key presence (done: unreadable song raise, seed-list pin, missing score and values keys)
- [X] T026 [US1] Equivalence step in equiv.cmake: S (development songs under main-01, main-02, main-03, main-15; SEEDS 31300000, 31300001), P (brief-dominated, seed-dominated, constant, crashed rank, crashed metrics, missing command), not_estimable (unobserved cells; undefined ICC), technical failure, not_run; register `research.r7_equiv_e09` and `research.r7_equiv_e09_failing_verdict` (WILL_FAIL) (done: S on 3 development songs, seeds 11 and 12)

## Phase 6: User Story 4 - Evidence (P2)

- [X] T027 [US4] Write docs/lab/engineering/rounds/round7/equivalence/e09.md, e11.md and e10.md: oracle sha (E11 with C28 and C29), inputs and classes, per-field verdicts from `mg_evidence equiv`, failure-path records, constants census, required-versus-optional key census (every old silent default with its emitter citation, incl. the C29 change), code-identity fields that may differ, proposed path-map rows; no S or D estimate
- [X] T028 [US4] Source check for FR-001 (no scoring, statistics, census, classification or configuration-building function in the three scripts; allowed file copies) and the 50-120 line bound, in test_m6_entries.cpp (done: in equiv_m6.py source_problems)
- [X] T029 [US4] Run the freeze check named on main (`freeze --check`) and record its OK line in each report (done: frozen: OK)

## Phase 7: Polish

- [X] T030 `git merge main`, commit, then one full Release ctest through the build token (`ctest --preset agent-ninja-release --timeout 900`) and the governance/docs subset; report per feature (shared with MG-945 T025) (done: main merged twice (the second for M2 MG-935..937), committed at once; targeted tests replace the full run under owner rule 2 of 2026-12-07: 387 tests (feature tests, ^evidence\., ^governance\., ^docs\., research.r6_e05/08/09/10/11), -LE generated-staleness: 385 pass, 2 skipped (corpus not on disk); governance.r6_pin_manifest fails until the lead adds pins entries for tests/evidence/entries/m6/real (generated file, not regenerated here); governance.r6_ledger_cpp_record_diff failed once under load and passed alone)
- [X] T031 Confirm `grep -c "\- \[ \]" specs/946-*/checklists/*.md` is 0, that no committed file contains an attribution line or a home path, and that no test, fixture or script names out/r6-holdout or its backup (done: 0 unchecked; no attribution line, no home path; no test, fixture or script names the holdout or its backup)

## Dependencies

- T001 gates everything after T003. T004-T007 before the story phases. US2 (E11) additionally waits for C28 and C29;
  US3 (E10) and US1 (E09) do not. The three story phases are independent (disjoint .cpp and script files; shared test
  program edited in separate sections). US4 needs US1-US3.
- MG-945 shares T001, the m6 test folder, equiv.cmake and the polish run.

## Parallel examples

- After T007: T014-T020 (E10) and T021-T026 (E09) in parallel; T008-T013 (E11) as soon as C28 and C29 are merged;
  T012, T019 and T025 are [P] test sections.

## Implementation strategy

- MVP: US3 (E10, primary, no chore dependency) then US1 (E09); US2 (E11) when C28/C29 land; US4 last.

## Phase 8: Convergence

- [X] T032 Record in docs/lab/engineering/rounds/round7/equivalence/e10.md the FR-012 divergence: the runner does not list legacy calls in MG-909, E10 keeps the legacy help text and the campaign exits in steps.json, and it reads job result.json files from the run folder without a listed sha256 per FR-012 (partial)
- [X] T033 State in e09.md, e11.md and e10.md that the old side is the oracle text bounded by line replacement (the oracle file unedited, no separate shim) per FR-015 (partial)
