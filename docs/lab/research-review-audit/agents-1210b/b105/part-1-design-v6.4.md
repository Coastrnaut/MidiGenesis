# b105 part 1: design draft v6.4 of the 400 USD study (GEN vs P+, F16), not sealed
Doc-only research draft, 2026-12-10 (EST), CR-17. **Draft, not a protocol**: registers, seals, allocates, spends and
edits nothing. **v6.4 = v6.3 plus the two b126 ST notes, marked [v6.4: id]**: **GM** g_max uses the largest unchecked
block exposure max(20U, 16U_dev, 16U_pilot) (§11, §13); **ZM** owner options (a)-(c) state their zero margin at the
1,500,000 edge and a 1,550,000-edge variant with its cost; (c) amends the §13.1 E_avail formula (§13.1, §14, §23).
Upper bounds on U are truncated or given in micro-USD. Log: `b105/part-1-v6.4-changes.md`. v6.3 = v6.2 (with the v6.2a b120 fixes) plus closures marked **[v6.3: id]**: **DF** dev-round funding
(pot D §13.2, n_G §14, order §14.1); **CT** the b120 citation actions (§1, §12, §16-18); **ON** onset rule defined (§4);
**SR** study-lane spend refusal = stop (§11). Log: `b105/part-1-v6.3-changes.md`. Outcome-blind: no run outcome,
cells.jsonl, RC1 result or MidiGenesis-out content read. A row closes only on its non-writer PASS (§25). Labels V, R, I,
U, OWED as v6.1. Markers: [v6: id]; [v6.1: RT-n] b110; [v6.2: N-n] b114; [v6.2: ST-n] b113 (ST-1 D1/D2; ST-2..4).
## 1. Question
- Owner's question, verbatim (V, b87:91-93): "On fresh original full-song briefs, does access to a fixed set of typed
  musical tools increase the probability of delivering independently qualified MIDI under equal maximum resources
  versus the same plan-only workflow?"
- **[v6: B1]** Estimand: **delta_Q = P(Q_GEN = 1) - P(Q_P+ = 1)** over the sealed brief population, paired by brief, where
  Q_a is the qualified-completion indicator (Q1..Q11 as frozen, §6) of the song produced by arm a's **complete assigned
  workflow**: its C, U, N, tool set, harness validation, repair policy, deadline and the §11 stop list. Every terminal
  stop, the ceiling included, scores Q = 0. This is the **at-cap quantity d\***, not the unstopped effect d; the paper
  says so. **[v6.1: RT-7, RT-8; v6.2: N4, ST-1, ST-2]** With t_a = arm a's realized terminal non-answer share (ceiling
  plus deadline stops, §11) on the analysed pairs' cells (§16), |d\* - d| <= max(t_GEN, t_P+) when stopped runs share
  the unstopped prefix (**the study's own lemma**, ST b113 **[v6.3: CT]**), provided no remaining-time or remaining-
  allowance value enters any request or harness rule before the stop (**D1**) and every deadline-caused halt, a request
  in flight at the deadline included, is booked as a deadline stop (**D2**); D3 (latency unchanged by the stop) is met
  by §11. **The bound is on the realized shares**, not population probabilities. G3 (§16) withholds categorical claims
  unless it is <= 0.10, below the 0.15 lower edge of the decision-useful difference. Two-sided.
- It is the effect of assigned access to typed in-app generation assistance over a strong plan-only comparator; not an
  MCP transport effect, not one tool's value, not musical quality. A null speaks only to this comparator and route.
- **[v6: m9, 82-M1, 82-M3]** Title: "Typed in-app musical generation assistance (fixed GEN set plus draft-safe reading)
  vs a strong plan-only comparator, under N = 3 requests per window attempt, on complete 32-bar four-role songs"; no
  "full songs"; no "MCP" unless MG-1135 passes; contrast label adds "GEN has additional song information on request".
## 2. P+ vs GEN
| Arm | Gets inside one window attempt |
|---|---|
| **P+** | No tools. After every draft answer the harness runs the ordinary validation (acceptance check, metric part off) and returns the full issue text (code, path, message, at most 20 lines, deterministic order) as a plain user turn; an accepted draft is final. At most N = 3 requests per attempt. |
| **GEN** **[v6: M1]** | P+ plus the per-role GEN set of §5 through the tool loop and draft-safe reading. The same harness validation runs after every draft answer, identical in text, order and acceptance semantics; it is **never a tool and never runs on partial drafts**; `window_check_draft` is not in GEN's set. Tool calls consume the same N requests. |

- **[v6: 82-M1]** At most N validations per attempt in both arms; counts per arm. Same fixed fact block in both (§23a);
  GEN reading disclosed. Not RDR. If GEN fails F0, keep the money. No native fill or repair, critique 0, no window subset.
## 3. Unit
- Unit = one fresh brief with one seed, run once per arm; Q per arm; pair by brief. Windows are never units.
- **[v6: M11]** One random sealed order of the evaluation pool; **core = the first n_G briefs**; extension blocks follow
  in that order; only the pilot stream is disjoint; replacements only before sealing. **[v6: m15, 82-m6]** Salt
  commitment (hash) in the freeze record, salt revealed after the end record. Arm order rotates by a sealed rule; one
  worker. **[v6: M8]** Fresh isolated workspace per cell (scoped cache, hashed clean listing, prior candidates
  unreadable, stale or cross-arm receipts refused, path and hash logged).
### 3.1 Brief writer (owner, PM session ~13:3x EST 2026-12-10: "Yes, add it"; design only)
- One separate, isolated agent session writes the briefs from the frozen grammar (F0a-2); nobody else edits a brief.
  **[v6: M11]** Inputs: grammar, F16 table, originality rules, neutral instructions only; never tuning prompts, results,
  arm outputs, sealed sets, RC1 prompt lists or endpoint details. Transcript, access log and input hashes kept in a
  restricted store; a safe receipt is published; CU attests.
- **[v6: M11, 82-m7]** Pool = 150 evaluation + 8 pilot (disjoint stream) + 20 pre-seal rejection reserve = **178**, fixed
  before writing. The dev briefs of §21 item 2 come from a separate dev stream, never from these 178.
- Checks before sealing: copying check (no lyrics, titles or quoted melodies), artist-imitation check, grammar
  validation; a failed brief is replaced from the reserve before sealing, logged.
- **[v6.1: RT-23]** If the reserve runs out, the pilot stream is filled first (8 needed), then the evaluation pool is
  sealed short; the sealed evaluation count replaces 150 as the cap in §14 and §15, and the shortfall is disclosed. No
  brief is written after the reserve is used up.
- Sealing: each brief hashed; whole pool sealed in salted order before any pilot, and after the H2 hash (§23a).
- **[v6: m5, m6]** Limitation **L-brief** (§16 Limitations): Claude-written briefs may affect the arms differently;
  direction unknown. Isolation and one grammar limit contamination; they do not guarantee symmetry.
- **[v6: M9, M11; v6.2: N1]** The **H1** hash (§23a) precedes the writer's first input hash.
## 4. F16 form
- 4 roles, 4/4, 32 bars in 2-3 sections of 8 or 16 bars, 16 eight-bar windows written by the model.
- Initial state from the brief's structured fields alone; zero notes; no native chords, motifs or notes; brief-derived
  metadata declared as metadata and equal in both arms.
- **[v6: M12]** The frozen hard-requirement table (role -> track, channel, pitch range; section boundaries; required
  roles per section) appears **verbatim in the fixed system text of both arms** (§9 row 2).
- **[v6: M9; v6.1: RT-11; v6.3: ON]** 8-bar onset rule: yes/no **OWED** by the owner (§23a H1; research: yes).
  Definition (b98 part 1 v5 §4, made exact, I): each aligned **onset span** j = 1..4 (bars 1-8, 9-16, 17-24, 25-32)
  has >= 1 note-on (velocity > 0, any role or channel) at a tick t, 32 x PPQ x (j - 1) <= t < 32 x PPQ x j (4/4); notes
  held from an earlier span do not count. If yes: one sentence in both arms' F16 text, checked by NE5'; if no: descriptive.
- SysEx excluded; format 1; drums channel 10. One fresh original brief per pair; no copied songs, no artist imitation.
## 5. Tools
- GEN = curated per-role generation-assistance set (role-native harmony, melody, rhythm helpers that propose notes for
  the current window) plus draft-safe reading (glossary); no `metrics_catalog`, no `evaluate_*`, no validation tool
  **[v6: M1]**, no helper that ranks or filters by guard metrics (transitive handlers included).
- Caps per serialized request: <= 16 tools per role, 20 strict tools, 24 optional and 16 union-typed parameters.
- Read or propose only; no file, shell, network or project mutation; bound to the draft snapshot; deterministic on
  replay; stateless across cells **[v6: M8]**. GEN tools run locally; no provider-side priced tool is offered (any
  provider tool fee would enter B_ue, §13). **[v6: M12]** Helpers suggest; none enforces a constraint absent from the
  F16 table; no primary-oracle access. The F0a-1 census rejects planted over-cap schema, hidden-state, hidden-range,
  write-capable helpers and a readable prior-cell candidate **[v6: M8]**; no silent tool substitution after freeze.
- **[v6: M2]** Arm-neutral Q9 tool screen (§8) over the full finite enumerated parameter space where finite, otherwise a
  declared bounded domain plus independent collision controls; no exhaustiveness claim for continuous or unbounded seeds.
## 6. One endpoint
- Q = 1 iff Q1..Q11 all hold, every cell (A); **[v6.2: N1]** B (Q1..Q10, Q11 descriptive, every cell) iff the F0 exit
  receipt for Q11's wire schema is not PASS; rule in H1, outcome in H2; never a per-song mix.
- Q1-Q8 as v5 (edge rules: b98 part 4 §4); Q9 §8; Q10 §7; Q11 route-appropriate model-answer integrity (glossary).
- A started song with missing output, receipt or log scores Q = 0; an unstarted cell is administrative missing (§17).
## 7. Lineage (Q10)
Five origins (`model_direct`, `model_selected_tool`, `deterministic_expansion`, `native_autonomous`, `silent_fallback`)
plus checker status **unattributed**; only the first three qualify. Product sidecar keyed by stable note id; NE5'
rebuilds the final SMF multiset independently.
- **[v6: M3, 82-M8]** Each Q10/Q11 failure is **model-caused** or **instrument-caused** by a frozen rule (instrument =
  NE5' rebuilds from raw logs but the sidecar or a wire field disagrees or is missing); per-arm counts; any pilot
  instrument failure = no-go (§12); primary keeps Q = 0; instrument-excluded estimate is a sensitivity (§18).
## 8. Leakage (Q9)
"No scoped reference overlap or injection under the registered rule": 9a empty initial state, 9b no injected reference,
9c overlap alarm against a frozen reference list, 9d arm-neutral tool screen (§5). Never "original" or copyright clearance.
- **[v6: M2]** R holds only synthetic references built independently of GEN handler outputs (provenance in the
  calibration report). If 9c fairness cannot be shown before freeze, 9c is descriptive in both arms, 9a/9b hard, dated
  before the pilot. Replay-confirmed GEN-tool coincidences reported separately, never reclassified. **[v6: m11]** 9c
  thresholds are starting values; the log names which may move and which way; frozen in H2 on synthetic calibration.
## 9. Matched resources (19 rows)
| # | Resource | v6.2 rule |
|---|---|---|
| 1 | Model, id, effort, sampling, thinking | identical (legacy owner choice 6, §23) |
| 2 | System text, facts, rules, schema | fixed portions byte-identical except the tool list and one quoted GEN sentence; **[v6: M12]** the F16 table verbatim in both |
| 3 | Song facts at window start | fixed fact block from §23a; fixed portions byte-equal, state-dependent portions same code, sha256 logged; **[v6.2: ST-1]** no elapsed or remaining time and no remaining C or token allowance in any fact block, issue text or harness rule (D1) |
| 4 | Initial state | identical, brief-only, note-empty |
| 5 | Validation diagnostics | identical full issue text; no tool-only oracle or hidden budget in issue or provider text |
| 6 | Checks inside an attempt | **[v6: M1]** harness validation after every draft in both arms; accept-on-check identical |
| 7 | Repairs | 2 answer-defect repairs in both; **[v6: C-11]** previous-draft policy per §23a, identical repair payload shape |
| 8 | Max output tokens per request | 3000 in both |
| 9-10 | Cumulative output/input tokens per song | **[v6.2: N3]** formula F4 (§23a): output 16 x 3N x 3000 (432,000 at N = 3); input = sum of the proven per-request input bounds at maximum size; backstops, never bind before C (§11) |
| 11 | Requests | N per attempt incl. terminal; **[v6.1: RT-19]** <= 3N per window; **[v6: N4]** 144 per song at N = 3, 192 at N = 4 (= 16 x 3N, a backstop, §10) |
| 12 | Wall clock per song | **[v6: M4; v6.2: N3]** one deadline by formula F1 (§23a); tool and harness time count |
| 13 | USD per song | **[v6: B2]** C (allowance, B_ue units incl. fees) enforced; reservation and n_G from U (§13-14) |
| 14, 15, 19 | Critique; native fill; workers | 0; none; 1 |
| 16 | Final pipeline and oracle | same code path and commit; oracle independent (NE5') |
| 17 | Stops, retries, uncertain | **[v6: m3, m16]** §11 list; retry none; no resend of uncertain |
| 18 | Order and cache | balanced rotation; cost with and without cache credit |
## 10. Request and repair
- N = 3 requests per attempt, terminal request included; initial attempt plus at most 2 repairs per window; no dummy
  calls. A repair follows an **answer defect** only: unparsable, ingest-rejected, truncated, malformed terminal answer,
  invalid final, or **[v6.1: RT-6]** the attempt's N requests used without an accepted draft.
- **[v6.1: RT-17]** A validation rejection returns its issue text inside the same attempt as the next request's user
  turn; it is neither a repair nor a defect. Only N used without an accepted draft (or a listed defect on the terminal
  request) makes the attempt an answer defect.
- **[v6.1: RT-6]** N used inside an attempt = answer defect (repairable; assigned-policy failure when repairs are
  exhausted), never a ceiling stop. The per-song cap 16 x 3N equals the sum of window maxima, so it cannot bind before
  the windows end: it is a fail-closed backstop whose trip is a **driver fault** (Q = 0 if initiated; §17 count), as
  are the F4 token caps **[v6.2: N3]**. Fixtures: one attempt exhausting N; planted counter faults tripping the request
  backstop and F4. **[v6.2: N7]** GEN's tool calls compete with drafts for N; N-exhausted attempts per arm (§16, L-N).
- **[v6: M9; v6.1: RT-11]** Valid model content refusal: rule **OWED** (§23a H1; recommend assigned-policy failure, no
  repair). **[v6: m16]** Any §11 terminal stop halts the song (remaining windows `not_attempted`); one stop list only.
- MG-1101 terminal request with tool history: BLOCKED until provider-contract proof for the pinned API/SDK and an
  offline serialized-payload test; a terminal answer that calls a tool is an invalid final. No N+1.
- **[v6: N4; v6.1: RT-1, RT-19; v6.2: N1]** N = 3 is an H1 literal; N = 4 only by the owner before H1, both arms: 192
  requests per song, rho 192, W recomputed (grows by more than 4/3), F4 output 576,000, fixtures cover 192 with no stale
  "144", G1 paths at N = 4, C grid, U and n_G recomputed, MG-1101 covers request N. After H1 a change is a new design.
## 11. Operational stops
**[v6: m16; v6.1: RT-4, RT-6, RT-8]** One terminal-stop list, the same in both arms. Song-level stops end one cell;
block-level halts end the running block.

| Stop | Level | Class | Counts as |
|---|---|---|---|
| Ceiling: C (row 13) **[v6.2: N3]** | song | terminal non-answer | Q = 0; per arm (G1-G3) |
| Deadline F1 (row 12), incl. a request in flight when it passes, never booked "timeout after send" **[v6.2: ST-1 D2]** | song | terminal non-answer | Q = 0; per arm (G1-G3) |
| Answer defects exhaust repairs | song | assigned-policy failure | Q = 0 |
| Request backstop or F4 token-cap trip (§10) | song | driver fault | Q = 0 if initiated; §17 count |
| Transport, 5xx, per-request latency over F2 after send | song | provider-side | Q = 0 if initiated; sensitivity (§18); G3 gap; no resend |
| Uncertain dispatch | song | held | reservation held until reconciled; never resent; Q = 0 |
| Provider spend or key refusal, provider outage | block | provider-side | in-flight cell Q = 0 (sensitivity); unstarted cells admin. missing; never rerun **[v6.3: SR]** |
| Study cancel, external lane block, m17 price stop, pricing-error stop, billed check open past T_b **[v6.2: N5, ST-3]** | block | administrative halt | in-flight cell Q = 0; unstarted cells admin. missing |

- **[v6.1: RT-4]** A key or spend refusal is provider-side whether it falls before or inside a block. A cell whose first
  request is refused with definitive zero-cost no-send evidence (m13) is not initiated (administrative missing); any
  other refused cell is initiated. A halted block is reported **truncated**, never resumed and never refilled; its
  unstarted pairs stay administrative missing (§17). Later blocks start only under the §13 start rule.
- **[v6.3: SR]** In the study lane (pilot, dev, core, extension) a spend or key refusal is always this stop: block truncated, cell **never rerun on any
  key**; the per-lane rule's same-cell rerun (owner 7A, 12-10 14:58 EST) is for exploratory lanes only (b121 item 9).
- **[v6: m3, C-10]** Retry: **none**, pilot and main (a later zero-cost retry needs a new prospective rule); lane rules
  never authorise a rerun of a study cell. **[v6: m13]** "Definitive zero-cost no-send" = documented error class +
  absent or zero usage + transport receipt + authorised reconciliation; an HTTP code alone is not enough; else held.
- **[v6: M4, 82-M4, 82-m4; v6.1: RT-16]** Before each block the verified key headroom on the study's lane is
  **>= mU + kappa x H_unresolved** (m = 20, pilot 16, dev round 16 at U_dev **[v6.4: GM]**; H_unresolved = all held, unreconciled requests of every pot on the
  lane); one worker; a dedicated key lane with no other spend (owner 7A per-lane keys, §93). Provider error is not
  claimed impossible. **[v6.2: N3]** Per-request latency threshold = F2 (fixed; never from remaining time, D1) plus an
  "unknown" class (no post hoc median rule). Per arm: latency, transport, cancel, key-stop and double-halt counts.
## 12. Pilot
- **[v6: B1, C-07]** One 16-cell block (8 pairs) from the disjoint pilot stream at **the main study's C, U, N, tool set,
  deadline, repair and stop policies**; C is fixed at F0 exit by the §14.1 rule before the pilot, never from pilot data.
  Retry none. 16U is reserved from the 40 USD pilot pot before the first dispatch; **16U <= 40,000,000 iff U <=
  2,500,000** (V, b103 §1.6). **[v6.2: ST-4; v6.3: DF]** At the floor (U <= (360,000,000 - X - D)/200: 1,293,103 at
  X = 60,000,000, r = 2) the reserve is <= 20,689,648; the rest stays unspent, never moved to E_avail or D, never pooled.
- **[v6: m3]** v5's option (b) (C_p = 2.00 with four retry attempts) is deleted.
- Every initiated attempt counts (settled plus held); per-assigned-cell means divide by 8 per arm.
- **[v6: B1, 82-X1; v6.1: RT-8, RT-9]** G2 no-go, each on all 16 initiated cells (no exclusion, no retry): (a) **3 or
  more of 8** songs in **either** arm end in a terminal non-answer stop (ceiling or deadline); (b) **[v6: M3]** any
  instrument failure; (c) pooled qualified count outside **2..14 of 16** (stopped and instrument cells count Q = 0).
  OC of (a), per-song stop rate p, both arms at p [v6.2: ST-4] (V, b113 §1-2), P(no-go by (a)) v6 2+ / v6.1 3+ /
  P(G1 and G2(a) both GO): p 0.05: 0.111 / 0.012 / 0.896; p 0.10: 0.339 / 0.075 / 0.366; p 0.15: 0.568 / 0.199 /
  0.056; p 0.25: 0.865 / 0.540 / 0.000 (joint assumes G1's synthetic rate equals the pilot rate). G1 does most of the
  screening: at p = 0.10 it alone ends the design about 60% of the time (P(G1 pass) 0.396). Why 3+: at p = 0.10 the 2+
  rule ended the design 34% of the time; 3+ cuts that to 7.5% and still ends 54% of pilots in no-go at p = 0.25 [v6.2a: b120; v6.3: CT] (both arms; one arm at
  0.25, the other 0.05: 0.325). Band (c): P(in band) about 0.47-0.50 at mean rate 0.10 or 0.90 (splits included),
  >= 0.994 at 0.50 (V, b103 §1.3, b113 §3); the §16 saturation flag is the second guard.
- **[v6.2: N9]** G2(a) tolerates 2 of 8 (25%) per arm while G3 fires above 0.10, so such a pilot funds a study whose
  categorical claims G3 will likely withhold. The GO packet prints each arm's pilot terminal-stop share (custodian, not
  Q); no GO rule changes. **[v6: m14]** Operator sees pooled cost and status only; per-arm facts go to the custodian; no
  Q field in any operator input (logged). **[v6: M5]** A no-go ends this design; a redesign is new and prospective (own
  F0, review, owner decision listing pilot facts seen, new disjoint pilot, never pooled). A second pilot only on owner
  authorisation within the remaining total, E_avail reduced and n_G recomputed.
## 13. Money quantities, containment and reservation
**[v6: B2, m4, C-06, C-08]** Eight quantities, each defined once, all in integer micro-USD:

| Quantity | Definition |
|---|---|
| billed | the provider's charge; reconciliation only |
| booked | the key ring's charge at cache rates (0 for unbilled classes); bookkeeping only, never a cap input |
| B_ue(r) | **[v6.1: RT-1]** uncached-equivalent charge of request r from its reported usage: every input, cache-read and cache-write token at the uncached input rate, output at the output rate, **plus F_r = every per-request, tool or other non-token fee of r at its dated price**, rounded up; classes the key ring books at 0 included in full. Neither billed nor booked. |
| C | per-song allowance in B_ue units (fees included), equal in both arms; stop when B_ue committed + w_ue(next) > C |
| w_ue(r) | pre-dispatch upper bound of B_ue(r): proven input bound, output at max_tokens, plus the maximum fee r can incur, rounded up |
| kappa | **[v6.1: RT-2]** max(1, max over every priced class c the route can trigger of price_c / the rate B_ue applies to c), from the dated published price (§13.1) |
| U | funded per-cell bound = ceil(kappa x C) + rho, rho = one micro-USD per admissible request (144 at N = 3, 192 at N = 4) for rounding; **[v6.1: RT-1]** fees are inside C, so rho has no fee term |
| W | structural maximum (sum of w_ue over every admissible request at maximum size); disclosure only, never reserved |

- **[v6: B2]** Settled = definitive terminal state with reported usage; until then a request sits in H at w_ue. **S_p**
  = sum of B_ue (fees included) over settled requests of pot p (not billed); **H_p** = sum of w_ue over dispatched,
  unsettled requests; **R_p** = unspent reserved capacity of started, not ended blocks, disjoint from S and H, >= 0.
- **[v6: B2]** Invariant at every atomic transition (reserve, dispatch, settle, hold, release), per pot and globally:
  **kappa(S_p + H_p) + R_p <= Cap_p** and the sum over pots **<= 400,000,000 - X** for the operating pots (§13.1).
- **[v6.1: RT-1]** Fees enter S at settlement inside B_ue, so kappa(S + H) + R tracks the whole bill; releasing R_block
  frees only the unspent remainder (paid fees stay in S). Reconciliation checks **billed(r) <= kappa x B_ue(r)** per
  settled request, so a correctly billed fee passes and only a real table error fails. No fee in the dated price list:
  F_r = 0 is recorded with that receipt and a fixture plants a fee to show it is caught.
- **[v6: B2, "block"; v6.1: RT-4]** **One containment level, the block.** Core and extension blocks reserve **20U**
  (10 pairs), the pilot block **16U**, a dev round **16U_dev** (§13.2) **[v6.3: DF]**. A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum + mU
  stays within the operating cap and the §11 headroom holds. Pairs and cells reserve nothing: dispatch moves kappa x w_ue
  from R_block to H; settlement moves w_ue out of H, B_ue into S, kappa(w_ue - B_ue) back to R_block. The cell stop keeps
  each cell within U, so a started block is **always fundable to completion**; whether it completes depends on §11
  block-level halts (a halted block is truncated, §11, §17). Block end releases R_block; unresolved H stays encumbered.
- **[v6: B2]** "spent" in any start rule := kappa(S + H); capacity released only on definitive termination; no
  negative entry; uncertainty never freed. **[v6: m12]** w_ue uses a proven bound on the exact serialized input with
  the pinned tokenizer (not chars/2). **[v6: m17]** Price and caps re-checked before each block (and each request where
  price can change mid-block); a change invalidating U or kappa is a block-level halt (§11).
- **[v6.1: RT-3; v6.2: N5, ST-3]** Reconciliation cadence and exposure. (i) Per settled request: every reported usage
  field must map to a priced class in the dated table (an unknown field, tier or fee = pricing-table error, stop before
  the next dispatch). (ii) Billed check: provider-reported charges are compared with kappa x B_ue after the first pair
  of every block and at every block end. **No dispatch happens while any billed check is open; a block does not start
  until the previous block's end check has closed PASS; a check still open after T_b (F3) is a block-level
  administrative halt (§11).** So at most one block's spend is unchecked: with true/table ratio g on a known class the
  undetected excess is <= (g - 1) x (that class's table-priced spend in the block) <= (g - 1) x 20U (pilot 16U, dev round 16U_dev), and X
  absorbs any g <= **g_max = 1 + X / max(20U, 16U_dev, 16U_pilot)** **[v6.4: GM]**, stated in the registration with
  each term (U_pilot = U, §12, so 16U_pilot never dominates; 16U_dev dominates iff U < 0.8 U_dev, which §14.1 step (1)
  can produce). Values at X 60,000,000 (truncated): g_max 3.00 at U = U_dev = 1,500,000 (r 0); 3.32 at U = U_dev =
  1,293,103 (r 2, default) [v6.3: DF]; at the default edge, if §14.1 picks U_k <= 1,034,482 (20U_k < 16U_dev =
  20,689,648), g_max = 1 + 60/20.689648 = **3.90** (v6.3's 1 + X/(20U) would have stated 4.00 at U 1,000,000).
  ST's proof: liability <= 400,000,000 if every table error has g <= g_max and is caught at the next billed check; only a
  verified provider-side limit (§13.1) is unconditional, and its status is stated.
### 13.1 Contingency inside the 400 and the provider limit
- **[v6: B2, C-06; v6.1: RT-14; v6.2: N12; v6.3: DF]** Pots: pilot 40,000,000; contingency **X**; dev **D** (§13.2);
  evaluation **E_avail = 400,000,000 - 40,000,000 - X - D**. **[v6.4: ZM]** If the owner picks §14 option (c), the
  pilot pot becomes 16U (U at the chosen C, logged with D after the F0b-4 receipt) and the formula is amended to
  **E_avail = 400,000,000 - 16U - X - D** (n_G >= 100 iff U_dev <= (400,000,000 - X)/(200 + 2s + 2sr) at U = U_dev;
  s 8, r 1: /232); §12's 40,000,000 pilot pot and its reserve line read 16U; options (a), (b), (d) keep the formula above. X is **OWED**, fixed and dated **before the F0b-4 price receipt and H1** (v5 default
  60,000,000) with an exposure field: price facts known at X time (yes/no; which: list, cache or tier rates, RC1 cost
  facts), since public prices precede the receipt. X is never reserved for ordinary work, pair or block completion, or
  borrowed; it is drawn only for a proven pricing-table error (stop all sends, reconcile, disclose). v5 items 2-3 deleted.
- **[v6: B2; v6.1: RT-2]** Before registration every priced class has a dated published price and a kappa ratio: input,
  output, cache read, each cache-write duration, long-context or other size tiers, service/priority/batch tiers,
  regional or residency multipliers, per-request or tool fees (ratio 1, inside B_ue), rounding. A class is **excluded**
  from kappa only with a proof it cannot be triggered: a size tier above the proven serialized-input bound plus 3000
  output tokens; a tier or feature whose request field is absent in the pinned serialized-payload fixture. An excluded
  class that appears anyway fails check (i) above (exposure bounded as in RT-3). F0 fixtures plant a cache-write
  premium, a size-tier premium and a fee and show the invariant and reconciliation hold. **Unbounded price = no-go.**
- **[v6: B2]** Provider-side key limit = defence in depth only, after scope, latency and refusal-vs-429 are verified by
  a dated receipt (U); never replaces the local journal. Neither a verified limit nor the local bound shown: no-go.
### 13.2 Dev pot D **[v6.3: DF]**
- The §21 item 2 dev rounds are paid calls: s = 8 briefs x 2 arms = 16 cells a round, up to K rounds (OWED; research 3):
  worst case 48U (72,000,000 at U 1,500,000). They are paid **inside the 400** from their own pot **D**, never from the
  pilot pot, X or E_avail, and D is booked **before n_G is computed**. **F8**: D = 2 s r U_dev; r = guaranteed rounds
  (research **r = 2**, r <= K); U_dev = U at **C_dev**, the largest grid C_k with U_k <= (360,000,000 - X)/(200 + 2sr).
  D is logged after the F0b-4 price receipt, before the first dev dispatch and G1 receipt; no outcome enters it.
- A **dev round** is a block (16 cells, m = 16, reserve 16U_dev) under §13 and §11; it starts iff D's free capacity >=
  16U_dev: rounds 1..r always fundable, r+1..K only on realized headroom. An unfunded or halted round (never rerun, SR)
  ends the dev phase: F0b-2/3 FAIL unless both arms passed. Unspent D never moves; dev data enter no analysis.
## 14. n_G rule
- **[v6: M13; v6.3: DF]** **n_G = min(P, 10 floor(E_avail / (20 U)))**, P = 150 or the sealed short count (§3.1),
  E_avail = 360,000,000 - X - D (micro-USD; no hardcoded 300); financial capacity only (reservable blocks, not completed
  pairs). n_G >= 100 iff E_avail >= 200U; under F8 (s = 8) iff **U_dev <= (360,000,000 - X)/(200 + 16r)**.
- **[v6: m1; v6.3: DF]** n_G at U = U_dev, X = 60,000,000 (truncated; V, `python -I`; r = 0 is v6.2, b102 §1.3, b113 §7):

| U (USD) | r = 0 (D = 0) | r = 1 (D = 16U) | **r = 2 (D = 32U)** | r = 3 (D = 48U) |
|---|---|---|---|---|
| 1.00 / 1.10 / 1.25 | 150 / 130 / 120 | 140 / 120 / 110 | 130 / 120 / **100** (D 40, E_avail 260 USD) | 120 / 110 / 90 |
| 1.50 | 100 | 90 | **80** (D 48, E_avail 252 USD) | 70 |
| floor edge U_dev (micro-USD) | 1,500,000 | 1,388,888 | **1,293,103** | 1,209,677 |
- **Floor check**: r = 2 has a feasible C at U 1.25 (100; 120 unreachable), **not at 1.50** (80); no r >= 1 at s = 8,
  X 60,000,000 funds 1.50, so §14.1 picks a smaller C (more G1 stop risk). To keep 1.50 something gives (**owner, with
  X, before the F0b-4 receipt and H1; b121 item 1**; n_G at 1.50 / 1.25, g_max): (a) X 36,000,000, r 1: 100 / 120, 2.2;
  (b) s 4 (pass >= 1 of 4 per arm), r 1, X 48,000,000: 100 / 120, 2.6; (c) pilot pot = 16U, r 1, X 52,000,000: 100 /
  120, 2.73; (d) **research default**: lower edge (r 2, X 60,000,000, 3.32). (a), (c) thin X; (b) weakens the dev check.
- **[v6.4: ZM]** **Zero margin**: (a)-(c) each put the floor edge at exactly **1,500,000** micro-USD (U 1,500,001 gives
  n_G 90), so any m17 price rise at U 1.50 halts (§14.1 N10 (i)), and (c) needs the §13.1 amended formula. **Margin
  variants** (edge 1,550,000, i.e. U may rise 50,000 micro-USD, 3.33%, above 1.50 and keep n_G 100; 1,550,001 gives 90;
  n_G at 1.50 / 1.25 stays 100 / 120): (a') X **25,200,000**, r 1, g_max 1.84 at U 1.50 (costs 10,800,000 of X, g_max
  -0.36); (b') s 4, r 1, X **37,600,000**, g_max 2.25 (costs 10,400,000 of X, -0.35); (c') pilot pot 16U, r 1, X
  **40,400,000**, g_max 2.34 (costs 11,600,000 of X, -0.39). Edge formula: X <= base - k x 1,550,000 with (base, k) =
  (360,000,000, 216) for (a'), (360,000,000, 208) for (b'), (400,000,000, 232) for (c'). g_max truncated to 2 decimals
  (V, `python -I` scratch, exact integers and Fraction). The owner names the variant with the option; (d) is unchanged.
- **[v6: OF, M10, C-13]** **Owner floor (rulings §93): n_G >= 100, 120 preferred, 2026-12-10 14:58 EST, before any
  pricing. No post-price waiver**: n_G < 100 is no-go (retain the money or a new prospective design); 60-90 withdrawn.
- **[v6.1: RT-15]** The floor is a **funding condition at registration**, not a guarantee of analysed pairs. If a later
  stop (m17, pricing error, §11 halt) truncates the core, it is analysed as registered: planned n_G, realized initiated
  pairs and the §17 bounds are reported; no top-up from X, no replacement briefs.
- **[v6: m2, 82-m2]** Blocks of 10 kept (sealed order, balanced orientation, containment). Unused fundable capacity
  (<= **9** pairs, < 20U; V, b103 §3.3; b113 §10) and pool-limited capacity above P are disclosed, not rounded up;
  a non-block core needs a new prospective rule.
### 14.1 Choosing C **[v6.1: RT-10]** (rule fixed now, outcome-blind; formula F5 in H1)
- Grid C_k = k x 50,000 micro-USD up to the first C_k >= W; U_k from the dated price. **[v6.3: DF]** (0) C_dev, D (F8,
  §13.2) and n_G(k) = min(P, 10 floor(E_avail / (20 U_k))); dev rounds at C_dev must pass (§21 item 2); G1 then runs on
  the final binary. (1) The **largest** C_k <= C_dev with n_G(k) >= 120: G1 (§21 item 1) passes in both arms -> C = C_k.
  (2) Else C_dev, same test. (3) Else no-go. At most two G1 receipts, each logged (C_k, U_k, n_G(k), stops).
- Why largest, not b110's smallest passing C: the largest fundable C minimises terminal stops and the d\* bias (§1) and
  is set by price and floor alone. Inputs: price, W, floor, G1 stop counts, B_ue per path; no Q value, dev outcome or
  pilot fact; inputs logged (m14). **[v6.2: N3; v6.3: DF]** F1-F4 (deadline, latency threshold, T_b, token caps) are
  logged before the first dev dispatch and G1 receipt, never changed after a dev, G1 or pilot result (else new design).
- **[v6.2: N10]** Stated side effects: (i) n_G(k) sits at the band edge, so a small m17 price rise halts the study and
  a truncation falls under the floor more easily (analysis matter, RT-15); (ii) "minimises stops" assumes stops are
  monotone in C (prefix equivalence). No slack block is reserved (H1).
- **[v6: B1, C-14]** F0 does not pass by setting C artificially low: G1 (§21) bounds terminal stops at the chosen C.
## 15. Extension
- Option A (recommended): core n_G is the sole primary. A script that sees no Q value (inputs logged, **[v6: m14]**)
  then starts blocks of 10 pairs in sealed order while §13 admits 20U, up to P pairs: supplementary and pooled
  descriptive, never promoted. B only with independent coverage verification; C: no extension. Never-started reserve
  briefs are not missing core cells. **[v6.1: RT-4]** A started block is fundable to completion; a halt truncates it.
## 16. Analysis
- Primary: paired difference with Newcombe (1998) method 10 95% interval on the core pairs with **both cells initiated** (the
  **analysed pairs**), estimand d\* (§1). **[v6.1: RT-5]** An **initiated pair** has at least one cell initiated; a
  half-initiated pair (stop between its two cells) has its uninitiated member administrative missing and enters the §17
  worst/best bound tables; counts of complete, half-initiated and unstarted core pairs are printed beside the primary.
- Report numbers first ("the difference was X (95% CI a to b)"), then the four cells. **[v6: m10; v6.3: CT]** When
  min(f, g) <= 2 (the study's own rule) the exact conditional McNemar (McNemar 1947; Fagerland et al. 2013: conservative) is in
  the same sentence, with the one-sided-discordance caveat: method 10 covered 0.926-0.942 (D 0.10-0.20; 0.881 at n 100,
  D = Delta = 0.02) in **the study's own simulation (b98 part 2 §3)**, not a Newcombe figure.
- **[v6: m7, m8]** Decision-useful difference 0.15-0.20; precision grid row at the funded n_G shown (b98 part 2 §2/§7);
  0.10 is a discussion threshold; **no equivalence test**; an interval containing 0 does not show ineffectiveness.
- **[v6: B1, 82-X1; v6.1: RT-7, RT-8; v6.2: N4, ST-1, ST-2]** t_a = (ceiling plus deadline stops) / (arm a cells of the
  analysed pairs); shares over all initiated cells printed alongside. G3 fires if (i) t_a exceeds **0.10** in either
  arm, or (ii) t_GEN and t_P+ differ by more than **5 percentage points**, or (iii) the provider-side stop shares (same
  denominator) differ by more than **5 percentage points**. If G3 fires, the primary is retained with per-arm counts,
  the workflow caveat is stated and no categorical claim is made. If not: "the realized |d\* - d| <= 0.10 < 0.15, under
  prefix equivalence and D1-D2 (the study's lemma, §1)". The realized bound max(t_GEN, t_P+) is always printed by the interval, with
  per-class counts and, as information only, each t_a's exact one-sided 95% Clopper-Pearson upper limit (realized 0.10
  at 100 pairs allows up to 0.164; 0.157 for 12 of 120) [v6.2a: b120]. G3 stays a point rule on realized shares.
- **[v6.1: RT-18]** **Saturation flag**: both arms' analysed qualified rates < 0.10, or both > 0.90, gives counts and
  interval only ("floor (ceiling) of the endpoint; no comparison possible"). A one-arm floor or ceiling is reported as
  such with the usual interval sentence. No outcome-dependent change of G1-G3 or the flag.
- **[v6: B1, 82-M8; v6.2: N7]** Per arm beside the primary: initiated pairs; ceiling, deadline, W-bound, provider/admin.
  missing, driver-fault, instrument (§7), truncated-block, **N-exhausted attempt, assigned-policy-failure song** counts.
- Key secondary: qualified songs per B_ue USD per arm **[v6: B2]**. Mechanism measures descriptive.
- **Limitations**: **L-brief** (§3.1); L-dstar (at-cap estimand); L-review (internal reviewers only); **[v6.2: N7]
  L-N** (tool calls compete with drafts for N: a GEN-heavy route to Q = 0 inside the assigned workflow); **[v6.2: N2]
  L-profile** (G1's profile comes from RC1 requests of other task shapes and max_tokens, not F16 windows; a screen).
## 17. Missingness
- Started and failed = Q 0. Unstarted core pairs, unstarted cells of a truncated block and uninitiated members of
  half-initiated pairs **[v6.1: RT-4, RT-5]** = administrative missing: worst/best bounds (Horowitz and Manski 2000
  **[v6.3: CT]**), intended/attempted/evaluable denominators, method 10 on each bound table **[v6: 82-m3]**; driver-fault
  and provider-stop cells per arm. No missing-at-random claim (Rubin 1976).
## 18. Sensitivities
Newcombe method 8; exact conditional McNemar (McNemar 1947; Fagerland et al. 2013) **[v6.3: CT]**; provider-side stops
(song and block level) as administrative missing with bounds **[v6: M4]** (beside the primary); instrument-excluded **[v6: M3]**; ceiling truncation at 0.75C/0.5C (exact only if
prefix-equivalence mocks pass); extension; missing-pair bounds; clustering **[v6: M9]** per §23a (OWED); no ITT rows.
## 19. Listening appendix
Optional, owner-only, after the primary; separately authorised; <= 60 min; randomized, key outside; no participant study.
## 20. Engineering prerequisites
- §9/§13: MG-1079 journal (per-song ceiling, reserve before request, single authority, replay-identical); B_ue counter
  with F_r **[v6.1: RT-1]**, kappa over every class **[v6.1: RT-2]**, block invariant, usage-field and billed checks
  with no dispatch while open **[v6.1: RT-3; v6.2: N5]**, per-request log (committed-before, w_ue, cap hash, ms);
  proven token bound MG-1127 **[v6: m12]**; F1-F4 from the H1 formulas **[v6.2: N3]**; pot D (§13.2), SR (§11) **[v6.3]**.
- Q9-Q11/§7: raw answer and tool-result logs; sidecar, NE5', PB-36, NE6'; classifier **[v6: M3]**. §2-§5/§10:
  brief-only state, critique 0, fresh workspace **[v6: M8]**, harness validation both arms **[v6: M1]**, symmetric
  repairs, backstop = driver fault **[v6.1: RT-6]**, no remaining-time or remaining-C value in any request (D1) and
  in-flight-at-deadline booking (D2) **[v6.2: ST-1]**, MG-1133 census, MG-1135 (MCP wording), MG-1101 (BLOCKED).
  Pilot GO: MG-1141, MG-1142, MG-1129 goldens, MG-1096 recorded pass. G1 profile extraction script (§21 item 1) by EL.
## 21. F0 acceptance
F0a (read-only design) and F0b (implementation and qualification). Exit receipts (glossary map), each PASS, FAIL or
BLOCKED/UNKNOWN with evidence. Research acceptance values:
1. **[v6: M10, OF, B1, C-14; v6.1: RT-8, RT-13]** (F0b-4) Priced bounds give U with **n_G >= 100** at the C chosen by
   §14.1, and **G1**: a synthetic ordinary path = one song through the arm's complete assigned workflow on the exact
   candidate binary, zero-send, mock provider, dev-stream briefs, usage and latency profiles per the rule below;
   "ordinary" excludes planted faults. **n_syn = 40 initiated paths per arm** (same arm-neutral specs in both);
   numerator = terminal non-answer stops (ceiling, including w-bound stops where the answer would have fitted, and
   deadline F1). **PASS iff stops <= 4 of 40 in GEN and <= 4 of 40 in P+**; else that C fails (§14.1). Part of B1
   closure (b103 §1.7 item 5). F1-F4 are fixed before the first G1 receipt (§14.1); G1 follows the dev pass **[v6.3: DF]**.
   **Profile rule [v6.1: RT-13; v6.2: N2]** (H1). Source: a hashed **manifest** of RC1 record files (path + sha256) with
   a cut-off T_cut already past at H1; every request of the study's model id in them, pooled, **no status, lane, arm,
   brief or outcome filter**; only `output_tokens` and `latency_ms` are read. The extraction script's hash is in H1
   before it runs; EL (who wrote no part of v6-v6.2) runs it and publishes only n and each field's p50/p90/p99 (M6
   exposure log). Output is capped at max_tokens = 3000; a path at a capped value is a truncated answer (answer defect,
   §10). Fallback (output 3000; latency p99 120,000 ms, I) **only if the manifest yields n = 0**. Per arm: output per
   request at source p50 (16 paths), p90 (16), p99 (8); latency at source p99 in every path; input at the proven bound.
   **[v6.2: N11]** In both arms every attempt not accepted by the shared mock schedule (fixed per path) uses all N
   requests (GEN by tool calls and drafts, P+ by drafts and issue turns). **RT PASS iff** run script hash = H1 hash;
   fields read = {output_tokens, latency_ms}; manifest hash and T_cut equal to the log; 0 status, Q, lane or arm fields
   read; extractor not a design author; paths 16/16/8 per arm (data F0b-4-owed; criterion fixed now).
2. **[v6: M7; v6.1: RT-12]** (F0b-2/3) Dev set: **8 dev-stream briefs**, ids and hashes fixed in H1 before the first
   dev iteration, disjoint from pilot and evaluation streams. **Pass rule**: in each arm Q = 1 through the independent
   oracle on **>= 2 of 8** dev briefs, every Q = 0 carries a §11 class, no instrument failure, and the oracle fails
   closed on every planted negative. One shared template for both arms; after it only **adapter bug fixes** (a defect
   reproduced on a planted or logged fixture), applied to both arms wherever code or text is shared; prompt-wording
   **tuning** banned in both. Each iteration runs the whole dev set in both arms; stop when both pass or after K (OWED,
   H1), same K for both. **[v6.2: N8]** K reached, or dev funding exhausted (§13.2 **[v6.3: DF]**), without both arms passing = F0b-2/3 FAIL = no-go for this design. Every
   change logs dev brief id, prompt/schema/handler hash, bug fixture, arm(s) touched and arm-only vs shared; per-arm fix
   counts are reported in the paper. No arm is tuned toward a favourable Q; a pass is a pipeline check, not a target.
3. **[v6: B2; v6.1: RT-1, RT-2, RT-3]** (F0b-3/4) B2 zero-send fixtures pass: premium on every request, planted size
   tier and fee, concurrent/restart, partial and uncertain dispatch, rounding at the boundary and one micro over, cap
   refusal, block start one micro short refused, planted price rise stops, unknown usage field stops; **[v6.2: N5,
   ST-3]** dispatch while a billed check is open refused, block start before the previous end check closes PASS refused,
   check open past T_b halts the block; **[v6.2: ST-1]** grep of every serialized request and harness rule for elapsed
   or remaining time or remaining C/token allowance = 0 (D1), planted in-flight-at-deadline request booked as deadline
   (D2); ST's written proof (numbered lemmas, §25) of the conditional bound of §13; v6.3 fixtures in §25 Money, Guards.
4. (F0a-1, F0b-1) GEN census and Q9 tool screen pass; Q9 thresholds frozen in H2 on synthetic calibration only.
5. (F0b-5, I) MG-1101 conformance proven or the item stays BLOCKED (no pilot).
6. **[v6.2: N1]** (F0a-2) Brief-writer rule (§3.1) and H1 hashed before any brief is written; H2 before seal and pilot.
F0 PASS means "eligible to request a pilot", never authorisation. **[v6: B1]** B1, B2 block F0 exit, registration, pilot.
## 22. Independent review
- ST re-derives method 10/8, McNemar, coverage and d\* **[v6: B1]** with own code (b103 `dstar_r12.py`, b113 `st_check.py`).
  Q9R blind to arm outcomes; oracle-independence review of NE5' and the Q1-Q8 parser; reviewer and custodian inputs
  logged **[v6: m14]**. Research and PM give separate verdicts; the owner signs. Red teams are not peer review.
## 23. Owner choices
**[v6: M6; v6.2: N1]** Order: principles and every H1 owner value before the writer's first input (X also before the
F0b-4 price receipt); built-route values by H1 formulas after F0, before the seal (H2); never from realized differences.
Each row logs time, RC1/process/price facts known, who had access, direction exposure. RC1 is design input only.

| Choice | Status / research recommendation |
|---|---|
| V3-1 margin | 0.10 discussion threshold only; decision-useful 0.15-0.20 **[v6: m8]** |
| V3-2 treatment | GEN, conditional on F0a-1/F0b census (principle; owner confirmation OWED, B2o) |
| V3-3 ceiling stops | **[v6.1: RT-7, RT-8; v6.2: N4]** G3 numbers (§16), realized, conditional on D1-D2 |
| V4-1 pilot band | **[v6.1: RT-9]** 2..14 of 16 pooled, plus 3+ of 8 terminal stops and instrument no-go |
| V4-2 N | 3 as an H1 literal; N = 4 only by the owner before H1, in both arms, with §10 consequences **[v6: N4; v6.2: N1]** |
| V4-3 Q11 | uniform A; B iff the Q11 F0 exit receipt is not PASS (rule in H1) **[v6.2: N1]** |
| V4-4 floor | **[v6: OF]** decided: n_G >= 100, 120 preferred, owner 2026-12-10 14:58 EST, no post-price waiver; **[v6.1: RT-21]** RC1 cost exposure at that time: yes/no and which facts, **OWED** (owner states; PM records) |
| Extension | option A (principle; owner confirmation OWED, B2o) |
| Retry | **[v6: m3]** none, pilot and main; spend or key refusal = stop, no key-switch rerun **[v6.3: SR]** (owner confirmation OWED, B2o) |
| Q9 fallback | 9c descriptive with 9a/9b hard, decided before the pilot **[v6: M2]** |
| Onset rule; SysEx | onset rule OWED (recommend yes; definition §4 **[v6.3: ON]**); exclude SysEx |
| Contingency X | **[v6.1: RT-14; v6.2: N12]** OWED, inside the 400, dated before the F0b-4 price receipt and H1; price-knowledge exposure field: yes/no and which facts, **OWED**; **[v6.3: DF]** with X the dev-pot option of §14 ((d) default; (a)-(c) owner) **[v6.4: ZM]**; (a)-(c) have zero margin at the 1,500,000 edge; the owner also picks the plain option or its 1,550,000-edge variant (a')-(c') of §14 |
| Legacy 1, 2, 3, 6-11 | as v4 §13, with 9 replaced by §11 and 11 by a new dated cap and per-lane key (7A, §93) |
### 23a. Decision table: two hashes **[v6: M9, 82-X1, C-11; v6.1: RT-11; v6.2: N1]**
**H1**, hashed before the writer's first input: every cell a literal (number, yes/no, named rule, or formula F-n with
named inputs); an OWED or non-literal cell blocks H1 and so brief writing. **H2**, hashed before seal and pilot: each
value = an H1 formula or rule on named F0b receipts, listed with formula id, input receipt hashes and result. No
"rarely", "routinely", "severe" or "pending"; §25 checks "0 OWED or non-literal cells" per hash at its own time.

| Item | H1 cell (literal) | Fixed by / when |
|---|---|---|
| G1 | n_syn 40 per arm; <= 4/40 terminal non-answer stops in each arm; profile rule §21 item 1 incl. manifest hash, T_cut, script hash, fields {output_tokens, latency_ms}, fallback only at n = 0 | research, now (manifest at H1) |
| G2 | 3+ of 8 terminal non-answer stops in either arm; any instrument failure; pooled outside 2..14/16 | research, now |
| G3 | t_a > 0.10 in either arm; t gap > 5 percentage points; provider-side gap > 5 percentage points; denominator = arm cells of analysed pairs | research, now |
| Saturation flag | both arms < 0.10 or both > 0.90 | research, now |
| F1 deadline | D_song = 16 x 3N x (2 x L99 + 5,000) ms, L99 = source latency p99 (ms), 120,000 if n = 0 (I) | research, now; value before first G1 receipt |
| F2 latency threshold | per request 2 x L99 ms; over it after send = provider-side timeout | research, now; value before first G1 receipt |
| F3 T_b | 24 hours from block end or first-pair end to billed-check close (I) | research, now |
| F4 token caps | output 16 x 3N x 3000; input sum of proven per-request input bounds at maximum size; trip = driver fault | research, now; value before first G1 receipt |
| F5 C rule | §14.1 grid (50,000 micro-USD steps), largest C with n_G >= 120 then >= 100, G1 pass; no slack block | research, now |
| F6 money; F8 dev pot | kappa, U, E_avail, n_G by §13-14 from the dated price receipt and X; **[v6.3: DF]** F8: D = 2 s r U_dev, s 8, r 2, C_dev, round rule §13.2; **[v6.4: GM, ZM]** g_max = 1 + X/max(20U, 16U_dev, 16U_pilot) with each term; option (c)/(c') uses E_avail = 400,000,000 - 16U - X - D | research, now |
| F7 Q9 thresholds | §8 synthetic calibration rule; which may move, which way | research, now |
| Q11 variant | A; B iff Q11 F0 exit receipt not PASS | research, now |
| N | 3 | owner (V4-2), before H1 |
| Dev set, pass rule | 8 dev-stream brief ids and hashes; Q = 1 on >= 2/8 per arm; bug fixes only; K reached or dev funding exhausted = FAIL; paid from D **[v6.3: DF]** | research, now (ids at H1) |
| Retry | none (pilot and main); spend or key refusal = stop, no key-switch rerun **[v6.3: SR]** | research now; owner confirms (B2o) before H1 |
| Content refusal | **OWED** (research recommends assigned-policy failure, no repair) | owner, before H1 (B2o) |
| Iteration cap K | **OWED** (one integer, same for both arms) | owner, before H1 (B3o) |
| Clustering | **OWED** (yes/no; if yes, the family definition) | owner, before H1 (B2o) |
| Onset rule | **OWED** (yes/no; research recommends yes); definition fixed in §4 **[v6.3: ON]** | owner, before H1 (B2o) |
| X | **OWED** (micro-USD) plus price-knowledge exposure field | owner, before F0b-4 pricing and H1 (B1o) |
| Reserve size | 20 briefs (pool 178); exhaustion rule §3.1 | research, now |
| Floor | n_G >= 100, 120 preferred (OF) | owner, done |
| Previous-draft policy | repair request includes the previous answer verbatim, same in both arms; "excludes" in both if the code cannot (the engineering receipt selects, H2) | rule now; receipt before H2 |

H2 values: deadline, latency threshold, token caps (F1, F2, F4 on the extraction log, N and the MG-1127 bound; logged
before the first dev dispatch and G1 receipt, carried unchanged); C_dev, D, C, kappa, U, E_avail, n_G (F8, F5, F6); tool subset, Q9 thresholds, Q11
variant, previous-draft policy (census, F7, Q11 rule, engineering receipt); all before the seal, disclosed.
## 24. Change table
v6 rows: as v6 §24 (V, b103 §3.1); v6.1 and v6.2 rows: as v6.2 §24, unchanged. **v6.3 rows**: DF -> 12, 13, 13.1, 13.2,
14, 14.1, 20, 21, 23, 23a, 26; CT -> 1, 12, 16, 17, 18; ON -> 4, 23, 23a, 25, 26; SR -> 11, 20, 21, 23, 23a, 26. **v6.4 rows** (b126 notes): GM -> 11, 13, 23a; ZM -> 13.1, 14, 23, 23a.
## 25. Non-writer PASS packets (per row group; b103 §3.4 step 8) **[v6.1: RT-20; v6.2: N6]**
The writer never reviews. Each reviewer records, per row, PASS or FAIL with the evidence path; prose alone closes
nothing. Every id of §24 belongs to exactly one group.

| Group (rows) | Reviewer | Pass condition (literal check: file, field, comparator) |
|---|---|---|
| Money: B2, M4, M13, m3, m4, m12, m13, m17, C-06, C-08, RT-1, 2, 3, 16, N5, ST-3, DF | EL, ST, RT, PM | **[v6.3: DF]** F8 log time < first dev dispatch and < first G1 receipt; ST recomputes C_dev, D, E_avail, n_G from the dated price file (equal); fixtures PASS: dev round start one micro short of 16U_dev refused, any transfer out of D refused; journal transfers out of D = 0; §13 table: row count = 8 and, for each of the 8 names, count of definition rows = 1; grep "booked" in S/H/R definitions = 0; every §21 item 3 fixture status = PASS in the fixture log, including the three billed-check fixture ids (dispatch while open refused; early block start refused; open past T_b halts); kappa table lists every class of the dated price file or an exclusion proof id; ST proof = numbered lemma list, each lemma re-run by EL against a named fixture id with PASS; key-lane headroom fixture PASS; provider-limit receipt status V or "absent"; §13 (ii) contains "No dispatch happens while any billed check is open" (string equal) |
| Guards: B1, M5, M9, M10, m1, m2, m7, m8, 82-X1, 82-m2, C-07, C-13, C-14, RT-4, 6, 7, 8, 9, 10, 11, 15, 18, N1, N3, N4, N9, N10, ST-1, ST-2, SR | RT, ST, PM | **[v6.3: SR]** study-lane refusal fixture: 0 rerun and 0 key-switch dispatches, block reported truncated; H1: count of OWED or non-literal cells = 0 at H1 time; H2: every value lists formula id + input receipt hashes, count without = 0; pilot and main harness config hashes equal (EL); abs(dstar_ST - dstar_r12) <= 0.005 on each of the 120 b103 scenarios; m1 thresholds re-run equal; m2 bound = 9; floor record 14:58 EST < F0b-4 receipt timestamp; G1 receipt <= 4/40 per arm; §14.1 log lists at most 2 C_k, each with n_G(k) and stop counts; an independent ST recomputation of F5 from the dated price file selects the same C_k; F1, F2, F4 log timestamps < first G1 receipt timestamp and F1-F4 values in H2 equal to that log; G2(a) OC table re-computed within 0.001; §16 G3 thresholds and denominator string equal to the H1 G3 cell; §16 saturation rule string equal to the H1 flag cell; fixture ids PASS: halted block reported truncated with unstarted pairs administrative missing (RT-4), N-exhaustion attempt, request-backstop and F4 token-cap trips as driver fault (RT-6), D1 grep = 0, in-flight-at-deadline booked deadline (ST-1); §16 prints Clopper-Pearson limits and the word "realized" (grep >= 1) |
| Endpoint: M2, M3, m10, m11, 82-M8, 82-m3, RT-5, CT, ON | Q9R, oracle-independence reviewer, ST | **[v6.3: CT, ON]** grep >= 1 each: "McNemar 1947", "Fagerland", "b98 part 2 §3", "study's own lemma", "Horowitz and Manski", "0.164"; onset fixtures PASS (a silent span fails; an onset on a span's first tick counts for it; a held note does not); count of handler outputs in R = 0; every planted defect fixture classified as expected; McNemar golden with f or g = 0 equal to the reference; threshold-move log entries each name a calibration run id; half-initiated pair fixture enters the bound tables |
| Arm fairness: M1, M7, M8, M12, m6, m9, m16, 82-M1, 82-M3, 82-M4, 82-m4, C-11, RT-12, RT-17, RT-19, N7, N8, N11 | EL, RT | each census fixture PASS; byte-diff of the two fixed system texts = {tool list, one GEN sentence} exactly; F16 table byte-equal in both; §10 and b98 P5 §2 cite the §11 list (grep); dev change log: every entry typed "bug fix" with a fixture id and arm-only/shared field, iterations <= K, both arms same iteration count; per-arm fix counts present; §16 per-arm list contains "N-exhausted" and "assigned-policy-failure" (grep >= 1 each); G1 path spec identical in both arms (byte-diff = 0); grep "x 4/3" and "<= 9 per window" = 0 |
| Writer isolation: M11, m5, m14, m15, 82-m6, 82-m7, RT-23 | CU | access and input logs vs frozen list: 0 unlisted inputs; H1 timestamp < writer's first input timestamp; pool counts 150 + 8 + 20 = 178 (or the sealed short count with reason); H2 timestamp < seal timestamp < pilot timestamp; salt commitment hash present in freeze record; L-brief cross-ref resolves |
| Timing: M6, RT-13, RT-14, RT-21, N2, N12 | RT, PM | every principle row and X dated < F0b-4 receipt timestamp and < H1 timestamp; each owner row has an exposure field filled (yes/no + facts), the X row's price-knowledge field included; extraction log: script hash = H1 script hash, fields read = {output_tokens, latency_ms}, manifest hash and T_cut equal to H1, T_cut < H1 timestamp, 0 status/Q/lane/arm fields read, extractor id not in the v6-v6.2 author list, published values = n, p50, p90, p99 only; fallback used iff n = 0 |
| Notes: n1, n2, RT-20, RT-22, N6, ST-4 | ST, RT | grep in b98 P2/P4: no "T" arm label; I label present; for each term in {draft-safe reading, Q11 integrity, W-bound stop, double-halt, driver fault, prefix-equivalence mocks, analysed pairs, H1, H2, D1, D2, manifest, T_cut, F1-F8, L-N, L-profile, dev pot D, onset span, study lane}: count of §26 entries = 1; each id in §24 occurs in exactly one §25 group (count = 1 per id); ST-4 notes present (grep "both arms at p", "0.47-0.50", "(360,000,000 - X - D)/200") |
## 26. Glossary and receipt map **[v6.1: RT-22; v6.2: N6]** (I where marked; source b98 part 1 v5 unless noted)
- **draft-safe reading**: read-only GEN tools over the current draft snapshot; no metric, evaluation or validation output.
- **Q11 integrity** (route-appropriate model-answer integrity): the final answer reached the harness through the route's
  wire schema unaltered and attributable to the model (b98 part 4 §3).
- **W-bound stop**: a ceiling stop where w_ue(next) exceeded the remaining C though the realized B_ue would have fitted.
  **double-halt** (I, b82 82-m4): one cell meeting two stop conditions at once; counted under the first in §11 order,
  the second logged. **driver fault**: a stop caused by the study's own harness or driver (backstop trip, §10).
  **prefix-equivalence mocks**: mock replays showing a capped run equals the uncapped run's request prefix up to the cap.
- **analysed pairs**: core pairs with both cells initiated (§16). **H1 / H2**: the two §23a hashes. **D1 / D2**: §1
  conditions (ST b113 §4-5). **manifest / T_cut**: §21 item 1. **F1-F8**: §23a formulas. **L-N / L-profile**: §16.
- **[v6.3]** **dev pot D** (F8, C_dev, U_dev, r, s, dev round): §13.2. **onset span**: §4. **study lane**: §11 SR.
- Reviewers (I, per b98 §22 roles): EL engineering lead; ST statistics; RT red team; CU custodian; Q9R Q9 reviewer.
- Receipts (I; R7 table r7.md:30-36 not re-read): F0a-1 census design (item 4); F0a-2 writer rule, H1 and H2 (item 6);
  F0b-1 GEN adapter and census (item 4); F0b-2/3 sidecar, oracle, dev set (item 2) and money fixtures (item 3, with
  F0b-4); F0b-4 prices, C, G1, profile extraction (item 1); F0b-5 MG-1101 (item 5).
