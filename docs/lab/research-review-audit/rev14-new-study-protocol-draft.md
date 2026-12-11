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

Owner decisions of 2026-12-09 evening, relayed verbatim by the PM (rev 2026-12-09b):
- Staged plan, about 20:30 EST: "i agree, as you recommneded" (candidate-studies.md section 10). No budget is
  committed now. Two families run on one shared sealed brief set: F1, native B vs C (0 USD) with paid D as its
  secondary; F2, paid S vs W with S-nolock. The free A5 pilot comes first. The scoped paid request builder for S, W
  and S-nolock is a Round 8 feature now (proposed MG-1109). The arm-D path and the continuity oracle wait for A5.
- Funding triggers: "Approve both (Recommended)". T1-T6 of study400-funding-triggers.md (aa9786350) are adopted as
  written. Whether F2 runs, with or without S-nolock, whether D runs, and the final n follow from T1-T6 by
  arithmetic (sections 13 and 14). Nobody picks them by judgment.
- Pilot cap: "Raise the pilot cap to $28 (Recommended)" (amendment 001, 35c4038c3). The paid pilot and the T3 retest
  may use up to 28 USD of the 400, after X06.
- Pilot design, research ruling before any study call (amendment 002, cee7b2dd0): option (f), section 14.

Owner decision O01, 2026-12-09, relayed verbatim by the PM (rev 2026-12-09c): "H2 and H3 (Recommended)".
- The F2 primary family is H2 (S vs W on E) and H3 (S vs S-nolock on E), Holm m = 2. This is the primary family of
  outcome 1 of the sealed funding rule (study400-funding-triggers.md at aa9786350, section 1).
- H1 (preservation P, S vs W) becomes a tested F2 secondary.
- If the triggers give "H2 alone", H2 is tested alone at two-sided alpha 0.025, as the sealed rule says (section 5).
- Both primaries are on E. So O01's other choice is settled too: E is the single primary endpoint, and P is a tested
  secondary. Preservation still enters E through D_lock (E = D_lock + R_scope).

Later owner decisions and sealed amendments of 2026-12-09, relayed verbatim by the PM (rev 2026-12-09d):
- D pilot guard: "Add the guard (Recommended)". Amendment 003 (d85fcbb1f) adds one check before the pilot's D step.
  Amendment 004 (research corrections to 003, within that approval; it governs where the two differ) keeps T6
  unchanged, needs at least 10 charged D cells, bounds the check by the D reservation with a 28 USD fallback, and
  states the effect. Section 14.
- Overlap-audit tool: "Add MG-1110 (Recommended)". MG-1110 is the brief overlap-audit tool. Section 9.3.
- Corpora: "1. OpenEWLD (Recommended), 2. Mutopia (Recommended)". Both are approved with conditions. Essen,
  Nottingham and Ryan's are not approved. Section 9.3.

Owner answers to owner packet 1 (study400-owner-packet-1.md), 2026-12-09, relayed verbatim by the PM
(rev 2026-12-09f):
- O02, W route: "One request, as S (Recommended)". W is one request, as for S (section 3).
- O11, scope kinds: "Equal thirds, adjustable (Recommended)". Track, section and region in equal thirds, no
  chord-only kind, with the adjustable rule of section 8.
- O10: "Custodian, with conditions (Recommended)". Held pending the new brief design.
- O03: "this is ridculous find a different experiment or something that doent reuire 70 hours of volunteer work".
  This rejects hand-written volunteer briefs. The redesign is in study400-brief-source-options.md (rev 2026-12-09b).
  Its owner questions Q1-Q3 are not yet answered. Section 9's volunteer and custodian text is suspended, not deleted.

## 1. Questions and hypotheses

Q1. When a person asks for a change to one part of an existing song, does scoped regeneration keep the rest of the
song intact more often than regenerating the whole song?

Q2. Does scoped regeneration need fewer note edits to reach an acceptable export?

Q3 (mechanism; primary from rev 2026-12-09c, was secondary). Is any benefit due to lock enforcement in the workspace, or only to telling the model
the scope?

Hypotheses (two-sided tests; the expected direction is stated, not assumed):
- H1 (tested secondary; rev 2026-12-09c, was primary): locked-material preservation is higher under scoped
  regeneration (S) than under whole-song regeneration (W).
- H2 (primary): edits needed (E, section 4) are lower under S than under W.
- H3 (primary; rev 2026-12-09c, was secondary): E is lower under S than under S-nolock (same scoped request, locks
  not enforced).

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
- For F1, the master 7.3 arms (run under the staged plan, rev 2026-12-09b), the remaining contrast is narrower: explicit declared context
  to one native generator vs the same generator without it, under exact locks, with oracle-counted preservation.
  Implicit context conditioning is standard (Composer's Assistant 2, MIDI-GPT).

## 2. Unit, sampling frame and pairing

- **Unit: one brief.** A brief has four parts, written before any output exists:
  1. a song description (genre, tempo, key, form, instrumentation);
  2. a base song, realised offline by the engine from the description at the brief's seed (0 USD);
  3. a change request in plain words for one scope (a track, a section, or a bar region; no chord-only kind, O11);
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
  from route. W is one request, as for S (owner O02, rev 2026-12-09f; section 17 question 2). Stated limit: W is
  less like the product's multi-role `aisong` song route; the report says so and cites the multi-role and
  matched-budget prior work.
- W gets the base plan (rev 2026-12-09). Without it the model cannot keep anything the same, and S and W would
  differ in more than scope. W's request is S's request with the `scope` member removed; every other member has the
  same bytes (design-gap-routes.md section 6.1). W is the one-request route (owner O02, rev 2026-12-09f).
- Route (rev 2026-12-09b). S, W and S-nolock are modes of one scoped paid request builder (proposed MG-1109), run
  only from `mg_real_run` (MG-1081). S sends the scope payload under the lock table. W is scope mode `whole`, with no
  `scope` member and the base plan included. S-nolock sends the stored first-request bytes of the paired S cell, on a
  recorded lock-free copy that is never promoted. The builder writes `refusal_code` from the studio plan path and
  never routes S through MCP, where the code is renamed. Its dependencies are MG-1043, MG-1044, MG-1078, MG-1079,
  MG-1080 and MG-1081, not MG-1059 (round8-amendments-study400.md section 3).
- Model: the newest Opus on the official list at registration, pinned by id, effort medium. Requested and served
  ids are logged per call. An unknown or changed id is refused, never substituted. No silent switch between
  providers or keys; key rollover is announced.
- R0 anchors E: it keeps all locked material and fails the scope checks by construction (inclusion rule 4).
- Negative control for the metric oracles: a planted set of songs with known lock violations and known scope
  failures, built before any output. Both oracles must report the planted values exactly.

### 3.1 Mechanisms and arm map (rev 2026-12-09)

Fidelity rules are keyed on mechanisms, not arm names (s9-s11-protocol-clauses.md, S9-5 and its 2026-12-09
revision). Each final arm maps to exactly one mechanism. Under the staged plan (rev 2026-12-09b) both designs run on
one brief set: the REV-14 rows are F2 and the master 7.3 rows are F1. Rows of an arm the triggers do not fund
(S-nolock, D) are kept and the arm is reported as "not run".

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
| study400 design rev c | B' (B rerun at the same seed; determinism control, rev 2026-12-09g) | M5 | none | S9-11; every B' output equals B byte for byte |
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

Context control C-x (rev 2026-12-09g; proposal only, rev10-fidelity-and-oracles.md NS-10-9 (b)): C given the
declared context of another brief, deranged by the order seed. It is not an arm of this protocol until engineering
accepts the S9-5 row (M7 with `context_sha256` equal to another brief's declared hash), the MG-1044 rule and the
MG-1103 generator change. Until then the report says that a C advantage cannot be tied to the brief's own context.

## 4. Endpoints, fixed before any output

The primary endpoint (or endpoints) is fixed in the registered protocol before any data exist, pilot data included
(rev 2026-12-09). SMEBENCH (arXiv:2610.36715, sec. 4.3, Table 3) found that the metric chosen to rank editing systems
can flip the ranking. So the choice between P and E as co-primaries and E alone (owner slot O01) is made at
registration and is never revisited after an outcome is seen. The pilot reads no P or E (section 14).
O01 is decided (rev 2026-12-09c; owner, 2026-12-09: "H2 and H3 (Recommended)"): E is the single primary endpoint,
tested as H2 (S vs W) and H3 (S vs S-nolock). P is a tested secondary (H1). This is fixed before any data.

All note comparisons use note tuples (track id, MIDI pitch, onset tick, duration ticks, velocity) after
normalising to 480 PPQ. Tracks are matched by track id and General MIDI program. Comparisons are exact: no
tolerance on any field.

### 4.1 Locked-material preservation (tested secondary, H1; rev 2026-12-09c, was primary P1)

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

### 4.2 Acceptable export and edits needed (primary endpoint E, H2 and H3; rev 2026-12-09c, was primary P2)

An output is an **acceptable export** when all three hold:
1. the exported SMF parses, and a re-import gives the same note tuples (round trip);
2. D_lock = 0;
3. every scope check of the brief passes.

Scope checks are written with the brief, 2-4 per brief, from this closed list: key and mode of the scope
(independent key-profile oracle), pitch range of a named track in the scope, note density range (notes per bar),
GM program of a named track, and bar count of the scope. Each check must fail on the base song (inclusion rule
4). (rev 2026-12-09f: the chord-at-a-bar check is withdrawn; the export carries no chord symbols, owner S-12, and
no independent check exists.)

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

Secondary, tested (F2 Holm family, m = 3, section 11; rev 2026-12-09c): acceptable-as-is rate; full preservation
rate (P = 1); preservation P, S vs W (H1). (rev 2026-12-09b had H3 as the third member; H3 is now primary.)
Secondary, reported without a test (rev 2026-12-09b): cost USD per acceptable export (bootstrap CI); refusal rate in
S (the wrong-refusal rate below); changed locked chords; D vs S (descriptive, section 11).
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
- **Lock cost beside E (rev 2026-12-09e).** For each of S, S-nolock and W, reported beside E: (a) the count of
  failed repairs, where the one repair attempt did not reach acceptance; (b) the count of lock refusals by
  `refusal_code` (section 7); (c) the count of cells at E_max. These are counts only, with no test. They are in no
  Holm family. They show whether enforced locks cost E through refusals and failed repairs
  (h3-lock-literature.md section 5, S3 and S4).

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
5. no open overlap flag (section 9.3). A hard flag is closed only by REVISE or REPLACE; a review flag may also be
   closed by KEEP with a reason code (r14-audit-rules.md section 6; rev 2026-12-09d, was "no overlap flag").
Exclusions after the first paid call are not allowed. A brief that later proves broken is kept and scored by
section 4; the defect is reported.

## 7. Attempt ledger, failures and missing data

- Every attempt is logged before dispatch: attempt id, brief, arm, replicate, model requested and served, seeds,
  tokens, reserved and charged USD, status, output sha256, protocol sha256, release SHA and the budget profile's
  sha256 (MG-1079; rev 2026-12-09b). Status is a closed set, as proposed for MG-1044: `ok` (the earlier "complete"),
  `refused`, `provider_error`, `uncertain`, `invalid_export`, `not_sent`, `not_run` (rev 2026-12-09b). A status
  outside the set fails record validation. Also, before dispatch (rev 2026-12-09, S9-5): `route`,
  `context_sha256` and `regen_scope_sha256`; the brief manifest holds `declared_context_sha256`, `scope_sha256` and
  `whole_song_scope_sha256` (section 3.1). A missing field is a fidelity failure (`field_missing`), never a pass.
- **Refusal code (rev 2026-12-09, trigger T4).** Every attempt record carries the refusal code the workspace
  returned with the attempt, as its own field. A lock refusal is recorded as `ws.service.locked`. An attempt with
  status `refused` and no refusal code is a fidelity failure (`field_missing`), never a pass, and makes T4 unknown.
  Source: [study400-funding-triggers.md](study400-funding-triggers.md) at aa9786350, T4 (input fields and unknown
  rule).
  Field details (rev 2026-12-09b, MG-1044 amendment, round8-amendments-study400.md section 1): the field is
  `refusal_code`, typed and separate from the free `reason`. It holds the workspace code verbatim, never the MCP
  rename `mcp.compile.locked`. It is empty unless status is `refused`. A refused S or S-nolock attempt with an empty
  code fails `refusal_code_missing`; an absent field fails `field_missing`. A repair attempt carries its own code;
  T4 and the checker read the first attempt only. MG-1109 writes the field; MG-1044 owns it and its check.
- **Template check before send (rev 2026-12-09g, NS-10-4; engineering proposal inside MG-1109).** Before each S, W
  or S-nolock send, the sha256 of the template text used to build the request (T_S, T_W or the S-nolock clause)
  equals the hash in the list-freeze commit. A mismatch refuses the send (`template_mismatch`). A planted changed
  template is refused before dispatch.
- **Fidelity failures in the analysis (rev 2026-12-09g, NS-10-6; rev10-fidelity-and-oracles.md section 3.3).** A
  fidelity failure stays in every analysis set (intention to treat). The per-protocol view drops it. A fidelity
  failure rate above 5% in any arm is named in the summary, with the arm, the count and the codes.
- **No resend of an uncertain request.** An uncertain cell is scored as its end state (normally no output, E_max).
- A definite transport failure with no response and no charge may be retried once as a new logged attempt from
  the reserve. Nothing else is retried. The scored attempt is the first one that reaches a response.
- No imputation for the primary analysis. Sensitivity analyses: per-protocol (only complete cells) and
  worst-case for S (every S failure set to E_max). Under the no-output rule of section 4.1 every S failure already
  scores E_max, so the worst-case view differs from the primary only if a later deviation changes that rule
  (rev 2026-12-09).
- A brief with a missing arm because the cap was reached is "not run" (administrative). It is excluded from the
  paired analysis and listed. Arm order within a brief is randomized, so this cannot favour one arm. If a cap stop
  leaves fewer than 60 complete F2 briefs, F2 is reported as exploratory (rev 2026-12-09b).
- All outputs, including failures and every replicate, go to the private MidiGenesis-out repository with an
  index.csv of sha256 values. This repository keeps only run ids, paths and hashes.
- **Output paths (rev 2026-12-09g, NS-15-5).** The operator uses the path pattern of rev15-artifact-manifest.md
  section N3 (`MidiGenesis-out/study400/<stage>/...`, one new folder per run and attempt, each with `index.csv`), or
  records a different pattern once in this protocol, before the first study output.

## 8. Randomization, blocking and seeds

- Blocks of 10 briefs, stratified by scope kind (track, section, region) in about equal thirds. No chord-only kind.
  Adjustable rule (owner O11, "Equal thirds, adjustable (Recommended)", rev 2026-12-09f): if A5 picks the continuity
  measure as the free family's main endpoint, the split becomes 2/5 section, 2/5 region and 1/5 track. The split is
  fixed before the first batch of withheld briefs is sealed. Only the name of the endpoint A5 picks is read, never
  which arm did better. A track change has no before-and-after window for continuity.
- Within each brief, the order of all funded arms is seeded and interleaved (MG-1043 bench mode; rev 2026-12-09b,
  was "the three paid arms"). Briefs are run in block order, so drift over time is spread evenly across arms.
- ~~One master seed is drawn at registration (a public random beacon value or dice, recorded in the protocol).~~
  Struck 2026-12-09 (rev 2026-12-09g, NS-10-5): no public random value is used. The seed is the order seed of
  study400-exploratory-design.md section 2.5: sha256("mg.study400.order/1" || main-list sha256), fixed by the list
  freeze. The oracle's specified generator, not a standard-library distribution, derives every arm order and the
  replicate subset from it. The MG-1043/MG-1044 seed checker (`seed_mismatch`) uses the same derivation. Stated limit:
  research writes the list and could compute this seed before freezing (design section 2.5).
- Each brief seed fixes the base-song realisation and every engine compile seed in all arms.
- The Claude API takes no seed. Model sampling is not controlled, and the replicate block (section 13) measures it.

## 9. Withheld set: creation, sealing and overlap audit

**Suspended (rev 2026-12-09f, 2026-12-09).** The owner rejected hand-written volunteer briefs (O03, relayed
verbatim by the PM: "this is ridculous find a different experiment or something that doent reuire 70 hours of
volunteer work"). The volunteer-authoring and custodian text below (9.1, and the custodian steps of 9.2 and 9.3) is
suspended pending the brief-source decision (study400-brief-source-options.md rev 2026-12-09b, owner questions
Q1-Q3, not yet answered). It is kept, not deleted. It is replaced or restored by the revision that records those
answers.

### 9.1 Authors and custodian

- Briefs are written by one or more authors outside engineering and research (volunteers). Authors get a one-page
  template and the closed scope-check list. They do not see RC1 prompts, the product's prompt kit or any output.
- A custodian outside engineering and research holds the set. Developers and research never see brief text before
  the protocol is registered and the release is qualified.
- Target (rev 2026-12-09b): authors write slots in a seeded slot order, in two tranches, both sealed before P06:
  slots 1-140 (about 100 included) and slots 141-210 (about 150 included), at 1.4 written per included brief
  (option3-400-proposal.md section 5.1). F2's n is the first n included briefs in slot order; F1 takes every
  included brief. The earlier target was 130 written. Trigger T5 is unchanged: it needs at least 130 sealed briefs,
  and final n never exceeds the largest multiple of 10 at or below N_sealed / 1.3.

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

Rules, tool and corpora (rev 2026-12-09d):
- **Rules file.** The audit follows [r14-audit-rules.md](r14-audit-rules.md). It keeps the two text measures and the
  0.50 line above, and adds a masked text measure, an exact-duplicate test, and plan, melody, harmony, structure and
  name measures (its section 5). It also sets the generic-material exemption, the genre list and the three
  dispositions on a flag: REVISE, REPLACE, or KEEP with a reason code for review flags only (its section 6). The
  custodian records the file's sha256 before the first tranche is audited. It is then frozen. Where the bullets above
  and the rules file differ, the rules file governs.
- **Tool.** The audit runs on MG-1110, the overlap-audit tool (owner, 2026-12-09, relayed verbatim by the PM: "Add
  MG-1110 (Recommended)"). It is a small Qt-free `mg_evidence` command. It reads the rules file by sha256 and reports
  counts only, never brief text. Its goldens are the planted cases of r14-audit-rules.md section 8. No brief is sealed
  until MG-1110 passes on them.
- **Public corpora.** Each brief's melodies are also checked against public corpora, as hashed 6-note fingerprints
  (measures M2a and M2b). A corpus match is a review flag only. Owner, 2026-12-09, relayed verbatim by the PM: "1.
  OpenEWLD (Recommended), 2. Mutopia (Recommended)" (r14-corpus-licences.md, owner decision).
  - OpenEWLD: approved with conditions. MusicXML melodies only. The CC BY-NC metadata is never read or used. The
    dataset is cited in the registered protocol. Any file later found to be in copyright is dropped.
  - Mutopia: approved with conditions. Public-domain and CC BY pieces only (no CC BY-SA). Each piece's licence, source
    URL and sha256 are logged. Mutopia is credited. Downloads are piece by piece, at a polite rate, from the official
    site.
  - Both: research downloads only when the MG-1110 work needs them, never an engineering agent. The copy is private,
    in a gitignored folder, with fingerprints only. Nothing is committed or shared: not the files, the melodies or the
    fingerprints.
  - Not approved and not downloaded: the Essen Folksong Collection, the Nottingham Music Database and Ryan's Mammoth
    Collection.
  - Stated gap: the corpus check covers song-form lead sheets and classical themes only. It has no folk-song or
    fiddle-tune coverage.

## 10. Independent metric oracles

- P, D_lock, E and the round-trip check are computed twice: by the product, and by a separate oracle target with
  its own SMF parser and its own diff. The oracle follows rules R1-R7 of the Round 8 plan: no product includes or
  links, written by a separate session that does not read the product function.
- Scope checks use `mg_oracle_theory` (key profile by a documented alternate method, independent chord
  vocabulary) and plain counting for range, density, program and bar count.
- Statistics come from `mg_oracle_stats`: exact Wilcoxon enumeration, Holm, Hodges-Lehmann on sorted Walsh
  averages, and the index-based bootstrap check.
- Methods to add (rev 2026-12-09g, NS-10-1; engineering proposal, MG-1047 or a new id, product side in
  `mg_evidence` the same): Newcombe hybrid score interval for paired proportions (Newcombe 1998, method 10, no
  continuity correction); BCa bootstrap with the fixed percentile fallback when fewer than 20 paired differences are
  non-zero; Hodges-Lehmann shift with the Wilcoxon-inverted interval from normal-approximation ranks, zeros kept;
  Wilcoxon with zeros dropped and with Pratt's zero handling. `mg_oracle_stats` has none of these today. Goldens:
  hand values per method, an all-ties case, 19 and 20 non-zero differences, a Hodges-Lehmann [0, 0] case.
- Hand-checked goldens with sha256 and the planted negative-control set (section 3) must pass on both before any
  paid call. Any product/oracle disagreement on study data is a finding; the oracle value is reported beside it.
  Tolerances: integer counts exact; derived values as in reproduction-rules.md §2a.

## 11. Analysis and multiplicity

Two families on one brief set (rev 2026-12-09b, option3-400-proposal.md section 4). Each claim is made per family.

- **F2 primary family (Holm, m = 2, two-sided alpha 0.05; rev 2026-12-09c):** H2 on E (differences W - S) and H3
  on E (differences S-nolock - S), each an exact Wilcoxon signed-rank test on per-brief differences (zero
  differences dropped, by Pratt as a sensitivity). Reported with Hodges-Lehmann shifts and exact CIs. Owner decision
  O01, 2026-12-09: "H2 and H3 (Recommended)" (section 17). Was (rev 2026-12-09b default): H1 on P and H2 on E.
- **F2 secondary family (Holm, m = 3; rev 2026-12-09c):** acceptable-as-is rate S vs W (exact McNemar); full
  preservation rate S vs W (exact McNemar); H1 P for S vs W (exact Wilcoxon on W - S). H3 is not in this family; it
  is primary. Was (rev 2026-12-09b): the same two rates and H3, m = 3 (and m = 4 before that, cost included). Cost
  per acceptable export stays out of the family, reported with a bootstrap CI and no test claim.
- **F1 primary (m = 1, two-sided alpha 0.05):** native B vs C on the endpoint chosen after A5 (exact McNemar).
- **F1 secondary (Holm m = 1, two-sided alpha 0.05), only if D is funded (T6):** D vs C on the same endpoint. D vs
  C is the clean pair: same generator (MG-1059), same locks, same context bytes; only who plans the scope differs.
- **D vs S is descriptive only.** D differs from S in the declared context, the reply kind (`transaction` vs
  `revised_plan`) and the generator that writes the notes. A difference cannot be put down to context. It is
  reported with exact CIs and no test.
- **Study-wide bound.** There are two primary families and no correction across them. The chance of at least one
  false primary claim in the study is at most 0.10 (Bonferroni bound, under any dependence). The families share
  briefs, so their results are correlated. S is used only in F2's tests; C is shared within F1 only.
- **Arms the triggers do not fund (rev 2026-12-09c).** If the decision table gives "H2 alone", S-nolock is not run
  and H3 is reported as "not run". The sealed rule then applies: H2 is analysed by Wilcoxon on E at two-sided alpha
  0.025, the same level as the first Holm step. No alpha is moved to H2 because H3 was dropped
  (study400-funding-triggers.md at aa9786350, section 5, "Analysis under H2 alone"). The F2 secondary family is
  unchanged (the two rates and H1, m = 3); H3 is not in it. If D is not funded, F1's secondary is "not run". If F2
  is released, F2 is "not run" and F1 runs alone. Removed (rev 2026-12-09c): the research default "H3 keeps its
  place in the secondary Holm family with p = 1"; H3 is no longer a secondary, and the sealed rule governs.
- Every power figure at alpha 0.025 is Holm step 1, a lower bound.
- **Exploratory:** everything else. No p value outside the four families above is called confirmatory.
- Expected ceiling: under the no-output rule (section 4.1) an S refusal or compile failure gives P = 0, so P under
  S falls below 1 by the no-output share; the produced-output view shows the ceiling, the all-briefs view the cost of
  refusals (rev 2026-12-09). H1 is therefore not "near 1 by construction". It measures what S's refusals cost
  against what W's lock damage costs; a modest S no-output share can cancel or reverse H1 and H2, because no-output
  cells take the top ranks (option3-400-proposal.md section 2.3; rev 2026-12-09b). This is said plainly in the
  report. The same holds for H3 (rev 2026-12-09c): an S refusal-heavy mix takes it to about 0.04, and H3 can reject
  in S-nolock's favour, meaning lock enforcement cost more completions than it saved. That is reported as found.
  A result favouring S-nolock is reported as such and never reframed (rev 2026-12-09e). The two-sided H3 test
  already allows it. The lock-cost counts of section 4.3 are shown beside it (h3-lock-literature.md section 5).
- **Blind analysis (rev 2026-12-09g, NS-10-7).** Arm labels are coded in the analysis files until the analysis
  script and its sha256 are committed. The engineering lead holds the code key (the listening key holder). The
  analysis-script commit is dated before the key is revealed.
- **Within-arm null (rev 2026-12-09g, NS-10-8).** On the 30 replicate briefs, S vs S' and W vs W' are reported with
  the headline method of study400-exploratory-design.md section 1.2 (Newcombe share difference), beside H2 and H3,
  labelled "within-arm noise, same arm sampled twice". 0 USD beyond the replicate block. It is a scale for H2 and H3,
  never a test of them.
- **F1 determinism control (rev 2026-12-09g, NS-10-9 (a)).** B' equals B byte for byte on every brief (discordance
  exactly 0). Any difference is a finding, reported beside F1.
- This section's Holm and alpha text is replaced at P06 by the exploratory methods of
  study400-exploratory-design.md section 1.2 (rev b, kept in rev c). The acceptance rule for oracle-product
  disagreement under those methods (NS-10-3) waits on O12.
- Reporting: all prespecified outcomes, nulls and deviations; effect sizes with intervals; per-stratum tables by
  scope kind (descriptive).

## 12. Power and precision

The F2 n is not fixed here (rev 2026-12-09b). It is set by trigger T1's formula once, after the paid pilot
(section 13). When F2 is funded, n lies between 100 and 150. Reference point: n = 100 briefs, paired. Normal
approximation, Wilcoxon efficiency 0.955 (effective n 95.5), two-sided alpha 0.025 at the Holm first step (a lower
bound), power 0.80. Minimum detectable standardised paired effect d_z ≈ 0.32 (0.315 at n = 100, 0.301 at 110,
0.258 at 150; option3-400-proposal.md section 2.3).

**n is sized mainly for H3 (rev 2026-12-09c).** With H2 and H3 as the primaries (O01), H3 is the weaker primary: its
discordance is expected to be lower than H2's (option3-400-proposal.md section 2.3: H3 d 0.05 / 0.25 / 0.40 against
H2 d 0.10 / 0.30 / 0.50). So the n target is read off H3's power, not H2's. The sealed T1 formula still sets n by
arithmetic, in [100, 150] when F2 is funded; nobody picks a value. The reading only says that the largest n the
formula allows serves H3 first, and that the d_z MDEs above are the bar H3 must clear. With H3 likely small, H2 is
mostly tested at the Holm first step (0.025): at d_z 0.3, H2 power is 0.76 at n = 100, 0.80 at 110, 0.91 at 150
(it would have been 0.83 / 0.87 / 0.95 if a primary partner rejected first). Under "H2 alone", H2 is tested at 0.025
by the sealed rule, so the same figures apply.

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
- Power on a stated E distribution with ties and E_max cells (rev 2026-12-09b; option3-400-proposal.md section 2.3,
  simulation, assumptions not data). At the central derived splits, H2 power is about 0.26 at n = 100 and 0.38 at
  n = 150; H3 about 0.19 and 0.29. An S refusal-heavy mix takes both to 0.04-0.05. Only the high case (W often
  damages locks) reaches 0.80 for H2. So the paid family is underpowered at central assumptions at any n under the
  cap. This is why F2 runs only if T1-T5 hold. For H3, now primary (rev 2026-12-09c): central power 0.19 at
  n = 100, 0.22 at 110, 0.29 at 150; 0.72 / 0.79 / 0.89 only in the high case. H3 does not reach 0.80 at any funded
  n under central assumptions. A null H3 is reported as "not distinguishable at this n", never as equivalence.
- F1 (exact McNemar, alpha 0.05, derived splits, option3-400-proposal.md section 2.2). B vs C at central d = 0.06:
  power 0.35 at n = 100, 0.65 at n = 150. D vs C at central d = 0.30: 0.52 at n = 100, 0.74 at n = 150. The count of
  discordant briefs limits F1, not the money.

## 13. Budget arithmetic (hard cap 400 USD)

Rewritten (rev 2026-12-09b) from option3-400-proposal.md sections 1.1-1.4, the adopted trigger rule
(study400-funding-triggers.md at aa9786350, T1 and section 5) and amendments 001 and 002. No budget is committed
now (staged plan). The table is a planning view, not an allocation. Revised (rev 2026-12-09d) to the T1 grid
(option3-400-proposal.md, "T1 grid (rev 2026-12-09c)"), its red team (t1-grid-redteam.md) and amendments 003 and 004.

**Funding condition (rev 2026-12-09d).** The sealed T1 decides funding. The planning tables below only illustrate
it. In the grid's terms: m is the largest charged USD of any S, W or S-nolock pilot cell, d the largest charged USD
of a D pilot cell, and r the guard's in-flight reservation per cell (0.78 USD, the RC1 dry-run ratio). The pilot
spend is at most P = 38m + 10d. The red team confirmed both limits below by an independent exact recomputation.
- F2 is funded (T1 met, without D) only if 578m + 10d ≤ 310 - 30r, that is 286.6 at r = 0.78. So m must be at
  most about 0.49 USD (exact: 0.4958 at d = 0, 0.4889 at d = 0.40, 0.4855 at d = 0.60; at r = 1.56, 0.455 to 0.445).
- D is kept at n ≥ 100 (Full F2) only if 578m + 160d ≤ 310 - 40r, that is 278.8 at r = 0.78. Above m = 0.427, D
  is never kept at any d of the grid. Under "H2 alone" the D test leaves out S-nolock, so D survives more often.
- At planning prices (0.60 priced, so m = 0.40 charged): T1 gives n = 120 without D. With D scaled (d = 0.267) it
  gives n = 100 with D, at the minimum. If D costs as much as the main arms (d = 0.40) or P is taken at the planned
  26.80, D is dropped and n = 120 without D.
- In price-factor terms (f = 2.5m, D scaled with the rest, r = 0.78): T1 holds up to f = 1.23; D is kept up to
  about f = 1.02; n = 110 with D needs f ≤ 0.94; n = 150 with D needs f ≤ 0.73.
- Above that, the outcome is Release, never a smaller n or a narrower arm set by cost.

O01 (rev 2026-12-09c) changes no line, price or rule here. S-nolock now carries primary H3, but it is still funded
only by T3 and T4 and never by cost, as the sealed rule says. Without S-nolock the outcome is "H2 alone".

**Planning prices per cell.** S, W and S-nolock 0.60 USD each: all three return a full revised plan and carry the
base plan (option3-400-proposal.md section 1.1). D 0.40 USD, an assumption, with 0.60 as a sensitivity row. B, C,
native A, R0, E0 and the controls 0 USD. Only W has an RC1 analogue (RC1 arm A's largest stage-1 cell, 0.164776
USD), and an imperfect one. The paid pilot measures the real cost per arm.

**Planning view: full design at planning prices (n = 100 with D, the T1 result; rev 2026-12-09d, was n = 110).**
The in-flight term K (up to 31.20 USD at r = 0.78 with D) is held inside the run cap while a block runs. It is a
reservation, not spend, so it is not a line here.

| Line | Cells | Planning USD |
|---|---|---|
| Paid pilot, option (f): 10 research-written dev briefs x (S, W, S-nolock, D) | 40 | 22.00 |
| T3 retest: second S sample on the first 8 pilot briefs | 8 | 4.80 |
| F2 main: 100 briefs x (S, W, S-nolock) | 300 | 180.00 |
| F1 arm D: 100 briefs x D (only if D's condition holds) | 100 | 40.00 |
| Replicates: 30 completed F2 briefs, second sample of S and W | 60 | 36.00 |
| **Planned** | **508** | **282.80** |
| Reserve: one retry of a definite transport failure, or a price overrun; never raises n; not committed under Release | | 80.00 |
| **Committed if everything is funded** | | **362.80** |
| Slack to the run cap 390 / to the key-ring cap 400 | | 27.20 / 37.20 |

A cell has at most 2 calls (one repair). There is no unallocated headroom any more: the rest of the 400 stays
held until the decision moment and is released if the triggers do not fund it.

**Pilot cap.** Up to 28 USD for the paid pilot and the T3 retest, on dev briefs, after X06 (owner, amendment 001:
"Raise the pilot cap to $28 (Recommended)"). Nothing else from the 400 is released before the decision moment. No
paid call before O17.

**Final n rule (rev 2026-12-09b).** Applied once, at the decision moment, after the paid pilot and before the
withheld set is opened. The sealed trigger rule governs; option3-400-proposal.md section 1.3 is its illustration.
- For each funded arm a, the priced cost c_a = 1.5 x the largest charged USD among its pilot cells. The price factor
  f is c_a divided by the planning price of the arm.
- r_a = the largest reserved USD among its pilot cells (not scaled).
- B = the sum of c_a over the funded F2 arms; R = 30 x (c_S + c_W); K = 10 x the sum of r_a; P = actual pilot
  spend.
- Room = 390 - 80 - P - R - K.
- n = the largest multiple of 10 in [60, 150] with n x B <= Room, then capped by T5 (at or below N_sealed / 1.3).
- Funding (T1): F2 is funded only if this n, computed on S, W and S-nolock together, is at least 100. D is added
  only if n computed with c_D added to B and 10 x r_D added to K is still at least 100 (and T6 and D's failure
  share hold). D is also not added if the pilot's D step was not run by the guard, or if fewer than 10 D cells have
  a charged USD value (amendments 003 and 004, section 14; rev 2026-12-09d). D is dropped first. S-nolock is dropped only by T3 or T4, never by cost: if S, W and S-nolock
  together give n below 100, the outcome is Release.
- n is recorded before the withheld set is opened. The reserve never raises it.

What the sealed T1 gives at a common price factor f (rev 2026-12-09d; research arithmetic with exact fractions,
hypothetical values). Assumptions as in the T1 grid: m = 0.4f for S, W and S-nolock, D scaled (d = 0.267f),
r = max(0.78, m), every pilot cell at its largest charge, T2-T6 met, T5 not binding. The amendment 002 cost stop and
the amendment 003/004 guard are applied. Planned = actual pilot spend + n x priced cost per brief + replicates;
committed = planned + 80.

| f | Largest charge m | Outcome | n | Planned | Committed |
|---|---|---|---|---|---|
| 0.50 | 0.200 | Full F2 + D | 150 (ceiling) | 191.93 | 271.93 |
| 0.75 | 0.300 | Full F2 + D | 140 | 271.40 | 351.40 |
| 0.94 | 0.376 | Full F2 + D | 110 | 278.11 | 358.11 |
| 1.00 | 0.400 | Full F2 + D | 100 | 273.87 | 353.87 |
| 1.10 | 0.440 | Full F2, D dropped by the D test | 110 | 277.05 | 357.05 |
| 1.23 | 0.492 | Full F2, D step skipped by the guard | 100 | 284.38 | 364.38 |
| 1.25 and above | 0.500 or more | Release at the cost stop | none | pilot spend only | none |

Limits of this table. It assumes one price factor for every arm. A real pilot will not be so even, so the funding
condition above is the rule to read. It reads T1 under Full F2; under "H2 alone" the D test is looser. Rows with n
below 100 do not exist under T1: a shortfall is Release (rev 2026-12-09d; the old rows f = 1.25 to 2.50 are in the
change log). The worked example at f = 1.0 with D at 0.40 charged or P at the planned 26.80 still holds: n = 120
without D (B 1.80, R 36, K 23.4, Room 223.8) and n = 90 with D (B 2.20, K 31.2, Room 216.0), so D is not added. T1
is met only if the largest S, W or S-nolock pilot cell costs at most about 0.49 USD (rev 2026-12-09d, was "about
0.49-0.53 USD"; the 0.53 figure left out K). At planning prices exactly (0.60 charged), T1 fails and F2 is released.

**Cap safety (option3-400-proposal.md section 1.4).**
- The per-request guard keeps spend under the cap: it refuses any send with spent + in flight + worst case above the
  cap, under a cross-process lock. The 10 USD between the 390 run cap and the 400 key-ring cap is slack against a
  wrong price table, not money in flight.
- Every paid line runs with `--cap 390` on the study ring's cumulative spent plus reserved.
- Blocks of 10 briefs, replicates included. A block starts only if spent + reserved + the block's dry-run worst case
  is at most 390. Otherwise the rest is "not run (cap)". The replicates never run as one 60-cell block.
- Uncertain requests are never resent.
- **Budget profile (MG-1079 amendment, round8-amendments-study400.md section 2).** The frozen build's ring cannot run
  this study (1000 combined, RC1 shares, stop 2026-12-12 23:59 EST, opening balance outside the cap). MG-1079 adds a
  budget profile. With no profile, the program behaves exactly as the frozen build. The study profile has a 400 USD
  cap counted over every key and process, no opening balance outside the cap, its own end date and its own ledger,
  and only dedicated study keys. Owner-only shares (the reserve and the main block) open only by an appended ledger
  entry that quotes the owner, never by a flag. The profile's sha256 is on every dispatch line and attempt record; a
  changed profile refuses the next send.
- Dedicated study keys whose provider console limits sum to at most 400 USD, as a second guard outside the code.
  Rollover stays announced and does not reset the cumulative cap.

Qwen strata, offline arms (B, C, native A, R0, E0), audio rendering and all analysis cost 0 USD.

## 14. Stages and stopping rules

Order of events (rev 2026-12-09b; study400-funding-triggers.md section 2). If a step does not happen, the triggers
that depend on it are unknown, and unknown counts as not met.

1. The trigger rule is sealed by its commit (aa9786350) before A5.
2. Free A5 pilot: nine dev briefs, native, 0 USD. T6 is recorded when A5 closes, before the paid pilot. Only the
   discordance share is read for T6, never its direction. T6 keeps this value. Nothing in the paid pilot changes it,
   the D guard included (amendment 004 item 1; rev 2026-12-09d).
3. Registration, P06, P07, and the owner's activation of the budget and keys at P08 (O17).
4. Mock dry run on the qualified release (0 USD), then a no-send real-path probe (stops before dispatch).
5. **Paid pilot (rev 2026-12-09b; amendments 001 and 002).** After X06, because it needs the scoped request builder
   (MG-1109). Up to 28 USD. Option (f): 10 research-written dev briefs x S, W, S-nolock and D, plus a second S sample
   on the first 8 pilot briefs in seeded order. Fixed order:
   1. S, W and S-nolock, interleaved per brief in seeded order (30 cells);
   2. the 8 retest cells of S;
   3. D on the 10 briefs (10 cells), last, so a cap stop can cut only D cells. It runs only if the D step guard
      below passes (rev 2026-12-09d).
   Planning prices 0.60 USD per S, W, S-nolock and retest cell, 0.40 per D cell. Planned 26.80 USD; 27.58 with one
   in-flight worst-case reservation (0.78 USD).
   - **Cost stop after step 1.** Compute T1 with P = step-1 spend + 4.80 USD. If T1 cannot be met, stop: the outcome
     is Release, and neither the retest nor D runs. This reads cost fields only.
   - **D step guard (rev 2026-12-09d; amendment 003, owner "Add the guard (Recommended)", as corrected by amendment
     004).** D's pilot cells count in P, and the cost stop above does not see them. So, after the retest and before
     the first D send, compute T1 (on S, W and S-nolock, as sealed) with P = the pilot's charged USD so far + 10 x u.
     u is the larger of two values: the largest charged cost of any pilot cell so far, and the guard's worst-case
     reservation for the D requests, computed with no send. A reservation is never below the charge, so this bounds
     the D spend. If the reservation cannot be computed without a send, P is taken as 28.00 USD (the pilot cap). The
     computation never uses `real_validation fullsong --dry-run`. It reads cost and reservation fields only.
     - If T1 would fail, the D step is not run. D is reported as "not run (pilot room)" and is not added. T6 is not
       changed (amendment 004 withdrew amendment 003's "T6 for D is 'not met'"). D is not added because, with no D
       cells, D's failure share is unknown, and unknown counts as not met (sealed section 3).
     - Otherwise the D step runs. T1 is then computed on the actual P, as sealed.
     - T1-T5 are read from the S, W, S-nolock and retest cells.
   - **Minimum D cells (rev 2026-12-09d; amendment 004 item 2).** If fewer than 10 D cells have a charged USD value
     (for example a cap stop inside the D step), D is "not run (pilot room)" and is not added.
   - **Effect of the guard (rev 2026-12-09d; amendment 004 items 4-6).** No threshold changes and no trigger is
     added. D can only be dropped, never added. The guard widens F2 against amendment 002 in one band only: where the
     D cells alone would turn a pass into Release, the outcome becomes the one the S, W, S-nolock and retest cells
     support (Full F2 or H2 alone), without D. The owner approved this before A5. Under sealed section 9, no further
     widening change may be made once A5 has started. The guard uses the three-arm T1 because T3 and T4 are not yet
     known. Under H2 alone it can skip a D that the looser H2-alone test would keep (m about 0.482-0.496). This is
     accepted. Worked edge (m = 0.49, d = 0.40): the margin before the D cells is 3.38 USD at the real spend (2.50 at
     amendment 002's cost-stop estimate); after the D cells T1 would fail by 0.62, so the guard skips D and T1 is met
     at n = 100.
   - Every pilot line runs under the cap-stop rule of section 13.
   - Cost, validity and refusal mechanics only. No P or E is read. Pilot outputs are kept but never pooled with the
     main block.
   - **Narrow T3 exception (rev 2026-12-09; pair count rev 2026-12-09b).** One exception to "no P or E is read".
     The engineering lead scores the 8 retest pairs (first and second S sample on the same dev brief) after the paid
     pilot closes. The output is only two numbers: the count of briefs where the two S samples differ on E = 0, and
     the number of pairs. Nothing per brief is shown, recorded or read by research or the authors. No success level
     (no count or share of E = 0 in either sample) is reported. 8 pairs is T3's own minimum; below 8, T3 is
     unknown. Source: [study400-funding-triggers.md](study400-funding-triggers.md) at aa9786350, T3; amendment 002.
6. Pilot stop: if more than half of pilot cells fail technically in any arm, stop and fix by a dated amendment
   before the withheld set is opened. If that arm is D only, D may instead be dropped ("not run") and F2 goes on
   without an amendment (rev 2026-12-09b, option3-400-proposal.md section 5.3). Trigger T2 (at most 0.20 failure per
   S, W and S-nolock, and no `uncertain` attempt in any paid arm) is stricter and decides funding.
7. T1-T5 are computed and recorded (T3 by the engineering lead as above; the rest by research, re-checked by the PM).
8. **The decision moment (rev 2026-12-09b).** Exactly one. The PM puts one record to the owner: the six trigger
   values with inputs, the outcome of the decision table (Full F2, H2 alone, or Release; D added or not), the final
   n (section 13) and the committed amount, and the RC1 sensitivity rows. The owner accepts that outcome or releases
   the money; the owner may not fund more arms or a larger n. It is not revisited.
9. Only then is the withheld set opened, and only then may a main-block paid call be made.
10. Main block, by blocks of 10.
- No interim efficacy or futility look at P or E.
- Hard stop at the cap. Remaining briefs are "not run".
- Stop for a privacy or key-safety incident; resume only after a dated deviation entry.

## 15. Replication, reproduction and deviations

- **Within-study replication:** the replicate block gives test-retest agreement of E per arm (ICC and the share of
  briefs whose S - W sign flips). It is reported, not tested.
- **Reproduction (rev 2026-12-09g, NS-13-1; replaces Track A and Track B, old text in the change log).** Three steps,
  in order, after the main block and before the study report, at 0 USD. Each step writes to a new folder and never
  changes the record. Research reviews each step before the next starts.
  1. **Step W**, "same-host recomputation (Windows, same release binaries)": recompute every reported number from
     the stored outputs with the qualified release's binaries, checked first against the release manifest. Exact
     equality. Any difference is a finding (nondeterminism or record error), never "within tolerance". If MG-1012
     passes on the qualified release, step W adds a second clean build of the release SHA in another folder, with a
     byte-equal release manifest (NS-13-3; engineering runs). If not, the report says "binary identity rests on the
     stored release folder".
  2. **Linux step**, "same host, same commit, alternate OS and toolchain (Linux)": a no-patch Linux build of the
     release SHA. Recompute as in W; re-execute every 0 USD arm and control. Tolerances: the frozen table of
     trackA-commands.md section 7.1, re-pinned here by sha256 (`<P06>`).
  3. **A-ind**, "independent host, cross-platform, same project team (macOS arm64)": a no-patch macOS build of the
     release SHA on a separate computer. Same scope as the Linux step. Tolerances: trackA-commands.md section 7.2,
     re-pinned here by sha256 (`<P06>`).
  A build that needs any patch makes its step "not reproduced (platform patch needed)". Labels and causes follow
  reproduction-rules.md section 4 and the closed cause list. Scope per arm and output: rev13-status-2026-12-09.md
  section 4.2. Paid and local-model cells are recomputed only (re-parse, re-compile and re-realise each stored plan
  at its recorded seeds); paid calls are never repeated. MG-1097's second host is the A-ind host unless a second
  Windows host exists; its "decisions" are the 4.2 list (signs, interval excludes 0, fallback applies, T1-T6, T1e, n
  and arms), not Holm rejections (NS-13-2; engineering proposal).
- **Command list (NS-13-4).** Research freezes a study command list by sha256 before the main block, modelled on
  trackA-commands.md rev 2 (pinned scripts, identity checks, network off, spend proof, custody before and after each
  step). Every open item is closed on a dev fixture first.
- **Custody (NS-13-5).** Reproduction outputs go to MidiGenesis-out, a new folder per step and attempt
  (`MidiGenesis-out/study400/repro/<step>/<utc>/`, section 7). This repository keeps paths and sha256 values only.
  Hashes of the record are equal before and after each step.
- **Track C (NS-13-6).** No migration record is needed: Round 8 is merged and gated before P07. Its role is taken by
  the oracle-product agreement (section 10; rev10-fidelity-and-oracles.md sections 3.5 and 6) and, only if baseline
  metrics are scored, MG-1106 parity.
- **No independent-group reproduction (NS-13-7).** None is planned and none has a budget. The report says so. To make
  one possible later, the public package holds the frozen command list, the tolerance tables, the briefs, the oracle
  goldens and the per-cell index with sha256 values.
- A reproduction outcome never re-grades the run of record. A mismatch is a finding cited beside the affected
  estimate.
- **Artifacts and licences (rev 2026-12-09g, NS-15-2).** What is public, what stays private in MidiGenesis-out, and
  what is never shared follow rev15-artifact-manifest.md, "New study" section (rows 1-17), pinned by commit at P06
  (`<P06>`). Raw outputs, wire logs and rater sheets stay in MidiGenesis-out. Rater data are published only within
  the consent text (section 16; the default is an open owner row, NS-15-4). No third-party music is used.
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
- Blinding: arm order and labels randomized per rater; the answer key stays with the engineering lead, outside the
  listening folder (2026-12-09: design rev c, NS-10-7; old text: "stays with the custodian").
- Analysis: share preferring S, with exact binomial CIs per rater and over raters (rater as a cluster). The
  owner's ratings are reported separately. No test claim; the results are exploratory, whatever n is reached.
- Listening results never enter P, E or the primary family.

## 17. Open questions for the owner

1. Primary endpoints. DECIDED (rev 2026-12-09c). Owner, 2026-12-09, relayed verbatim by the PM: "H2 and H3
   (Recommended)". F2 primary family: H2 and H3 on E, Holm m = 2. H1 on P is a tested secondary. Under "H2 alone",
   H2 is tested at 0.025 (sealed rule, section 5). Known costs, accepted with the answer: H2 power 0.83 to 0.76 at
   n = 100 (d_z 0.3); H3's central power about 0.2-0.3; T4 may drop H3 before the main block.
   Earlier text (rev 2026-12-09b): "keep P and E as co-primaries (draft), or make E the single primary? OPEN", with
   H3-for-H1 as a third, optional answer and H1 + H2 as the default that research recommended.
2. W route. DECIDED (rev 2026-12-09f). Owner, 2026-12-09, relayed verbatim by the PM: "One request, as S
   (Recommended)". W is one request, as for S: the description, the base plan and the change request, at most one
   repair. MG-1109's W mode (scope mode `whole`, base plan included) stands. Stated limit in section 3.
   Earlier text: "W route: the one-shot whole-song plan (draft; isolates scope, cheap), or the product's `aisong`
   route (more realistic, planning price about 3.20 USD per W cell; only about 40-45 briefs would fit even with S and
   W alone, rev 2026-12-09b, option3-400-proposal.md section 1.3)? The budget of section 13 assumes the one-shot
   route."
3. Who writes the withheld briefs, and who is custodian? Can the owner be custodian, or must it be someone outside
   the project? REOPENED by the O03 rejection (rev 2026-12-09f); see the brief-source options
   (study400-brief-source-options.md rev 2026-12-09b, owner questions Q1-Q3). Owner, 2026-12-09, relayed verbatim
   by the PM: "this is ridculous find a different experiment or something that doent reuire 70 hours of volunteer
   work". Hand-written volunteer briefs are rejected.
4. n and the reserve. SET BY THE ADOPTED RULE, no separate owner answer (rev 2026-12-09d; research reading, the PM may confirm). Owner, 2026-12-09, relayed verbatim by the PM:
   "Approve both (Recommended)" (trigger rule T1-T6 adopted), with "Raise the pilot cap to $28 (Recommended)"
   (amendment 001) and "Add the guard (Recommended)" (amendment 003, corrected by 004). n comes from T1's formula:
   100-150 when F2 is funded, otherwise Release. The 80 USD reserve is committed only if F2 is funded (section 13).
   Earlier text (rev 2026-12-09b): "n = 100 with a range of 60-150 by the final-n rule, and an 80 USD reserve:
   acceptable? ... The slot stays open for the owner to confirm that reading."
5. S-nolock. SET BY THE ADOPTED RULE (rev 2026-12-09d), as question 4. S-nolock runs only if T3 and T4 are met,
   never dropped by cost. At planning prices it costs 60 USD at n = 100 (the T1 planning view, section 13).
   Earlier text (rev 2026-12-09b/c): "Keep the S-nolock mechanism arm, or drop it to raise n? ... At planning prices
   it costs 66 USD at n = 110 (optimistic; see T1 grid). The slot stays open for the owner to confirm that reading."
6. Model and effort: newest Opus at registration, effort medium, as in the RC1 supplement?
7. Listening: target number of volunteers, the consent text, and whether owner ratings are shown only separately.
8. Registration: private timestamped commit, or a public registry?
9. Who is the independent research and statistical reviewer (P08)?
10. May the custodian access the RC1 holdout prompts for the overlap audit, or should that source be skipped and
    the gap stated? REOPENED by the O03 rejection (rev 2026-12-09f); see the brief-source options (Q3). Owner,
    2026-12-09, relayed verbatim by the PM: "Custodian, with conditions (Recommended)". The answer is held pending
    the new brief design; it assumed a volunteer custodian.
11. Scope kinds. DECIDED (rev 2026-12-09f). Owner, 2026-12-09, relayed verbatim by the PM: "Equal thirds,
    adjustable (Recommended)". Track, section and region in equal thirds; no chord-only kind. If A5 picks the
    continuity endpoint, the split becomes 2/5 section, 2/5 region, 1/5 track (section 8). Stated gap: chord-only
    edits are not studied.
    Earlier text: "Scope kinds: are track, section and region the right three, or should chord-only edits be a
    stratum?"
12. Public corpora for the overlap audit. DECIDED (rev 2026-12-09d). Owner, 2026-12-09, relayed verbatim by the PM:
    "1. OpenEWLD (Recommended), 2. Mutopia (Recommended)". OpenEWLD and Mutopia are approved with the conditions of
    section 9.3. Essen, Nottingham and Ryan's are not approved. The folk-song and fiddle-tune gap is stated.
13. Overlap-audit tool. DECIDED (rev 2026-12-09d). Owner, 2026-12-09, relayed verbatim by the PM: "Add MG-1110
    (Recommended)". MG-1110 is the tool (section 9.3).

Questions 12 and 13 are not O-slots of study400-readiness.md. They record decisions the audit needs (rev
2026-12-09d).

Owner-decision slots (rev 2026-12-09). Questions 1-11 above are slots O01-O11 in study400-readiness.md. Slots
O12-O17 are listed there too: O12 primary analysis on oracle or product values (S11-18); O13 REV-14 design or
master 7.3 design; O14 use of the headroom; O15 the protocol as its own frozen file or a section; O16 the secondary
family under "measurement not agreed"; O17 the separate owner activation of the budget and keys. Question 1 (O01)
must be answered at registration, before any data (section 4); it was answered on 2026-12-09, before any data
(rev 2026-12-09c).

Owner answers recorded (rev 2026-12-09b; earlier text: "All seventeen are open. This draft records no answer to any
of them."), verbatim as relayed by the PM:
- O13: "i agree, as you recommneded" (staged plan, about 20:30 EST; candidate-studies.md section 10). Both designs
  run on one shared sealed brief set (F1 master 7.3, F2 REV-14). The free A5 pilot comes first. No budget is
  committed now.
- O01 (rev 2026-12-09c): "H2 and H3 (Recommended)". F2 primary family H2 + H3, Holm m = 2; H1 a tested secondary;
  "H2 alone" tests H2 at 0.025 (sections 4, 11, 12).
- O14: "Approve both (Recommended)" (candidate-studies.md, "O14 decided"). The trigger rule T1-T6 decides whether
  the held money funds F2 and D, and the final n. No second paid study is in this plan. Follow-up decision: "Raise the
  pilot cap to $28 (Recommended)" (amendment 001). Second follow-up (rev 2026-12-09d): "Add the guard
  (Recommended)" (amendment 003, d85fcbb1f; corrected by research amendment 004 within that approval; section 14).
- O04 and O05 (rev 2026-12-09d): decided through O14's answer, "Approve both (Recommended)". The trigger rule sets n,
  the reserve and whether S-nolock runs (questions 4 and 5).
- Corpora (rev 2026-12-09d): "1. OpenEWLD (Recommended), 2. Mutopia (Recommended)" (question 12).
- Overlap-audit tool (rev 2026-12-09d): "Add MG-1110 (Recommended)" (question 13).
- O02 (rev 2026-12-09f): "One request, as S (Recommended)" (question 2).
- O11 (rev 2026-12-09f): "Equal thirds, adjustable (Recommended)" (question 11).
- O10 (rev 2026-12-09f): "Custodian, with conditions (Recommended)". Held pending the new brief design; reopened
  (question 10).
- O03 (rev 2026-12-09f): "this is ridculous find a different experiment or something that doent reuire 70 hours of
  volunteer work". Rejects hand-written volunteer briefs; reopened (question 3).

Open owner or PM rows named by the rev 2026-12-09g sources (research does not decide them): O12, with research's
proposal NS-10-3 (acceptance rule on the sign of each estimate, whether each 95% interval excludes 0 and whether the
mean-E fallback applies; oracle values primary, product values beside them); NS-15-3, the Anthropic terms version per
study key and an LM Studio terms review before the paid pilot (PM with the owner); NS-15-4, whether per-rater coded
choices may be published (default: aggregates only; with O07); O07; O08; C01 (strong or weaker R2 key case); C15
(anonymisation of the owner's handle).

Still open (2026-12-09, after O18 "Exploratory, dev briefs"): O06-O09, O12, O16 and O17. O03 and O10 are dropped as
moot (study400-readiness.md rows O03, O10). Old text (rev 2026-12-09f): "O03 and O10 (reopened by the O03 rejection;
see the brief-source options, owner questions Q1-Q3), O06-O09, O12, O16 and O17". O02 and O11 are decided. Earlier (rev 2026-12-09e): O02, O03, O06-O12,
O16 and O17.

Earlier still open (rev 2026-12-09e; O15 removed: decided by the owner's doc-cut answer "Accept all recommended", Q6, 523bef346: the protocol is its own frozen file): O02, O03, O06-O12, O16 and O17. Earlier (rev 2026-12-09d): O02, O03, O06-O12 and O15-O17. O10 (custodian
access to the RC1 holdout prompts) is still open; the corpus decision does not answer it. O17 is still needed before
any paid call, the pilot included. Earlier text (rev 2026-12-09c): "Still open: O02-O12 and O15-O17. O04 and O05 are
now governed by the adopted trigger rule, but stay open for the owner's confirmation."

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
- rev 2026-12-09b (tonight's committed decisions, research). Sources: study400-funding-triggers.md (aa9786350,
  adopted); amendment 001 (35c4038c3); amendment 002 (cee7b2dd0); option3-400-proposal.md (latest);
  candidate-studies.md section 10; round8-amendments-study400.md. No run output was read.
  1. Preamble: the evening owner decisions quoted verbatim (staged plan, trigger rule, 28 USD pilot cap) and the
     amendment 002 pilot ruling.
  2. Section 1.1, 3.1: F1 (master 7.3 arms) and F2 (REV-14 arms) both run on one brief set. Old: "If the master 7.3
     design is chosen (owner slot O13)" and "At registration only the rows of the chosen design are kept".
  3. Section 3: S, W and S-nolock are modes of the MG-1109 builder, run from `mg_real_run`, with its dependency
     list (MG-1059 out). The builder writes `refusal_code`.
  4. Section 4.3: cost per acceptable export and the refusal rate in S moved out of the tested secondaries. Old:
     one secondary Holm family listing six items, cost included.
  5. Section 7: typed `refusal_code` (MG-1044 amendment), checker codes `refusal_code_missing` and `field_missing`,
     first attempt only for T4; closed status set (old: "complete, refused, provider_error, uncertain,
     invalid_export"; "complete" is now `ok`, `not_sent` and `not_run` added); budget profile sha256 on the attempt
     record (MG-1079); fewer than 60 complete F2 briefs after a cap stop makes F2 exploratory.
  6. Section 8: arm order seeded and interleaved over all funded arms. Old: "the order of the three paid arms is
     randomized".
  7. Section 9.1: seeded slot order, two tranches of 140 and 210 written, spare 1.4. Old: "Target: 130 briefs
     written". T5's 130 sealed and N_sealed / 1.3 cap unchanged.
  8. Section 11: four families (F1 primary, F1 secondary D vs C, F2 primary, F2 secondary), D vs S descriptive
     only, study-wide bound 0.10, the "not run" handling of H3 and D, and the trigger note's alpha rule if O01 puts H3
     in the primaries. Old: one primary family (m = 2) and one secondary family (m = 4, cost included). The
     "expected ceiling" bullet no longer says P under S is "near 1 by construction".
  9. Section 12: n set by T1, 100-150 when funded (old: "n = 100 briefs" as the design n); MDEs at 100, 110 and 150;
     simulated H2 and H3 power and F1 McNemar power from option3-400-proposal.md sections 2.2-2.3.
  10. Section 13 rewritten. Old values: planning prices S and S-nolock 0.30, W 0.60 (now 0.60 for all three, D 0.40);
      pilot 10 x 3 arms, 30 slots, 12 USD (now option (f), 48 cells, 26.80 USD, cap 28); main 100 x 3 arms, 300
      slots, 120 USD (now 110 x 3 arms, 198 USD, plus D 44 USD); replicates 60 slots, 27 USD (now 36 USD); planned
      390 slots, 159 USD (now 548 cells, 304.80 USD); committed 239 USD (now 384.80 if everything is funded);
      unallocated headroom 161 USD (now none: held money is funded or released by the triggers). Old final-n rule:
      dry-run worst case per cell, 400 - pilot - 80 - replicates, S-nolock dropped first below 60 (now the sealed T1
      formula on 1.5 x the largest pilot cell, with the in-flight term K, Room = 390 - 80 - P - R - K; D dropped
      first; S-nolock only by T3 or T4; cost shortfall gives Release). Added the option 3 price-factor table with its
      limits, the cap-safety rules and the MG-1079 budget profile.
  11. Section 14 rewritten as the order of events: A5 and T6 first; O17; paid pilot option (f) with fixed order,
      prices, the 28 USD cap and the cost stop after step 1; T3 exception now on 8 pairs (old: "the pilot retest
      pairs", 10 in the sealed section 8); pilot stop with the D-only branch; the decision moment; then the withheld
      set. Old pilot: "10 research-written dev briefs", 3 arms, no retest count.
  12. Section 17: question 1 gains the optional H3-for-H1 answer and stays OPEN, REV-14's primaries the default;
      question 2's `aisong` figure (old: "about 3-5x the cost, n would fall to about 40-60"; now 3.20 USD per W cell,
      about 40-45 briefs); questions 4 and 5 note that the trigger rule now governs and stay open; O13 and O14 owner
      answers quoted verbatim (old: "All seventeen are open").
- rev 2026-12-09c (owner decision O01, research). Owner, 2026-12-09, relayed verbatim by the PM: "H2 and H3
  (Recommended)". Source rule: study400-funding-triggers.md at aa9786350 (section 1, outcome 1; section 5, "Analysis
  under H2 alone"). No run output was read.
  1. Preamble: O01 quoted, with its meaning.
  2. Section 1: Q3 and H3 primary, H1 a tested secondary. Old: "Q3 (secondary, mechanism)", "H3 (secondary)".
  3. Section 4: O01 decided; E the single primary endpoint, P a tested secondary; headings 4.1 and 4.2 relabelled.
     Old: "primary P1", "primary P2", O01 open.
  4. Section 4.3: tested secondaries are the acceptable-as-is rate, the full preservation rate and H1, m = 3. Old:
     the two rates and H3, m = 3.
  5. Section 11: F2 primary H2 + H3, Holm m = 2; F2 secondary the two rates + H1, Holm m = 3; H3 in no secondary
     family. "H2 alone" now tests H2 at 0.025 by the sealed rule. Removed: the research default "H3 keeps its place
     in the secondary Holm family with p = 1" and the conditional bullet "If O01 puts H3 in the F2 primary family".
     Old primary: H1 on P and H2 on E. Added the H3 refusal and reverse-direction caution.
  6. Section 12: n is sized mainly for H3 (within T1's arithmetic); H2 power at Holm step 1 (0.76 / 0.80 / 0.91 at
     d_z 0.3) and H3 simulated power stated as primary figures.
  7. Section 13: one note that O01 changes no budget line and that S-nolock is still funded only by T3 and T4.
  8. Section 17: question 1 DECIDED, O01 answer recorded, O01 removed from "still open".
  9. Sections 13 and 17: the "n = 110 with D" planning view is marked "(optimistic; see T1 grid)": it leaves out the
     sealed T1's K term (option3-400-proposal.md, section "T1 grid", ebbacb814). The budget table is not reworked.
- rev 2026-12-09d (sealed amendments 003 and 004, owner decisions, research). Sources:
  study400-funding-triggers-amendment-003.md (d85fcbb1f; owner "Add the guard (Recommended)"),
  study400-funding-triggers-amendment-004.md (research corrections, governs where it differs from 003),
  option3-400-proposal.md "T1 grid (rev 2026-12-09c)", t1-grid-redteam.md, r14-audit-rules.md,
  r14-corpus-licences.md (owner decision), findings-backlog.md FB-076 (owner "Add MG-1110 (Recommended)"). No run
  output was read. Values in the new f table are research arithmetic (exact fractions) on hypothetical inputs.
  1. Preamble: the guard, MG-1110 and corpus decisions quoted verbatim.
  2. Section 6, inclusion rule 5: "no open overlap flag", closed by the dispositions of r14-audit-rules.md section 6.
     Old: "no overlap flag (section 9.3)".
  3. Section 9.3: new paragraph on the rules file (r14-audit-rules.md, frozen by its sha256; governs where it
     differs), MG-1110 as the tool, the two approved corpora with their conditions, the three not approved, and the
     stated folk-song and fiddle-tune gap. The existing method bullets are kept.
  4. Section 13: new "Funding condition" paragraph with the confirmed T1 limits: T1 without D needs
     578m + 10d ≤ 286.6 (m about 0.49); D kept at n ≥ 100 needs 578m + 160d ≤ 278.8, both at r = 0.78.
  5. Section 13, planning view: n = 100 with D. Old values: header "n = 110 with D (optimistic; see T1 grid)"; F2 main
     110 x 3 = 330 cells, 198.00 USD (now 300 cells, 180.00); D 110 cells, 44.00 (now 100 cells, 40.00); planned
     548 cells, 304.80 (now 508, 282.80); committed 384.80 (now 362.80); slack 5.20 / 15.20 (now 27.20 / 37.20).
  6. Section 13, final-n rule: D is also not added if the guard skipped the D step or fewer than 10 D cells were
     charged.
  7. Section 13, price-factor table replaced by the sealed T1 outcomes. Old table (option3-400-proposal.md section
     1.3; mean pilot cost, 22 USD pilot, no K): f 0.50 all four arms n 150, planned 205.0, committed 285.0; f 0.75 all
     four n 150, 296.5 / 376.5; f 1.00 all four n 110, 300.0 / 380.0; f 1.25 D dropped n 100, 292.0 / 372.0; f 1.50
     S, W, S-nolock n 80, 292.0 / 372.0; f 2.00 same arms n 60, 310.0 / 390.0; f 2.50 S and W n 60, 292.0 / 372.0.
     Rows below n = 100 or with a narrower arm set by cost do not occur under T1.
  8. Section 13, limits paragraph: T1 limit "about 0.49 USD". Old: "about 0.49-0.53 USD" (0.53 left out K).
  9. Section 14, item 2: T6 keeps its A5 value; nothing in the paid pilot changes it.
  10. Section 14, item 5: the D step guard (bound u, 28.00 USD fallback, no `real_validation fullsong --dry-run`),
      the minimum of 10 charged D cells, and the stated effect (one widening band, approved before A5, no further
      widening once A5 has started; the H2-alone scope note; edge margin 3.38, not 2.50). Amendment 003's "T6 for D
      is 'not met'" is not used (withdrawn by amendment 004).
  11. Section 17: questions 4 and 5 (O04, O05) DECIDED through O14's answer, with the owner's words. Question 5's
      cost now 60 USD at n = 100 (old: 66 USD at n = 110). New questions 12 (corpora) and 13 (MG-1110), DECIDED.
      "Still open" now O02, O03, O06-O12 and O15-O17 (old: O02-O12 and O15-O17, with O04 and O05 awaiting
      confirmation).
- rev 2026-12-09e (H3 lock literature, research). Source: h3-lock-literature.md section 5 (S3, S4: enforced locks
  can cause refusals and failed repairs, so E can favour S-nolock). No hypothesis, alpha, family or n changed. H3 is
  two-sided in section 11 as it stood ("F2 primary family (Holm, m = 2, two-sided alpha 0.05").
  1. Section 4.3: new descriptive bullet "Lock cost beside E": failed repairs, lock refusals by `refusal_code` and
     E_max cells, per S, S-nolock and W; no test, in no Holm family.
  2. Section 11, expected-ceiling bullet: a result favouring S-nolock is reported as such, never reframed.
- rev 2026-12-09f (owner packet 1 answers, research). Source: study400-owner-packet-1.md; owner answers of
  2026-12-09 relayed verbatim by the PM. No run output was read.
  1. Preamble: new block with the four answers verbatim (O02, O11, O10, O03).
  2. Section 2, brief part 3: "a chord or bar region" is now "a bar region; no chord-only kind, O11". Old: "(a
     track, a section, or a chord or bar region)".
  3. Section 3, route bullets: W is one request, as for S; stated limit line added. Old: "The product's multi-role
     `aisong` route as W is an owner question (section 17)." and "This holds only if W is the one-shot route (owner
     slot O02)."
  4. Section 4.2: the chord-at-a-bar scope check is withdrawn (owner S-12; the follow-up the packet named for O11).
     Old list ended "bar count of the scope, and presence of a named chord at a named bar".
  5. Section 8: equal thirds with the adjustable rule (2/5 section, 2/5 region, 1/5 track if A5 picks the continuity
     endpoint, fixed before the first batch is sealed). Old: "Blocks of 10 briefs, stratified by scope kind (track,
     section, region) in about equal thirds."
  6. Section 9: dated suspension note for the volunteer-authoring and custodian text, pending the brief-source
     decision. Nothing in 9.1-9.3 deleted or changed.
  7. Section 17: question 2 (O02) and question 11 (O11) DECIDED with the owner's words; old text kept as "Earlier
     text". Questions 3 (O03) and 10 (O10) reopened by the O03 rejection, with the owner's words; old question text
     kept. Old state: all four open. O10's answer is held pending the new brief design.
  8. Section 17, still open: O03, O06-O10, O12, O16, O17. Old (rev 2026-12-09e): O02, O03, O06-O12, O16 and O17.
- rev 2026-12-09g (new-study proposals adopted as research rulings, 2026-12-09, research). Sources:
  rev10-fidelity-and-oracles.md section 6.5 (NS-10-1, NS-10-4 to NS-10-9), rev13-status-2026-12-09.md sections
  4.1-4.3 (NS-13-1 to NS-13-7), rev15-artifact-manifest.md section N5 (NS-15-2, NS-15-5),
  study400-exploratory-design.md rev c. No hypothesis, endpoint, family, alpha, n, budget or trigger changed. The
  sealed funding rule and amendments 001-004 are not touched. Engineering items are proposals. No run output was
  read. Old values:
  1. Section 3.1 arm map: new row B' (M5, none, S9-11; byte-equal to B; NS-10-9 (a)). New paragraph on C-x as a
     proposal only (NS-10-9 (b)). Old: no B' row, no C-x text.
  2. Section 7: new bullets "Template check before send" (NS-10-4, `template_mismatch`), "Fidelity failures in the
     analysis" (NS-10-6, the 5% naming rule) and "Output paths" (NS-15-5). Old: none of the three.
  3. Section 8, master seed. Old: "One master seed is drawn at registration (a public random beacon value or dice,
     recorded in the protocol). The oracle's specified generator, not a standard-library distribution, derives every
     brief seed, arm order and the replicate subset from it." New: the old sentence struck with a dated note; the
     seed is the design's order seed (section 2.5); the seed checker uses it (NS-10-5).
  4. Section 10: new bullet naming the stats methods to add (NS-10-1). Old: none.
  5. Section 11: new bullets "Blind analysis" (NS-10-7), "Within-arm null" (NS-10-8), "F1 determinism control"
     (NS-10-9 (a)), and a note that the Holm and alpha text is replaced at P06 by the design's exploratory methods,
     with NS-10-3 waiting on O12. Old: none.
  6. Section 15. Old: "**Track A (independent Windows host):** recomputes every metric and test from the stored
     outputs, and reruns the offline arms (R0, E0) and base songs. Paid calls are not repeated." / "**Track B (Linux,
     same commit):** the same, under reproduction-rules.md §§1-3 tolerances and cause list." / "Labels as in
     reproduction-rules.md §4. A reproduction outcome never re-grades the run of record." New: step W, Linux step and
     A-ind (macOS arm64) with labels, tolerances by sha256 and the patch rule (NS-13-1); MG-1097 decision list
     (NS-13-2); step W rebuild check (NS-13-3); command list (NS-13-4); custody (NS-13-5); Track C sentence
     (NS-13-6); no independent-group reproduction and the package contents (NS-13-7); artifacts and licences
     paragraph (NS-15-2). The replication and deviations bullets are unchanged.
  7. Section 17: new paragraph listing the open owner or PM rows (O12 with NS-10-3, NS-15-3, NS-15-4, O07, O08, C01,
     C15). The "Still open" lists are unchanged.

### Research ruling on the S refusal reversal (2026-12-09, research lead; reversible until registration)

The uniform no-output rule stays the primary analysis: a refused S plan scores as no output (P = 0/|L|, E = E_max).
This is the conservative choice. It means an arm cannot raise P by refusing. Wrong refusal is reported as its own
secondary. "Refused S keeps the base song" (P = |L|/|L|, E = E_max) comes back as a labelled sensitivity analysis,
reported beside the primary for S only, because a refusal does leave the person's song unchanged. P06 confirms or
changes this before registration; it is tied to O01.
