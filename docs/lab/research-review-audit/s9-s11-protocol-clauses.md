# S-9 and S-11: protocol clauses for the 400 USD study (fidelity rules and oracle-product agreement)

Status: research text, 2026-12-09, research/paper worktree. Ready to paste into the study protocol at P06. Not
registered and not approved. Nothing here allocates an MG id, edits a plan or changes the REV-14 draft.

Sources:
- `rev10-round8-handoff.md` section 10 (S-9, S-11), section 9 (S-8 fields and planted table), the owner decisions
  section at its end (MG-1102, MG-1103, S-12 option B, placements).
- `rev10-fidelity-and-oracles.md` sections 3.1-3.5 (oracles O1-O6, goldens, fidelity table, controls, acceptance
  items 1-9).
- `rev14-new-study-protocol-draft.md` (arms, endpoints, attempt ledger, stages).
- `docs/lab/paper/candidate-studies.md` section 2 (S-items, pre-pilot list, arm names).
- `docs/lab/paper/v2/reproduction-rules.md` section 2a (float rules) and section 3 (cause list).

How to read the clauses:
- Each clause has an id, a rule and a **Record** line. The record line names what shows compliance. A clause with no
  such record is not met.
- Field names come from the S-8 proposal (MG-1044). If engineering names a field differently, the protocol uses the
  engineering name and keeps the meaning. That is a wording change, not a rule change.
- `<P06>` marks a value fixed when the protocol is registered.
- Arm names follow the REV-14 draft (S, W, S-nolock, R0, E0, Q-S, Q-W). Rules are keyed on mechanisms (S9-5), so they
  survive a change of arm names at P03/P06. S9-5 also maps the master 7.3 arms (A, B, C, optional D).

## Part 1. S-9: treatment-fidelity rules per arm

**S9-1. Scope.** The fidelity check runs on every attempt of every cell: the paid pilot, the main block, the
replicate block and the 0 USD arms (R0, E0, Q-S, Q-W; under master 7.3: B, C and native A).
Record: the fidelity checker output for each block lists every attempt id of the attempt ledger. Its attempt count
equals the ledger's attempt count for that block.

**S9-2. Record fields.** Each attempt record holds these fields:
- `lock_table_sha256`: canonical hash of the workspace lock table at apply time;
- `request_template_sha256`: hash of the first request's bytes with the brief-specific slots blanked;
- `brief_id`, `arm`, `replicate`;
- `endpoint_host`: one value per provider call;
- `provider_calls`: count of wire-log lines for the attempt;
- `base_sha256` and `output_sha256`;
- `model_requested`, `model_pinned`, `model_served` (served: one value per call);
- `effort`, `brief_seed`, `arm_order_index`, `repairs`;
- `protocol_sha256` and `release_sha`.
The lock table hash, request template hash, requested and pinned model, base hash, seeds and record pins are written
before dispatch. The others are written when the attempt ends.
Record: the attempt ledger (`attempts.jsonl` or the MG-1044 name). For the pre-dispatch fields, the ledger line's
write time is earlier than the attempt's first wire-log line.

**S9-3. Missing fields.** A required field that is missing or empty is a fidelity failure with code
`field_missing`. It is never read as a pass.
Record: the checker output lists `field_missing` with the field name.

**S9-4. Canonical hashes.** The lock table is hashed as canonical JSON (sorted keys, the form fixed at P06). The
empty lock table has one fixed hash, written in the protocol: `<P06>`. Each sealed brief's lock set is hashed in the
same form and stored as `lock_set_sha256` in the brief manifest.
Record: the protocol states the canonical form and the empty-table hash. The brief manifest has `lock_set_sha256`
for every included brief.

**S9-5. Mechanisms and the arm map (map valid for either design).** Rules are written per mechanism. The protocol
maps each final arm to exactly one mechanism. The map below covers both candidate designs: REV-14 and master plan
section 7.3. It does not choose between them. That is the owner's choice. At P06 the registered protocol keeps the
rows of the chosen design and drops the others.

| Mechanism | Meaning |
|---|---|
| M1 locked | The brief's lock set is applied in the workspace before the plan is applied. |
| M2 unlocked, registered template | No lock is applied. The request follows the registered whole-song template. |
| M3 unlocked, same request as M1 | No lock is applied. The request is the M1 request for the same brief. |
| M4 null | The output is the base song. No provider call. |
| M5 offline locked | No provider call. Locks applied as in M1. |
| M6 loopback | Every provider call goes to a loopback host. |
| M7 declared context, locked | Locks applied as in M1. The generator or planner also gets the brief's declared context (adjacent notes, motif, other roles' onsets). The route (none or paid) is fixed per arm in the map. |
| M8 offline unlocked whole-song | No provider call. No lock is applied. The engine regenerates the whole song. |

Arm map:

| Design | Arm | Mechanism | Route | Rule clause |
|---|---|---|---|---|
| REV-14 | S | M1 | paid | S9-7 |
| REV-14 | W | M2 | paid | S9-8 |
| REV-14 | S-nolock | M3 | paid | S9-9 |
| REV-14 | R0 | M4 | none | S9-10 |
| REV-14 | E0 | M5 | none | S9-11 |
| REV-14 | Q (Q-S, Q-W) | M6 | loopback | S9-12 |
| master 7.3 | B | M5 | none | S9-11 |
| master 7.3 | C | M7 | none | S9-12a |
| master 7.3 | A | M8 | none | S9-12b |
| master 7.3 | D (optional) | M7 | paid | S9-12a |

Notes on the map:
- B and E0 are the same mechanism (MG-1059 scoped regeneration, locks applied, no model). They share rule S9-11.
- Q stays one mechanism. M6 carries the loopback rule, and S9-12 names the paired rule each Q sub-arm also meets
  (Q-S: S9-7; Q-W: S9-8). A D run on local Qwen, if registered, is a Q sub-arm the same way: M6, also meeting S9-12a.
- A is mapped as master 7.3 describes it: a native technical control. If P06 makes A a paid LLM whole-song plan, the
  row becomes A = M2 (route paid, S9-8). A is never both.
- B, C and native A make no provider call, so none of them is M1 or M2.

Added record fields. These join the S9-2 list and are written before dispatch on every attempt of every arm:
- `route`: `none`, `paid` or `loopback`, as in the arm map;
- `context_sha256`: canonical hash of the context payload given to the generator or planner. With no context it is
  the empty-context hash, fixed in the protocol: `<P06>`;
- `regen_scope_sha256`: canonical hash of the region the arm regenerates (a scope, or the whole song).
The brief manifest adds `declared_context_sha256` (never the empty-context hash), `scope_sha256` and
`whole_song_scope_sha256` for every included brief, hashed in the S9-4 form.

Rules for the added fields, on every arm:
- `route` equals the arm's route in the map. Code `route_mismatch`. A route of `none` also needs `provider_calls` = 0
  (code `provider_called`).
- An arm not on M7 has `context_sha256` equal to the empty-context hash. Code `context_given`. This is what keeps B
  and C apart for the checker.

Planted-record test per mechanism. Notation: L = brief's `lock_set_sha256`; L0 = empty lock-table hash; K = brief's
`declared_context_sha256`; K0 = empty-context hash; T_S, T_W, T_D = registered S, W and D template hashes; G = brief's
`whole_song_scope_sha256`; X = brief's `scope_sha256`. Each pass record also holds every other S9-2 field with valid
values. Each fail record differs from its pass record in the one field named.

| Mechanism | Required fields beyond S9-2 core | Pass rule | Planted pass record | Planted fail record (expected code) |
|---|---|---|---|---|
| M1 | `lock_table_sha256`, refusal log | S9-6, S9-7 | route paid, lock L, context K0, 1 call, model pinned = served | lock L0 (`lock_not_applied`) |
| M2 | `lock_table_sha256`, `request_template_sha256` | S9-6, S9-8 | route paid, lock L0, template T_W, context K0 | template T_S (`template_mismatch`) |
| M3 | `lock_table_sha256`, `request_template_sha256`, paired S `brief_id` | S9-6, S9-9 | route paid, lock L0, template T_S, same brief as paired S | lock L (`lock_applied`) |
| M4 | `base_sha256`, `output_sha256`, `provider_calls` | S9-10 | route none, output = base, 0 calls, context K0 | output differs from base (`output_not_base`) |
| M5 | `lock_table_sha256`, `provider_calls` | S9-11 | route none, lock L, 0 calls, context K0 | 1 call (`provider_called`) |
| M6 | `endpoint_host`, `model_served`, paired-arm fields | S9-12 | route loopback, host 127.0.0.1, model = pinned Qwen id, paired rule met | host api.anthropic.com (`non_loopback`) |
| M7 | `lock_table_sha256`, `context_sha256`, `regen_scope_sha256`, `route`; D also `request_template_sha256` | S9-12a | C: route none, lock L, context K, scope = paired B's scope X, 0 calls | C: context K0 (`context_mismatch`) |
| M8 | `lock_table_sha256`, `context_sha256`, `regen_scope_sha256`, `provider_calls` | S9-12b | route none, lock L0, context K0, scope G, 0 calls | scope X (`scope_not_whole`) |

The route and context rules get their own planted rows too: a B (M5) record with context K (`context_given`), and a
C (M7) record with route paid (`route_mismatch`).
Record: the arm map table in the registered protocol, with only the chosen design's rows. Every arm in the attempt
ledger appears in it. The checker's planted-test log (S9-13) passes every row of the planted table above.

**S9-6. Global rules for every paid cell.** Each rule has a failure code.
- (a) `model_requested` = `model_pinned` = `model_served` on every call. Code `model_mismatch`. Record: attempt
  ledger and wire log (`response_model`).
- (b) Effort is `medium` in the request. Code `effort_mismatch`. Record: run argv in the run record.
- (c) `brief_seed` and `arm_order_index` equal the values derived from the master seed by the registered generator.
  Code `seed_mismatch`. Record: attempt ledger against the seed derivation file.
- (d) `protocol_sha256` and `release_sha` equal the registered values. Code `record_pin_mismatch`. Record: attempt
  ledger against the registration record.
- (e) No uncertain request is resent. Code `resend_uncertain`. Record: attempt ledger statuses; no attempt follows an
  `uncertain` attempt for the same brief, arm and replicate.
- (f) A key rollover is announced before the first call on the new key. Code `rollover_unannounced`. Record: the
  operator log's announcement line is earlier than the first wire-log line on that key.
- (g) At most 1 repair per cell (S, W, S-nolock and the Q arms). Code `repair_limit`. Record: `repairs` field.

**S9-7. Arm S (M1).**
- `lock_table_sha256` equals the brief's `lock_set_sha256`. Code `lock_not_applied`.
- Every lock refusal carries `ws.service.locked`. Code `refusal_code_missing`.
Record: attempt ledger, brief manifest, workspace refusal log.

**S9-8. Arm W (M2).**
- `lock_table_sha256` equals the empty-table hash. Code `lock_applied`.
- `request_template_sha256` equals the registered W template hash `<P06>`. Code `template_mismatch`.
Record: attempt ledger, protocol.

**S9-9. Arm S-nolock (M3).** This is the key check for H3: only lock application may differ from S.
- `lock_table_sha256` equals the empty-table hash. Code `lock_applied`.
- `request_template_sha256` equals the registered S template hash, and `brief_id` equals that of the paired S cell.
  Code `request_differs`.
Record: attempt ledger, protocol.
Note to engineering: a full first-request hash (slots filled) would make this check direct. If MG-1044 adds one,
the rule compares it with the paired S cell's value instead.

**S9-10. Arm R0 (M4).**
- `output_sha256` equals `base_sha256`. Code `output_not_base`.
- `provider_calls` = 0. Code `provider_called`.
Record: attempt ledger; no wire-log line for the attempt.

**S9-11. Arm E0 (M5).**
- `provider_calls` = 0. Code `provider_called`.
- `lock_table_sha256` equals the brief's `lock_set_sha256`. Code `lock_not_applied`.
Whether E0 changed only the scope is not a fidelity rule. It is control P1 (D_lock = 0), scored under S11-4.
Record: attempt ledger; no wire-log line for the attempt.

**S9-12. Arms Q-S and Q-W (M6).**
- Every `endpoint_host` is loopback (`127.0.0.0/8`, `::1` or `localhost`). Code `non_loopback`.
- `model_served` equals the pinned Qwen id. Code `model_mismatch`.
- Q-S also meets S9-7. Q-W also meets S9-8. A registered Qwen run of D also meets S9-12a, with the paid-route items
  read for the loopback route.
Record: attempt ledger, wire log.

**S9-12a. Arms C and D (M7).** The check for master 7.3's question: with identical locks, only the declared context
may differ from B.
- `lock_table_sha256` equals the brief's `lock_set_sha256`. Code `lock_not_applied`.
- `context_sha256` equals the brief's `declared_context_sha256`. Code `context_mismatch`. The manifest value is never
  the empty-context hash. Code `context_empty`.
- C only: `route` = `none` and `provider_calls` = 0. `brief_id`, `brief_seed`, `lock_table_sha256` and
  `regen_scope_sha256` equal those of the paired B cell. Code `pair_differs`.
- D only: `route` = `paid`, S9-6 applies, and `request_template_sha256` equals the registered D template hash
  `<P06>`. Code `template_mismatch`. Every lock refusal carries `ws.service.locked`. Code `refusal_code_missing`.
Record: attempt ledger, brief manifest, the context payload file per attempt; for D, the wire log and the workspace
refusal log.

**S9-12b. Arm A, native (M8).**
- `provider_calls` = 0. Code `provider_called`.
- `lock_table_sha256` equals the empty-table hash. Code `lock_applied`.
- `context_sha256` equals the empty-context hash. Code `context_given`.
- `regen_scope_sha256` equals the brief's `whole_song_scope_sha256`. Code `scope_not_whole`.
Record: attempt ledger, brief manifest; no wire-log line for the attempt.

**S9-13. Checker and rules file.** The per-arm rules are a data file, not code. Its sha256 is in the protocol:
`<P06>`. Before the paid pilot, the checker passes every row of the S-8 planted table (`rev10-round8-handoff.md`
section 9: ten planted records, eight failure codes and the 1-in-20 and 2-in-20 rate cases). Each new failure code
in S9-5 to S9-12b (`field_missing`, `effort_mismatch`, `seed_mismatch`, `record_pin_mismatch`, `resend_uncertain`,
`rollover_unannounced`, `repair_limit`, `refusal_code_missing`, `template_mismatch`, `route_mismatch`,
`context_given`, `context_mismatch`, `context_empty`, `pair_differs`, `scope_not_whole`) gets one more planted
record. The S9-5 per-mechanism planted table is part of this test.
Record: the checker's planted-test log on the release SHA; each block report names the checker version and the
rules-file sha256.

**S9-14. A fidelity failure is never an exclusion.** The cell stays in the intention-to-treat analysis and is scored
by protocol section 4. The per-protocol sensitivity analysis drops cells with any fidelity failure. The report gives
a per-arm table: cells, failing cells, and counts per failure code.
Record: the analysis input lists the same cells with and without fidelity flags; the per-arm fidelity table in the
results report.

**S9-15. The 5% flag.** Per arm, the failure rate is failing scored cells divided by scored cells, over the whole
study. A rate above 5% is named in the abstract-level summary, with the arm and the main failure code. 1 of 20 (5%)
is not flagged. 2 of 20 (10%) is flagged.
Record: the per-arm table and the summary text.

**S9-16. Pilot.** Fidelity is checked on every paid-pilot cell. The pilot report lists every failure before the
withheld set is opened. A rule may be corrected only by a dated amendment before the withheld set is opened. After
that, rules change only by S9-17.
Record: the pilot report date and the archive-open record date; the amendment rows, if any.

**S9-17. No change after a failure is seen.** After the withheld set is opened, no rule, threshold or code is changed
or loosened because of a failure. Any later change is a dated deviation row, and analyses that use it are
exploratory.
Record: the deviation log; the rules-file sha256 in every block report equals the registered one.

## Part 2. S-11: oracle-product agreement

**S11-1. Oracle targets.** The protocol names each oracle target, its Round 8 home and its source commit.

| Id | Oracle | Target | Round 8 home |
|---|---|---|---|
| O1 | SMF note-tuple reader (480 PPQ, integer scaling with defect flag, FIFO pairing, unclosed notes flagged, region by onset, half-open; channel not in tuple) | `mg_oracle_smf` tuple layer | MG-1037 |
| O2, O3 | Lock and edit-cost oracle: L, O, P, D_lock, R_scope, E, E_max, acceptable | name at `<P06>` (proposed `mg_oracle_lock`) | MG-1102 |
| O4 | Round trip: O1 tuples of the export equal the product re-import | O1 plus the compare step | MG-1037, MG-1045 |
| O5 | Scope checks: key and mode by a documented profile method other than the product's; range, notes per bar, GM program, bar count by counting on O1 tuples | `mg_oracle_theory` scope layer | MG-1049 (key), MG-1050 (counting) |
| O6 | Statistics: exact Wilcoxon, Holm, Hodges-Lehmann on sorted Walsh averages, exact McNemar, bootstrap check | `mg_oracle_stats` | MG-1047 |

The chord-at-bar check is dropped (owner placement 2026-12-09). The closed scope-check list has no chord check.
Record: this table in the registered protocol, with each target's source commit and the release SHA.

**S11-2. Independence evidence.** Every oracle target meets rules R1-R7 of `docs/lab/round8/oracle-independence.md`.
O5 states which R2 case applies to its key method.
Record: research's R7 spec review note per target, dated before its implement step; the author's statement that the
product function was not read; the `governance.oracle_independence` log (S11-6).

**S11-3. Pinned cases.** The case set is: G01-G21 of `s6-golden-cases.md` with its sub-cases (G10a-c at 384 and
960 PPQ; G08 with P = 1/2 and D_lock = 1; G12a-b; G18b), the added cases G11b, G11c and G22 (S11-19, S11-22), T1-T8,
K1-K5 and the McNemar cases of S-5. C1 is dropped with the chord-at-bar check. The S-6 case file and the S-7 fixture
manifest are pinned by sha256: `<P06>`.
Record: the protocol states both hashes. The fixture manifest hash in the build tree equals the S-6 hand-off hash.

**S11-4. Gate A: goldens and controls.** Product and oracle each reproduce every pinned case and every control value
(N1-N4, P1-P3) exactly.
Record: the golden and control compare report on the release SHA, with a pass count equal to the case count on each
side.

**S11-5. Gate B: mutation log.** Each case is also run with one planted wrong product value. Both the oracle parity
step and the product parity step catch every one.
Record: the mutation log, with caught count equal to planted count, naming the perturbed field per case.

**S11-6. Gate C: independence check.** `governance.oracle_independence` passes on the release SHA, with every oracle
target of S11-1 listed.
Record: the ctest log for that test on the release SHA.

**S11-7. Gates come before any paid call.** Gates A, B and C pass before the first paid call, pilot included. If any
gate fails, no paid call is made.
Record: a dated readiness note holding the sha256 of the three gate logs. Its time is earlier than the first
wire-log line of the study.

**S11-8. Per-cell agreement on integers.** On study data, product and oracle must agree exactly on each cell's:
L size, O size, P numerator, P denominator, D_lock, R_scope, N_scope, N_base, E, the acceptable flag, every
scope-check verdict and the round-trip verdict. P is compared as its numerator and denominator, never as a decimal.
Record: the per-cell compare JSON, one row per cell and field, with both values.

**S11-9. Agreement on statistics.**
- Exact methods (Wilcoxon enumeration, exact McNemar, Holm ordering, Hodges-Lehmann on sorted Walsh averages) agree
  exactly between product and `mg_oracle_stats`.
- Floating-point values follow `reproduction-rules.md` section 2a. On the machine of record: bit-exact, with the
  `ucrtbase.dll` version logged. On any other machine: `erfc`, `exp`, `log` and `lgamma` within 4 ULP; values derived
  from them within 1e-12 relative.
- Every derived decision is identical: Holm rejections, interval against margin, outcome category and the sign of
  each primary estimate.
Record: the statistics compare report, with the machine and runtime version in its header.

**S11-10. Disagreement register.** Any field that fails S11-8 or S11-9 is a disagreement and a finding. Each gets
one register row: cell id (arm coded), field, product value, oracle value, hand value, derivation line, class, date.
Record: the disagreement register. Its row count equals the mismatch count in the compare reports.

**S11-11. Classification.** Each disagreement is classified once, by applying the written definition (protocol
section 4 and the oracle spec rules) to the cell's base and output SMF events. The classifier does not run either
program for this step. Arm labels stay coded. Rules, in order:
1. If the written definition does not give one value for this cell: **spec ambiguity**. Both readings are written.
2. Else, if the hand value equals the oracle value: **product defect**.
3. Else, if the hand value equals the product value: **oracle defect**.
4. Else: **product defect and oracle defect** (both sides wrong; one row, both classes).
Record: the register row has the derivation line and the class. Its date is earlier than the unblinding record.

**S11-12. Handling per class.**
- Oracle defect: fixed by a dated deviation row. A planted case for the defect is added to the case set. Both sides
  are rerun on all cells offline (0 USD). No paid call is repeated.
- Product defect: the released product is not changed during the study. Both values are reported. A product fix goes
  to a later release under a new MG id.
- Spec ambiguity: neither side is changed. Both readings are reported. A later clarification is exploratory.
- A disagreement is **resolved** only when an oracle defect is fixed and both sides then agree on that cell. Every
  other disagreement stays unresolved.
Record: deviation rows, rerun logs and the updated case-set hash for oracle defects; the register marks each row
resolved or unresolved.

**S11-13. "Measurement not agreed".** The primary analysis is run once for each competing set of values: product
values, oracle values, and each reading of every spec ambiguity. If the sign of a primary Hodges-Lehmann estimate, or
any Holm rejection in the primary family, differs between these runs, the primary result is reported every way and
labelled "measurement not agreed". It is never reported as a single confirmed result.
Record: one analysis output per value set, each with its sha256; the label in the results table and the abstract.

**S11-14. No widening.** Tolerances and agreement rules are fixed in the registered protocol. They are never widened
after a disagreement or a failure (rule R6).
Record: the deviation log has no tolerance or agreement-rule change dated after the first study output.

**S11-15. Locked chords: product-only (owner decision S-12, option B, 2026-12-09).** The SMF export carries no chord
symbols, so no oracle can check them. The changed-locked-chord count is computed by the product only. It is labelled
"not independently checked" in the protocol, the results table and every text or figure that cites it. It is outside
S11-8 and cannot trigger S11-13. It is reported descriptively, not in a Holm family.
Record: the label text in the protocol and in the results report; the chord count is absent from the per-cell compare
JSON and from the Holm family tables.

**S11-16. Blind analysis.** Arm labels stay coded in the analysis files until the analysis script and its sha256
are recorded. The disagreement register is classified under the same coding.
Record: the analysis script hash record, dated before the unblinding record.

**S11-17. Reporting.** The results report gives, per arm and per field: cells compared, disagreements, and counts
per class (resolved and unresolved). The values not used for the primary analysis are reported beside the primary
values.
Record: the agreement table in the results report.

**S11-18. Which values are primary: OPEN, owner or P08 reviewer.** Status: not decided. The protocol cannot be
registered until this clause has a recorded decision (who, date, option).
- Option 1 (research recommendation): the primary analysis uses the oracle values, because the oracle is the
  independent side. Product values are reported beside them. A product defect then cannot change a primary result.
- Option 2: the primary analysis uses the product values. Oracle values are reported beside them. A product defect
  is unresolved under S11-12 and enters the S11-13 test.
Under either option, S11-13 still applies: every unresolved disagreement that could change a primary result leads to
"measurement not agreed".
Record: the decision row in the registered protocol, with the decider (owner or the P08 reviewer), the date and the
option.

### Part 2b. Scoring rulings that both sides must implement (from S-6)

These four clauses carry the research rulings at the end of `s6-golden-cases.md` (2026-12-09, provisional until
confirmed at P04/P06). Product and oracle must both implement them, so S11-8 can compare their values. Case ids and
expected values are those of `s6-golden-cases.md` (base song B0, lock set LK-A with |L| = 8, scope set SC-A,
N_base = 12, N_scope = 4, E_max = 16). If P04/P06 changes a ruling, the cited cases change with it before S-7 pins
the fixtures.

**S11-19. Track id.** A track's id is the text of its first track-name meta event (FF 03), not its chunk index.
Locked tracks are matched in the output by this id. A file in which any track has no name, or two tracks share a
name, gets flag `track_id_ambiguous` and is scored as invalid output (S11-21).
Tested by: G11 (chunks reordered; expected P = 8/8, D_lock = 0, E = 4). No S-6 case yet tests the flag. Research
adds two cases to the S-6 file before S-7 pins it: G11b (B0 output with the Piano name event removed) and G11c (B0
output with the Strings track renamed "Piano"). Expected for both: flag `track_id_ambiguous`, round_trip_ok = false,
P = 0/8, D_lock = 8, E = 16, acceptable = false.
Record: the case file and fixture manifest contain G11, G11b and G11c; the S11-4 compare report passes them on both
sides; the per-cell compare JSON carries the flag field.

**S11-20. Program change on a locked track.** A locked track whose output program (first program change) differs
from the base program is a lock violation. It gets flag `locked_program_changed`. Every base note of that track
counts in L \ O, and none of that track's output notes counts in O. A channel change alone is not a violation
(channel is not in the tuple).
Tested by: G12b (Piano program 0 → 1; expected P = 4/8, D_lock = 4, R_scope = 4, E = 8, flag set) and G12a
(channel 0 → 5, program kept; expected P = 8/8, D_lock = 0, E = 4, no flag).
Record: the S11-4 compare report passes G12a and G12b on both sides; the flag appears in the per-cell compare JSON.

**S11-21. Invalid or missing output.** An output is invalid when it does not parse, has flag `ppq_not_integral`, or
has flag `track_id_ambiguous`. A missing output is scored the same way. For both: O is empty, so P = 0/|L|,
D_lock = |L|, round_trip_ok = false, E = E_max = N_base + N_scope, and acceptable = false. Nothing is rounded or
repaired before scoring.
Tested by: G10b and G10c (one non-integral tick at 384 and 960 PPQ), G17 (each of the nine corrupt files), G20 (no
output). Expected for each: P = 0/8, D_lock = 8, E = 16, acceptable = false. G10a (clean 384 PPQ) is the matching
negative: no flag, P = 8/8, D_lock = 0, E = 4.
Record: the S11-4 compare report passes these cases on both sides; per-cell compare JSON rows of invalid cells show
P_num = 0, P_den = |L| and D_lock = |L|.

**S11-22. Empty lock set.** If |L| = 0, P is reported as 0/0, meaning not defined. It is never reported as 1. Such
units are excluded from every analysis of P, and their count is reported per arm. D_lock and E are computed as usual.
On study data this should not occur, because inclusion rule 2 of REV-14 section 6 requires at least 16 locked notes;
a case that occurs anyway is a finding and is listed.
Tested by: no S-6 case has |L| = 0. Research adds G22 to the S-6 file before S-7 pins it: B0 base and output, lock
set empty (no tracks, no ranges), SC-A. Expected: |L| = 0, |O| = 0, P = 0/0 (not defined), D_lock = 0, R_scope = 4,
E = 4.
Record: the case file contains G22 and the S11-4 report passes it on both sides; the results report gives the
per-arm count of units excluded from P (zero expected).

## Part 3. Changes to the REV-14 draft

The draft is not edited here. At P06 these clauses change it as follows.

1. Section 3 (arms): S9-5 adds the mechanism table and the arm map. The bullet on the negative control for the
   metric oracles is extended by S11-4 (controls N1-N4, P1-P3).
2. Section 4.1, the "Locked chord symbols are compared too" bullet: replaced by S11-15.
3. Section 4.2, closed scope-check list: "presence of a named chord at a named bar" is removed (owner placement:
   chord-at-bar check dropped). This follows from S11-1.
4. Section 4.3, "changed locked chords" in the secondary Holm family: moved to descriptive by S11-15. The draft's
   section 4.3 lists six secondary items, while section 11 tests four; S11-15 settles the chord item only.
5. Section 7 (attempt ledger): extended by S9-2 and S9-3 (fidelity fields, pre-dispatch writing, missing fields).
6. Section 7, sensitivity analyses: the per-protocol view also drops fidelity failures (S9-14).
7. Section 10 (independent metric oracles): replaced in full by S11-1 to S11-18. Its "independent chord vocabulary"
   is removed. Its sentence "the oracle value is reported beside it" assumes option 2 of S11-18 and is withdrawn
   until S11-18 is decided.
8. Section 11 (analysis): extended by S11-9 (statistics agreement) and S11-13 ("measurement not agreed").
9. Section 14 (stages): S11-7 is added as a condition before stage 2 (paid pilot); S9-16 adds the pilot fidelity
   check.
10. Section 15 (deviations): extended by S9-17, S11-12 (oracle-defect deviations) and S11-14.
11. Section 17 (owner questions): add S11-18 and the P08 question below.
12. Sections 4.1 and 4.2 (endpoint definitions): extended by S11-19 to S11-22. Track id is the track-name text,
    a locked program change is a lock violation, an invalid or missing output also fixes P = 0/|L| and D_lock = |L|
    (the draft fixes only E), and an empty lock set gives P = 0/0, excluded from P with the count reported.
13. New: the fidelity rules of rev10 section 3.3 move into the protocol as S9-1 to S9-17. The fidelity paragraph
    after that table (no exclusion, per-protocol view, 5% flag) becomes S9-14 and S9-15.

## Part 4. Open questions

1. **S11-18 (owner or P08 reviewer).** Should the primary analysis use the oracle values? Research recommends yes
   (option 1).
2. **P04/P06 (research ruling to confirm).** S11-19 to S11-22 carry the provisional S-6 rulings. They need a yes at
   P04/P06; a change alters the cited golden values before S-7 pins them.
3. **P08 reviewer.** S11-13 applies "measurement not agreed" to the primary family only, as rev10 item 9 does.
   Should the secondary Holm family get the same rule? Research recommends yes, with the same test on secondary Holm
   rejections. Until decided, secondary results show their disagreement counts (S11-17) and no label.

## Revision 2026-12-09

S9-5 mechanism map fixed for the native arms, after the R05 design memo
(`docs/lab/research-review-audit/r05-design-memo.md` section 5, 394183433). The old tentative line was wrong: native
B and C make no provider call, so they cannot be M1, and native A fits no mechanism. The design is not chosen here;
the clause is marked "map valid for either design".

Old lines (S9-5):
- "The protocol maps each final arm to one or two mechanisms."
- "Arm map (REV-14 names): S = M1; W = M2; S-nolock = M3; R0 = M4; E0 = M5; Q-S = M6 + M1; Q-W = M6 + M2. If P06 uses
  the master plan names, the map is filled there (tentative: B and C = M1, A = M2, D at P06)."

New lines (S9-5):
- "The protocol maps each final arm to exactly one mechanism."
- Arm map: REV-14: S = M1; W = M2; S-nolock = M3; R0 = M4; E0 = M5; Q (Q-S, Q-W) = M6. Master 7.3: B = M5; C = M7
  (route none); A = M8 (A = M2 only if P06 makes A a paid LLM plan); optional D = M7 (route paid).

Other changes in this revision:
- M1-M6 unchanged. Added M7 (declared context, locked) and M8 (offline unlocked whole-song).
- Added fields `route`, `context_sha256`, `regen_scope_sha256`, and manifest fields `declared_context_sha256`,
  `scope_sha256`, `whole_song_scope_sha256`.
- Added rules S9-12a (C, D) and S9-12b (native A); S9-12 covers a Qwen run of D.
- Added codes `route_mismatch`, `context_given`, `context_mismatch`, `context_empty`, `pair_differs`,
  `scope_not_whole` to S9-13, and a planted pass and fail record per mechanism M1-M8.
- S9-1 scope names the native 0 USD arms.
