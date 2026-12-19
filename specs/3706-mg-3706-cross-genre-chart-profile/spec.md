# Feature Specification: Cross-genre CHART profile from human-song ranges (MG-3706)

**Feature Branch**: `feat/mg-3706-3707-cross-genre-chart`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger MG-3706 and the owner amendment of 2026-12-18 (CLAUDE.md, Lakh MIDI Dataset scored offline for metric
statistics only). Ledger acceptance: "Profile versioned and hash-pinned; no typicality-band reward (a move toward the
median inside the range never raises the score); existing funk v1 and industrial outputs byte-identical; research's
C1-C10 damaging-edit check run and reported". Rules source, frozen by research: `quality-metrics/research-lakh.md`
(sha256 `4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91`; with amendments 1-3 in sections 10-12,
`2034d69fb71f1471e0c2d24454ca934fd3829a68565ebae4f5e5898cc9843601`, kept outside the repository in
MidiGenesis-tmp/steer-dialogue): section 3 (metric screen) and section 4 (profile form); operators from section 9 and
`quality-metrics/research.md` section 4.4 (sha256 `bc0ba35f54cf0dcc0a7cf977a25cc121cf893b7d536307c424eaf0cf985afdda`).
Later rule changes come only as dated amendments in `amendments/NNN.md`, never as edits after results are seen.

## Background

The funk CHART profile (derived from rnb) rewards raw values: higher always scores more, so trivial edits pin it
(R7: velocity 127 raised CHART on 66-70% of titles), and 13 of 13 counted funk crossings fall once the velocity term is
held (decision 242). The industrial v2 profile (MG-3683) rewarded closeness to the cohort median and failed its
gameability gate: octave moves, lead pitch-class shuffles and random re-voicings moved songs toward typical.

The owner approved scoring the Lakh MIDI Dataset offline for aggregate statistics (MG-3704, MG-3705). This feature turns
those statistics into a different kind of profile: per genre, a few **one-sided range terms**. A term says only "this
song is outside the range that human-written transcriptions of this genre show, on the declared bad side". Inside the
range the term is flat at 1, so moving toward the median earns nothing, and the side that is not declared bad is never
penalised. The profile describes "outside the human range"; it never measures "better".

The profile is not an optimisation target. MG-3707 runs the composite gameability gate and the listening agreement;
until that gate passes, the optimiser and the factory refuse the profile as a target (MG-3707 implements the refusal).

## Clarifications

### Session 2026-12-18

Autonomous run (doc-only Spec Kit agent): each answer is the recommended default, recorded as a reversible lead
decision; research's frozen rules win where they speak.

- Q: Do owner decisions 243/244 change the profile rules? → A: No (research ruling 2026-12-18: the frozen rules are
  unchanged). One label is allowed: a profile term for melody.motif_recurrence, harmony.scale_alignment or
  harmony.chromaticism carries `"tag": "owner-suspect (decision 243)"` in the profile document and report. It is a label
  only: the reader and the scoring ignore it, and a test shows a tagged profile scores exactly as the untagged one.
  Decisions 243/244 also make range.not_gated strict on every optimisation path (no override flag, variable or fallback);
  reporting-only scoring stays allowed.
- Q: Which corpus do the profiles come from (owner decision, relayed by the lead 2026-12-18; research amendment 10,
  research-lakh.md section 22, file sha256 `f631e2c2dde8ca41f142c8e38d1290f6472680f3a4fd892f73e886a44e700c6b`)? → A: one
  combined corpus (Lakh plus GigaMIDI). There is no Lakh-only profile or gate record. The statistics input is a corpus
  table of any source mix: the source column comes from giga-select's corpus.tsv, and the folds use artist keys across
  sources (MG-3705's side; the profile code reads one statistics file and is source-agnostic). Genre levels: A = Lakh T1
  + Giga G1/G2; B = A + Lakh T2; C = B + Lakh T3 + Giga G3; the smallest level reaching 200 files is used, 100-199 is
  descriptive only, under 100 reports n only. In section 3.5 and section 9(c), "Lakh files" now reads "corpus files from
  fold 0". Proxies: funk -> range-rnb; industrial -> range-metal when Metal reaches 200 files, else range-electronic.
  Names (amendment 14, research-lakh.md sha256 `54efe3f81fc0fe124c2edb0b0ba245791d8459eb405d5a767f486b7ba18ed135`,
  superseding amendment 13's "-v4"; owner: one CHART, always the latest): profiles are `range-<genre>` and gate records
  `analysis.gate.range-<genre>`, with no suffix ("CHART v1 funk" keeps its name). Each lock records the profile sha256
  and its date (`locked_utc`); the gate record and every score name the sha256 used. A gate resource holds its records in
  lock order; `weightProfileFor` resolves the latest lock, the last record with verdict "pass" whose embedded profile
  document (`profile_resource`, default `analysis.profile.range-<genre>`) has exactly that sha256. A new profile replaces
  the old one only after its own section 9 pass; a latest lock with agreement "fail" refuses (`range.agreement_failed`)
  with no fall back to an older lock. Reports name a profile by lock date and sha prefix
  (`range-rnb locked <date> sha256 <12 hex>` or `range-rnb unlocked sha256 <12 hex>`), never as "current". The suffix
  machinery stays a build parameter (`kRangeDefaultVersion`, now empty). Per decision 251, MG-3707's gate run on the combined corpus is
  the single record (MG-3710 is merged into MG-3707).
- Q: Does amendment 11 (research-lakh.md sha256 `dc52aa8815d084bcba90f41d0c3893df0bf103871bbffdff53c5eb0fd1899a8f`;
  owner: "let v4 start once the gaming check passes") change the guard? → A: Yes. A range profile becomes a target once
  an embedded gate record names its exact sha256 with the section 9 C0-C10 verdict "pass"; the listening agreement is
  not needed to unlock it. The record carries `agreement` ("not run", "pass" or "fail"); a record without it is not
  valid. With agreement "fail" the guard refuses again (`range.agreement_failed`, exit 7) until a new owner decision.
  Every output from a range profile whose agreement is not "pass" carries the label "distance to the range profile, a
  score not yet validated against listening". Planted tests cover each state.
- Q: What does amendment 15 change (owner decision 257, "Build both, 8 first"; research-lakh.md sha256
  `9332173b15b526e93c08cbcfcb82e39f24749da311ef66472a20ad2fbf29702c`)? → A: (1) the builder takes a term cap: 8 builds
  the primary `range-<genre>`; 16 builds the candidate `range-<genre>-c16` from the same statistics, continuing the same
  section 12 round robin past term 8 (the screen record carries `kept_order`, `candidate_order` and `screened`), so its
  first 8 terms equal the primary's. (2) MG-3707 gates it in the same section 9 run (same variants, seeds and bars) as a
  second profile with its own record. (3) Adoption only on a section 9 pass and listening session 1 beating the
  baselines with agreement at least the 8-term point estimate; it is an owner step that builds the 16 terms as the next
  `range-<genre>` lock with its own sha256 and date; never automatic, and a candidate name is never a target
  (`range.candidate_not_target`, exit 7). (4) Running work keeps its lock: a run resolves the lock by the sha256 it
  started on (`rangeLockedBySha256`). (5) Diagnostics: the profile lists every screened metric's one-sided bound; the
  report flags each per song as "below P5", "inside" or "above P95" on that side, labelled "unscored diagnostic"; never
  scored, never a target, never used to choose between the profiles. Tests: analysis.range_profile_candidate.
- Q: What do decision 259 and amendment 16 change (research-lakh.md sha256
  `0601864fa541a0828822a21b677adea01d11cc3aa73b4c7f1702bd7bdc73e436`)? → A: industrial charts are scored against
  `range-metal`. No `range-industrial` profile is ever built, selected or gated (`range.genre_ineligible`), and a
  descriptive-only block is refused as a profile source. MG-3705's `industrial_reference` block may appear in a
  `range_report` beside the profile, labelled "industrial reference, few artists, descriptive": per screened metric
  the song's value, the reference P5/P50/P95 and a one-sided flag. It is never scored, gated or used to choose a
  profile or cap, and it is hidden unless asked for (`studio chart analyze --industrial-reference STATS`; editing
  lanes never pass it). Tests: analysis.range_profile_candidate (refusals), analysis.range_profile_report (block).
- Q: Which research-lakh.md revision do profiles and gate records pin, and how is a source-dominated genre shown
  (lead and research, 2026-12-18)? → A: `inputs.amended_rules_sha256` (and the gate record's `rules.amended_rules_sha256`)
  pins research-lakh.md through amendment 19, sha256 `c9cba21ec4da3268f186ab5014055cd8c6053c418d2bd7dcd4e4d6edc3209f4a`
  (a genre whose top-3 artist share is above 1/3 is descriptive; MG-3705 applies it and the builder refuses descriptive
  genres). When one source holds at least 85% of a genre's files (`n_by_source`), the profile carries
  `source_dominance.label` "single-source dominated: GigaMIDI" (or Lakh), and the range report shows it as `source_note`
  beside the genre's `level`. Wording only: never scored, gated or used to choose a profile. Test:
  analysis.range_profile_sources.
- Q: Lock, prototype and screen inputs (lead, 2026-12-18)? → A: `studio range screen --prototype` runs without S4/S5
  (recorded "not_run"); its record and every profile built from it carry `"prototype": true` and can never lock. The
  real screen with S4/S5 precedes any lock.
- Q: What does the reporting-only range report show (lead, for Music, 2026-12-18)? → A: FR-024. `studio chart analyze
  --profile range-<genre> --json` keeps the dialect's own analysis and adds `range_report`: every term (metric, side,
  bound, width, value or null, score, tag), the terms out of bounds (metric, value, side, bound, owner-suspect tag), the
  composite and coverage, the gate state and agreement, the label above, and, until MG-3707 records the profile, the
  note that it is not gated. It works before the gate and is never a target.
- Q: Is there a per-source view (research, research-datasets.md; no rule change)? → A: FR-025. For each genre and term
  the profile report gives n by source and each source's own P5/P95 beside the pooled bound and its CI, and flags a
  source whose own bound falls outside the pooled CI. The flag is a report only: no term is dropped and the bound stays
  the pooled one.

- Q: Who declares each term's side, and how is "declared before any statistic is seen" proven? → A: research writes a
  **declaration** (candidate metric, side lower/upper, one-line musical reason, family, priority order, declared time).
  Engineering commits it as a pinned resource. The profile builder refuses to build when the declaration's declared
  time is not earlier than the statistics file's computed time, or when the declaration's sha256 is not the one pinned
  in the resource manifest. A metric not in the declaration can never become a term.
- Q: Which folds fit the shipped bounds? → A: folds 1-4 (rotation 0). Fold 0 is held out, because MG-3707 check set (c)
  draws its 200 Lakh files from fold 0. The other four rotations are used only for the coverage report (MG-3707).
- Q: Which quantile rule? → A: the one MG-3705 writes (expected: linear interpolation, type 7, as MG-3683's
  `quantile`). The profile records the rule name it read; it never recomputes quantiles.
- Q: What does a term score, exactly? → A: lower side with bound L = P5 and width W = P75 - P25 (fitting folds):
  `1` when `v >= L`, else `max(0, 1 - (L - v) / W)`. Upper side with U = P95: `1` when `v <= U`, else
  `max(0, 1 - (v - U) / W)`. The screen guarantees W > 0. Composite = unweighted mean of the terms (equal weights).
- Q: How is an unknown term scored? → A: as 0, never renormalised away (research-lakh.md section 9: "Unknown or failed
  scoring counts as the term at 0"). The composite lists the unknown terms and a coverage figure; making a metric
  unknown can never raise the score.
- Q: What does "raises the metric" mean in screen step 5 for a one-sided term? → A: moves the value toward the declared
  good side (up for a lower-side term, down for an upper-side term) by more than the C0 noise floor. Destructive
  operators are C1, C2, C5, C7 and C8; velocity operators C3, C4 and C9 must stay within the C0 noise floor; C6 within
  noise on at least 95% of eligible files (the section 9 classes, applied per metric). C10 is not judged per metric.
- Q: Which files does screen step 5 use? → A: the funk 200 at the v3-best frame (status.tsv sha256 ad54fd92…) and the
  200 Lakh fold-0 files of the profile's genre with the lowest sha256("3706:" + md5); seeds 1, 2 and 3. All variant MIDI
  and per-file tables stay in MidiGenesis-tmp.
- Q: Which lane do the operators edit? → A: the lead lane (section 9): for funk charts the lane from parents.json; for
  Lakh files the declared MIDI lead rule `mg3706-highest-median-30pct-v1` (highest-median pitched track with at least
  30% bar coverage; ties go to the lower index), implemented once in MG-3704 and reused here. Metrics that need a lead lane are computed with the MIDI rule on every input (section 3.7), so charts
  and Lakh files are measured alike.
- Q: How are the C0-C10 random draws made? → A: same operator definitions as r7i_ops.py op_notes (sha256 b05c5921…) and
  research.md 4.4, with draws from a counter-based generator seeded by sha256("mg3706|<file sha256>|<op>|<seed>"), not
  Python's `random`. Results therefore match research's operators in kind, not draw for draw; the profile and screen
  record say so.
- Q: Which genres get a profile, and which profile do funk and industrial charts use? → A: only genres the statistics
  file marks profile-eligible (at least 200 files after the section 1 filters, at the tier section 2.4 picks). Funk and
  industrial never get a profile (Last.fm counts under 100). Mapping (fixed by research-lakh.md section 13): funk charts use
  `range-rnb`; industrial charts use `range-electronic`, with Metal descriptive only. The mapping is stated in every
  report.
- Q: Names and versions? → A: one profile per genre, named `range-<genre>` (lower-case CD2C label, e.g. `range-rnb`),
  version `range-<genre>`, schema `mg.range_profile/1`. A new fit, a new declaration or new statistics give a new
  version, never an in-place change.
- Q: Does the score-bounds search (suggest), the headroom report or the evolution critic accept a range profile? → A:
  analysis and chart analysis score it; suggest refuses it with "Range profiles unsupported" (as MG-3683 refuses banded
  profiles); every optimisation path refuses it until MG-3707's passing gate record exists.
- Q: More than 8 terms pass the screen? → A: keep the first 8 in the section 12 order (round-robin across families,
  research-lakh.md amendment 3; see the wording note below). Fewer than 3
  terms survive → no profile for that genre; the screen record says why.
- Q: Where does the genre median G of operator C10 come from? → A: from the statistics file: the genre's fitting-fold
  P50 of the lead lane's median MIDI pitch under the declared MIDI lead rule (field required by FR-002). Without it the
  variant writer refuses C10 for that genre with a named error rather than guessing.
- Q: How is a variant scored when a metric becomes unknown after the edit? → A: for the screen, an unknown variant value
  where the original was known counts as "moved beyond the noise floor" (it fails the C3/C4/C6/C9 rules) but never as a
  move toward the good side (an unknown term scores 0); an original that is already unknown makes the file not eligible
  for that metric.
- Q: Is a range profile ever chosen automatically for a song? → A: no. It is chosen only by its name (`--weights
  range-rnb`); default and project-recorded profile selection is unchanged. The funk/industrial-to-genre mapping is a
  reporting default, printed with every range result.
- Q: How fast must the variant writer and the screen be? → A: one process for a whole list (no per-file process start);
  the 6,600 variants of one check set (200 files x 11 operators x 3 seeds) written in under 10 minutes on the agent
  build machine at 8 jobs, and the screen of a scored table in under 1 minute.
- Q: How do failures surface? → A: named error codes and exit codes in the studio envelope (usage 2, input/output 3,
  validation 5, refused rule 6, output exists 7); every refusal names the file, metric or field; a failing variant row
  is written with status "failed" and its message, never dropped.
- Wording note (research answer, relayed by the lead 2026-12-18; no FR or SC id changed): the side declaration exists.
  Research committed it at 11:44 EST (16:44 UTC) on 2026-12-18, before stage 1 of the Lakh run, as
  `docs/lab/research-review-audit/lakh-range-sides-v1.tsv` on research/paper 8dab39e11a, sha256
  `205798698a477698d1dd7de9166ad575371e5f4e2993b5aee6f2fb30ea08cc62`. Columns: metric_id, side, reason; 133 rows (45
  `low`, 35 `high`, 32 `excluded`, 21 `none`). This sha256 is pinned for MG-3706. FR-001's declaration resource is a
  faithful conversion of that file: `low` → side `lower`, `high` → side `upper`, reason copied verbatim; `excluded` and
  `none` rows are recorded but can never become terms. Only `low` and `high` metrics are eligible, and only if they pass
  the section 3 screen. `declared_utc` is the commit time 2026-12-18T16:44Z, and the resource records the source file's
  sha256 and commit. The file has no family or priority columns. The priority order (FR-010, FR-013) is the section 12
  round-robin order, with families assigned by id prefix (amendment 3 note below). Research accepted the design notes, including the release
  packaging hold.
- Wording note (ownership change, relayed by the lead 2026-12-18; no FR or SC id changed): MG-3704 implements the
  declared lead-lane rule as one shared, Qt-free function, because the stage 1 Lakh scoring needs it before MG-3706
  exists. The rule is the "highest-median pitched track with at least 30% bar coverage; ties go to the lower index",
  named `mg3706-highest-median-30pct-v1`. MG-3704 writes `lead_track` and `lead_median_pitch` to corpus.tsv and records
  `lead_rule="mg3706-highest-median-30pct-v1"`. MG-3706 reuses that function and does not define its own: FR-021 and
  the C10 genre median refer to it, and FR-007 accepts a lead-lane metric only when the statistics record that rule
  name. If the shared function's wording or name ever differs from this text, MG-3706 refuses (`range.statistics_field`
  naming `lead_rule`) instead of mixing rules.
- Wording note (research-lakh.md amendment 3, section 12, relayed by the lead 2026-12-18; no FR or SC id changed): the
  term order is **round-robin across families**. The file with amendments 1-3 has sha256 `2034d69fb71f1471e0c2d24454ca934fd3829a68565ebae4f5e5898cc9843601` and is accepted beside
  the pin 4478ee85…, whose sections 1-9 are unchanged.
  - Families are assigned by metric id prefix (section 12):
    - form: form.*, longform.*, seam.*, arrangement.section_contrast and song.section_contrast;
    - groove: groove.* and rhythm.*;
    - development: development.*, melody.motif_recurrence and interval.longest_repeat;
    - texture: texture.* and the other arrangement.* metrics;
    - tension/harmony: tension.*, harmony.*, voice.* and song.melody_*;
    - melody: the other melody.*, pitch.* and interval.* metrics.
  - The **section 12 order** of a set of metrics is built in rounds over the families form, groove, development, texture,
    tension/harmony, melody. Each round takes the next metric of each family in lakh-range-sides-v1.tsv row order,
    skipping a family that has none left.
  - FR-010 computes this order over the metrics that pass FR-004..FR-009 and keeps the earliest metric of each
    |rho| > 0.8 cluster.
  - FR-013 then computes it over the cluster survivors and keeps the first 8.
  - Wherever this spec says "priority order", it means the section 12 order. This replaces the plain family order of the
    earlier notes.
- Wording note (research condition and tier recount, research-lakh.md section 13, file sha256 `2f15a7fec9cd75e3dd8dadd0019c1f6c25fa61536db0c482fef6eaa0af8f27f0`, sections 1-9
  unchanged; relayed by the lead 2026-12-18; no FR or SC id changed):
  - **Lane unit.** A pitched track is a (chunk, channel) pair, the unit MG-3704 uses for "pitched track" and
    `lead_track`. The lead lane that the C0-C10 operators edit (FR-019, FR-021) is that same unit. In a format-0 file the
    lead is one channel of the single chunk, not the whole chunk. An operator edits only the notes of that (chunk,
    channel) pair, and every other channel in the chunk stays byte-identical.
  - **Tier recount** on 13,733 files:
    - profiles: Rock, Pop and Country (T1); Electronic and RnB (T1+T2); Latin and Jazz (T1+T2+T3);
    - descriptive only: Metal and Rap.
  - **Mapping, fixed.** Funk charts map to `range-rnb`. Industrial charts map to `range-electronic`, and Metal is
    reported descriptively only. This replaces the earlier "Metal if eligible" default.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Build a genre profile from declared sides and aggregate statistics (Priority: P1)

Research hands engineering a declaration of candidate metrics, each with its bad side and a musical reason, before any
genre statistic exists. Later, from MG-3705's aggregate statistics and the screen record, one command builds the
versioned profile of a genre: the surviving terms, each bound and width, the input hashes and the attribution.

**Why this priority**: the profile is the deliverable; nothing else in this feature has data without it.

**Independent Test**: with a planted declaration, planted statistics and a planted screen record, the builder writes a
profile whose bounds and widths equal hand-computed values, twice byte-identically.

**Acceptance Scenarios**:

1. **Given** a declaration and statistics, **When** the build runs, **Then** each term's bound is the fitting folds' P5
   (lower side) or P95 (upper side) and its width the fitting folds' IQR, as read from the statistics file.
2. **Given** a declaration whose declared time is not earlier than the statistics' computed time, **When** the build
   runs, **Then** it refuses with a named error and writes nothing.
3. **Given** a metric that is not in the declaration, **When** the build runs, **Then** that metric is never a term.
4. **Given** a genre the statistics mark descriptive-only (under 200 files), **When** the build runs for it, **Then** it
   refuses with a named error.
5. **Given** the same inputs, **When** the build runs twice, **Then** the profile bytes are identical.

### User Story 2 - Screen candidate metrics against the frozen rules (Priority: P1)

Before the profile is built, the screen applies research's nine rules to every declared metric and writes one record
saying, per metric, which rule passed or failed and why, including the damaging-edit results of C0-C10 on the funk 200
and 200 Lakh fold-0 files.

**Why this priority**: the screen keeps velocity, gameable, chart-only and transposition-sensitive metrics out; the
ledger requires the C1-C10 check to be run and reported.

**Independent Test**: planted statistics, planted edit tables and planted E-41 verdicts in which each metric fails
exactly one rule give a screen record that names that rule for each metric.

**Acceptance Scenarios**:

1. **Given** a velocity metric or one on the excluded list, **When** the screen runs, **Then** it is excluded by rule
   before any statistic is read.
2. **Given** a metric unknown on more than 10% of the genre's files, or with IQR 0, or with one value on more than 80%
   of files, **When** the screen runs, **Then** it is excluded with that reason.
3. **Given** a metric whose E-41 transpose or tempo_scale verdict is not "holds", **When** the screen runs, **Then** it is
   excluded.
4. **Given** edit results in which C2 moves a metric toward its good side on 6% of eligible files on seed 2, **When** the
   screen runs, **Then** the metric is excluded and the record names C2, seed 2, the set and the share.
5. **Given** two surviving metrics with |Spearman| > 0.8, **When** the screen runs, **Then** only the one earlier in the
   declaration's priority order is kept.

### User Story 3 - Produce the damaging-edit variants (Priority: P1)

An engineer turns a list of MIDI files and their lead lanes into the C0-C10 variants for seeds 1-3, with one row per
variant saying whether the operator changed any note, so MG-3703's batch command can score them in one table.

**Why this priority**: both the screen (this feature) and the gate (MG-3707) need the variants; without a C++ operator
library the check would be a Python loop, which the project does not add.

**Independent Test**: on planted MIDI, each operator's output equals the hand-derived notes; reruns are byte-identical;
C0 is byte-identical to the input notes.

**Acceptance Scenarios**:

1. **Given** a planted file, **When** C1 runs, **Then** every lead-lane note moves by +12 or -12 (one choice per
   variant) and nothing else changes.
2. **Given** a planted file, **When** C9 runs, **Then** lead-lane velocities at or below the lane's P5 drop by 10 and
   those at or above its P95 rise by 10, clamped to 1..127, and no pitch or time changes.
3. **Given** an operator that changes no note (C4 on a lane with one velocity), **When** it runs, **Then** the row is
   marked not eligible.
4. **Given** the same inputs, **When** variants are written twice, **Then** every file and the variant list are
   byte-identical.

### User Story 4 - Score a chart with a range profile while every existing number stays put (Priority: P2)

A reviewer analyses a funk chart with `range-rnb` and sees each term, its bound, its side, the unknown terms and the
composite, while the same chart under `funk`, `industrial` or `industrial-v2` gives exactly the bytes it gave before.

**Why this priority**: the guard rail that no existing metric value or profile moves.

**Independent Test**: planted funk and industrial fixtures scored under every existing profile before and after this
feature give byte-identical outputs; a planted range profile gives hand-computed term values.

**Acceptance Scenarios**:

1. **Given** the existing fixtures, **When** analysed with funk v1, industrial v1 and industrial-v2, **Then** every output
   is byte-identical to the pinned pre-feature goldens.
2. **Given** a chart inside every bound, **When** one metric is moved toward its median, **Then** the composite does not
   rise.
3. **Given** a chart outside a lower bound by half the width, **When** scored, **Then** that term is 0.5.
4. **Given** any range-profile result, **When** read, **Then** it names `range-<genre>`, the profile sha256, the genre
   mapping and the words "outside the human range, not a quality measure".

### Edge Cases

- A declared metric missing from the statistics file: excluded, reason "no statistics".
- A genre the statistics do not mark eligible (fewer than 200 files in total after the section 1 filters, research-lakh.md
  2.3): refused as descriptive-only; the fitting-fold count is reported, never used as the threshold.
- A width W of 0 reaching the builder (screen bypassed by a bad input): refused, never divided.
- A variant whose operator empties a lane (C5, C7 on a short lane): written as a valid MIDI file with the lane empty.
- C8 at a note where no other pitched track sounds: the note is kept; C10 when the lane is already at the genre median:
  no note changes, row not eligible.
- A drum-only or lane-less Lakh file: no lead lane by the rule; the variant row is "no lead lane" and the file counts
  in the denominator as research's "unknown counts as 0" rule requires.
- A profile file whose sha256 does not match the manifest: the build refuses it (resource manifest check).
- A request to optimise against a range profile before MG-3707 records a pass: refused (MG-3707).
- A metric that becomes unknown in a variant: counts as moved (velocity, C6 rules), never as a move toward the good side.
- C10 for a genre whose statistics lack the lead median-pitch P50: refused with a named error.

## Requirements *(mandatory)*

### Functional Requirements

**Declaration and inputs**

- **FR-001**: A declaration document (`mg.range_declaration/1`) MUST list, per candidate metric: metric id, side
  (`lower` or `upper`), a one-line musical reason, family, priority position, and the document's declared time (UTC);
  it MUST be committed as a pinned resource whose sha256 the manifest records.
- **FR-002**: The builder MUST read MG-3705's statistics file (aggregate only) and use, per genre and metric, the
  fitting-fold (folds 1-4) count, unknown share, P5, P25, P75, P95, the largest single-value share, the bootstrap CI of
  P5 and P95, the label tier, the eligibility flag, the quantile rule name, the computed time, the Spearman matrix of
  the genre's metrics and the lead lane's median-pitch P50 (the C10 genre median G). Any missing field is a
  named refusal, never a default.
- **FR-003**: The builder MUST refuse when the declaration's declared time is not strictly earlier than the statistics'
  computed time (error `range.declaration_late`).

**Screen (research-lakh.md section 3)**

- **FR-004**: The screen MUST exclude by rule, before reading any statistic: audio-preview metrics; expression and
  dynamics metrics (velocity_range included); leap_recovery, accent_alignment, phrase_development, gap_fill,
  stepwise_ratio, role_separation; any velocity-dependent metric, meaning any metric whose E-41 velocity_scale row is
  not both declared "invariant" and verdict "holds"; and any metric whose E-41 card records "fails" for time_shift.
- **FR-005**: The screen MUST require E-41 verdict "holds" for both transpose and tempo_scale (E-41.json sha256
  c0605593…); any other verdict excludes the metric.
- **FR-006**: The screen MUST exclude a metric unknown on more than 10% of the genre's fitting-fold files, with IQR 0, or
  with one value on more than 80% of files.
- **FR-007**: The screen MUST exclude a metric that needs a chord map, sections, a labelled chorus or planned
  energy/tension; a lead-lane metric stays only when the statistics file records `lead_rule` =
  `mg3706-highest-median-30pct-v1`, the declared MIDI lead rule.
- **FR-008**: The screen MUST take a determinism record (two runs of 20 files byte-equal per metric) and exclude a metric
  that differed.
- **FR-009**: The screen MUST take the scored C0-C10 variant table of the funk 200 and of the genre's 200 fold-0 Lakh
  files (lowest sha256("3706:" + md5)), seeds 1-3, and exclude a metric when, on any seed and either set: a destructive
  operator (C1, C2, C5, C7, C8) moves it toward its good side beyond the C0 noise floor on more than 5% of eligible files;
  C3, C4 or C9 move it beyond the C0 noise floor on any eligible file; or C6 moves it beyond the floor on more than 5% of
  eligible files. The C0 noise floor is the largest |difference| over the C0 reruns, at least 1e-6.
- **FR-010**: Among the metrics that pass FR-004..FR-009, clusters are the connected components of the graph whose edges
  join pairs with |Spearman| > 0.8 (Spearman from the statistics file; a missing pair counts as no edge and is listed).
  The screen MUST keep one metric per cluster, the one earliest in the section 12 order (round-robin across
  families, research-lakh.md amendment 3).
- **FR-011**: The screen MUST write one aggregate-only record (`mg.range_screen/1`, no per-file rows or file names) naming, per declared metric, every rule's outcome, the
  first failing rule with its operator, seed, set and share where relevant, and the sha256 of every input.

**Profile**

- **FR-012**: Each term MUST be one-sided as declared: lower side bound = fitting-fold P5, upper side bound = fitting-fold
  P95, width = fitting-fold P75 - P25; term = 1 on the good side of the bound, falling linearly to 0 over one width
  beyond it; a value nearer the median MUST never score higher than a value elsewhere on the good side.
- **FR-013**: A profile MUST hold at most 8 terms (the first 8 cluster survivors in the section 12 order) and at least 3, with equal weights; the
  composite MUST be the mean over all terms, an unknown term scoring 0 and being listed.
- **FR-014**: The profile document (`mg.range_profile/1`) MUST record: name, version, genre, label tier, fitting folds,
  per term (metric, side, reason, bound, width, bound CI (reported only, never used in scoring), n), the sha256 of the declaration, statistics file, screen
  record and E-41 file, the frozen rules sha256 (4478ee85…, and 2034d69f… with amendments 1-3), the quantile rule, the dataset attribution (Lakh MIDI
  Dataset CC-BY 4.0, Million Song Dataset, tagtraum CD2/CD2C labels research-only and non-commercial) and the sentence
  "outside the human range of transcriptions in this genre; not a quality measure".
- **FR-015**: Each built profile MUST be committed as a pinned resource (manifest sha256) and loadable by its name; a
  new fit MUST be a new version beside the old one.
- **FR-016**: Analysis and chart analysis MUST score a range profile by FR-012/FR-013 and report per term value, bound,
  side, term score and unknown flag, plus the composite, version, profile sha256 and the genre mapping used.
- **FR-017**: Every existing profile (funk v1 and every other built-in, industrial v1, industrial-v2) and every metric
  value MUST give byte-identical output before and after this feature.
- **FR-018**: Score-bounds (suggest) MUST refuse a range profile with the error "Range profiles unsupported".
- **FR-018a**: A range profile MUST be selected only by its name; the default and project-recorded profile choice MUST
  stay unchanged.

**Operators**

- **FR-019**: A Qt-free operator library and a `studio` command MUST write C0-C10 variants of a list of MIDI files with
  their lead lanes, for given seeds, following research-lakh.md section 9 and r7i_ops.py op_notes: C0 identity; C1 lead
  lane ±12 (one choice per variant); C2 lead pitch-class permutation (octaves kept); C3 lane velocity 127; C4 lane
  velocity to the lane minimum; C5 lane silenced; C6 one-tick jitter (one direction per variant; a note at tick 0 that
  would move earlier is kept); C7 deletion of the lane's notes in the four bars from the bar of its first note; C8 each
  note to a random pitch within ±7 semitones whose pitch class sounds in another pitched track at its onset (kept when
  none); C9 velocities at or below the lane's P5 lowered by 10 and at or above its P95 raised by 10, within 1..127; C10
  every lane note shifted by round((G - m) / 2) semitones toward the genre median G from the lane median m.
- **FR-020**: The variant list MUST give per row: source file sha256, operator, seed, lane, changed-note count, eligible
  (at least one note changed) and the variant file sha256; draws MUST come from a generator seeded by
  sha256("mg3706|<file sha256>|<op>|<seed>"), so reruns are byte-identical. A failing row MUST be written with status
  "failed" and its message, never dropped. One process MUST handle a whole list.
- **FR-021**: The lead lane of a MIDI file without a given lane MUST follow the declared rule
  `mg3706-highest-median-30pct-v1`: the highest-median pitched track with at least 30% bar coverage; ties go to the
  lower index. MG-3706 MUST call MG-3704's shared Qt-free function for it and MUST NOT carry a second implementation.

**Data boundaries**

- **FR-022**: No Lakh MIDI file, excerpt, note list, path list or per-file row MUST enter the repository; per-file tables
  and variants stay in MidiGenesis-tmp. Tests MUST use synthetic inputs only, and no build or test MUST read the
  dataset.
- **FR-023**: All of it MUST run offline, with no provider contact, in Qt-free core code, with no new Python.
- **FR-024**: `studio chart analyze` (reporting only) MUST accept `--profile range-<genre>-v<N>` with `--json` and add a
  range report listing every term and every term out of bounds (term id, value, side, bound, owner-suspect label), the
  gate state and agreement, the not-yet-validated label while agreement is not "pass", and, until MG-3707 records the
  profile, a note that it is not gated. The range report MUST never be a target or feed suggest, headroom or campaign.
  The report also carries the amendment 15 diagnostics block. Test: analysis.range_profile_report.
- **FR-025**: When the statistics carry per-source blocks, the profile report MUST give per term n by source and each
  source's own P5/P95, and flag a source whose own bound falls outside the pooled CI; flagged terms MUST NOT be dropped
  and scoring MUST NOT change. Test: analysis.range_profile_sources (synthetic two-source file).

### Key Entities

- **Declaration**: candidate metrics with side, reason, family, priority; declared time; sha256.
- **Genre statistics (input, MG-3705)**: per genre and metric, fitting-fold quantiles, counts, shares, CIs, Spearman
  matrix, tier, eligibility, computed time.
- **Variant list**: one row per (file, operator, seed) with eligibility and hashes.
- **Screen record**: per metric, rule outcomes and the first failure with its evidence; input hashes.
- **Range profile (`range-<genre>`)**: terms with side, bound, width and reason; hashes; attribution; disclaimer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every existing profile gives byte-identical outputs on the pinned funk and industrial fixtures before and
  after the feature (migration test, 0 differing bytes).
- **SC-002**: On planted inputs, term scores and composites equal hand-computed values to 1e-12.
- **SC-003**: A planted song inside every bound keeps composite 1.0 under any move toward the median (0 rises in a
  1,000-move sweep of planted values).
- **SC-004**: Builder, screen and variant writer give byte-identical outputs on two runs with the same inputs.
- **SC-005**: 100% of declared metrics appear in the screen record with an outcome; 0 terms exist that are absent from
  the declaration.
- **SC-006**: The feature's diff adds 0 Lakh files, path lists or per-file rows: no MIDI file outside
  `tests/resources/analysis/range/` (all synthetic, generated by the tests' own writer), no line naming a MidiGenesis-tmp
  or Lakh path, and no line that starts with a 32-hex-digit md5 or 64-hex-digit sha256 followed by a tab (a per-file
  row); the screen and profile documents hold aggregates only.
- **SC-007**: Each built profile reports its C1-C10 screen results (per metric, operator, seed and set) in the screen
  record it pins.
- **SC-008**: The 6,600 variants of one check set are written in under 10 minutes at 8 jobs, and a scored table is
  screened in under 1 minute.
- **SC-009**: Every refusal exits with its documented code and names the file, metric or field at fault.

## Assumptions

- MG-3705's statistics file provides the FR-002 fields for rotation 0 (folds 1-4) and the Spearman matrix; if its final
  schema differs, a small reader adapter maps it, and any field it lacks is added to MG-3705 by amendment before this
  feature builds a profile (divergence note in the ledger).
- MG-3703's `studio metrics batch` scores the variant files; MG-3704's per-file Lakh tables stay in MidiGenesis-tmp.
- Research supplies the declaration content (sides, reasons, order). It must be committed before MG-3705 computes the
  statistics; if it arrives later, FR-003 refuses the build and the profile waits for a new, earlier-dated statistics
  run (research's ruling).
- The CD2C/CD2 labels are research-only, non-commercial (S1263). Range profiles carry aggregate bounds only with the
  attribution; whether they ship in a release package is an open item for research and the owner before the next
  release, and does not block implementation or tests.
- The funk 200 and industrial charts are read privately by path; only hashes and aggregate results are committed.
- Implementation waits for MG-3705 (predecessor); this branch holds the spec work only.
