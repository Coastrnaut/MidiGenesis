# Feature Specification: E17 seam baseline (MG-785, R6-055), pre-built to the pre-MG-769 boundary

**Feature Branch**: `feat/mg-885-785-seam-chain` (spec directory `specs/785-mg-785-e17-seam-baseline`)

**Created**: 2026-12-06

**Status**: Draft (pre-build; the run of record stays open)

**Input**: User description: "MG-785 E17 seam baseline: run E17 through the studio CLI, current engines vs the
boundary-aware engines (R6-200 melody, R6-201 transitions), scored with the seam metrics frozen by R6-014 before either
engine started; primary = held-out cadence-at-boundary rate from R6-217's realised-notes checker (notes_only key).
Pre-build to the pre-MG-769 boundary: implement and test the registered analysis on development fixtures and a simulated
studio CLI; the run of record waits. Follow the research rulings (B1 undefined handling, B3 per-boundary subtype, M6
secondaries with Holm, M4a unhumanised realisation with manifest assertions and note identity, related_by_construction
pairs, MG-766-off SMF equality, polyphonic scope, exploratory transition secondary)."

## Context

- E17 is a registered contrast entry (docs/lab/round6/experiments-r6.md, frozen in scripts/experiments/frozen.json; claim
  family C17-R3; methods wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, tost, holm; fallback
  sign_test; support predicate `holm_p < 0.05 and hl_shift(boundary-aware - current) > 0`). Its analysis is run by the
  repository runner (`scripts/experiments/run_experiment.py E17`), which calls the product only through the studio CLI.
- The research deviation log (docs/lab/paper/v2/deviation-log.md, E17 rows of 2026-12-05 and 2026-12-06) fixes, before
  any E17 run: the unhumanised realisation and note-identity check (M4a), the primary's classes and undefined handling
  (B1, B3), the definability check and defined-only secondary, the secondaries' units and Holm (M6), the onset-only scope
  (MG-885), the polyphonic-scope wait for `sep/1` (MG-890), the related-by-construction pairs, the MG-766-off equality
  check and attribution to R6-200, and the exploratory transition secondary (owner decision "Add exploratory test").
- Blocking predecessors of the run of record: MG-769 (evidence build freeze), MG-890 (`sep/1` voice separation in the
  realised-notes cadence checker, seam deviation 3) and MG-891 (studio route: `--engine-mode` on `studio analyze` and
  `studio snapshot --out`, structured `seams` block in `studio analyze --all`). Research binding condition (2026-12-06):
  no seam metric or `studio analyze` may run on output produced by MG-760 or MG-766 until seam deviation 3 is recorded.

## Clarifications

### Session 2026-12-06

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: When is the E17 outcome support, contrary or null? → A: support = raw one-sided exact Wilcoxon p < 0.05 and HL
  shift > 0 (Holm is applied once in R6-090), and the definability and `sep/1` rules pass; contrary = HL shift < 0 with
  its 95% bootstrap CI entirely below 0 (worse seams; no second primary p, since the runner records exactly one); null
  otherwise.
- Q: Which bootstrap settings do the primary and the secondaries use? → A: the shared stats defaults: 10,000
  resamples, seed 20261203, 95% percentile interval, songs resampled.
- Q: How is a song valued when some seeds fail technically in one arm? → A: per arm, the song value is the mean over the
  seeds where both arms completed (paired seeds); a song with no paired seed is excluded as technical, listed, and n is
  reported.
- Q: When is the pre-named sign-test fallback used? → A: its sign counts are always reported beside the primary; it
  grades the outcome (its one-sided p becomes the primary p) only if the exact Wilcoxon cannot be computed, with the
  reason.
- Q: How are per-boundary secondary values aggregated and which metrics form the secondary Holm family? → A: per song
  and seed, the mean over boundaries with a defined value (unknown values skipped and counted), then the seed mean; the
  Holm family is pitch jump, density step signed, density step absolute and harmonic continuity (4 members).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Registered E17 analysis is ready to run (Priority: P1)

An experiment runner invokes `run_experiment.py E17` on the evidence build. The E17 analysis realises the 24 R6-004
plans with both engine modes and the registered seeds (unhumanised), reads per-boundary seam values through the studio
CLI, computes the registered primary and its test, and writes a result with a manifest.

**Why this priority**: E17 cannot be graded without the analysis; the pre-build removes it from the critical path after
the freeze.

**Independent Test**: `research.r6_e17` runs the whole analysis against a simulated studio CLI (planted envelopes) and
checks every computed number against hand-computed expectations.

**Acceptance Scenarios**:

1. **Given** simulated per-boundary seam values for 24 songs x 5 seeds x 2 modes, **When** the analysis runs, **Then**
   the song rate is the count of boundaries with subtype PAC, IAC or HC over all boundaries of the song (undefined = 0,
   kept in the denominator), averaged over seeds, and the primary is the exact one-sided Wilcoxon signed-rank test of
   boundary-aware minus current over the paired song means, with raw p, Hodges-Lehmann shift and percentile bootstrap CI.
2. **Given** the registry song value `seam.cadence_at_boundary` differs from the subtype-based rate, **When** the analysis
   runs, **Then** only the per-boundary `cadence_subtype` is used (B3).
3. **Given** a run whose realisation record does not assert humanize off and groove 0, or lacks a scored-notes sha256,
   **When** the analysis would report a number, **Then** it refuses (`not_estimable` with the reason) (M4a).

---

### User Story 2 - Research rulings are enforced mechanically (Priority: P1)

The analysis applies every pre-run ruling in code so the result cannot be graded outside them.

**Why this priority**: the rulings were fixed before any run; enforcing them in the runner avoids post-hoc choices.

**Independent Test**: planted inputs for each ruling in `research.r6_e17`.

**Acceptance Scenarios**:

1. **Given** the undefined share per song and arm, **When** the paired Hodges-Lehmann shift of the undefined share has a
   bootstrap CI excluding 0 or an absolute shift above 0.10, **Then** "support" additionally requires the defined-only
   secondary (boundaries defined in both arms, paired by section index) to have a positive shift with a 95% CI excluding
   0; otherwise the outcome is graded inconclusive (definability confound) and reported as `null` with that reason (B1).
2. **Given** the scored-notes identity hashes of a song differ, within one arm and seed, between the unhumanised
   realisation and the default (humanised) realisation of the same plan and seed (pitch sequence per track, ignoring
   onset, duration and velocity), **When** the analysis runs, **Then** that song is void, listed and excluded from every
   seam number, and counted (M4a note identity; both arms get the same check). The default realisation's cadence scope
   is reported per arm as a diagnostic (count of flagged songs).
3. **Given** the boundary-aware arm's SMF bytes differ from a run with MG-766 off for some song and seed, **When** the
   analysis runs, **Then** the song is listed and its density step is labelled by_construction (MG-766 attribution
   rule); the contrast is reported as the effect of the R6-200 melody engine.
4. **Given** the polyphonic census (realised cadence scope per song), **When** the voice-separation step `sep/1` is not
   reported by the build (MG-890), **Then** the analysis does not grade a pooled primary: it returns `not_estimable` with
   reason `sep1_missing` and reports the monophonic and polyphonic strata separately as
   labelled diagnostics; the n = 10 fallback is never chosen by the analysis itself (PM and research decide).
5. **Given** the related-by-construction pairs main-02/main-03 and main-13/main-15, **When** the result is written,
   **Then** the primary is reported without them as a sensitivity row beside the registered primary over all 24 songs
   (research brief note 2f4ad7b85), each row naming the pairs.

---

### User Story 3 - Secondaries and the exploratory transition secondary (Priority: P2)

The analysis reports the registered secondaries and the owner-approved exploratory transition secondary apart from the
primary.

**Independent Test**: planted values in `research.r6_e17`.

**Acceptance Scenarios**:

1. **Given** per-boundary pitch jump, density step and harmonic continuity, **When** secondaries are computed, **Then**
   pitch jump is the raw mean in semitones (the saturated value shown for information only), density step is signed and
   absolute, harmonic continuity in its registry unit; each is tested two-sided (exact Wilcoxon), Holm-adjusted within
   the entry, and moves no claim; `seam.closing_tonic` and `seam.closing_long_note` are not E17 metrics and, where shown
   for the boundary-aware arm, are labelled by_construction (M6, M2).
2. **Given** within-section metrics for both arms, **When** non-inferiority is computed, **Then** TOST with margin 0.05
   is reported per metric.
3. **Given** the exploratory transition plan set (24 variant plans; set hash = sha256 of manifest.sha256 =
   aa7fac016fe0e09b1eac2cf5f9847139bfc8ceca3f81ba54dc7b604630db585c), **When** it is present and its hash matches,
   **Then** both modes run on both plan sets and the per-song difference in differences (variant BA - variant default) -
   (original BA - original default) is reported for `seam.pitch_jump` (semitones), `seam.harmonic_continuity` and
   `seam.cadence_at_boundary` (PAC/IAC/HC) with a Hodges-Lehmann shift and percentile bootstrap 95% CI (10,000
   resamples, seed 20261203, songs resampled); `seam.closing_tonic`, `seam.closing_long_note` and `seam.density_step`
   are by_construction for this arm and never evidence; `transition.*` rule counts are reported as a manipulation check; songs with
   an `mgl.compile.engine_fallback` warning on a TRANSITION section are listed and excluded from this secondary only; no
   p-value; labelled exploratory and claim-free. A set-hash mismatch refuses this secondary (reported), never the primary.

---

### User Story 4 - The pre-build never measures boundary-aware output (Priority: P1)

Until seam deviation 3 is recorded, no test or development run of this feature runs seam metrics or `studio analyze` on
output produced by MG-760 or MG-766.

**Independent Test**: the test suite uses only a simulated studio CLI for seam values; the dry run on the slot build
is restricted to entry, fixture and refusal checks.

**Acceptance Scenarios**:

1. **Given** the `research.r6_e17` test, **When** it runs, **Then** every seam value it reads comes from planted
   envelopes; it never starts a product binary with `--engine-mode boundary-aware` together with an analyze command.
2. **Given** the registered run on a build without MG-891's route, **When** the analysis starts, **Then** it returns
   `not_estimable` with reason `studio_route_missing` before any realisation.

### Edge Cases

- A song with no boundary: unknown (`no_boundary`), excluded from the primary with a count (technical, not metric-based);
  R6-004 songs all have boundaries (MG-756 census: 93 boundaries).
- A crash or timeout of a studio call: listed in attempts.jsonl as a pre-declared technical exclusion with its exit code;
  the song's arm values use only the seeds where both arms completed, and a song with no such seed is excluded (listed).
- All differences zero: exact Wilcoxon drops zeros; HL shift and CI are reported over all pairs; p = 1.
- A seed list other than the registered one: refused with `not_estimable`, reason `seeds_differ` (seeds are pinned in
  the analysis and the manifest).
- Variant plan folder missing (before research merges it): the exploratory secondary is reported `not_run` with reason;
  the primary is unaffected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The E17 analysis MUST realise each of the 24 R6-004 plans with seeds 20261203..20261207 in both engine modes
  (`default`, `boundary-aware`) through the studio CLI, unhumanised (humanize off, groove 0), and read the per-boundary
  seam report through one isolated adapter function targeting the MG-891 route.
- **FR-002**: The manifest/result MUST assert humanize = off and groove = 0 for every scored realisation and record the
  sha256 of every scored note list (`scored_notes.notes_sha256` per song); missing or false assertions refuse every E17
  number (M4a).
- **FR-003**: The analysis MUST check note identity per song, seed, arm and track between the unhumanised and the default
  (humanised) realisation (pitch sequence; onset, duration and velocity ignored) and void mismatching songs from every
  seam number, listing them; the arms are never compared for identity (the melody engine changes notes by design).
- **FR-004**: The primary MUST be the per-song (seed mean) rate of boundaries whose `cadence_subtype` is PAC, IAC or HC
  over all boundaries (undefined = 0, kept), compared by the exact one-sided Wilcoxon signed-rank test (boundary-aware
  above current) with raw p, HL shift and percentile bootstrap CI (10,000 resamples, seed 20261203, 95%) and the
  registered MDE (d = 0.55 at the family level, RP-175); Holm is never
  applied by the runner (R6-090). Outcome: support when p < 0.05 and HL > 0 (and FR-005/FR-009 allow grading); contrary
  when HL < 0 and its 95% CI lies entirely below 0; null otherwise. The paired sign test's counts are always reported as
  the pre-named fallback; it grades (its p becomes the primary p) only when the exact Wilcoxon cannot be computed.
- **FR-005**: The analysis MUST report per song and arm the undefined share and reasons, the paired HL shift of the
  undefined share with its bootstrap CI, the defined-only secondary, and the bounds (worst case: every undefined
  boundary set to 1 in the current arm and 0 in the boundary-aware arm; best case: the reverse; paired HL shift each,
  descriptive, no p); it MUST apply the
  definability rule of User Story 2, scenario 1, to the outcome.
- **FR-006**: The analysis MUST report the primary also without the related-by-construction pairs (sensitivity row).
- **FR-007**: Secondaries MUST follow M6 (pitch jump raw semitones; density step signed (a - b) and absolute (|a - b|)
  in notes per beat, with a and b the frozen contract's onset densities of the bar holding B and the bar holding B - 1,
  computed from the scored SMF and cross-checked against the report's relative value to 1e-9; harmonic continuity in its
  registry unit; two-sided exact Wilcoxon; Holm within the entry, applied in R6-090 like every adjustment, never by the
  runner; no claim) plus TOST non-inferiority (margin 0.05) for the within-section metrics, defined as every non-`seam.`
  registry metric reported with a normalised value by the analyze route. Each secondary is one result row with an id
  `E17.secondary.<name>` and one raw p; per song and seed the mean over boundaries with a defined value (unknowns skipped and
  counted), then the seed mean; the Holm family is pitch jump, density step signed, density step absolute and harmonic
  continuity; closing metrics labelled by_construction for the boundary-aware arm and never E17 metrics.
- **FR-008**: The analysis MUST compare, per song and seed, the boundary-aware arm's SMF sha256 with a run where MG-766 is
  off, list differences and label those songs' density step by_construction; the result attributes the contrast to R6-200.
- **FR-009**: The analysis MUST read the cadence scope per song; while the build reports no `sep/1` step it MUST refuse to
  grade the pooled primary (`not_estimable`, reason `sep1_missing`) and report the monophonic and polyphonic strata
  separately as diagnostics.
- **FR-010**: The exploratory transition secondary MUST follow US3-3 and be written apart from the registered result
  fields, labelled exploratory and claim-free. The variant folder defaults to `docs/lab/round6/e17-transition-variants/`
  (overridable for the test); each plan's sha256 must also match its manifest line.
- **FR-011**: The analysis MUST refuse (`not_estimable`, `studio_route_missing`) when the build's studio catalog lacks the
  MG-891 route, before realising anything.
- **FR-012**: The test `research.r6_e17` MUST exercise the analysis only on a simulated studio CLI and frozen fixtures and
  MUST pass with planted cases for every ruling; it is registered in tests/r6/experiments.cmake.
- **FR-013**: The run of record is an open task, blocked on MG-769, MG-890 and MG-891; this feature records evidence of the
  pre-build only (no result of record, no grading).
- **FR-014**: Offline only, 0 USD, no provider, no resend; outputs name files by paths relative to the repository root
  (no home-directory path); Python stdlib only, run with `python -I`, kept in scripts/experiments/e17/.

### Key Entities

- **Song arm record**: song, seed, mode, plan sha256, SMF sha256, realisation (humanize, groove), scored notes hashes,
  boundaries (index, section_after, cadence_subtype, values, unknown reasons), cadence scope.
- **E17 result**: outcome, primary block, definability block, sensitivity row, secondaries, exploratory block, voids,
  exclusions, by_construction labels, attribution note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `research.r6_e17` passes with 100% of planted ruling cases (B1, B3, M4a, M6, pairs, MG-766-off, sep/1,
  exploratory hash, route refusal) giving their expected outcomes; computed numbers equal hand-computed values to 1e-9.
- **SC-002**: The entry hash check passes (E17 entry unchanged; frozen.json untouched).
- **SC-003**: 0 seam or analyze calls on MG-760/766 output during the pre-build (simulated CLI only; logs name inputs).
- **SC-004**: The run-of-record task stays open in tasks.md, naming its three blockers.

## Assumptions

- Seeds 20261203..20261207 (the 20261203 family, five seeds as registered "24 songs x 5 seeds"); reversible lead decision.
- The MG-891 route is assumed as: `studio analyze --all --input PLAN.mgl --seeds S --engine-mode M --json` with a
  structured `seams` block (seam report schema `mg.seam_report/2`) and `studio snapshot --input PLAN.mgl --seed S
  --engine-mode M --out FILE.mid`; the adapter is one function so the run of record only re-checks it on the frozen build.
- The MG-766-off comparison uses an engine mode name exposed by MG-891/MG-766 if any; until one exists, the comparison is
  computed from the transition rule counts (zero changes on plans without a transition track), recorded as an adapter
  note. Reversible.
- `sep/1` presence is read from the cadence report (`voice_separation` field) once MG-890 defines it; absent = missing.
- Evidence: the CTest log of `research.r6_e17` in the build tree and the dry-run attempts under out/r6-dry/.
- Privacy and network: no provider, no network, no resend; nothing leaves the machine.
- The multiplicity registry lists E17's secondaries under the exploratory family `E17:exploratory` (BH), while the M6
  ruling says Holm within the entry. The runner records raw p only, so the analysis is the same either way; the result
  states the M6 Holm family, and the divergence is reported to the lead and research for R6-090 (registry unchanged
  here).
