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

### 1.1 Prior work: what it does and does not cover (rev 2026-12-09)

Wording for the registered text, from the R08 full reads (r08-full-reads.md sections 3-5). The register rows are
drafts until integrated.
- SMEBENCH (arXiv:2610.36715) already reports separate preservation and target endpoints, for audio editing, with
  learned audio metrics. It also finds that the metric used to rank systems can change the ranking. This study
  therefore fixes its primary endpoint before any data (section 4).
- MuseCPEval (arXiv:2512.14629): audio-domain preservation metrics, 500 planted pairs, 11 valid listeners. It is not
  cited as a validated preservation metric family without that qualifier. A note-exact preservation count on
  realised MIDI is not in it.
- Not that Groove (arXiv:2505.08203): symbolic unit tests of request constraints, checked against one professional
  drummer on 31 development items (TPR 89%, TNR 94%). It does not test preservation of unrequested material. It is
  never described as "checked against musicians".
- At Equal Inference Cost (arXiv:2609.04217): the date-id mismatch is confirmed and unresolved. Its identity is
  marked unverified.
- SeraEdit (doi:10.1016/j.softx.2026.103158): the closest prior work for this design. Its arms are not
  budget-matched, and its tasks are development tasks that overlap its pilots. So the matched-budget and
  fresh-brief contrasts stay open. Its main cost is wrong refusal. This study reports wrong refusal as a secondary
  (section 4.3).
- If the master 7.3 design is chosen (owner slot O13), its remaining contrast is narrower: explicit declared context
  to one native generator vs the same generator without it, under exact locks, with oracle-counted preservation.
  Implicit context conditioning is standard (Composer's Assistant 2, MIDI-GPT).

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
| W | whole-song regeneration: the description, the base plan and the change request (rev 2026-12-09), with the plain instruction "keep everything else the same"; no locks; at most 1 repair | yes |
| S-nolock | mechanism ablation: the same scoped request as S, locks not applied | yes |
| R0 | null control: the base song unchanged (0 edits made) | no |
| E0 | offline baseline: the engine regenerates only the scope at the brief's seed, locks applied, no model | no |
| Q-S, Q-W | the S and W arms on local Qwen (loopback LM Studio), secondary stratum | no |

- S, W and S-nolock use the same route family: one MGL plan request with at most 1 repair. This isolates scope
  from route. The product's multi-role `aisong` route as W is an owner question (section 17).
- W gets the base plan (rev 2026-12-09). Without it the model cannot keep anything the same, and S and W would
  differ in more than scope. W's request is S's request with the `scope` member removed; every other member has the
  same bytes (design-gap-routes.md section 6.1). This holds only if W is the one-shot route (owner slot O02).
- Model: the newest Opus on the official list at registration, pinned by id, effort medium. Requested and served
  ids are logged per call. An unknown or changed id is refused, never substituted. No silent switch between
  providers or keys; key rollover is announced.
- R0 anchors E: it keeps all locked material and fails the scope checks by construction (inclusion rule 4).
- Negative control for the metric oracles: a planted set of songs with known lock violations and known scope
  failures, built before any output. Both oracles must report the planted values exactly.

### 3.1 Mechanisms and arm map (rev 2026-12-09)

Fidelity rules are keyed on mechanisms, not arm names (s9-s11-protocol-clauses.md, S9-5 and its 2026-12-09
revision). Each final arm maps to exactly one mechanism. The map below is valid for either design. The design is not
chosen here (owner slot O13). At registration only the rows of the chosen design are kept.

| Mechanism | Meaning |
|---|---|
| M1 locked | The brief's lock set is applied in the workspace before the plan is applied. |
| M2 unlocked, registered template | No lock. The request follows the registered whole-song template T_W. |
| M3 unlocked, same request as M1 | No lock. The request is the M1 request for the same brief. |
| M4 null | The output is the base song. No provider call. |
| M5 offline locked | No provider call. Locks applied as in M1. |
| M6 loopback | Every provider call goes to a loopback host. |
| M7 declared context, locked | Locks applied as in M1. The generator or planner also gets the brief's declared context. The route (none or paid) is fixed per arm. |
| M8 offline unlocked whole-song | No provider call. No lock. The engine regenerates the whole song. |

| Design | Arm | Mechanism | Route | Rule clause |
|---|---|---|---|---|
| REV-14 | S | M1 | paid | S9-7 |
| REV-14 | W | M2 | paid | S9-8 |
| REV-14 | S-nolock | M3 | paid | S9-9 |
| REV-14 | R0 | M4 | none | S9-10 |
| REV-14 | E0 | M5 | none | S9-11 |
| REV-14 | Q (Q-S, Q-W) | M6 | loopback | S9-12 (Q-S also S9-7, Q-W also S9-8) |
| master 7.3 | B | M5 | none | S9-11 |
| master 7.3 | C | M7 | none | S9-12a |
| master 7.3 | A | M8 | none | S9-12b (A = M2, route paid, only if A is made a paid LLM whole-song plan; never both) |
| master 7.3 | D (optional) | M7 | paid | S9-12a |

New record fields (written before dispatch on every attempt of every arm; section 7): `route` (`none`, `paid` or
`loopback`), `context_sha256` (empty-context hash K0 when no context is given, value `<P06>`) and
`regen_scope_sha256` (the region the arm regenerates). New brief-manifest fields for every included brief:
`declared_context_sha256` (never K0), `scope_sha256` and `whole_song_scope_sha256`. Rules: `route` equals the map
(code `route_mismatch`); a `none` route has 0 provider calls (`provider_called`); an arm not on M7 has
`context_sha256` = K0 (`context_given`); M8 has `regen_scope_sha256` equal to the whole-song scope
(`scope_not_whole`). The same item for W is a proposed S9-8 addition (design-gap-routes.md section 6.2). Each mechanism gets one planted pass record and one planted fail record before the pilot
(S9-5 planted table, S9-13).

## 4. Endpoints, fixed before any output

The primary endpoint (or endpoints) is fixed in the registered protocol before any data exist, pilot data included
(rev 2026-12-09). SMEBENCH (arXiv:2610.36715, sec. 4.3, Table 3) found that the metric chosen to rank editing systems
can flip the ranking. So the choice between P and E as co-primaries and E alone (owner slot O01) is made at
registration and is never revisited after an outcome is seen. The pilot reads no P or E (section 14).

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
- P is reported as integers P_num / P_den, never reduced (rev 2026-12-09, S-6 rule R-M1).
- **Cell with no output (rev 2026-12-09).** One rule for every arm. A cell has no output when it ends with no
  accepted plan or no valid export: a W cell with no accepted plan after the repair, an S or S-nolock compile failure
  after the repair, an S lock refusal after the repair, a refused D (if D is registered), a provider error, an
  uncertain request, or an invalid or missing export. For all of these, O is empty: P = 0/|L|, D_lock = |L|,
  round_trip_ok = false and E = E_max (section 4.2). This is the S-6 ruling "invalid output means O is empty"
  (s6-golden-cases.md, rule R-P3 and research ruling 3; S11-21). The base song is never substituted for a missing
  output. No arm is scored as "base kept" unless it is R0.
- **Empty lock set (rev 2026-12-09).** If |L| = 0, P = 0/0: undefined, never 1. Such units are excluded from every
  analysis of P, and their count is reported per arm. D_lock and E are computed as usual (s6-golden-cases.md, rule
  R-L0 and research ruling 4; S11-22). Inclusion rule 2 should prevent this; a case that occurs anyway is a finding.
- **Two views of preservation (rev 2026-12-09).** P is reported (a) over all briefs, with every no-output cell scored
  as above; this is the analysed endpoint; and (b) among produced outputs only, with the number of produced outputs
  per arm as the denominator (SeraEdit's leakage denominator). Both are reported side by side, so a refusal cannot buy
  preservation unseen (r08-full-reads.md section 4, item 4).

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
  the base song's note count (rewrite everything). "No output" covers every case listed in section 4.1, the same
  way for every arm (rev 2026-12-09).
- An output is acceptable exactly when E = 0.

This is a deliberately simple, deterministic repair price. It is not a model of a real editor's effort. Its
limits are stated in the report: it treats all notes alike, and a near-miss scope costs as much as a bad one.
A finer scope cost is an exploratory secondary measure, never the primary.

### 4.3 Secondary and exploratory endpoints

Secondary (own Holm family, section 11): acceptable-as-is rate; full preservation rate (P = 1); refusal rate in S;
S vs S-nolock on E (H3); cost USD per acceptable export; changed locked chords.
Exploratory: wall time, tokens, repairs used, Qwen strata, E0 comparisons, listening sub-study.

Reported secondaries (rev 2026-12-09), descriptive, with exact CIs, no test claim; they do not change the Holm
families of section 11:
- **Wrong refusal**, per arm that can refuse (S; D if registered): refusals on executable briefs over all
  executable briefs. Every included brief is executable (inclusion rule 4). Expected-refusal briefs, if any are
  ever added, get a separate denominator and are never pooled with executable ones. This follows SeraEdit's split
  (r08-full-reads.md section 4, item 3); wrong refusal was SeraEdit's main cost, and S's lock-refusal rule invites
  the same trade-off. "Refusal rate in S" above means this wrong-refusal rate.
- **Preservation among produced outputs**, per arm, beside P over all briefs (section 4.1, two views), with the
  count of no-output cells per arm and per cause (W no plan, compile failure, lock refusal, provider error,
  uncertain, invalid export).

## 5. Estimand

- Population: briefs of the sealed withheld set that pass inclusion.
- Treatments: S vs W, under the pinned model, effort, route, repair limit and seeds.
- Variables: P and E per brief.
- Intercurrent events: lock refusal after the repair, provider error, uncertain request, invalid export, empty
  output. All are handled by a composite (treatment-policy) strategy: the cell keeps the output state it ends in
  and is scored by section 4. A cell with no output, in any arm, is scored by the no-output rule of section 4.1:
  P = 0/|L|, D_lock = |L|, E = E_max (rev 2026-12-09). This replaces the earlier draft line "A refused S plan
  leaves the base song unchanged, so P = 1 and E = N_scope", which scored S refusals and W failures differently.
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
  output sha256, protocol sha256 and release SHA. Also, before dispatch (rev 2026-12-09, S9-5): `route`,
  `context_sha256` and `regen_scope_sha256`; the brief manifest holds `declared_context_sha256`, `scope_sha256` and
  `whole_song_scope_sha256` (section 3.1). A missing field is a fidelity failure (`field_missing`), never a pass.
- **Refusal code (rev 2026-12-09, trigger T4).** Every attempt record carries the refusal code the workspace
  returned with the attempt, as its own field. A lock refusal is recorded as `ws.service.locked`. An attempt with
  status `refused` and no refusal code is a fidelity failure (`field_missing`), never a pass, and makes T4 unknown.
  Source: [study400-funding-triggers.md](study400-funding-triggers.md) at aa9786350, T4 (input fields and unknown
  rule).
- **No resend of an uncertain request.** An uncertain cell is scored as its end state (normally no output, E_max).
- A definite transport failure with no response and no charge may be retried once as a new logged attempt from
  the reserve. Nothing else is retried. The scored attempt is the first one that reaches a response.
- No imputation for the primary analysis. Sensitivity analyses: per-protocol (only complete cells) and
  worst-case for S (every S failure set to E_max). Under the no-output rule of section 4.1 every S failure already
  scores E_max, so the worst-case view differs from the primary only if a later deviation changes that rule
  (rev 2026-12-09).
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
  plainly in the report. H2 and H3 carry the substantive question. Under the no-output rule (section 4.1) an S
  refusal or compile failure gives P = 0, so P under S falls below 1 by the no-output share; the produced-output
  view shows the ceiling, the all-briefs view the cost of refusals (rev 2026-12-09).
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
   - **Narrow T3 exception (rev 2026-12-09).** One exception to "no P or E is read". The engineering lead scores
     the pilot retest pairs (first and second S sample on the same dev brief) after the paid pilot closes. The
     output is only two numbers: the count of briefs where the two S samples differ on E = 0, and the number of
     pairs. Nothing per brief is shown, recorded or read by research or the authors. No success level (no count
     or share of E = 0 in either sample) is reported. Source: [study400-funding-triggers.md](study400-funding-triggers.md)
     at aa9786350, T3.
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

Owner-decision slots (rev 2026-12-09). Questions 1-11 above are slots O01-O11 in study400-readiness.md. Slots
O12-O17 are listed there too: O12 primary analysis on oracle or product values (S11-18); O13 REV-14 design or
master 7.3 design; O14 use of the headroom; O15 the protocol as its own frozen file or a section; O16 the secondary
family under "measurement not agreed"; O17 the separate owner activation of the budget and keys. All seventeen are
open. This draft records no answer to any of them. Question 1 (O01) must be answered at registration, before any
data (section 4).

## Change log

- rev 2026-12-09 (P06 wording points, research):
  1. Section 3: the W arm receives the description, the base plan and the change request; W's request is S's
     request without the `scope` member (design-gap-routes.md section 6, open points).
  2. Sections 4.1, 4.2, 5, 7, 11: one no-output rule for every arm (failed W cell, failed S compile, S lock refusal,
     refused D, invalid or missing export): O empty, P = 0/|L|, D_lock = |L|, E = E_max. The empty lock set gives
     P = 0/0, undefined, never 1. The earlier "refused S = base kept, P = 1, E = N_scope" line is withdrawn
     (s6-golden-cases.md R-P3, R-L0, rulings 3-4; S11-21, S11-22).
  3. Sections 4.1, 4.3: wrong refusal as a reported secondary with a separate expected-refusal denominator;
     preservation reported over all briefs and among produced outputs (r08-full-reads.md section 4, SeraEdit).
  4. Section 4 preamble: the primary endpoint is fixed before any data, citing SMEBENCH's metric-dependent rankings
     (r08-full-reads.md section 3.1).
  5. New section 1.1: prior-work wording from r08-full-reads.md section 5 (MuseCPEval qualifier; Not that Groove
     "one professional drummer on 31 development items"; At Equal Inference Cost identity unverified; the narrower
     D2 contrast; wrong refusal for D1).
  6. New section 3.1 and section 7: the S9-5 mechanism map M1-M8 with the arm map for either design, and the new
     fields `route`, `context_sha256`, `regen_scope_sha256`, `declared_context_sha256`, `scope_sha256`,
     `whole_song_scope_sha256` (s9-s11-protocol-clauses.md, revision 2026-12-09).
  7. Section 17: owner-decision slots O01-O17 named and left open.
  8. Section 14 item 2: the narrow T3 exception (two numbers only, scored by the engineering lead). Section 7: the
     T4 refusal-code field (`ws.service.locked`; `field_missing` if absent). Both from study400-funding-triggers.md
     at aa9786350. Engineering check: t4-refusal-code-check.md.

### Research ruling on the S refusal reversal (2026-12-09, research lead; reversible until registration)

The uniform no-output rule stays the primary analysis: a refused S plan scores as no output (P = 0/|L|, E = E_max).
This is the conservative choice. It means an arm cannot raise P by refusing. Wrong refusal is reported as its own
secondary. "Refused S keeps the base song" (P = |L|/|L|, E = E_max) comes back as a labelled sensitivity analysis,
reported beside the primary for S only, because a refusal does leave the person's song unchanged. P06 confirms or
changes this before registration; it is tied to O01.
