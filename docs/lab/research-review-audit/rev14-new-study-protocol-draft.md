# REV-14: prospective protocol draft for the new study (scoped vs whole-song regeneration)

Status: DRAFT for the owner, research lead, 2026-12-09. Not registered and not approved. Nothing has been spent.
The study runs after the Round 8 reengineering, on a qualified release (round8-master-plan.md §2.3, planning ledger
P01-P12). This draft is input to P01-P06. An independent research and statistical reviewer approves the final
protocol before any study output exists (P08).

Binding owner decisions (2026-12-09):
- One hard cap of 400 USD covers every paid call: pilots, retries and replicates included. Local Qwen is outside it.
- The primary endpoint is technical: scoped regeneration (locked material kept) against whole-song regeneration.
  It measures locked-material preservation and the edits needed to reach an acceptable export.
- Fresh briefs and a new withheld set.
- Human evaluation: volunteers and the owner only, a blind keep/edit preference, exploratory if underpowered,
  no participant payments.
- The RC1 exploratory study is cited only as design rationale. No pooling with RC1.

## 1. Questions and hypotheses

Q1. When a person asks for a change to one part of an existing song, does scoped regeneration keep the rest of the
song intact more often than regenerating the whole song?

Q2. Does scoped regeneration need fewer note edits to reach an acceptable export?

Q3 (secondary, mechanism). Is any benefit due to lock enforcement in the workspace, or only to telling the model
the scope?

Hypotheses (two-sided tests; the expected direction is stated, not assumed):
- H1: locked-material preservation is higher under scoped regeneration (S) than under whole-song regeneration (W).
- H2: edits needed (E, section 4) are lower under S than under W.
- H3 (secondary): E is lower under S than under S-nolock (same scoped request, locks not enforced).

Nulls: no difference in the paired per-brief distribution. A null result means "not distinguishable at this n",
never equivalence.

Design rationale from RC1 (citation only). RC1 showed that the workspace refuses plans that would change locked
material, and that whole-song plans vary a lot between samples. No RC1 value enters any estimate here. RC1 numbers
may appear only as sensitivity inputs in section 12.

## 2. Unit, sampling frame and pairing

- **Unit: one brief.** A brief has four parts, written before any output exists:
  1. a song description (genre, tempo, key, form, instrumentation);
  2. a base song, realised offline by the engine from the description at the brief's seed (0 USD);
  3. a change request in plain words for one scope (a track, a section, or a chord or bar region);
  4. a lock set (everything outside the scope) and 2-4 machine-checkable scope checks (section 4.2).
- **Sampling frame.** The sealed withheld set (section 9). The study estimates for that set, which is meant to
  stand for the kinds of scoped edit requests a user makes. It is not a random sample of real users.
- **Pairing.** Each brief is run in every arm with the same base song, the same change request text, the same
  engine and coordinator seeds, the same model id and the same effort. Only the arm differs.
- **Run slot vs unit.** Each arm on a brief is one run slot. A replicate is a second slot of the same brief and arm.
  The analysis has n = number of briefs, not number of slots or MIDI files.

## 3. Arms, controls and baselines

| Arm | What it is | Paid |
|---|---|---|
| S | scoped regeneration: the plan targets only the scope; the lock set is applied in the workspace; a plan that touches locked material is refused (`ws.service.locked`) and gets at most 1 repair | yes |
| W | whole-song regeneration: the description plus the change request, with the plain instruction "keep everything else the same"; no locks; at most 1 repair | yes |
| S-nolock | mechanism ablation: the same scoped request as S, locks not applied | yes |
| R0 | null control: the base song unchanged (0 edits made) | no |
| E0 | offline baseline: the engine regenerates only the scope at the brief's seed, locks applied, no model | no |
| Q-S, Q-W | the S and W arms on local Qwen (loopback LM Studio), secondary stratum | no |

- S, W and S-nolock use the same route family: one MGL plan request with at most 1 repair. This isolates scope
  from route. The product's multi-role `aisong` route as W is an owner question (section 17).
- Model: the newest Opus on the official list at registration, pinned by id, effort medium. Requested and served
  ids are logged per call. An unknown or changed id is refused, never substituted. No silent switch between
  providers or keys; key rollover is announced.
- R0 anchors E: it keeps all locked material and fails the scope checks by construction (inclusion rule 4).
- Negative control for the metric oracles: a planted set of songs with known lock violations and known scope
  failures, built before any output. Both oracles must report the planted values exactly.

## 4. Endpoints, fixed before any output

All note comparisons use note tuples (track id, MIDI pitch, onset tick, duration ticks, velocity) after
normalising to 480 PPQ. Tracks are matched by track id and General MIDI program. Comparisons are exact: no
tolerance on any field.

### 4.1 Locked-material preservation (primary P1)

- L = the multiset of base-song note tuples inside the lock set (locked tracks, and locked sections or regions
  on all tracks).
- O = the multiset of output note tuples inside the same tracks and tick ranges.
- Preservation P = |L ∩ O| / |L| (multiset intersection). P lies in [0, 1]. P = 1 means every locked note survived
  unchanged.
- Locked chord symbols are compared too (symbol, start, length). A changed locked chord is reported as a
  secondary count, not folded into P.
- Lock drift D_lock = |L \ O| + |O \ L| (multiset symmetric difference): notes to re-insert plus notes to delete
  to restore the locked material exactly.

### 4.2 Acceptable export and edits needed (primary P2)

An output is an **acceptable export** when all three hold:
1. the exported SMF parses, and a re-import gives the same note tuples (round trip);
2. D_lock = 0;
3. every scope check of the brief passes.

Scope checks are written with the brief, 2-4 per brief, from this closed list: key and mode of the scope
(independent key-profile oracle), pitch range of a named track in the scope, note density range (notes per bar),
GM program of a named track, bar count of the scope, and presence of a named chord at a named bar. Each check
must fail on the base song (inclusion rule 4).

**Edits needed** E, in note edit operations (insert = 1, delete = 1; changing any field of a note = delete +
insert = 2):
- E = D_lock + R_scope.
- R_scope = 0 if all scope checks pass. Otherwise R_scope = N_scope, the number of base-song notes in the scope.
  N_scope is fixed per brief before any output. It prices rewriting the scope by hand at the size of the original.
- If the export is invalid (check 1 fails) or no output exists, E = E_max = N_base + N_scope, where N_base is
  the base song's note count (rewrite everything).
- An output is acceptable exactly when E = 0.

This is a deliberately simple, deterministic repair price. It is not a model of a real editor's effort. Its
limits are stated in the report: it treats all notes alike, and a near-miss scope costs as much as a bad one.
A finer scope cost is an exploratory secondary measure, never the primary.

### 4.3 Secondary and exploratory endpoints

Secondary (own Holm family, section 11): acceptable-as-is rate; full preservation rate (P = 1); refusal rate in S;
S vs S-nolock on E (H3); cost USD per acceptable export; changed locked chords.
Exploratory: wall time, tokens, repairs used, Qwen strata, E0 comparisons, listening sub-study.

## 5. Estimand

- Population: briefs of the sealed withheld set that pass inclusion.
- Treatments: S vs W, under the pinned model, effort, route, repair limit and seeds.
- Variables: P and E per brief.
- Intercurrent events: lock refusal after the repair, provider error, uncertain request, invalid export, empty
  output. All are handled by a composite (treatment-policy) strategy: the cell keeps the output state it ends in
  and is scored by section 4. A refused S plan leaves the base song unchanged, so P = 1 and E = N_scope.
- Summary: the paired difference W - S. Main estimate: Hodges-Lehmann shift of the per-brief differences with an
  exact CI. Also the mean difference with a BCa bootstrap CI (index-based check, R6 of the oracle rules).

## 6. Inclusion and exclusion

Applied by the custodian's script to the sealed set, before any paid call, and logged with reasons:
1. the base song compiles offline and its SMF round-trips;
2. the lock set holds at least 16 notes;
3. the scope holds at least 8 base notes (N_scope >= 8);
4. every scope check is evaluable on the base song and at least one fails there (a change is needed);
5. no overlap flag (section 9.3).
Exclusions after the first paid call are not allowed. A brief that later proves broken is kept and scored by
section 4; the defect is reported.

## 7. Attempt ledger, failures and missing data

- Every attempt is logged before dispatch: attempt id, brief, arm, replicate, model requested and served, seeds,
  tokens, reserved and charged USD, status (complete, refused, provider_error, uncertain, invalid_export),
  output sha256, protocol sha256 and release SHA.
- **No resend of an uncertain request.** An uncertain cell is scored as its end state (normally no output, E_max).
- A definite transport failure with no response and no charge may be retried once as a new logged attempt from
  the reserve. Nothing else is retried. The scored attempt is the first one that reaches a response.
- No imputation for the primary analysis. Sensitivity analyses: per-protocol (only complete cells) and
  worst-case for S (every S failure set to E_max).
- A brief with a missing arm because the cap was reached is "not run" (administrative). It is excluded from the
  paired analysis and listed. Arm order within a brief is randomized, so this cannot favour one arm.
- All outputs, including failures and every replicate, go to the private MidiGenesis-out repository with an
  index.csv of sha256 values. This repository keeps only run ids, paths and hashes.

## 8. Randomization, blocking and seeds

- Blocks of 10 briefs, stratified by scope kind (track, section, region) in about equal thirds.
- Within each brief, the order of the three paid arms is randomized. Briefs are run in block order, so drift
  over time is spread evenly across arms.
- One master seed is drawn at registration (a public random beacon value or dice, recorded in the protocol). The
  oracle's specified generator, not a standard-library distribution, derives every brief seed, arm order and the
  replicate subset from it.
- Each brief seed fixes the base-song realisation and every engine compile seed in all arms.
- The Claude API takes no seed. Model sampling is not controlled, and the replicate block (section 13) measures it.

## 9. Withheld set: creation, sealing and overlap audit

### 9.1 Authors and custodian

- Briefs are written by one or more authors outside engineering and research (volunteers). Authors get a one-page
  template and the closed scope-check list. They do not see RC1 prompts, the product's prompt kit or any output.
- A custodian outside engineering and research holds the set. Developers and research never see brief text before
  the protocol is registered and the release is qualified.
- Target: 130 briefs written, to leave room for exclusions and the 100-brief target.

### 9.2 Sealing

- The custodian packs the set into one archive and records its sha256 in a dated commit (hash only).
- The archive is opened only after registration and release qualification, by the operator, with the custodian
  confirming the hash.
- Pilot briefs (section 14) are written separately by research and never come from the withheld set.

### 9.3 Overlap audit

Run by the custodian before sealing. Research sees counts and hashes only.
- Against: RC1 tuning prompts, RC1 holdout prompts (custodian access only), the product's prompt kit and
  examples, and all pilot briefs.
- Method: normalised text (lower case, punctuation removed); word 5-gram Jaccard and character 8-gram Jaccard.
  Any pair at 0.5 or above on either is flagged. Exact duplicates of a description plus change request are flagged.
- A flagged brief is replaced by a fresh one, which is audited again. The report lists counts, thresholds and the
  final maximum similarity.

## 10. Independent metric oracles

- P, D_lock, E and the round-trip check are computed twice: by the product, and by a separate oracle target with
  its own SMF parser and its own diff. The oracle follows rules R1-R7 of the Round 8 plan: no product includes or
  links, written by a separate session that does not read the product function.
- Scope checks use `mg_oracle_theory` (key profile by a documented alternate method, independent chord
  vocabulary) and plain counting for range, density, program and bar count.
- Statistics come from `mg_oracle_stats`: exact Wilcoxon enumeration, Holm, Hodges-Lehmann on sorted Walsh
  averages, and the index-based bootstrap check.
- Hand-checked goldens with sha256 and the planted negative-control set (section 3) must pass on both before any
  paid call. Any product/oracle disagreement on study data is a finding; the oracle value is reported beside it.
  Tolerances: integer counts exact; derived values as in reproduction-rules.md §2a.

## 11. Analysis and multiplicity

- **Primary family (Holm, m = 2, two-sided alpha 0.05):** H1 on P and H2 on E, each an exact Wilcoxon
  signed-rank test on per-brief differences W - S (zero differences dropped, by Pratt as a sensitivity).
  Reported with Hodges-Lehmann shifts and exact CIs.
- **Secondary family (Holm, m = 4):** acceptable-as-is rate S vs W (exact McNemar); full preservation rate S vs W
  (exact McNemar); H3 E for S vs S-nolock (Wilcoxon); cost per acceptable export (bootstrap CI, no test claim beyond
  the family).
- **Exploratory:** everything else. No p value outside the two families is called confirmatory.
- Expected ceiling: P under S is near 1 by construction, so H1 mostly measures how much W loses. This is said
  plainly in the report. H2 and H3 carry the substantive question.
- Reporting: all prespecified outcomes, nulls and deviations; effect sizes with intervals; per-stratum tables by
  scope kind (descriptive).

## 12. Power and precision

n = 100 briefs, paired. Normal approximation, Wilcoxon efficiency 0.955 (effective n 95.5), two-sided alpha
0.025 at the Holm first step, power 0.80. Minimum detectable standardised paired effect d_z ≈ 0.32.

Sensitivity table (d_z = mean paired difference / SD of differences):

| Plausible d_z | Power at n = 60 | Power at n = 100 | Power at n = 150 | n for 0.80 power |
|---|---|---|---|---|
| 0.2 | 0.23 | 0.39 | 0.56 | 249 |
| 0.3 | 0.51 | 0.76 | 0.91 | 111 |
| 0.4 | 0.78 | 0.95 | 0.99 | 63 |
| 0.5 | 0.94 | 0.99 | 1.00 | 40 |
| 0.8 | 1.00 | 1.00 | 1.00 | 16 |

- Precision for the rate endpoints at n = 100: a 95% CI half-width of at most about 0.10 for a single proportion,
  and at most about 0.20 for a paired difference (all pairs discordant, the worst case).
- E is a bounded, likely zero-inflated count. Ties lower Wilcoxon power. The registered report states the achieved
  MDE from the observed tie structure.
- RC1 values (for example refusal rates or plan-to-plan variance from the RC1 inventory, if they exist there) may
  be added only as extra sensitivity rows, labelled as RC1-derived. They never set n alone and are never pooled.
- d_z = 0.2 is not detectable within the cap. If the true effect is that small, the study reports a precise
  interval, not a significant result.

## 13. Budget arithmetic (hard cap 400 USD)

Recorded prices (paid-supplement-draft.md §3): about 0.15 USD per one-shot cell. Planning prices are doubled
for safety and for a possibly dearer newest model: S and S-nolock 0.30 USD per cell; W 0.60 USD per cell (W
writes the whole song, so assume twice S).

| Block | Paid slots | Planning USD |
|---|---|---|
| Pilot: 10 dev briefs x 3 arms (cost and readiness only; no outcome read) | 30 | 12 |
| Main: 100 briefs x (S, W, S-nolock) | 300 | 120 |
| Replicates: a random 30 of the 100 briefs, second sample of S and W | 60 | 27 |
| **Planned** | **390** | **159** |
| Reserve: definite transport failures (one retry each) and price overrun only; never to enlarge n after outcomes | | 80 |
| **Committed** | | **239** |
| Unallocated headroom under the cap | | 161 |
| **Hard cap (key ring, enforced in code)** | | **400** |

Final n rule, fixed now: after the pilot, the route's dry-run worst case per cell is measured. The final n is the
largest multiple of 10 between 60 and 150 whose worst case fits in 400 - pilot spend - 80 reserve - replicate
cost. If fewer than 60 briefs fit, S-nolock is dropped first (H3 then becomes "not run"). If still fewer than 60,
the study is narrowed and re-approved, never run underpowered as confirmatory. n is recorded before the main block.
Using the headroom for n above 100 is allowed only by this rule, before any main-block output.

Qwen strata, offline arms, audio rendering and all analysis cost 0 USD.

## 14. Stages and stopping rules

1. Mock dry run on the qualified release (0 USD), then a no-send real-path probe (stops before dispatch).
2. Pilot on 10 research-written dev briefs: cost, validity and refusal mechanics only. No P or E is read. Pilot
   outputs are kept but never pooled with the main block.
3. Pilot stop: if more than half of pilot cells fail technically in any arm, stop and fix by a dated amendment
   before the withheld set is opened.
4. Main block, by blocks of 10.
- No interim efficacy or futility look at P or E.
- Hard stop at the cap. Remaining briefs are "not run".
- Stop for a privacy or key-safety incident; resume only after a dated deviation entry.

## 15. Replication, reproduction and deviations

- **Within-study replication:** the replicate block gives test-retest agreement of E per arm (ICC and the share of
  briefs whose S - W sign flips). It is reported, not tested.
- **Track A (independent Windows host):** recomputes every metric and test from the stored outputs, and reruns
  the offline arms (R0, E0) and base songs. Paid calls are not repeated.
- **Track B (Linux, same commit):** the same, under reproduction-rules.md §§1-3 tolerances and cause list.
- Labels as in reproduction-rules.md §4. A reproduction outcome never re-grades the run of record.
- **Deviations:** dated rows in a deviation log, with the original analysis kept. Any change after an outcome is
  seen is exploratory. The protocol is registered with a timestamp, the release SHA, the build recipe, the
  manifest, the sealed-set hash and this document's sha256.

## 16. Volunteer listening sub-study (exploratory)

- Raters: the owner and unpaid volunteers. Each gets a short consent text (purpose, time, anonymity, right to stop).
  No personal data beyond a rater code. No payments.
- Material: for up to 40 briefs, the S and W outputs (first sample) and the base song, rendered with the approved
  FluidSynth and SoundFont setup. Each item shows the change request in words.
- Task, per brief: listen to the base, then the two outputs in random order with neutral labels; say which you
  would keep and edit, and whether you would keep it as is, edit it, or discard it.
- Blinding: arm order and labels randomized per rater; the answer key stays with the custodian, outside the
  listening folder.
- Analysis: share preferring S, with exact binomial CIs per rater and over raters (rater as a cluster). The
  owner's ratings are reported separately. No test claim; the results are exploratory, whatever n is reached.
- Listening results never enter P, E or the primary family.

## 17. Open questions for the owner

1. Primary endpoints: keep P and E as co-primaries (draft), or make E the single primary, since P under S is near 1
   by construction?
2. W route: the one-shot whole-song plan (draft; isolates scope, cheap), or the product's `aisong` route (more
   realistic, about 3-5x the cost, n would fall to about 40-60)?
3. Who writes the withheld briefs, and who is custodian? Can the owner be custodian, or must it be someone outside
   the project?
4. n = 100 with a range of 60-150 by the final-n rule, and an 80 USD reserve: acceptable?
5. Keep the S-nolock mechanism arm (about 30-60 USD), or drop it to raise n?
6. Model and effort: newest Opus at registration, effort medium, as in the RC1 supplement?
7. Listening: target number of volunteers, the consent text, and whether owner ratings are shown only separately.
8. Registration: private timestamped commit, or a public registry?
9. Who is the independent research and statistical reviewer (P08)?
10. May the custodian access the RC1 holdout prompts for the overlap audit, or should that source be skipped and
    the gap stated?
11. Scope kinds: are track, section and region the right three, or should chord-only edits be a stratum?
