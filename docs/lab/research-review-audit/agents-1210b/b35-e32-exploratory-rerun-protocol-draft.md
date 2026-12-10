# b35: E32 exploratory rerun after MG-1111, protocol draft (research, 2026-12-10)

Status: draft for the research lead. Nothing here has been run. No build, binary, token or provider was used to write it.
Sources: E32's frozen entry (docs/lab/round6/experiments-r6.md, "## E32"); rulings-2026-12-10.md §22, §25, §28, §29 and
the §29 correction; deviation items 27, 29, 30 and 46 (docs/lab/paper/deviations.md on origin/main); MG-1111 in
origin/round8/integ `.autonomy/ledger.json` and round8-plan.md; tools/evidence/entries/e32.cpp on origin/main;
agents-1210b/b22 PB-08, PB-34, PB-F15.

Note on inputs: rulings §28 cites `itemE32-draft.md` (sha256 d5db9a6f…0c1). No file by that name is on research/paper,
main or round8/integ, so this draft relies on the appended item 46 instead. The lead should name where the draft was
kept, or say it was consumed into item 46.

This draft does not restate any value from the E32-r3-analysis result. Where the result matters it cites §29.

## 1. Purpose and label

- E32 has three lines (§29 correction): (1) the frozen run of record, not_run (analysis_error), folder E32-r2;
  (2) the corrected-build re-analysis under deviation item 46, folder E32-r3-analysis; (3) this planned rerun.
- This rerun is a **separate prospective exploratory** run. Fixed label for every table, log and paper line:
  "E32 rerun on Round 8 build <sha> after the album-route fix (MG-1111); exploratory, not RC1, not confirmatory".
- It is never pooled with line 1 or line 2. It never replaces either. It enters no Holm family (C18-R4) and no R6-090
  adjustment. Its p values are reported raw and labelled exploratory.
- The paper's E32 conclusion stays on the registered entry, with the re-analysis as a disclosed deviation (§25 (ii)).
  The rerun may only add an exploratory sentence. It cannot move C18-R4, C19-R2 or C18-R2.
- Purpose: (a) measure part 2 for the first time, if the owner allows it (section 3); (b) check that part 1 reproduces
  on a Round 8 build with the same inputs.

## 2. What differs from the frozen entry, and why

- **The one intended change is MG-1111.** On the frozen build the offline `auto album` loop writes draft song branches
  only, and `album duplicates` reads only an album revision. So no part 2 unit could be scored (deviation 29; the
  development calls of deviation 30 saw only exit codes). MG-1111 makes `auto album` store an mg.album/1 revision
  naming every track branch it made, and adds the album step to E32's step list (tools/evidence/entries/e32.cpp).
  The MG-746 guard and its exemption are unchanged by its scope.
- **The build also carries the non-finite writer fix** (round8/e32-nonfinite c268946b9, item 46). Without it the
  rerun could fail the same way as E32-r2. It changes only the written form of non-finite values.
- **Nothing else may differ.** Unchanged: the research question, design, arms, units, primary metric, secondaries,
  methods (cluster_mean_t, wilson_ci, exact_mcnemar, wilcoxon_signed_rank_exact, hodges_lehmann, mann_whitney_auc,
  holm, sign_test fallback), support predicate, falsifier, stopping rule, exclusion rules, folds, seeds, fixtures and
  every registered constant in e32.cpp (MU 0.8, REUSE_RATE 0.05, AUC_LIMIT 0.6, FOLD_SEED 20261203, PLANT_SEEDS
  20261203/20261204, ALBUM_SEEDS 20261203..20261205, SONG_DIR, POSITIVE_ALBUM, REUSE_PAIRS, ALBUM_BRIEFS).
- **Other Round 8 changes.** A Round 8 build holds many changes besides MG-1111. Before the run, the lead lists every
  commit between 3190b5597 and the rerun build that touches a file on E32's path (the guard and its exemption, the
  planting code, src/analysis/diversity.cpp, the R6-008 screen, the album store and commands, the studio auto route,
  tools/evidence/entries/e32.cpp, the evidence stats library and the canonical writer). Each one is either MG-1111,
  the non-finite fix, or shown output-neutral by the defaults-identity record (section 4). Any other change on the
  path blocks the run until research rules on it.

## 3. Part 2: owner decision first

- §25 (ii): "Part 2 stays not run (deviations 29/30) unless the owner decides otherwise". The owner question is
  b22 PB-F15.
- MG-1111 only matters for part 2. Part 1 does not use the album route's revision. So:
  - **If the owner allows part 2:** the rerun runs part 1 and part 2. Part 2 is the new measurement.
  - **If not:** the rerun is part 1 only. It is then only a reproduction check, and research recommends it be dropped
    or run as a short reproducibility note, not as a third result line.
- Research's recommendation: ask PB-F15 before any further work on this protocol, and allow part 2 in the rerun only.
  The frozen record's part 2 stays "declared not run" either way.
- Part 2 comparisons use only arms produced in this rerun on this build (guard off, guard on, and arm C if the step
  list produces it). No E31 RC1 record is read as data. If an arm cannot be produced, its secondary is not_estimable
  with the reason, as registered.

## 4. Build identity and defaults identity

- **Build.** One Round 8 commit, after MG-1111 is recorded pass from a main gate (Round 8 merges into main after the
  experiments; MG-1111's ledger start is X06). The commit must contain c268946b9. Release preset, Windows x64 MSVC
  (the platform of record).
- **Binaries.** The studio binary and mg_evidence are copied out of that build into a dedicated folder (for example
  .claude/worktrees/e32-x-bin/<sha>/), never run from the frozen bin-root, the freeze worktree, a gate worktree or an
  active slot build. Record: source commit, preset, compiler full version, sha256 of each binary and the copied
  folder's manifest. Research re-hashes them before the run.
- **Defaults-identity record (required before the run).** On development and planted inputs only, never registered
  songs or briefs:
  1. Part 1 path: the copied studio and mg_evidence give byte-identical E32 part 1 outputs (plantings, album create,
     add-track, `album duplicates` reports, comparison detectors, and the analysis on finite inputs) against copies of
     the frozen binaries (hash-checked against bin-manifest cddd8b152, never run in place). Reuse item 46's five finite
     planted cases and add the dev-song planting and album calls.
  2. Guard unchanged: the guard's source and its exemption show no diff between 3190b5597 and the rerun build, and its
     default threshold is the same.
  3. The only steps.json difference between the frozen step list and the rerun step list is the added album step(s).
     The record shows that diff.
  4. E39 shares the oracle path: E39's oracle parity test passes on the rerun build, and E39's frozen record is not
     touched (§25 (ii); OD-R8-15 keeps E32 "keep, then migrate").
  5. MG-1111's own tests used development briefs only, not a registered brief (its acceptance text says "a development
     brief"; deviation 30's lesson). The lead confirms this from the spec's test list.
  Verdict line: IDENTICAL (part 1) and "one changed step" (album step), or the run is blocked.

## 5. Inputs, fixtures and seeds

- **Fixtures.** Extracted from the frozen commit by `git archive 3190b5597` of exactly the fixture folders the frozen
  run read relative to its root, as accepted in §29. The extraction's file list and hashes must equal the 78 fixture
  files E32-r3-analysis verified. The route-stage envelope sha256 for the part 1 inputs must equal the envelope_sha256
  E32-r2's attempts.jsonl recorded for the route stage. If the rerun build's route envelope differs only because of the
  added album step, the lead shows that the part 1 fields are byte-identical and research rules on it before the run.
- **Seeds: reused, not fresh.** All seeds are the registered ones (FOLD_SEED, PLANT_SEEDS, ALBUM_SEEDS). Reasons: the
  folds and plantings stay the registered units; no seed choice can be made after seeing a result; part 1 then
  checks reproduction directly. No fresh-seed replicate is part of this protocol. A fresh-seed run would need its own
  protocol and deviation entry, written before it is run.
- **Expected part 1 behaviour.** The pipeline is offline and seeded. With the same fixtures, seeds and an identical part
  1 path, part 1 should reproduce E32-r3-analysis. A difference is a finding about the build, reported as such. Neither
  line is preferred because of its value.
- **Never written:** E32-r2, E32-r3-analysis, the rc1 tree. Output goes to a new folder outside rc1, for example
  C:/GIT/MidiGenesis-out/r8-exploratory/E32-x1/.

## 6. Registered method and its validity guard

- Primary: mean per-song recall over the 24 cross-fit test songs, each song scored under the threshold frozen on the
  other fold; one-sided cluster_mean_t against MU 0.8. A threshold of +inf is the registered "flag nothing" candidate
  and is graded as in §25 (b), written as null with k_status "infinite".
- Validity guard and fallback, as coded: if the t test gives no p (fewer than 2 per-song values or no variance), the
  sign test on per-song recall above 0.8 is used (e32.cpp, "sign-test fallback", FR-005). The support predicate keeps
  its false-flag conjunct: the intended-reuse false-flag Wilson upper bound must exist and be at most 0.1.
- Run guards kept: the route stage refuses the run on any missing studio step or fixture; the analysis refuses any
  steps.json call out of order or missing; exclusions only for pre-declared technical failures, all listed in
  attempts.jsonl.
- Support predicate computed exactly as coded, on the raw p, and reported as "exploratory, raw p, not Holm-adjusted".
- Part 2 (if allowed): near-duplicate pairs per album, guard on vs off, Wilcoxon signed-rank exact with Hodges-Lehmann
  CI, unit = album brief, paired, as registered. Holm across secondaries as registered, within this run only.

## 7. Outcome-blind rules

- **Disclosure.** Research has seen the E32-r3-analysis result (§29) and the development exit codes of deviation 30
  before writing this protocol. This protocol is therefore written outcome-informed. That is why the rerun is
  exploratory. The paper says so in one plain line beside the rerun.
- **No change after seeing.** No method, threshold rule, constant, fold, seed, n, unit, exclusion rule, fallback or
  outcome rule differs from the frozen entry. None may be changed after seeing E32-r2, E32-r3-analysis or any rerun
  output. The fixed constants are listed in section 2.
- **No added analyses chosen from the result.** Any analysis not in the frozen entry (for example a per-fold or
  per-type breakdown beyond the registered per-type recall) is labelled post hoc and kept out of the summary line.
- **Order.** The pre-run note (section 9, item 1) and the deviation entry (section 8) are committed before the run.
  No rerun output is opened until both are on their branches and research has checked the defaults-identity record.
- **One run.** One attempt to completion. A technical failure (crash with exit code, timeout) may be re-attempted once
  in a new attempt folder, with both attempts kept and disclosed. A completed run is not repeated.

## 8. Cost and timing

- Offline only. No provider call, zero outbound connections, 0 USD. No key, no budget share.
- When: after T6 (research's verdict that the last evidence line has ended), after MG-1111 and c268946b9 are
  recorded pass from a main gate, and after PB-F15 is answered. Outside every quiet window. It never uses the frozen
  bin-root, the freeze worktree, the reserve-build binary or any MidiGenesis-out run folder of the MIDI lane.
- Running the copied binaries is not a build and needs no build token. It should not overlap a gate's test phase on
  the same machine, to keep timeouts honest.

## 9. Deviation-entry points for the lead

The lead appends one new item to docs/lab/paper/deviations.md before the run, with the owner's words given in the lead
session. Research checks every value before the append. Points it must state:

1. Date, entry, and the fixed label from section 1.
2. Why: E32-r2 not_run (item 46 cause cited, not restated); part 2 unmeasurable on the frozen build (items 29, 30);
   MG-1111 (commit, gate id, owner words "Auto album saves an album") makes `auto album` store an album revision.
3. Build: Round 8 commit, gate, presence of c268946b9, studio and mg_evidence sha256, copied-out folder.
4. Defaults identity: report path and sha256, verdict IDENTICAL for part 1, the steps.json diff (album step only),
   guard source unchanged, E39 parity pass.
5. Inputs: fixtures by `git archive 3190b5597` (file count and list hash, equal to E32-r3-analysis's 78), registered
   seeds reused, no fresh seeds.
6. Scope: part 1 and part 2, or part 1 only, with the owner's PB-F15 answer quoted and timed.
7. Outcome-informed: research had seen E32-r3-analysis and deviation 30's exit codes; nothing was changed after.
8. Not pooled, not RC1, not confirmatory, no Holm family; reported beside the two earlier lines; the paper's E32
   conclusion unchanged.
9. Offline, 0 USD, output folder, E32-r2 and E32-r3-analysis not written.
10. Owner: "<words>" (<time> EST, lead session). Research ruling: rulings-2026-12-1x.md §<n> at <sha>; this draft
    b35 at <sha>.

The result is recorded afterwards as a rulings line by research, not by editing the entry (as §28 did for item 46).

## 10. Acceptance checks (research verifies after the run)

1. Pre-run note and deviation entry committed before the earliest file time in the output folder.
2. Binary sha256 values in the run log equal the pre-run note; binaries ran from the copied-out folder.
3. Fixture files verify against a fresh `git archive 3190b5597`; part 1 route fields match E32-r2's recorded envelope
   (or the ruled exception of section 5).
4. Every registered constant and seed in the run's manifest equals section 2.
5. steps.json differs from the frozen step list only by the album step(s).
6. outputs.sha256 verifies; attempts.jsonl lists every call and every exclusion with its exit code; technical
   failures counted.
7. E32-r2 and E32-r3-analysis unchanged (their indexes and outputs.sha256 re-verify).
8. No studio provider call, no outbound connection, no spend (provider log empty; spend ledger unchanged).
9. Run log time is outside every quiet window and after T6.
10. Part 2 present only if PB-F15 allowed it; every part 2 arm came from this run.
11. The result is written with the section 1 label, raw p only, and reported beside the frozen not_run and the
    re-analysis, each on its own line.

## Open points for the research lead

- Where `itemE32-draft.md` (§28) lives now, so this draft can cite it by path.
- PB-F15 (part 2) should be put to the owner first; without part 2 the rerun adds little.
- MG-1111's ledger start reads "X06". If the rerun must wait for X06, the paper's third E32 line is "planned" at
  submission unless the order changes.
