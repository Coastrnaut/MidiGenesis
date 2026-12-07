# Round 6 amendment queue (drafts for the next amendment window)

Drafted proposals for the lead's next amendment window (throughput rule 4: collected here, applied once a day between
gates). Nothing in this file is applied to the ledger; ids are assigned by the lead in the window. Each entry: title,
finding with evidence, proposed change, acceptance test, suggested predecessors.

## 2026-12-06 (drafted by the slot-2 agent, branch feat/mg-896-consent-store)

### (a) MGL realisation of a minor-key plan keeps the declared mode

- **Finding**: in the MG-889 trace of P001 (seed 2026), arms A1 and A2 declare and store D minor, but their realised
  notes sound the raised third F# (7.4% and 7.9% of duration) above F (5.9%), so the notes-only estimate reads D major.
  A2 has no refinement step and A1 (A2 plus refinement) differs from it by under 0.5 percentage points on F#, so the
  raised third enters in the plan-to-MGL realisation (`viaMgl`), not in refinement.
- **Evidence**: specs/889-mg-889-lab-arm-declared-key-check-declared-key-and/trace.md lines 9-13 (per-arm table) and
  lines 19-22 (verdict 1); routing note at lines 32-34.
- **Proposed change**: trace where the `viaMgl` realisation introduces the raised third for a minor-key plan (P001,
  seed 2026) and fix it so the realised material keeps the declared mode, using the raised degree only where the plan
  asks for it (for example a harmonic-minor dominant at a cadence).
- **Acceptance test**: a new CTest (suggested `cli.r6_lab_arm_minor_mode`) runs `studio lab arm --arm A1|A2` for P001
  seed 2026 with `--key-report` and requires F# below 1% of duration (or only at plan-declared dominant chords), stored
  and notes-only estimates in D minor; the MG-889 trace is kept as the before.
- **Suggested predecessors**: MG-889, MG-736 (key report), MG-891 (engine-mode seams, if the fix touches the realiser
  path).

### (b) Notes-only key estimate reports tied/undecided on third-poor material

- **Finding**: on arm A0 of P001 the notes contain no F# and only 2.3% F; about 90% of the duration is D and A. The
  MG-736 notes-only estimate (Krumhansl-Kessler, Pearson, duration input) still picks D major with a margin of 0.066
  over D minor, so the decision rests on weak degrees, not on the mode. E57 then counts a mode miss that is an
  estimator artefact.
- **Evidence**: specs/889-mg-889-lab-arm-declared-key-check-declared-key-and/trace.md line 11 (A0 row) and lines
  23-28 (verdict 2); MG-736 tie rule and outputs in specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/
  spec.md lines 31-33 and 136-139.
- **Proposed change**: add an `undecided` (or `mode_undecided`) outcome to the MG-736 notes-only estimate when the
  third degrees of the top two candidates together carry less than a stated share of the duration (proposal: 3%), and
  report the tonic with mode null instead of a forced pick; E57 counts such cases separately, never as a miss.
- **Acceptance test**: MG-736's fixtures (worked examples 12a-12d, the augmented-triad tie, undefined input) keep their
  verdicts byte-for-byte; a new third-poor fixture (D/A drone with a 2% F) returns `undecided` with tonic D; A0 P001
  is no longer a mode miss in the E57 tally.
- **Suggested predecessors**: MG-736, MG-889.

### (c) E44 engine-family factor (480 realisations as planned)

- **Finding**: E44's preregistered design is 24 songs x 5 seeds x 4 engine families = 480 realisations, but the studio
  CLI has no engine-family control for realising an MGL song (only `--engine-mode default|boundary-aware`), so MG-801
  runs 24 x 5 = 120 realisations and records preregistration mismatch 1.
- **Evidence**: specs/801-mg-801-e44-effective-number-of-metrics-on-untouched-rea/spec.md lines 25-26 and 167-169;
  research.md lines 14-15; tests/r6/e44/test_e44.py lines 201-203 and 227 (120 realisations asserted).
- **Proposed change**: a studio option that selects the engine family when an MGL song is realised (suggested
  `--engine-family <name>` on the realising commands, with the family named in the result and the seams block), and
  the E44 runner loops over the four families so the run of record has 480 realisations in 24 song clusters.
- **Acceptance test**: a CLI test shows each of the four families gives a distinct, repeatable realisation for one song
  and seed (byte-identical on repeat); tests/r6/e44 dry run asserts 24 x 5 x 4 = 480 and 24 clusters; existing outputs
  without the option are byte-identical.
- **Suggested predecessors**: MG-801, MG-891 (`--engine-mode` and seams block), MG-769 (frozen build for the run of
  record).

### (d) Flaky follow-ups seen on 2026-12-06

- **Finding**: `governance.r6_journal_kill_points` and `governance.r6_premerge_freshness` failed under load when
  orphaned ctest child processes from an earlier run still held files or the CPU; `core.workspace_writer_standalone`
  is timing-sensitive under load.
- **Evidence**: tests/r6/experiments.cmake lines 54-65 (`governance.r6_journal_kill_points`, Python, kills helper
  processes); tests/governance/CMakeLists.txt lines 326-347 (`governance.r6_premerge_freshness`, already RUN_SERIAL,
  timeout 300); slot full-suite logs of 2026-12-06 (gate known-flaky lists).
- **Proposed change**: the orphan side (ctest children that outlive their parent) is handled by item C6 in slot 5; this
  entry covers the rest: give `governance.r6_journal_kill_points` its own scratch folder per run and a bounded wait for
  its killed helpers to exit, and make `core.workspace_writer_standalone` measure order and completion rather than wall
  time (or raise its bound with a stated reason).
- **Acceptance test**: each of the three tests passes 20 of 20 repeats (`ctest --repeat until-fail:20 -R ...`) while a
  parallel full Release build runs at `-j 8`; none appears in a gate's known-flaky.txt for three consecutive gates.
- **Suggested predecessors**: slot-5 C6 (orphaned ctest children).

### (e) Cross-track motif links against chance, and an album record from `studio auto album`

- **Finding** (slot 3, MG-788/E31, branch 0ea5948eb): no studio command measures cross-track all-voice motif links
  against a chance baseline, and `studio auto album` writes no album record, so E31's primary (arm A minus arm B
  held-out link rate over chance) is not_estimable. Research note: the R6-004 songs declare no shared motif, so E31
  arms B and C are identical by construction.
- **Evidence**: MG-788 tasks T014/T015 blocked (specs/788-*/tasks.md on branch 0ea5948eb); the R6-004 song set
  (no shared motif declared).
- **Proposed change**: a new id for `studio album links`: the cross-track all-voice motif link rate of an album with
  a chance baseline (shuffled or key-matched null), JSON output; and an album record written by `studio auto album`
  (tracks, order, seeds, hashes) that `album links` can read. Research should revisit arm C so it differs from B (for
  example songs that declare a shared motif).
- **Acceptance test**: on dev fixtures `studio album links --json` reports link rate, chance rate and their difference
  with a stated null and seed, byte-identical on repeat; `studio auto album` writes the album record; E31's primary is
  estimable on the dev fixtures and MG-788 T014/T015 are unblocked.
- **Suggested predecessors**: MG-768, MG-788 (pre-build).

### (f) Product side of MG-887 amendment A2: the inner-voice exception in the v2 tendency branch

- **Finding** (lead): main's reference version 3 and its relabelled fixtures change TD 9 step 4 (the inner-voice
  exception of MG-887, amendment A2 of MG-882), but the product's version 2 tendency branch in
  src/theory/checkers_voice.cpp does not apply the exception yet. Two dev passages
  (hn.seventh_held_chord_tone-chorale-k00maj-0180 and hn.seventh_held_chord_tone-chorale-k01min-0183) differ from the
  reference by one `vl.unresolved_leading_tone` each and are listed as known-label defects under MG-877 FR-018.
- **Evidence**: src/theory/checkers_voice.cpp (v2 tendency branch); the MG-877 FR-018 known-defects list; MG-887
  reference version 3 fixtures.
- **Proposed change**: a new id for a ~5-line change in the v2 tendency branch that applies the TD 9 step 4
  inner-voice exception exactly as reference version 3 does.
- **Acceptance test**: `core.r6_theory_v2_checkers` passes with both passages removed from the known-defects list;
  no other fixture verdict changes.
- **Suggested predecessors**: MG-877, MG-887.

### (g) research.r6_e03 timeout under load (note only)

- **Finding** (lead): `research.r6_e03` exceeds its 300 s TIMEOUT under load (about 205 s alone); it timed out at
  300.08 s in this slot's full Release run of 2026-12-06 as well.
- **Handling**: part of chore C8 in slot 1; recorded here for the window's flaky list only, no new id proposed.

### (h) E39 needs per-unit raw tables that no source runner writes yet

- **Finding** (slot-6 agent in MG-822 D2, checked by the lead 2026-12-06): E39 reads each primary's per-unit raw table
  as `results/E-NN/raw.json` (`mg.multiverse.raw/1`, sha256 listed in the source manifest's `raw_tables`). A source
  without one is `not_run` in E39 with the reason `no raw table` (specs/822-*/spec.md Assumptions, plan D2). On main
  no runner except E39 itself writes `raw.json` or `raw_tables`, so as things stand every E39 source would be not_run.
- **Experiments affected**: E39 (specification curve over the confirmatory primaries) and every entry that owns one
  of the 17 registered primaries, as a source of raw tables. Frozen outcomes and Holm-adjusted p-values are not
  touched; the change would only add a stored raw table beside each result.
- **Timing**: it matters before the runs of record of the source entries. A raw table written later would come from
  a separate rerun, not from the run of record. Waiting for Round 7 leaves E39 reported as not_run (no raw table),
  with the gap visible, which is honest but empty. `scripts/experiments/` is outside the build-input freeze guard,
  but a change to a source runner after its pre-run notes is a change to a frozen run's outputs, so research rules
  first.
- **Different from (f)**: (f) is the MG-887 A2 inner-voice exception (E51 development defects); this is not related.

## Classification proposal (slot-2 agent for the lead and PM, 2026-12-06 evening)

Per the owner-approved steering of 2026-12-06 (docs/lab/agents/steering/2026-12-06.md, Phase A: no extra feature
wave; new findings are classified freeze-critical, deferred with owner-approved scope, or advisory; the PM
reconciles), the 2026-12-06 amendment window is not run and no ids are created for items (a)-(g). Proposed classes
below; the PM records the final disposition. "R6-004 inputs" means the 24 registered R6-004 songs; nothing here was
measured on them (no new measurement before the freeze), so where the effect on them is unknown the entry says so.

| item | proposed class | reason (one line) | registered experiment(s) affected | changes realised notes / checker output / key estimates on R6-004 inputs? |
|---|---|---|---|---|
| (a) minor-plan realisation keeps the mode | deferred (Round 7, owner-approved scope) | A product behaviour finding from a development trace (P001 of tuning.json, not R6-004); fixing it before the freeze would change the system under test to suit an E57 endpoint, so it is reported as an observed result and limitation, not tuned away | E57 (A1/A2 lab arms on the 30 tuning prompts, notes-only key adherence); E63 indirectly (compares with the E57 tuning rate) | Realised notes: yes on the A1/A2 `viaMgl` path for minor plans; whether R6-004 minor songs realised through MGL are affected is not determined (needs a trace on R6-004, not run). Checker output: no. Key estimates: only through the changed notes |
| (b) notes-only key estimate reports undecided | deferred (Round 7, new instrument outcome) | It changes a validated instrument (MG-736 notes-only estimate) whose accuracy E52 measures as registered; steering 5B keeps Round 6 to already permitted instruments. E57 reports the third-poor A0 case as an estimator limitation, descriptively, with the MG-889 trace as evidence | E52 (key-estimation accuracy, the instrument under test); E57 and E63 (notes-only key adherence) | Realised notes: no. Checker output: no. Key estimates: yes, for any third-poor R6-004 or R6-176 passage (count unknown; not measured) |
| (c) E44 engine-family factor (480 realisations) | deferred (owner decision if the run of record must have 480) | A new studio option (`--engine-family`) is a new feature; MG-801 already records preregistration mismatch 1 (120 realisations instead of 480), so E44 runs as specified and reports the mismatch as a limitation, nothing silently dropped | E44 (and MG-807 metric cards that read its result) | Realised notes: no change to existing outputs (the option would add new realisations; default outputs byte-identical by its acceptance test). Checker output: no. Key estimates: no |
| (d) flaky follow-ups | advisory (test reliability; chore track, no id) | Test isolation and timing only; no product or measurement input changes | none | No / no / no |
| (e) `studio album links` and the album record | deferred (Round 7, new instrument) | A new measurement command (cross-track link rate against a chance baseline) is a new instrument; steering 10B: if the album result is insufficient, report it as a limitation. E31's primary is reported not_estimable with its reason (no such measure; arms B and C identical by construction on R6-004) | E31 (MG-788 T014/T015 stay blocked; result not_estimable) | Realised notes: no (album record is new output only). Checker output: no. Key estimates: no |
| (f) MG-887 A2 inner-voice exception in the v2 tendency branch | advisory for Round 6 (deferred product fix, Round 7) | The two differing development passages are already disclosed as known-label defects under MG-877 FR-018; changing the product checker before the freeze changes the instrument E51 measures. E51 reports the product-reference disagreement as categorised inter-implementation disagreement, as registered. Lead may instead rule it freeze-critical if MG-877 FR-018 requires zero known defects at the freeze; then it is a ~5-line change under MG-877's own scope, not a new id | E51 (product-reference agreement and per-rule precision/recall of `vl.unresolved_leading_tone`); E47/E48 only if they read that rule | Realised notes: no. Checker output: yes, `vl.unresolved_leading_tone` can drop on R6-004 passages with an inner-voice held seventh (count unknown; not measured). Key estimates: no |
| (g) research.r6_e03 timeout | advisory (chore C8, no id) | Test timeout under load only | none (E03 test harness only) | No / no / no |

Freeze relevance summary: none of (a)-(g) is proposed as freeze-critical. (a), (b) and (f) would change realised
notes, key estimates or checker output if applied, which is exactly why they are proposed for after the evidence
window rather than before it; (c) and (e) add capability without changing existing outputs and are recorded as
limitations (E44 mismatch 1, E31 not_estimable). If the PM or owner classifies any of them freeze-critical, it must
land and be re-verified before the MG-769 freeze (steering Phase B: changed inputs need a full re-review).

## PM disposition 2026-12-06

Recorded on the lead's instruction after the PM reconciliation. Both leads and research agree on (a), (b) and (d)-(g):
none of them is freeze-critical and no id is created for them. (c) was changed by the owner (below).

- **(a)** DEFERRED to Round 7. E57 reports it as a realisation miss plus a limitation; fixing it on E57 material would
  tune to evaluation data.
- **(b)** DEFERRED to Round 7; must NOT land before the freeze (it changes a registered instrument: key_estimate.cpp
  is in the seam map, and E52 and E57 read it). Reported as a limitation now.
- **(c)** FREEZE-CRITICAL by owner decision "Want 480" (2026-12-06, about 7:45 PM EST, said in the PM session and
  relayed by the PM), replacing the earlier deferral. E44 runs at its registered 480 realisations (24 songs x 5 seeds
  x 4 engine families); the engine-family factor is MG-897 (single-item amendment e44family1206), which lands before
  the MG-769 freeze (MG-769's next_action names it).
- **(d)** ADVISORY, chore track.
- **(e)** DEFERRED to Round 7. E31's primary is reported not_estimable.
- **(f)** ADVISORY for Round 6. E51 reports the two known development defects (MG-877 FR-018) as categorised
  inter-implementation disagreement; the fix does not land before the freeze.
- **(g)** ADVISORY, chore C8.

## Chore C16 (slot-1 agent, branch chore/c16-e15-poller-retry, 2026-12-06; lead decision, reversible, before the MG-769 freeze)

### (i) E15 poller start retry under 0xC0000142 start-failure bursts

- **Finding** (lead): during machine-wide 0xC0000142 start-failure bursts, one failed PowerShell start in E15's Bound
  sweep set the unit to `poller_unavailable`, and `research.r6_e15` failed.
- **Change** (scripts/experiments/run_experiment.py): `poll_process` now runs a poller start check before it launches
  the measured studio CLI. The check runs the same `Get-NetTCPConnection -State Bound` cmdlet on the runner's own
  process, with up to 3 tries 2 s apart (`POLLER_START_TRIES`, `POLLER_RETRY_WAIT_S`). It retries only a PowerShell that
  produced no measurement: a start error, a timeout or a non-zero exit such as 0xC0000142. A completed sweep is never
  retried. Every retry finishes before the CLI launch, so the observation window is never shortened. If all 3 tries
  fail, the unit is still `poller_unavailable` and is never treated as a late-started measurement. In-run sweeps keep
  MG-779's existing 2 tries with no wait, unchanged. No measured value, threshold, ordering or result field changed.
- **Traceability**: every polled call in attempts.jsonl now carries `poller_start_attempts`, the number of poller start
  attempts for that unit. Each retry is also listed under Notes in deviations.md. result.json is unchanged.
- **Equivalence** (research's conditions 1-3; E15 is a check entry, so there is no deviation row). Code and tests are
  in commit a0086bb00 (first version 3f40e5f84).
  - Tests: `research.r6_e15` passed (1331 s) on the slot's Release build. Its new planted part is
    `start_retry_checks` in tests/r6/e15/test_e15.py. With 1 or 2 failed starts (an OSError, then exit 0xC0000142),
    `bound_rows` returns the same rows as with no failure. With 3 failed starts it raises OSError. Through
    `run_unit`: 0 or 1 failed start gives `observed` with 1 or 2 attempts; 3 failed starts give
    `poller_unavailable` with error `poller start: ...` and 3 attempts. Every failed start was the start check on the
    runner's own pid, and the poller was ready before the CLI launched (`ready_at <= launched_at`).
  - Dev-fixture comparison: the E15 dry run on 2 dev songs and 2 dev briefs through main's runner and through this
    branch's runner, with the same binaries. Both gave outcome not_estimable from 191 studio calls.
    - result.json is identical once the run-to-run timing fields are masked (`achieved_interval_ms_max`, `sweeps`).
    - deviations.md is identical apart from the run start time.
    - result.md is byte-identical.
    - attempts.jsonl is identical once timing, envelope hashes and the temporary root path are masked and
      `poller_start_attempts` is dropped. The branch has `poller_start_attempts` 1 on all 190 polled calls.
    - Endpoints, exits, ok flags and error codes are identical on every call.

## Chores C19-C21 (slot-1 agent, branch chore/c19-c21-runner-census-key-fixes, 2026-12-06; lead chores, before the e11/e14/e15/e17/e31/e39/e43/e44 script migration and the MG-769 freeze)

Research condition 9 holds for every item below. Each field read from studio output is in a fixture captured from real
output of the slot's Release build, on development songs or a development pool only. A key-presence test fails if the
key disappears. No registered input, holdout or backup was read.

### (j) C19: E44 runner census (research pre-run row 2026-12-07, 6894a4a52)

- **What**: E44 reports a census for each family and song:
  - cells realised by the family's own engine;
  - fallback cells, each with its refusing engine and diagnostic;
  - duplicate realisations: an equal realised-note hash to another family's realisation of the same song and seed;
  - distinct realisations out of 480 (`primary.n_distinct`).
  A family with no cell on its own engine anywhere is reported as "collapsed to fallback". An exploratory dedup
  effective number, labelled as such, keeps one realisation per song, seed and note hash, and uses the same song-cluster
  bootstrap (10,000 resamples, seed 20261203). Fallback cells stay in the registered primary, which is unchanged.
- **Why**: the MG-897 finding. `af_ground_bass` refuses sections shorter than 5 bars, so a contrast cell can sound like
  the primary family. Only counts were printed, so the refusing engine and the duplicates could not be named.
- **Product change** (additive; printed only with `--engine-family`): `studio validity matrix` adds three fields to its
  `engine_family` block:
  - `own_engine`;
  - `fallbacks`: one row per fallback cell (track, section, refusing_engine, fallback_engine, diagnostic, family_pick);
  - `notes_sha256`: the same hash as `realisation.notes_sha256`.
  `mgl::FamilyCounts` gains `ownEngine` and `fallbacks`, filled in `mgl::compile`. Compile output and the declared
  family are byte-identical. The command schema lists the new fields.
- **Evidence**: on dev 01_ignition (seed 20261203), contrast has 5 fallback cells of 33: `af_ground_bass [form.infeasible]`
  x2 (BASS INTRO/OUTRO) and `at_broken_contrary [accompaniment.infeasible]` x3 (CHORDS CHORUS1-3). Own-engine cells are
  declared 33, primary 22, alternate 29, contrast 28. All four note hashes differ.
- **Tests**: `research.r6_e44` (46 checks).
  - `real_fixture_census`: real fixtures in tests/r6/e44/fixtures/validity-matrix-01_ignition-{declared,primary,alternate,contrast}.json,
    with key presence and the 5-of-33 acceptance.
  - A planted collapsed contrast family. It shows 120 duplicates, "collapsed to fallback", 360 distinct of 480, a
    primary still on 480, and the dedup sensitivity on 360 rows.
  - The no-duplicate case. It shows 480 distinct, and the dedup estimate equals the primary.
  - The bounded real dry run. It shows 5 fallback cells per seed on 01_ignition.

### (k) C20: E39 sign-zero count and three filter tests

- **What**: `e39/analysis.py` counts `zero_differences` before the sign-zero branch, so the planted E63 case (5e-13)
  carries an integer.
- **Filter tests** (each fails when its filter is removed):
  - E17: voids and out-of-scope songs stay out of raw.json (22 units, not main-09 or main-14).
  - E31: raw.json holds the 15 unrelated albums and no related pair.
  - E43: a dry-mode run writes no raw.json and the result has no raw_tables. The bounded real dry run's manifest lists
    no raw_tables.
- **Tests**: `research.r6_e39` (25 checks), `research.r6_e17`, `research.r6_e31` (34 checks), `research.r6_e43` (34 checks).

### (l) C21: key mismatches against the studio builders

1. **E17 `transition_counts`**: an empty `{}` counts as absent (None, never zero).
2. **E17 `sep1`**: it was always False, because `studio analyze --all` prints `cadence_voice_separation`
   (metric_seam.cpp:303), not `voice_separation`. Both keys are accepted now. Real seams fixture:
   tests/r6/e17/fixtures/seams-01_ignition.json (01_ignition, seed 20261203, engine mode default, humanize off, groove
   0; per-track note lists dropped).
3. **E17 plan scan**: the comment strip is string-aware. `TITLE "a//b"; TRACK T { ENGINE tr_dropout }` finds tr_dropout.
4. **`research.r6_e17`**: prints `r6_e17: OK (78 checks)`.
5. **E11** reads `lab rank` as the product prints it:
   - candidates from `ranking.order`;
   - values by index of the top-level `objectives` [{metric, sense, weight}];
   - the top pick's pass is the plan-level adherence value, because no per-candidate pass is printed.
   - **Lead-visible note on directions**: `selectionJson` prints values that are already oriented (less = 1 - x,
     target = closeness, ranking.cpp `objectiveValue`). Mapping sense `less` to "min" would therefore flip them a second
     time. Every sense maps to max, and the test checks that the resulting non-dominated set equals the product's own
     first front.
   - Real fixtures: tests/r6/e11/fixtures/lab-rank-dev-{pareto,composite,chebyshev,sweep}.json (the four
     tests/fixtures/album songs). All four cells are observed.
   - The planted test now uses the real shape.
   - **Open items (not changed)**: E11 still writes `pool.json` (plan plus seeds), but `lab rank` reads only `.mgl` files
     in the pool folder and has a single `--compile-seed`. The registered 32-seed pools are therefore refused at run time
     (`lab.pool`). Also, with the plan-level pass, the top picks of one pool can never differ in pass value. Both need
     a lead decision before E11's run.
6. **E15 option A**: parked. It is over 2 h, and the lead decided to make it a separate chore. Findings were sent to
   the lead:
   - discover() picks `provider select`, which sends nothing;
   - E15 passes an mg.fault_schedule where an mg.mock_script is required;
   - E15 never records consent or opens a budget session.
   Nothing about E15 changed on this branch.
7. **E14** is aligned with the provider run manifest (studio_provider.cpp dispatchProvider):
   - **terminal state**: "ok" when `outcome` is sent, else `failed:<fault>` from `error_code` (FAULT_OF_CODE);
   - **budget_reserved**: 1 while `attempt.state` is reserved or dispatched, else 0;
   - **form_check**: read only if a later build prints it;
   - **the run manifest**: a failed call's envelope carries only `error.code`, so E14 reads the manifest through `--out`
     when the command offers it;
   - **the mock spec**: an mg.mock_script that carries the R6-032 schedule.
   The stop at `no_policy_parameter` is unchanged. Real fixtures: tests/r6/e14/fixtures/provider-send-mock-<fault>.json
   for all 7 faults (scratch project with consent and a budget session, policy none). Each gives exit 10,
   `failed:<fault>`, 1 call, mock, settled. Test: `research.r6_e14` (59 checks).

## Chores C23 and C24 (slot-4 agent, branch chore/c23-c24-sccache-job-budget, 2026-12-07; lead chores, reversible)

### (m) C23: a compiler server started inside a build-token job lost its console host (0xC0000142 on every compile)

- **Finding** (lead, 2026-12-06): for hours every compile through the shared sccache server (port 4226) failed at once
  with cl.exe exit 0xC0000142 (STATUS_DLL_INIT_FAILED), until the server was restarted. A server the lead started from
  its own shell worked (22:30, and again from 22:56 with SCCACHE_IDLE_TIMEOUT=0: 2300+ compiles, 0 errors); the server
  a client started inside an agent build after the first one hit sccache's 600 s idle timeout failed 629 compiles.
- **Root cause**: sccache starts its server with a new hidden console of its own, and that console's host
  (conhost.exe) is created in the same job as the server. When the server is started from inside a build, that job is
  mg_job_run's (tools/job_run, chore C6). When the build command ends, mg_job_run ended every leftover process in its
  job except sccache.exe and mspdbsrv.exe, so it ended the server's conhost.exe. The server lived on attached to a dead
  console, and every cl.exe it started from then on inherited that console and failed during loader init with
  0xC0000142. A restart from a shell outside any runner gave the server a console host nobody ends, which is why
  restarts helped. The idle timeout was the trigger (it made the next build start the server inside its job), not the
  cause; the job itself, the inherited handles and the error mode are not the cause either (a server started inside a
  job whose conhost survives works).
- **Evidence** (private port and cache only; the shared server on 4226 was never stopped, restarted or reconfigured):
  - `sccache --start-server` with SCCACHE_SERVER_PORT=4291, run plainly: 3 of 3 compiles of fresh sources OK; the
    server has its own conhost.exe child.
  - The same through the old `mg_job_run sccache --start-server` (ports 4292, 4293): the runner printed
    `mg_job_run: ended leftover process 74220 (conhost.exe)`, the server had no conhost child left, 3 of 3 compiles
    failed (`Compiler not supported: ""`), and the server's debug log shows `compiler status: exit code: 0xc0000142`
    for every compiler probe.
  - The live shared server (pid 77180, started by the lead at 22:56) has its own conhost.exe child, as the theory needs.
  - After the fix, the same through the new runner (port 4294): no conhost ended, the server keeps its own conhost.exe
    child, 3 of 3 compiles OK and no 0xc0000142 in its log. With no server on port 4295, a runner call started one
    there through the pre-start (about 0.1 s per call, also when a server already listens). The private servers on
    4291..4295 were stopped afterwards; the shared server on 4226 (pid 77180) was left as it was.
  - Observation (d), the opposite case: a server started by a client inside a build works for the rest of that build
    and breaks only when that build's runner ends; a server started from an agent shell whose command ran through the
    token wrapper (and so through mg_job_run) breaks when that command ends. Observation (e), private servers failing
    only at -j 8 with about 22 processes, matches neither the job nor the console and is the separate machine-wide
    process-start failure under load already handled by the start retries (chore C16) and the error mode (chore C17);
    not changed here.
- **Change** (tools/job_run/main.cpp; code only, no Windows setting touched):
  - The runner never ends a conhost.exe at the end of a command; a console host ends by itself once no process uses
    its console, so the leftovers it hosted still go away.
  - Before it creates its job, the runner pre-starts the shared server: when SCCACHE_DIR is set (cmake/msvc_env.cmake
    sets it) and sccache.exe is on PATH, it runs `sccache --start-server` with SCCACHE_IDLE_TIMEOUT=0, no inherited
    handles, its own hidden console and CREATE_BREAKAWAY_FROM_JOB (plain creation where a job above forbids breakaway),
    bounded to 30 s. A server already listening makes it exit at once (about 0.1 s, "Address in use"); otherwise the
    server starts outside the runner's job, so neither the end of the build nor a killed runner takes it down, and it
    no longer idles out. MG_JOB_RUN_SCCACHE=0 turns the pre-start off.
- **Tests**: governance.job_run now has 12 cases (regex in tests/governance/CMakeLists.txt). The test sets
  MG_JOB_RUN_SCCACHE=0 so no case touches the real server.
  - Case 10 `server_console_kept`: mg_error_mode_probe copied to sccache.exe starts itself as a server with its own
    hidden console (as sccache does) under the runner; after the runner returns, the server starts a console child,
    which must exit 0. Against the old runner the case fails with child exit c0000142 and
    `ended leftover process ... (conhost.exe)`, the planted reproduction of the incident.
  - Case 11 `prestart`: with a stand-in sccache.exe first on PATH and SCCACHE_DIR set, the stand-in records one
    `--start-server` with SCCACHE_IDLE_TIMEOUT=0 before the command runs.
  - Case 12 `prestart_off`: MG_JOB_RUN_SCCACHE=0 starts nothing.

### (n) C24: mix_texture_reviewer context summary over its 8192-byte default budget

- **Finding** (lead): the smallest mix_texture_reviewer summary of the 20-minute test plan was 8207 bytes, 15 over the
  8192-byte default (MG-220 budget, bytes; tokens are estimated as bytes / 4), so compressContext refused it with
  orch.ctx.budget_too_small.
- **Why the suite stayed green**: the merge of MG-894 (section ENERGY scales velocities, so loud sections carry
  three-digit mean velocities) added an exception for this one role in TestOrchContext::defaultsFitLongComposition
  (tests/unit/test_orch_context.cpp): it accepted the refusal and checked the role only at twice the budget.
- **Change** (src/orchestration/context_compression.cpp, mg_core, Qt-free): one more last-resort attempt after every
  droppable class the role does not need is gone. Per-section features then leave out their `section` label, which the
  sections list already holds in the same order with the same start bar as the feature's `from` (or `bar`), so no
  information is lost and every needed class (velocities and bar registers for this role) stays. Every summary that
  fit before is unchanged byte for byte, since the new attempt runs only where the old code refused.
- **Tests**: the exception is gone. defaultsFitLongComposition now requires every built-in role to fit 8192 bytes
  (and 2048 estimated tokens) with none of its needed classes omitted, and for a per-section summary checks that the
  features map one to one, in order, onto the sections by start bar (and by label where present).

## Chore C25 (agent, branch chore/c25-ci-token-jobrun, 2026-12-07; lead chore, reversible)

### (o) C25: governance.build_token and governance.job_run failed on the hosted CI runner only

- **Finding** (lead): `windows-ci` on main failed on these two tests in every completed run since they reached CI
  (runs 47728882729, 47735947377, 47743050317, 47753224582, 47767507861; 2026-12-07 from 01:24Z). Local gates passed
  both.
- **Root cause 1, build_token**: case 1 `success` stopped at the fail-closed rule of chore C17 (`no mg_job_run found`).
  The test gave the wrapper no runner, so the wrapper's lookup searched build/windows-msvc-ninja/Release and
  build/windows-msvc/Release of the checkout (and of the main checkout). CI builds with the windows-msvc-ci-ninja
  preset into build/windows-msvc-ci-ninja/Release, so nothing was found. Locally the lookup always found some slot's
  or the main checkout's runner, so the test also ran whatever runner happened to be there, not this build's.
- **Root cause 2, job_run**: case 5 `runner_killed` used execute_process TIMEOUT 3 to kill the runner. CMake 3.29 up to
  3.31.9 (and 4.0.0-4.0.4, 4.1.0-4.1.2) do not terminate the child when TIMEOUT is reached; CMake 3.31.10, 4.0.5 and
  4.1.3 restored it (their release notes: the command "once again terminates child processes when its TIMEOUT is
  reached"). The hosted windows-2022 image runs a CMake 3.x in that range (the build_token test already notes CMake
  3.x on CI); local machines run CMake 4.4. On CI the runner was therefore never killed: execute_process returned
  "Process terminated due to timeout" after 3 s, the tree ran on, the writer wrote its marker after 8 s, and the
  end-of-test check reported an orphan that no kill had made. The runner is not at fault: a local reproduction under
  outer jobs with BREAKAWAY_OK, SILENT_BREAKAWAY_OK and KILL_ON_JOB_CLOSE in every tried combination, with and without
  a console (CREATE_NO_WINDOW, DETACHED_PROCESS), ended the tree every time the runner really was killed.
- **Change** (tests only; cmake/build_token.cmake and mg_job_run unchanged, so real runs still refuse without a runner):
  - tests/governance/CMakeLists.txt passes `-DRUNNER=$<TARGET_FILE:mg_job_run>` to governance.build_token, and
    build_token_test.cmake sets MG_JOB_RUNNER from it (plus MG_JOB_RUN_SCCACHE=0, so no case touches the shared
    sccache server). Case 16 still proves the C17 rule: an explicit missing runner is refused with exit 1.
  - mg_error_mode_probe gained `--kill-after <ms> <command...>`: it starts the command as a plain child and after <ms>
    terminates that one process, as a killed parent or `timeout` would, and fails when the command had already ended.
    governance.job_run cases 5 and 6 and the no-runner control kill through it (TIMEOUT 60 stays only as a bound); the
    test prints the CMake version and shows the case's output when a marker survives.
- **Tests**: governance.build_token (16 cases) and governance.job_run (12 cases) pass locally on CMake 4.4. CI
  confirmation comes with the next push of main.
