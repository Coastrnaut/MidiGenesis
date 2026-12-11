# b105 part 1: design draft v6 of the 400 USD study (GEN vs P+, F16), not sealed
Doc-only research draft, 2026-12-10 (EST), CR-17. **Draft, not a protocol**: it registers, freezes, seals, draws, allocates
and spends nothing, and it edits no record. H2/H3 and every sealed or approved record stay as they are. v6 starts from v5
(`b98/part-1-design-v5.md`) and applies, row by row, the b101 red team, the b102 closure plan (part 1) and the b103 row
corrections (part 1), plus the owner's dated floor (rulings §93). Where b102 and b103 differ, b103 governs (it corrects
b102). Outcome-blind: no run outcome, result field, cells.jsonl, RC1 result file or MidiGenesis-out content was read; of
the rulings file only §93 was read. v6 closes no row: a row closes only when its named non-writer reviewer records PASS
against its evidence (§25). Labels: **V** verified, **R** ruling or prior review, **I** proposal, **U** unknown.
Markers: **[v6: id]** = paragraph changed by that row; ids = b101 B1, B2, M1-M13, m1-m17, n1, n2; b82 rows "82-X1" etc.;
b89 rows "C-06" etc.; **OF** = owner floor record (§93). Unmarked text is carried from v5. Parts 2-5 of b98 are not
rewritten here; the change table (§24) names the edits they need.
## 1. Question
- Owner's question, verbatim (V, b87:91-93): "On fresh original full-song briefs, does access to a fixed set of typed
  musical tools increase the probability of delivering independently qualified MIDI under equal maximum resources
  versus the same plan-only workflow?"
- **[v6: B1]** Estimand: **delta_Q = P(Q_GEN = 1) - P(Q_P+ = 1)** over the sealed brief population, paired by brief, where
  Q_a is the qualified-completion indicator (Q1..Q11 as frozen, §6) of the song produced by arm a's **complete assigned
  workflow**: its C, U, N, tool set, harness validation, repair policy, deadline and the §11 stop list. Every terminal
  stop, the ceiling included, scores Q = 0. This is the **at-cap quantity d\***, not the uncapped effect d; the paper
  says so. |d\* - d| <= max(c_GEN, c_P+), c_a = arm a's ceiling-stop share (V, b103 §1.2). Two-sided.
- It is the effect of assigned access to typed in-app generation assistance over a strong plan-only comparator; not an
  MCP transport effect, not one tool's value, not musical quality. A null speaks only to this comparator and route.
- **[v6: m9, 82-M1, 82-M3]** Title: "Typed in-app musical generation assistance (fixed GEN set plus draft-safe reading)
  vs a strong plan-only comparator, under N = 3 requests per window attempt, on complete 32-bar four-role songs". No
  "full songs", no "MCP" unless MG-1135 passes for the exact selected handlers. Contrast label adds: "GEN has additional
  song information on request".
## 2. P+ vs GEN
| Arm | Gets inside one window attempt |
|---|---|
| **P+** | No tools. After every draft answer the harness runs the ordinary validation (acceptance check, metric part off) and returns the full issue text (code, path, message, at most 20 lines, deterministic order) as a plain user turn; an accepted draft is final. At most N = 3 requests per attempt. |
| **GEN** **[v6: M1]** | P+ plus the per-role GEN set of §5 through the tool loop and draft-safe reading. The same harness validation runs after every draft answer, identical in text, order and acceptance semantics; it is **never a tool and never runs on partial drafts**; `window_check_draft` is not in GEN's set. Tool calls consume the same N requests. |

- **[v6: 82-M1]** At most N validations per attempt in both arms (3 at N = 3); counts reported per arm.
- Both arms: the same fixed fact block (fields, snapshot, clip, hash in the §23a table); GEN reading is disclosed.
- RDR is not this study (separate question, owner acceptance first). If GEN fails F0, keep the money.
- No native fill, critique 0, no provider-window subset, no native repair.
## 3. Unit
- Unit = one fresh brief with one seed, run once per arm; Q per arm; pair by brief. Windows are never units.
- **[v6: M11]** One random sealed order of the evaluation pool; **core = the first n_G briefs**; extension blocks follow
  in that order. Only the pilot stream is disjoint. Replacements happen only before sealing, never for a started or
  missing pair.
- **[v6: m15, 82-m6]** A salt commitment (hash) is published in the freeze record; the salt is revealed after the end
  record; the sealed order is never exposed earlier.
- Arm order inside a pair rotates by a sealed rule; one worker, concurrency 1.
- **[v6: M8]** Each cell runs in a fresh isolated workspace with a scoped cache; the clean initial listing on approved
  scratch paths is hashed; the prior cell's candidates are unreadable; stale or cross-arm receipts are refused; path
  and hash logged per cell.

### 3.1 Brief writer (owner, PM session ~13:3x EST 2026-12-10: "Yes, add it"; design only)
- Who: one separate, isolated agent session writes the briefs from the frozen grammar (F0a-2). Operators, arms and
  analysts never edit a brief.
- **[v6: M11]** Inputs: the frozen grammar, the F16 table, the originality rules and permitted neutral instructions only.
  It never sees tuning prompts, results, arm outputs, sealed sets, RC1 prompt lists or endpoint details. Its full
  transcript, tool/file-access log and input hashes are kept in a permitted restricted store; only a safe receipt is
  published; CU attests.
- **[v6: M11, 82-m7]** Pool = 150 evaluation + 8 pilot (disjoint stream) + 20 pre-seal rejection reserve = **178**, fixed
  before writing.
- Checks before sealing: copying check (no lyrics, titles or quoted melodies), artist-imitation check, grammar
  validation; a failed brief is replaced from the reserve before sealing, logged.
- Sealing: each brief hashed; whole pool sealed in salted order before any pilot.
- **[v6: m5, m6]** Limitation **L-brief** (§16 Limitations): Claude-written briefs may affect the arms differently;
  direction unknown. Isolation and one grammar limit contamination; they do not guarantee symmetry.
- **[v6: M9, M11]** The §23a decision-table hash precedes the writer's first input hash.
## 4. F16 form
- 4 roles, 4/4, 32 bars in 2-3 sections of 8 or 16 bars, 16 eight-bar windows written by the model.
- Initial state from the brief's structured fields alone; zero notes; no native chords, motifs or notes; brief-derived
  metadata declared as metadata and equal in both arms.
- **[v6: M12]** The frozen hard-requirement table (role -> track, channel, pitch range; section boundaries; required
  roles per section) appears **verbatim in the fixed system text of both arms** (§9 row 2).
- **[v6: M9]** 8-bar onset rule: yes/no fixed in §23a (research recommends yes, as a declared F16 form rule).
- SysEx excluded; format 1; drums channel 10. One fresh original brief per pair; no copied songs, no artist imitation.
## 5. Tools
- GEN = curated per-role generation-assistance set (role-native harmony, melody, rhythm helpers that propose notes for
  the current window) plus draft-safe reading; no `metrics_catalog`, no `evaluate_*`, no validation tool **[v6: M1]**,
  no helper that ranks or filters by guard metrics (transitive handlers included).
- Caps per request: at most 16 tools per role, 20 strict tools, 24 optional and 16 union-typed parameters, counted on
  the actual serialized request.
- Every tool read or propose only; no file, shell, network or project mutation; bound to the draft snapshot;
  deterministic typed output on replay. **[v6: M8]** Stateless across cells (fresh workspace, §3).
- **[v6: M12]** Helpers may suggest; none enforces a constraint absent from the F16 table; no primary-oracle access.
  The census rejects a planted helper enforcing a hidden range.
- F0a-1 census rejects a planted over-cap schema, a hidden-state helper, a write-capable helper and **[v6: M8]** a
  readable prior-cell candidate; no silent tool substitution after freeze.
- **[v6: M2]** Arm-neutral Q9 tool screen (§8) over the full finite enumerated parameter space where finite, otherwise a
  declared bounded domain plus independent collision controls; no exhaustiveness claim for continuous or unbounded seeds.
## 6. One endpoint
- Q = 1 iff Q1..Q11 all hold, for every cell, uniformly (variant A). If Q11's wire schema cannot be qualified on the
  candidate build at F0 exit, the owner fixes Q = Q1..Q10 with Q11 descriptive for every cell before registration
  (variant B); never a per-song mix.
- Q1-Q8 as v5 (edge rules: b98 part 4 §4); Q9 §8; Q10 §7; Q11 route-appropriate model-answer integrity.
- A started song with missing output, receipt or log scores Q = 0; an unstarted cell is administrative missing (§17).
## 7. Lineage (Q10)
Five origins (`model_direct`, `model_selected_tool`, `deterministic_expansion`, `native_autonomous`, `silent_fallback`)
plus checker status **unattributed**; only the first three qualify. Product sidecar keyed by stable note id; NE5'
rebuilds the final SMF multiset independently.
- **[v6: M3, 82-M8]** Each Q10/Q11 failure is classified **model-caused** or **instrument-caused** by a frozen rule
  (instrument = NE5' rebuilds from raw logs but the sidecar or a wire field disagrees or is missing). Per-arm instrument
  counts are reported. Any pilot instrument failure = no-go (§12). The primary keeps Q = 0 for initiated songs; the
  instrument-excluded estimate is a descriptive sensitivity with bounds (§18); no relabelling after unblinding.
## 8. Leakage (Q9)
"No scoped reference overlap or injection under the registered rule": 9a empty initial state, 9b no injected reference,
9c overlap alarm against a frozen reference list, 9d arm-neutral tool screen (§5). Never "original" or copyright
clearance.
- **[v6: M2]** R holds only synthetic references built independently of the offered GEN handlers' outputs (no handler
  output in R; provenance in the calibration report). If 9c fairness cannot be shown before freeze, 9c is descriptive in
  both arms and 9a/9b stay hard, decided and dated before the pilot. Replay-confirmed GEN-tool coincidences are reported
  separately, never reclassified in the primary.
- **[v6: m11]** The 9c thresholds are calibration starting values; the calibration log names which may move and in which
  direction; frozen by hash on synthetic calibration only; no outcome-driven change.
## 9. Matched resources (19 rows)
| # | Resource | v6 rule |
|---|---|---|
| 1 | Model, id, effort, sampling, thinking | identical (legacy owner choice 6, §23) |
| 2 | System text, facts, rules, schema | fixed portions byte-identical except the tool list and one quoted GEN sentence; **[v6: M12]** the F16 table verbatim in both |
| 3 | Song facts at window start | fixed fact block from §23a; fixed portions byte-equal, state-dependent portions same code, sha256 logged |
| 4 | Initial state | identical, brief-only, note-empty |
| 5 | Validation diagnostics | identical full issue text; no tool-only oracle or hidden budget in issue or provider text |
| 6 | Checks inside an attempt | **[v6: M1]** harness validation after every draft in both arms; accept-on-check identical |
| 7 | Repairs | 2 answer-defect repairs in both; **[v6: C-11]** previous-draft policy per §23a, identical repair payload shape |
| 8 | Max output tokens per request | 3000 in both |
| 9-10 | Cumulative output/input tokens per song | one value each, from F0b-4 bounds |
| 11 | Requests | N = 3 per attempt incl. terminal; <= 9 per window; **[v6: N4]** 144 per song at N = 3, 192 at N = 4 |
| 12 | Wall clock per song | **[v6: M4]** one deadline, value in §23a before freeze; tool and harness time count |
| 13 | USD per song | **[v6: B2]** C (allowance, B_ue units) enforced; reservation and n_G from U (§13-14) |
| 14 | Critique | 0 |
| 15 | Native fill | none |
| 16 | Final pipeline and oracle | same code path and commit; oracle independent (NE5') |
| 17 | Stops, retries, uncertain | **[v6: m3, m16]** §11 list; retry none; no resend of uncertain |
| 18 | Order and cache | balanced rotation; cost with and without cache credit |
| 19 | Workers | 1 |

## 10. Request and repair
- N = 3 requests per attempt, terminal request included; initial attempt plus at most 2 repairs per window; no dummy
  calls. A repair follows an **answer defect** only: unparsable, ingest-rejected, truncated, malformed terminal answer,
  tool loop exhausted without a valid answer, invalid final.
- **[v6: M9]** A valid model content refusal: rule fixed in §23a (research recommends: assigned-policy failure, no repair).
- **[v6: m16]** Halt the song on any §11 terminal stop; remaining windows `not_attempted`. §10 and b98 part 5 §2 cite the
  §11 list; there is no second list.
- MG-1101 terminal request with tool history: BLOCKED until provider-contract proof for the pinned API/SDK and an
  offline serialized-payload test; a terminal answer that calls a tool is an invalid final. No N+1.
- **[v6: N4]** N = 4 consequences (only in both arms, only before seal, never from pilot data): requests per song 144 ->
  192; rho grows to 192 micro-USD plus fees; W x 4/3; dispatch-count fixtures cover 192 and no stale "144" remains; G1
  synthetic paths regenerated at N = 4; "at most N validations per attempt"; C, U and n_G recomputed (§14 table on the
  new U); MG-1101 covers the N-th request.
## 11. Operational stops
**[v6: m16]** One terminal-stop list, the same in both arms: ceiling (C, token, request); answer defects exhausted;
transport, 5xx or timeout after send; uncertain dispatch; budget refusal; deadline; cancel.

| Stop | Class | Counts as |
|---|---|---|
| Ceiling (C, token, request) | model-side ceiling | Q = 0; counted per arm (G3) |
| Answer defects exhaust repairs | assigned-policy failure | Q = 0; halt |
| Transport, 5xx, timeout after send | provider-side | Q = 0 if initiated; sensitivity (§18); no resend |
| Uncertain dispatch | held | reservation held until reconciled; never resent; Q = 0 |
| Budget refusal, deadline, cancel | stop | Q = 0 if initiated; per-arm counts |
| External run/key block before a block starts | administrative | not started: missing, inside bounds |

- **[v6: m3, C-10]** Retry: **none**, in pilot and main. Any later zero-cost retry needs a new prospective rule with
  zero-token proof and no duplicate reserve.
- **[v6: m13]** "Definitive zero-cost no-send" (evidence for any such future rule) = documented error class + absent or
  zero usage + transport receipt + authorised reconciliation; an HTTP code alone is not enough; anything else is held.
- **[v6: M4, 82-M4, 82-m4]** Before each block the verified key headroom covers the block's reservation (20U, pilot 16U)
  plus the remaining reserved capacity; one worker; a dedicated key lane with no other spend (owner 7A per-lane keys,
  §93). Provider error is not claimed impossible. Latency stops use a fixed threshold plus an "unknown" class (no post
  hoc median rule). Per arm: latency, transport, cancel, key-stop and double-halt counts.
- Lane key-switch rules do not authorise this study's retries.
## 12. Pilot
- **[v6: B1, C-07]** One 16-cell block (8 pairs) from the disjoint pilot stream at **the main study's C, U, N, tool set,
  deadline, repair and stop policies**; C is fixed at F0 exit before the pilot, never from pilot data. Retry none. 16U
  is reserved from the 40 USD pilot pot before the first dispatch; **16U <= 40,000,000 micro-USD iff U <= 2,500,000**
  (V, b103 §1.6). At the floor (U <= 1,500,000) the reserve is <= 24,000,000 and the rest stays unspent; it is never
  moved to the evaluation pot automatically. Never pooled with the main study.
- **[v6: m3]** v5's option (b) (C_p = 2.00 with four retry attempts) is deleted.
- Every initiated attempt counts (settled plus held); per-assigned-cell means divide by 8 per arm.
- **[v6: B1, 82-X1]** G2 no-go, each on all 16 initiated cells (no exclusion, no retry): (a) 2 or more of 8 songs in
  **either** arm stop on C; (b) **[v6: M3]** any instrument failure; (c) pooled qualified count outside **2..14 of 16**
  (cap-stopped and instrument cells count Q = 0). Operating characteristic (V, b103 §1.3): P(in band) about 0.47-0.49
  at p 0.10 or 0.90, >= 0.994 at p 0.50; the §16 saturation flag is the second guard.
- **[v6: m14]** Pooled cost and status only reach the operator; per-arm facts go to the custodian; input logs (paths,
  hashes) kept, with no Q field in any operator decision input.
- **[v6: M5]** A pilot no-go ends this design. Any redesign is a new prospective design with its own F0, independent
  review and an owner decision that lists the pilot facts seen, and a new disjoint pilot; pilots are never pooled. No
  automatic second pilot; one is paid only if the owner authorises it within the remaining total, with E_avail reduced
  and n_G recomputed; otherwise no spend.
## 13. Money quantities, containment and reservation
**[v6: B2, m4, C-06, C-08]** Eight quantities, each defined once, all in integer micro-USD:

| Quantity | Definition |
|---|---|
| billed | the provider's charge; reconciliation only |
| booked | the key ring's charge at cache rates (0 for unbilled classes); bookkeeping only, never a cap input |
| B_ue(r) | uncached-equivalent charge of request r from its reported usage: every input, cache-read and cache-write token at the uncached input rate, output at the output rate, rounded up; classes the key ring books at 0 included in full. Neither billed nor booked. |
| C | per-song allowance in B_ue units, equal in both arms; stop when B_ue committed + w_ue(next) > C |
| w_ue(r) | pre-dispatch upper bound of B_ue(r): proven input bound, output at max_tokens, rounded up |
| kappa | max(1, highest cache-write rate the route can trigger / uncached input rate), from the dated published price |
| U | funded per-cell bound = ceil(kappa x C) + rho, rho = one micro-USD per admissible request (144 at N = 3, 192 at N = 4) plus any per-request fee bound |
| W | structural maximum (sum of w_ue over every admissible request at maximum size); disclosure only, never reserved |

- **[v6: B2]** Settled = definitive terminal state with reported usage; until then a request sits in H at w_ue.
  **S_p** = sum of B_ue over settled requests of pot p (not billed); **H_p** = sum of w_ue over dispatched, unsettled
  requests; **R_p** = unspent reserved capacity of started, not definitively ended blocks, disjoint from S and H, >= 0.
- **[v6: B2]** Invariant at every atomic transition (reserve, dispatch, settle, hold, release), per pot and globally:
  **kappa(S_p + H_p) + R_p <= Cap_p** and the sum over pots **<= 400,000,000 - X** for the operating pots (§13.1).
  Reconciliation checks billed(r) <= kappa x B_ue(r) per settled request; a breach is a pricing-table error.
- **[v6: B2, "block"]** **One containment level, the block.** Core and extension blocks reserve **20U** (10 pairs), the
  pilot block **16U**. A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU and the global sum + mU stays within
  the operating cap. Pairs and cells reserve nothing: dispatch moves kappa x w_ue from R_block to H; settlement moves
  w_ue out of H, B_ue into S, kappa(w_ue - B_ue) back to R_block. The cell stop keeps each cell within U, so a started
  block can always finish its 10 pairs and no partial block enters the analysis. Block end releases R_block;
  unresolved H stays encumbered. v5's per-pair 2U start rule and b102's per-cell/per-pair m_c are replaced.
- **[v6: B2]** "spent" in any start rule := kappa(S + H). Capacity is released only on definitive termination; no
  negative entry; uncertainty is never freed.
- **[v6: m12]** w_ue uses a proven bound on the exact serialized provider input (Unicode, JSON, schemas, overhead) with
  the pinned tokenizer; chars/2 is not a safe bound.
- **[v6: m17]** The dated published price and caps are re-checked before each block (and each request where price can
  change mid-block); stop if a change invalidates U or kappa.

### 13.1 Contingency inside the 400 and the provider limit
- **[v6: B2, C-06]** Pots: pilot 40,000,000; contingency **X** (owner number before registration; v5 default 60,000,000);
  evaluation **E_avail = 400,000,000 - 40,000,000 - X**. X is never reserved for ordinary work, never used for pair or
  block completion, never borrowed. It is drawn only for a proven pricing-table error: stop all sends, reconcile,
  disclose. v5 contingency items 2 (holds) and 3 (retries) are deleted.
- **[v6: B2]** Before registration every priced class (input, output, cache read, each cache-write duration, per-request
  or tool fees, rounding) has a dated published price inside kappa; **an unbounded price contract is no-go**.
- **[v6: B2]** Provider-side key spend limit = defence in depth only, used after its scope, enforcement latency and
  refusal-vs-429 behaviour are verified with a dated receipt (status U). It never replaces the local journal
  (reserve before send, fail closed). If neither a verified external limit nor the local bound can be shown: no-go.
## 14. n_G rule
- **[v6: M13]** **n_G = min(150, 10 floor(E_avail / (20 U)))**, E_avail the ring-fenced evaluation pot at registration in
  micro-USD (no hardcoded 300). Guarantees financial capacity only (reservable blocks, not completed pairs).
- **[v6: m1]** Thresholds at E_avail = 300,000,000, n_G = min(150, 10 floor(15,000,000 / U_micro)), whole micro-USD,
  truncated: 150 <= 1,000,000; 140 <= 1,071,428; 130 <= 1,153,846; **120 <= 1,250,000**; 110 <= 1,363,636; **100 <=
  1,500,000**; below 100 is no-go (OF). U = 1,666,666 gives 90 and 1,666,667 gives 80 (V, b102 §1.3); both are below the
  floor. For another E_avail the table is recomputed by the same formula.
- **[v6: OF, M10, C-13]** **Owner floor record (rulings §93): n_G >= 100, 120 preferred, fixed by the owner on
  2026-12-10 at 14:58 EST, before any pricing.** No F0b-4 number existed then. **No post-price waiver**: a price giving
  n_G < 100 is no-go (retain the money, or a new prospective design); 60-90 is not available. v5's and b102's "60-90 on
  explicit acceptance" path is withdrawn.
- **[v6: m2, 82-m2]** COUNTER: blocks of 10 are kept (sealed order, balanced orientation, block containment). Unused
  fundable capacity (up to **9** pairs, less than 20U; V, b103 §3.3) is disclosed, not rounded up. Pool-limited capacity
  above 150 pairs is disclosed separately. A non-block core needs a new prospective rule.
- **[v6: B1, C-14]** F0 does not pass by setting C artificially low: G1 (§21) bounds ceiling stops at the chosen C.
## 15. Extension
- Option A (recommended): the core n_G is the sole primary. After the core, a script that sees no Q value starts blocks
  of 10 pairs in sealed order while the block start rule (§13) admits 20U, up to 150 pairs. Extension blocks give a
  pre-specified supplementary estimate and a pooled descriptive estimate; never promoted. **[v6: m14]** The script's
  inputs (paths, hashes) are logged and contain no Q field.
- Option B only with independent coverage verification; option C: no extension, money stays.
- Never-started reserve briefs are not missing core cells; a started block always completes (§13).
## 16. Analysis
- Primary: paired difference with Newcombe method 10 95% interval on all initiated pairs of the core, estimand d\* (§1).
- Report numbers first ("the difference was X (95% CI a to b)"), then the four cells. **[v6: m10]** When min(f, g) <= 2
  the exact McNemar result is shown in the same sentence, with the one-sided-discordance coverage caveat.
- **[v6: m7, m8]** Decision-useful difference 0.15-0.20; the precision grid row at the funded n_G is shown (b98 part 2
  §2/§7). The 0.10 margin is a discussion threshold; **no equivalence test is registered**. An interval containing 0
  does not show ineffectiveness.
- **[v6: B1, 82-X1]** G3: if ceiling stops exceed **20%** of initiated songs in either arm, or the arms' ceiling-stop
  shares differ by more than **10 percentage points**, the primary is retained with per-arm counts, the workflow caveat
  is stated, and no categorical benefit or harm claim is made. **Saturation flag**: pooled analysed qualified rate < 0.10
  or > 0.90 gives counts and interval only ("floor (ceiling) of the endpoint; no comparison possible"). No
  outcome-dependent change of G1-G3.
- **[v6: B1, 82-M8]** Reported beside the primary, per arm: initiated pairs; ceiling-stop, W-bound, provider/
  administrative-missing, instrument (§7) and truncation counts.
- Key secondary: qualified songs per B_ue USD per arm **[v6: B2]**. Mechanism measures descriptive.
- **Limitations** (named items): **L-brief** (§3.1); L-dstar (at-cap estimand); L-review (internal reviewers only).
## 17. Missingness
- Started and failed = Q 0. Unstarted intended core pair = administrative missing; worst- and best-case bounds and
  intended/attempted/evaluable denominators. **[v6: 82-m3]** Method 10 on each bound table; driver-fault and
  provider-stop cells per arm beside the primary. No missing-at-random claim.
## 18. Sensitivities
Method 8 interval; exact McNemar; provider-side stops as administrative missing with bounds **[v6: M4]** (beside the
primary, never replacing it); instrument-excluded estimate **[v6: M3]**; ceiling truncation at 0.75C/0.5C (exact only if
prefix-equivalence mocks pass); extension supplementary and pooled; bounds for missing pairs; brief-family clustering
**[v6: M9]** per §23a (yes/no, family definition). The attempt-1 ITT and first-attempt rows are dropped **[v6: m3]** (no
retry exists).
## 19. Listening appendix
Optional, owner-only, after the primary is fixed; separately authorised; at most 60 minutes; randomized order, key
outside the folder; no participant study; no effect claim from one listener.
## 20. Engineering prerequisites
- §9/§13: per-song ceiling, reservation before request, single authority, replay-identical (MG-1079 journal); **[v6: B2]**
  B_ue counter, kappa source, block-level invariant journal, per-request log (committed-before, w_ue, cap hash, ms);
  **[v6: m12]** proven serialized-input token bound (MG-1127).
- Q9-Q11/§7: raw answer and tool-result logs on every request; note sidecar, NE5', PB-36, NE6'; **[v6: M3]** classifier.
- §2-§5/§10: brief-only initial state, critique 0, no provider subset; **[v6: M8]** fresh workspace per cell; **[v6: M1]**
  harness validation after every draft in both arms; symmetric repairs; GEN adapter and census (MG-1133); MG-1135 for any
  MCP wording; MG-1101 terminal request (BLOCKED).
- Q11/§16/pilot GO: MG-1141, MG-1142; MG-1129 method 10 goldens; MG-1096 recorded pass.
## 21. F0 acceptance
F0a (read-only design) and F0b (implementation and qualification). Exit receipts F0a-1, F0a-2, F0b-1..F0b-5, each PASS,
FAIL or BLOCKED/UNKNOWN with evidence. Research acceptance values:
1. **[v6: M10, OF, B1, C-14]** Priced bounds give U with **n_G >= 100 (the owner floor of §14)**, and **G1**: a synthetic
   ordinary path = one song through the arm's complete assigned workflow on the exact candidate binary, zero-send, mock
   provider, dev-stream briefs, declared usage profiles (sources logged under M6); "ordinary" excludes planted faults.
   **n_syn = 40 initiated paths per arm** (same arm-neutral specs in both); numerator = terminal ceiling stops
   (including w-bound stops where the answer would have fitted). **PASS iff cap-stops <= 4 of 40 in GEN and <= 4 of 40
   in P+**; either arm over: no-go for that C. RT (not EL) records representativeness PASS/FAIL. This F0b-4 receipt is
   part of B1 closure (b103 §1.7 item 5).
2. **[v6: M7]** Both arms reach Q = 1 on dev briefs through the independent oracle, which fails closed on every planted
   negative. Both arms' texts come from one template; arm-specific revisions are capped at K per arm (§23a) with equal
   opportunity; every change logs dev brief id, prompt/schema/handler hash, reason and "adapter bug fix" vs "tuning". No
   arm is optimised until a favourable Q.
3. **[v6: B2]** B2 zero-send fixtures pass: premium on every request, concurrent/restart, partial and uncertain dispatch,
   rounding at the boundary and one micro over, cap refusal, block start one micro short refused, planted price rise
   stops; ST's written proof that liability cannot exceed 400,000,000.
4. GEN census and Q9 tool screen pass; Q9 thresholds frozen by hash on synthetic calibration only.
5. MG-1101 conformance proven or the item stays BLOCKED (no pilot).
6. F0a-2 fixes the brief-writer rule (§3.1) and the §23a decision table, hashed before any brief is written.
F0 PASS means "eligible to request a pilot", never authorisation. **[v6: B1]** B1 and B2 block F0 exit, registration and
the pilot.
## 22. Independent review
- ST re-derives method 10/8, exact McNemar, coverage and **[v6: B1]** d\* under the registered rule with its own code
  (b103 `dstar_r12.py` may serve as a second check). Q9R blind to arm outcomes. Oracle-independence review of NE5' and
  the Q1-Q8 parser. **[v6: m14]** Each reviewer's and custodian's inputs (paths, hashes) are logged. Research and PM give
  separate verdicts; the owner signs. Internal red teams are not external peer review.
## 23. Owner choices
**[v6: M6]** Choices are made in this order: principles now (before F0b-4 pricing), built-route values after F0 and
before the pilot, never from realized differences. Each row logs the time, the RC1/process facts known, who had access,
and direction exposure. RC1 is exploratory design input, not confirmation.

| Choice | Status / research recommendation |
|---|---|
| V3-1 margin | 0.10 discussion threshold only; decision-useful 0.15-0.20 **[v6: m8]** |
| V3-2 treatment | GEN, conditional on F0a-1/F0b census (principle, now) |
| V3-3 ceiling stops | **[v6: B1]** G3 numbers (§16) |
| V4-1 pilot band | **[v6: B1]** 2..14 of 16 pooled, plus cap and instrument no-go |
| V4-2 N | 3; N = 4 only in both arms before seal, with §10 consequences **[v6: N4]** |
| V4-3 Q11 | uniform A; B only by prospective choice at F0 exit |
| V4-4 floor | **[v6: OF]** **decided**: n_G >= 100, 120 preferred, owner 2026-12-10 14:58 EST, no post-price waiver |
| Extension | option A (principle, now) |
| Retry | **[v6: m3]** none, pilot and main |
| Q9 fallback | 9c descriptive with 9a/9b hard, decided before the pilot **[v6: M2]** |
| Onset rule; SysEx | declare onset rule; exclude SysEx |
| Contingency X | **[v6: B2]** owner number before registration, inside the 400 |
| Legacy 1, 2, 3, 6-11 | as v4 §13, with 9 replaced by §11 and 11 by a new dated cap and per-lane key (7A, §93) |

### 23a. Decision table (F0a-2) **[v6: M9, 82-X1, C-11]**
Hashed before the writer's first input; no "rarely", "routinely", "severe" or "pending" remains in v6 rules.

| Item | Value now | Fixed when |
|---|---|---|
| G1 | n_syn 40 per arm; <= 4/40 cap-stops in each arm | now |
| G2 | 2+ of 8 capped in either arm; any instrument failure; pooled outside 2..14/16 | now |
| G3 | > 20% ceiling stops in either arm or share gap > 10 points | now |
| Saturation flag | pooled analysed rate < 0.10 or > 0.90 | now |
| Retry | none (pilot and main) | now |
| Content refusal | assigned-policy failure, no repair (recommended) | now |
| Previous-draft policy | repair request includes the previous answer verbatim, same in both arms; "excludes" in both if the code cannot | before seal |
| Revision cap K | integer per arm | now (before first dev iteration) |
| Clustering | yes/no and family definition | now |
| Onset rule | yes/no | now |
| Reserve size | 20 briefs (pool 178) | now |
| Floor | n_G >= 100, 120 preferred (OF) | done |
| Deadline, latency threshold | values from mock/local route timing | after built F0, before pilot |
| C, kappa, U, E_avail, X, N, tool subset, Q9 thresholds, Q11 variant | from F0b and owner | before seal, disclosed |

## 24. Change table (row id -> section -> change)
| Row | Sections | Change | Row | Sections | Change |
|---|---|---|---|---|---|
| B1 | 1, 12, 14, 16, 21, 22, 23, 23a | at-cap estimand d\*; pilot at main C/U/N; G1 4/40 per arm, G2, G3 numbers; d\* column in b98 P2 §5 | B2 | 9, 13, 13.1, 16, 20, 21 | eight quantities, B_ue (no "booked"), kappa, U = ceil(kappa C) + rho, invariant, block containment, X inside 400 |
| M1 | 2, 5, 9 | validation as harness step in both arms; no validation tool in GEN | M2 | 5, 8 | R independent of handler output; screen domain; 9c fallback dated before pilot |
| M3 | 7, 12, 16, 18 | model vs instrument classification; pilot no-go; sensitivity | M4 | 9, 11, 18 | key headroom per block; dedicated lane; latency threshold + unknown; per-arm counts |
| M5 | 12 | no-go ends design; no automatic second pilot | M6 | 23 | choice order and timestamped exposure log |
| M7 | 21 | one template, revision cap K, change log | M8 | 3, 5 | fresh workspace per cell; census fixture |
| M9 | 3.1, 4, 10, 18, 23a | decision table with numbers or yes/no | M10 | 14, 21, 23 | F0 item 1 = owner floor; coarse path withdrawn |
| M11 | 3, 3.1 | pool 178, one sealed order, core = first n_G, writer logs, CU | M12 | 4, 5, 9 | F16 table verbatim in both; no hidden-constraint helper |
| M13 | 14 | E_avail in the formula | m1 | 14 | integer truncated thresholds |
| m2 | 14 | COUNTER: blocks kept; up to 9 unused pairs disclosed | m3 | 9, 11, 12, 18, 23 | retry none; option (b) and retry pot deleted |
| m4 | 13 | eight quantities (b103 §2.1 supersedes "six") | m5, m6 | 3.1, 16 | L-brief item; symmetry wording |
| m7, m8 | 16 | no equivalence test; 0.15-0.20; grid row | m9 | 1 | title |
| m10 | 16 | McNemar in same sentence when min(f, g) <= 2 | m11 | 8 | thresholds as starting values, moves logged |
| m12 | 13, 20 | proven tokenizer bound | m13 | 11 | zero-cost no-send evidence |
| m14 | 12, 15, 22 | actor input logs, no Q field | m15 | 3 | salt commitment and reveal |
| m16 | 10, 11 | one stop list | m17 | 13 | price re-check per block |
| n1, n2 | b98 P2 §5, P4 §3 | T -> GEN; I label on Q11 reason 3 (no P1 text) | 82-X1 | 12, 16, 23a | saturation flag + G1-G3 |
| 82-M1 | 1, 2 | title; at most N validations, counts per arm | 82-M3 | 1, 2 | fact block in 23a; contrast label |
| 82-M4 | 11, 12 | latency class; pilot at main C | 82-M8 | 7, 16 | truncation counts; instrument rule |
| 82-m2 | 14 | as m2 (bound 9) | 82-m3 | 17 | method 10 on bound tables; driver-fault cells |
| 82-m4 | 11 | double-halt counts | 82-m6, 82-m7 | 3, 3.1 | salt; pool 178 |
| C-06, C-08 | 13, 13.1 | "spent" := kappa(S + H); X only for pricing error; kappa on every request | C-07 | 12 | pilot at main C; M5 path |
| C-11 | 9, 23a | previous-draft policy | C-13, C-14 | 14, 21 | floor; G1 numbers |
| OF | 14, 21, 23, 23a | owner floor 100/120, dated, no waiver | N4 | 9, 10, 23 | N = 4 consequences (b103 §2.3) |

Count (V, b103 §3.1): 48 scored rows (32 b101 + 10 b82 + 6 b89) plus 2 unscored notes = 50 lines; 43 ACCEPT, 3 ACCEPT
WITH AMENDMENT (M2, M4, M5), 2 COUNTER (m2, 82-m2); OF and N4 are carried requirements, not rows.
## 25. Non-writer PASS packets (per row group; b103 §3.4 step 8)
The writer never reviews. Each reviewer records, per row, PASS or FAIL with the evidence path; prose alone closes nothing.

| Group (rows) | Reviewer | Checks | Pass condition |
|---|---|---|---|
| Money: B2, M4, M13, m3, m4, m12, m13, m17, C-06, C-08 | EL, ST, RT, PM | §13 definitions and invariant; block start rule; X; zero-send fixture set (§21 item 3); key-lane headroom fixture; provider-limit receipt; E_avail in the template | one definition each of eight quantities; no "booked" in S; ST proof of <= 400,000,000; every fixture passes incl. one-micro-short refusal and price rise; limit V or "absent" |
| Guards: B1, M5, M9, M10, m1, m2, m7, m8, 82-X1, 82-m2, C-07, C-13, C-14 | RT, ST, PM | G1-G3 and flag numbers; pilot = main C/U/N (EL config hash); d\* reproduced; floor record date vs F0b-4 price date; m1 boundary re-run; m2 bound 9 | no undefined guard word; ST d\* matches within MC error; harness configs hash-equal; owner record 14:58 EST precedes any price; F0b-4 G1 receipt <= 4/40 per arm |
| Endpoint: M2, M3, m10, m11, 82-M8, 82-m3 | Q9R, oracle-independence reviewer, ST | R provenance; screen domain; dated fallback; classifier rule hash; planted defect fixtures; McNemar golden with f or g = 0 | no handler output in R; fixtures classify correctly; golden matches; threshold moves logged |
| Arm fairness: M1, M7, M8, M12, m6, m9, m16, 82-M1, 82-M3, 82-M4, 82-m4, C-11 | EL, RT | census (no validation tool; prior-cell candidate unreadable; hidden-range helper rejected); byte-diff of fixed text; change log <= K; repair payload shape | each census fixture passes; F16 table in both; one stop list cited by §10 and b98 P5 §2; revisions logged and within K |
| Writer isolation: M11, m5, m14, m15, 82-m6, 82-m7 | CU | access and input logs vs frozen list; pool 150 + 8 + 20; seal before pilot; salt commitment in freeze record; no Q in actor inputs | logs match; arithmetic 178; commitment hash present; cross-ref L-brief resolves |
| Timing: M6 | RT, PM | choice log | every principle row dated before F0b-4 pricing with RC1 exposure noted |
| Notes: n1, n2 | ST, RT | grep in b98 P2/P4 | no "T" arm label; I label present |
