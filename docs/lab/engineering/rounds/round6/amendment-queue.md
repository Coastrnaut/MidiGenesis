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
