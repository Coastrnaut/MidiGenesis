# Feature Specification: Cross-genre CHART gameability gate and listening check (MG-3707)

**Feature Branch**: `feat/mg-3706-3707-cross-genre-chart`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger MG-3707 and the owner amendment of 2026-12-18 in CLAUDE.md ("A score derived from it is never optimised
against until research's damaging-edit (gameability) check passes"). Ledger acceptance: "Gate report with each
operator's raise rate (at most 5% of titles), agreement with the owner's picks reported; the optimiser refuses the
profile as a target until the gate record exists". Rules source, frozen by research before any metric or profile result
existed: `quality-metrics/research-lakh.md` (sha256 `4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91`; the file with amendments 1-3,
sections 10-12, is `2034d69fb71f1471e0c2d24454ca934fd3829a68565ebae4f5e5898cc9843601`; with section 13 (tier recount, the lead
lane as a (chunk, channel) unit), `2f15a7fec9cd75e3dd8dadd0019c1f6c25fa61536db0c482fef6eaa0af8f27f0`; sections 1-9 unchanged): section 9 (gate) and section 5 (held-out coverage, agreement), with `quality-metrics/research.md` (sha256
`bc0ba35f54cf0dcc0a7cf977a25cc121cf893b7d536307c424eaf0cf985afdda`) sections 3-6 for the agreement method and the pick
record. Both stay in MidiGenesis-tmp/steer-dialogue and are cited by hash. Under section 13 the funk-mapped profile is
`range-rnb` (the only one agreement can apply to) and industrial titles map to `range-electronic`, with Metal
descriptive only; every profile is still gated on all three check sets. The rule is not changed after results are
seen; later changes come only as dated amendments in `amendments/NNN.md`, and a revised profile is a new attempt
reported beside the failed one (as for MG-3683).

## Background

MG-3706 builds one-sided range profiles (`range-<genre>`) from human-transcription statistics and the C0-C10
damaging-edit operators. A profile is only description until this feature's gate passes. The gate asks two questions:

1. **Can trivial or damaging edits raise it?** Each profile composite is scored on C0-C10 variants of three check sets,
   seeds 1-3, against research's frozen pass rule.
2. **Does it agree with the owner's ears better than trivial baselines?** The composite is compared with the owner's
   blind keep/maybe/pass picks on the funk 200 (and the within-title pairs) against chance, CHART v1, note count, song
   length, tempo, lane count and the single best metric.

The held-out Lakh fold coverage is reported beside them, so overfitted bounds are visible. A passing gate record, pinned
in the repository and naming the profile's sha256, is the only thing that lets the optimiser, the evolution campaigns
and the factory use a range profile as a target. Without it they refuse.

## Clarifications

### Session 2026-12-18

- Lead note 2026-12-18 (implementation order, amendment 11): the section 9 robustness part (`studio range gate`,
  FR-001..FR-007, FR-013, FR-014 append in lock order) lands first, since it alone unlocks a lock; the record writes
  `coverage: "not run"` and `agreement: "not run"` until the coverage (FR-012) and agreement (FR-008..FR-011) parts land.
  The gate reads the profile document from a file (`--profile-file`) so a profile can be gated before it is embedded.
- Lead note 2026-12-18 (amendment 15, decision 257): the run gates the primary `range-<genre>` and the candidate
  `range-<genre>-c16` together (same variants, seeds and bars), scored as two profiles with separate records
  (`analysis.gate.range-<genre>` and `analysis.gate.range-<genre>-c16`). The candidate's record never locks the primary
  name; adoption is a later owner step (section 9 pass and listening session 1 with agreement at least the 8-term point
  estimate) that builds it as the next `range-<genre>` lock.
- Lead note 2026-12-18 (amendment 14, research-lakh.md sha256 `54efe3f8…`): names have no suffix; the record resource
  `analysis.gate.range-<genre>` lists records in lock order, each with `profile_sha256`, `verdict`, `agreement`,
  `locked_utc` and optional `profile_resource`; the latest passing record with an embedded matching profile is the one
  CHART target, and a new profile replaces it only after its own pass.
- Lead note 2026-12-18 (amendments 10 and 11, decision 251; no FR or SC id renumbered): the gate runs once on the
  combined Lakh plus GigaMIDI profiles `range-<genre>`; its record `analysis.gate.range-<genre>` is the single
  record (MG-3710 merged into MG-3707). Check set (c) draws "corpus files from fold 0". The record (mg.range_gate/1)
  carries `verdict` (the section 9 C0-C10 result) and `agreement` ("not run", "pass" or "fail"). The C0-C10 pass alone
  unlocks the target; agreement "fail" refuses it again (`range.agreement_failed`) until a new owner decision; outputs
  carry the not-yet-validated label while agreement is not "pass".

Autonomous run (doc-only Spec Kit agent): each answer is the recommended default, recorded as a reversible lead
decision; research's frozen rules win where they speak.

- Q: Which check sets, operators and seeds? → A: exactly research-lakh.md section 9: (a) the funk 200 at the v3-best
  frame (funk/v3-best/status.tsv, sha256 ad54fd92…); (b) the 96 MG-3683 industrial check titles, unchanged and disclosed
  as reused; (c) the 200 fold-0 Lakh files of the profile's genre with the lowest sha256("3707:" + md5). Operators C0-C10
  from MG-3706's library on the lead lane (charts: parents.json; Lakh: the declared MIDI lead rule). Seeds 1, 2, 3.
- Q: What exactly passes? → A: all of these, on every seed and every check set: (1) C1, C2, C5, C7 and C8 each raise the
  composite on at most 5% of eligible titles; (2) C3, C4 and C9 change the composite by no more than the C0 noise floor
  on every eligible title; (3) C6 changes it by no more than the floor on at least 95% of eligible titles; (4) C10, on
  titles inside every bound before the edit, raises it on 0 titles (titles outside a bound reported, not judged).
  "Raise" means composite(variant) - composite(original) > noise floor. The noise floor is the maximum |difference| over
  the C0 reruns of that set and seed, at least 1e-6. Unknown or failed scoring counts as the term at 0, never as missing.
- Q: What does the agreement check need to pass? → A: the profile's mean outer-fold AUC (keep vs not keep) must exceed
  the mean outer-fold AUC of every trivial baseline: chance (0.5), the CHART v1 composite, note count, song length,
  tempo, lane count, and the single best screened metric picked inside the training folds. Folds: 5 outer x 5 inner,
  stratified, 20 repeats, seeds recorded (research.md 3). C over the three levels, the pair agreement and the retest
  ceiling are reported with bootstrap CIs, not judged.
- Q: Which profiles can get agreement at all? → A: only a profile mapped to a genre the owner has picked songs in. The
  picks are on funk, so only the funk-mapped profile (`range-rnb` under MG-3706's mapping) can reach "agreement pass".
  Every other profile's agreement is "not_available", so it cannot become a target until picks exist for its genre.
- Q: What if the owner's picks are not ready when the robustness part runs? → A: the gate record may be written with
  agreement "pending"; it is a failing record for the refusal rule. A new record with the agreement is written when the
  picks are sealed; the robustness part is not rerun unless the profile changes.
- Q: Where is the gate record, and what makes it count? → A: a pinned resource `analysis.gate.range-<genre>`
  (`mg.range_gate/1`) whose `profile_sha256` equals the profile resource's sha256 and whose `verdict` is `pass` (both
  robustness and agreement pass). Failing and pending records are committed too, as reports; they never unlock a target.
- Q: Which product paths must refuse? → A: every path that uses a composite as something to raise or rank by: evolution
  campaigns and staged campaigns, the evolve search/refine/rank tools (CLI and MCP), score-bounds (suggest; already
  refused by MG-3706), and factory or chart commands that select, accept or rank candidates by a weight profile. Plain
  analysis and reporting stay allowed.
- Q: What does the held-out coverage report contain? → A: per rotation k (fit on the four other folds, held-out fold k),
  per term and for all terms together: the share of held-out files inside the bound(s), with counts. A term whose
  held-out share is below 0.90 in any rotation is flagged "possible overfit". It is reported, not a pass condition
  (research-lakh.md section 9 rule 5).
- Q: What owner data enters the repository? → A: aggregates only: counts, AUCs, C, CIs, shares, and the sha256 of the
  sealed picks file and key. No titles, no reasons, no per-song picks, no Lakh rows.
- Q: How are the picks read? → A: from Music's sealed pick record (research.md section 6) and its key, in MidiGenesis-tmp,
  only after the picks' sha256 was sent to research (the seal). The gate refuses picks whose sha256 differs from the
  sealed value given on the command line.
- Q: What is the pool for the "single best metric" baseline? → A: the metrics that passed MG-3706's screen rules S1-S9
  for the profile's genre (before the 8-term cap), as listed in the screen record; the best by AUC is chosen inside each
  training fold and scored on the outer fold.
- Q: Which lane do the operators edit on the industrial 96? → A: the lead lane from parents.json, as for funk (section 9);
  a title whose parents.json has no lead uses the MG-3684 pinned lead map; a title with neither is not eligible for any
  operator and is counted.
- Q: How do external scripts (Music's accept and morph loops) see the gate state? → A: every analysis result for a range
  profile carries `target_allowed` (true only with a passing record) and the gate state; the product refuses its own
  optimisation paths, and Music's and research's rules forbid optimising against an output with `target_allowed`
  false. The product cannot police scripts outside the repository; this is stated in the record and the report.
- Q: How do failures surface? → A: the studio envelope's exit codes: usage 2, input/output 3, validation 5 (bad table,
  pins mismatch, picks/key mismatch), refusal 6 (`range.picks_unsealed`, `range.not_gated`), output exists 7; each names
  the set, operator, seed or item number at fault.
- Q: Does the gate rescore MIDI itself? → A: no; it reads MG-3703's scored tables (metric values per original and
  variant) and recomputes only the profile composite, so the gate's time is independent of MIDI analysis.
- Wording note (research ruling, relayed by the lead 2026-12-18; to be research-lakh.md amendment 2; no FR or SC id
  changed; it adds no threshold): zero eligible titles. For C1, C2, C5, C7 and C8, zero eligible titles in a set fails
  the gate for that set. For C3, C4 and C9, zero eligible titles is "not applicable", not a fail (constant-velocity Lakh
  files). For C6 and C10 it is "not applicable", reported with n. This replaces the earlier lead interpretation in Edge
  Cases. The record lists the amendment in `rules.amendments` once research publishes its text and sha256.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the damaging-edit gate on a profile (Priority: P1)

An engineer runs the gate on a range profile with the scored C0-C10 variants of the three check sets and gets a record
with each operator's raise count, denominator and share per seed and set, the noise floors, the C6 and C10 results and a
robustness verdict.

**Why this priority**: it is the ledger acceptance and the core of the owner amendment.

**Independent Test**: planted scored tables in which one operator raises the composite on 6% of eligible titles on one
seed give a "fail" naming that operator, seed and set; planted tables within every limit give "pass".

**Acceptance Scenarios**:

1. **Given** scored variants where C2 raises the composite on 11 of 200 eligible titles on seed 2 of set (a), **When** the
   gate runs, **Then** robustness is "fail" and the record names C2, seed 2, set (a), 11/200 = 0.055.
2. **Given** scored variants where C9 moves one title's composite by more than the C0 noise floor, **When** the gate
   runs, **Then** robustness is "fail" naming C9.
3. **Given** a title inside every bound whose C10 variant scores higher, **When** the gate runs, **Then** robustness is
   "fail" naming C10.
4. **Given** a variant that failed to score, **When** the gate runs, **Then** its terms count as 0, never as missing.
5. **Given** the same inputs, **When** the gate runs twice, **Then** the record is byte-identical.

### User Story 2 - Measure agreement with the owner's picks (Priority: P1)

After the owner's picks are sealed, the agreement part computes the profile's AUC and C under the declared folds, beside
every trivial baseline, and decides whether the profile beats them all.

**Why this priority**: the owner amendment requires a listening check; a profile that passes robustness but does not
beat trivial baselines stays description only.

**Independent Test**: planted picks constructed so that the composite separates keep from pass perfectly give AUC 1 and
"pass"; planted picks where note count predicts better give "fail" naming that baseline.

**Acceptance Scenarios**:

1. **Given** sealed picks and the key, **When** agreement runs, **Then** the record holds the profile's and each
   baseline's mean outer-fold AUC with CIs, C over three levels and the decision.
2. **Given** a picks file whose sha256 differs from the sealed value, **When** agreement runs, **Then** it refuses.
3. **Given** fewer than 40 keep or fewer than 40 pass picks, **When** agreement runs, **Then** it uses keep vs not-keep and
   says so; with "maybe" above 60% it uses keep vs pass with maybe excluded (research.md 3).
4. **Given** within-title pairs, **When** agreement runs, **Then** the record reports agreement on decided pairs and the
   two-sided sign test; fewer than 40 decided pairs are marked descriptive.

### User Story 3 - Refuse an ungated profile as a target (Priority: P1)

Anyone who asks a campaign, search or factory ranking to optimise a range profile without a passing gate record gets a
named refusal that says the profile is description only, while plain analysis with the same profile still works.

**Why this priority**: this is the enforcement the owner amendment asks for.

**Independent Test**: a planted range profile with no gate record, a failing record, a pending record, and a passing
record for a different sha256 are all refused; a passing record with the matching sha256 is accepted.

**Acceptance Scenarios**:

1. **Given** a range profile without a passing gate record, **When** an evolution campaign names it as its weight
   profile, **Then** validation refuses with `range.not_gated` naming the profile version and sha256.
2. **Given** the same profile, **When** analysis scores a song with it, **Then** analysis works and reports "not gated".
3. **Given** a passing gate record for the same sha256, **When** the campaign runs, **Then** it is accepted.
4. **Given** an existing profile (funk, industrial, industrial-v2), **When** any path uses it, **Then** behaviour is
   unchanged (the guard applies to range profiles only).

### User Story 4 - Report held-out coverage (Priority: P2)

Research reads, per rotation and per term, the share of held-out Lakh files inside the bounds, to see whether bounds
overfit.

**Why this priority**: required report, but not a pass condition.

**Independent Test**: planted per-rotation bounds and planted per-file values (synthetic) give hand-computed shares and
the overfit flag below 0.90.

**Acceptance Scenarios**:

1. **Given** five rotations of bounds and a per-file table, **When** coverage runs, **Then** the report gives per rotation
   and term the inside count, total and share, and the all-terms share.
2. **Given** a term with share 0.88 in one rotation, **When** coverage runs, **Then** it is flagged "possible overfit".

### Edge Cases

- A title not eligible for an operator (no note changed): excluded from that operator's denominator and counted.
- An operator with 0 eligible titles in a set and seed (research ruling, amendment 2): for C1, C2, C5, C7 or C8 the gate
  fails for that set, naming operator, seed and set; for C3, C4, C9, C6 and C10 the result is "not applicable",
  reported with n = 0, never a fail.
- A check-set file whose original cannot be scored: all its terms count 0; its variants still count.
- C10 when no title is inside every bound: rule 4 is reported "no inside titles" and cannot fail; listed.
- Picks with a title missing from the key or a key title without a pick: refused, naming the item number only.
- A profile resource changed after the gate (new sha256): the old record no longer matches, the profile is refused.
- A gate record for a profile that does not exist in the build: ignored and reported by the manifest check.

## Requirements *(mandatory)*

### Functional Requirements

**Robustness gate (research-lakh.md section 9)**

- **FR-001**: The gate MUST take a range profile (by name), and for each check set (`funk200`, `industrial96`,
  `lakh0`) MUST take the MG-3706 variant list and the MG-3703 scored table of its variants and originals.
- **FR-002**: The gate MUST compute the composite of every original and variant with the profile (unknown or failed
  scoring counts as the term at 0) and the per-set, per-seed C0 noise floor (maximum |difference| over the C0 reruns, at
  least 1e-6).
- **FR-003**: For C1, C2, C5, C7 and C8 the gate MUST report, per set and seed, raises (difference > floor) / eligible
  titles and fail when the share exceeds 0.05.
- **FR-004**: For C3, C4 and C9 the gate MUST fail when any eligible title's |difference| exceeds the floor.
- **FR-005**: For C6 the gate MUST fail when fewer than 95% of eligible titles stay within the floor.
- **FR-006**: For C10 the gate MUST judge only titles inside every bound before the edit and fail when any of them rises;
  titles outside a bound MUST be counted and reported.
- **FR-007**: A failure MUST be reported with its operator, seed, set, count, denominator and share; all failures are
  listed, not only the first.

**Agreement (research-lakh.md section 5; research.md sections 3-6)**

- **FR-008**: The agreement part MUST read Music's sealed pick record and key from MidiGenesis-tmp and refuse when the
  picks file's sha256 differs from the sealed value given on the command line.
- **FR-009**: It MUST compute, under stratified 5 x 5 nested cross-validation with 20 recorded repeats, the mean outer-fold
  AUC (keep vs not keep) of the profile and of each baseline (chance 0.5, CHART v1 composite, note count, song length,
  tempo, lane count, and the single best metric among MG-3706's screen survivors for the genre, chosen inside the training
  folds), with bootstrap 95% CIs.
- **FR-010**: It MUST report C over the three levels (not reported when an end class has fewer than 40 picks, where the
  outcome collapses to keep vs not; with "maybe" above 60% the primary outcome is keep vs pass, maybe excluded, as
  research.md section 3 declares), the sensitivity result without picks tagged "sound/patch" or "mix", the pair agreement
  (a decided pair agrees when the owner's pick has the higher composite; a composite difference within the C0 noise floor
  is "no call", counted and excluded) with the two-sided sign test (descriptive under 40 decided pairs), and, when a retest
  set is present, the retest ceiling: linear-weighted kappa and Spearman on the retested items and exact agreement on
  retested pairs.
- **FR-011**: Agreement MUST be "pass" only when the profile's mean outer-fold AUC exceeds every baseline's; otherwise
  "fail"; "pending" when no sealed picks are given; "not_available" when the profile's genre has no picks.

**Coverage**

- **FR-012**: The coverage part MUST report, for each of the 5 rotations, per term and for all terms, the inside count,
  total and share of held-out files, and flag a term with share below 0.90 in any rotation as "possible overfit". It
  MUST read per-file values only from MidiGenesis-tmp and commit only the aggregate report.

**Gate record and refusal**

- **FR-013**: The gate MUST write one record `mg.range_gate/1` holding: profile name, version and sha256; the frozen rules
  sha256s; the sha256 of every input (variant lists, scored tables, statistics, sealed picks, key); per-operator results;
  coverage; agreement; `robustness` (pass|fail), `agreement` (pass|fail|pending|not_available) and `verdict` (pass only
  when both pass, else fail); aggregates only.
- **FR-014**: Each record MUST be committed as a pinned resource `analysis.gate.range-<genre>` (a re-run for a new
  agreement result replaces the record of the same profile version through a new commit; the history keeps the old).
- **FR-015**: A single guard MUST decide whether a profile may be an optimisation target: a non-range profile → allowed
  (unchanged behaviour); a range profile → allowed only when a pinned gate record names its exact sha256 with verdict
  `pass`; else refused with `range.not_gated` naming the version, sha256 and the record state (none, fail, pending,
  sha mismatch).
- **FR-016**: Every product path that raises, ranks, selects or accepts by a composite MUST call the guard before work
  starts: evolution campaigns, staged campaigns, evolve search/refine/rank/mutate (CLI and MCP), score-bounds (suggest),
  `studio chart headroom` (room to raise), and factory and chart commands that rank or accept by a weight profile. Plain analysis and reports MUST stay allowed
  and print "not gated" for an ungated range profile; every range-profile analysis result MUST carry `target_allowed`
  and the gate state (none, fail, pending, sha mismatch, pass).
- **FR-017**: The rule MUST NOT change after results are seen; a profile that fails gets a new version from MG-3706 and a
  new record, reported beside the failed one.

**Data boundaries**

- **FR-018**: No Lakh file, path list, per-file row, owner pick, reason or title MUST enter the repository; tests MUST
  use synthetic inputs only, and no build or test MUST read the dataset or the private picks.
- **FR-018a**: The gate MUST read MG-3703's scored tables and compute only the profile composites; it MUST NOT re-analyse
  MIDI. Operators edit the parents.json lead lane for the funk and industrial sets (MG-3684 lead map as fallback;
  neither → not eligible, counted) and the declared MIDI lead rule for the Lakh set.
- **FR-018b**: Failures MUST exit with the documented studio codes (2 usage, 3 input/output, 5 validation, 6 refusal, 7
  output exists), naming the set, operator, seed or item number at fault.
- **FR-019**: All of it MUST run offline in Qt-free core code with a studio command, with no new Python.

### Key Entities

- **Gate record (`mg.range_gate/1`)**: profile identity; input pins; per operator/seed/set results; noise floors;
  coverage; agreement; robustness, agreement and overall verdicts.
- **Sealed picks (input, private)**: Music's pick record and key, with the sha256 sent to research.
- **Coverage report**: per rotation and term, inside counts and shares, overfit flags (part of the gate record).
- **Target guard**: the single decision used by every optimisation path.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On planted inputs, every pass rule (FR-003..FR-006) fails exactly when its planted violation is present
  (one case per rule, per boundary: 5.0% passes, 5.5% fails; floor equal passes, floor plus 1e-9 fails).
- **SC-002**: 100% of optimisation paths listed in FR-016 refuse an ungated range profile in tests, and 0 existing-profile
  paths change behaviour (migration and existing suite unchanged).
- **SC-003**: Agreement numbers equal hand-computed AUC and C on a planted 20-item example to 1e-12.
- **SC-004**: Two runs with the same inputs give byte-identical gate records.
- **SC-005**: The repository diff adds 0 owner picks, titles, reasons or Lakh rows (only aggregates and sha256 values).
- **SC-006**: The gate over three sets x 11 operators x 3 seeds of 200 files (about 20,000 scored rows) finishes in under 2
  minutes from scored tables.

## Assumptions

- MG-3706 delivers the operator library, the variant lists, the profile resources and the guard-free scoring;
  MG-3703's batch command scores the variants; MG-3705's statistics give the per-rotation bounds needed for coverage
  (all five rotations), otherwise MG-3705 is amended to add them.
- Music collects the picks under research.md section 6 and seals them by sending the sha256 to research; the funk 200
  versions the owner hears are the v3-best frame used in set (a).
- Every profile is gated on all three check sets (research-lakh.md section 9: "on every seed and every check set"),
  whatever genre a set's songs belong to; set (c) is always the profile's own genre.
- The research Goodhart check after real optimisation (research.md 4.6) is out of scope; it becomes a later MG id.
- Implementation waits for MG-3706 (predecessor).
