# b105 part 1: design draft v6.1 of the 400 USD study (GEN vs P+, F16), not sealed
Doc-only research draft, 2026-12-10 (EST), CR-17. **Draft, not a protocol**: registers, seals, allocates and spends
nothing; edits no record. v6.1 = v6 (`b105/part-1-design-v6.md`; from v5 `b98/part-1-design-v5.md`, b101-b103 and the
owner floor, rulings §93) with the 23 findings of `b110-v6-redteam.md` resolved (dispositions:
`b105/part-1-v6.1-dispositions.md`). Outcome-blind: no run outcome, cells.jsonl, RC1 result or MidiGenesis-out content
read. A row closes only on its non-writer PASS (§25). Labels: **V** verified, **R** ruling/prior review, **I** proposal,
**U** unknown, **OWED** owner value missing. Markers: **[v6: id]** (ids as v6 §24); **[v6.1: RT-n]** b110 finding n.
## 1. Question
- Owner's question, verbatim (V, b87:91-93): "On fresh original full-song briefs, does access to a fixed set of typed
  musical tools increase the probability of delivering independently qualified MIDI under equal maximum resources
  versus the same plan-only workflow?"
- **[v6: B1]** Estimand: **delta_Q = P(Q_GEN = 1) - P(Q_P+ = 1)** over the sealed brief population, paired by brief, where
  Q_a is the qualified-completion indicator (Q1..Q11 as frozen, §6) of the song produced by arm a's **complete assigned
  workflow**: its C, U, N, tool set, harness validation, repair policy, deadline and the §11 stop list. Every terminal
  stop, the ceiling included, scores Q = 0. This is the **at-cap quantity d\***, not the unstopped effect d; the paper
  says so. **[v6.1: RT-7, RT-8]** With t_a = arm a's terminal non-answer share (ceiling plus deadline stops, §11),
  |d\* - d| <= max(t_GEN, t_P+) when stopped runs share the unstopped prefix (V for ceiling, b103 §1.2; I for deadline,
  same argument). G3 (§16) withholds categorical claims unless this bound is <= 0.10, below the 0.15 lower edge of the
  decision-useful difference. Two-sided.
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
  GEN reading disclosed. RDR is not this study. If GEN fails F0, keep the money. No native fill or repair, critique 0,
  no provider-window subset.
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
- **[v6: M9; v6.1: RT-11]** 8-bar onset rule: yes/no is **OWED** by the owner (§23a; research recommends yes).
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
- Q = 1 iff Q1..Q11 all hold, every cell (variant A); if Q11's wire schema cannot be qualified at F0 exit, the owner
  fixes Q = Q1..Q10 with Q11 descriptive for every cell before registration (variant B); never a per-song mix.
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
9c overlap alarm against a frozen reference list, 9d arm-neutral tool screen (§5). Never "original" or copyright
clearance.
- **[v6: M2]** R holds only synthetic references built independently of GEN handler outputs (provenance in the
  calibration report). If 9c fairness cannot be shown before freeze, 9c is descriptive in both arms, 9a/9b hard, dated
  before the pilot. Replay-confirmed GEN-tool coincidences reported separately, never reclassified. **[v6: m11]** 9c
  thresholds are starting values; the log names which may move and which way; frozen by hash on synthetic calibration.
## 9. Matched resources (19 rows)
| # | Resource | v6.1 rule |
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
| 11 | Requests | N per attempt incl. terminal; **[v6.1: RT-19]** <= 3N per window; **[v6: N4]** 144 per song at N = 3, 192 at N = 4 (= 16 x 3N, a backstop, §10) |
| 12 | Wall clock per song | **[v6: M4]** one deadline, value in §23a before freeze; tool and harness time count |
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
  the windows end: it is a fail-closed backstop whose trip is a **driver fault** (Q = 0 if initiated; §17 count).
  Fixtures: one attempt exhausting N; one planted counter fault tripping the backstop. (Not b110's split: a per-song
  request stop is unreachable without a fault, so calling it a ceiling stop would hide a driver fault inside G1-G3.)
- **[v6: M9; v6.1: RT-11]** Valid model content refusal: rule **OWED** (§23a; recommend assigned-policy failure, no
  repair). **[v6: m16]** Any §11 terminal stop halts the song (remaining windows `not_attempted`); one stop list only.
- MG-1101 terminal request with tool history: BLOCKED until provider-contract proof for the pinned API/SDK and an
  offline serialized-payload test; a terminal answer that calls a tool is an invalid final. No N+1.
- **[v6: N4; v6.1: RT-1, RT-19]** N = 4 consequences (only in both arms, only before seal, never from pilot data):
  requests per song 144 -> 192; rho 192 micro-USD; W recomputed (later requests carry longer histories, so W grows by
  more than 4/3); dispatch-count fixtures cover 192 and no stale "144" remains; G1 synthetic paths regenerated at N = 4;
  "at most N validations per attempt"; C grid, U and n_G recomputed (§13-14); MG-1101 covers the N-th request.
## 11. Operational stops
**[v6: m16; v6.1: RT-4, RT-6, RT-8]** One terminal-stop list, the same in both arms. Song-level stops end one cell;
block-level halts end the running block.

| Stop | Level | Class | Counts as |
|---|---|---|---|
| Ceiling: C or cumulative token cap (rows 9-10, 13) | song | terminal non-answer | Q = 0; per arm (G1-G3) |
| Deadline (row 12) | song | terminal non-answer | Q = 0; per arm (G1-G3) |
| Answer defects exhaust repairs | song | assigned-policy failure | Q = 0 |
| Request backstop trip (§10) | song | driver fault | Q = 0 if initiated; §17 count |
| Transport, 5xx, timeout after send | song | provider-side | Q = 0 if initiated; sensitivity (§18); G3 gap; no resend |
| Uncertain dispatch | song | held | reservation held until reconciled; never resent; Q = 0 |
| Provider spend or key refusal, provider outage | block | provider-side | in-flight cell Q = 0 (sensitivity); unstarted cells admin. missing |
| Study cancel, external lane block, m17 price stop, pricing-error stop | block | administrative halt | in-flight cell Q = 0; unstarted cells admin. missing |

- **[v6.1: RT-4]** A key or spend refusal is provider-side whether it falls before or inside a block. A cell whose first
  request is refused with definitive zero-cost no-send evidence (m13) is not initiated (administrative missing); any
  other refused cell is initiated. A halted block is reported **truncated**, never resumed and never refilled; its
  unstarted pairs stay administrative missing (§17). Later blocks start only under the §13 start rule.
- **[v6: m3, C-10]** Retry: **none**, pilot and main; a later zero-cost retry needs a new prospective rule. Lane rules
  (per-lane keys, rerun of a refused cell on a later key) never authorise a rerun of a study cell. **[v6: m13]**
  "Definitive zero-cost no-send" = documented error class + absent or zero usage + transport receipt + authorised
  reconciliation; an HTTP code alone is not enough; anything else is held.
- **[v6: M4, 82-M4, 82-m4; v6.1: RT-16]** Before each block the verified key headroom on the study's lane is
  **>= mU + kappa x H_unresolved** (m = 20, pilot 16; H_unresolved = all held, unreconciled requests of every pot on the
  lane); one worker; a dedicated key lane with no other spend (owner 7A per-lane keys, §93). Provider error is not
  claimed impossible. Latency stops use a fixed threshold plus an "unknown" class (no post hoc median rule). Per arm:
  latency, transport, cancel, key-stop and double-halt counts.
## 12. Pilot
- **[v6: B1, C-07]** One 16-cell block (8 pairs) from the disjoint pilot stream at **the main study's C, U, N, tool set,
  deadline, repair and stop policies**; C is fixed at F0 exit by the §14.1 rule before the pilot, never from pilot data.
  Retry none. 16U is reserved from the 40 USD pilot pot before the first dispatch; **16U <= 40,000,000 micro-USD iff
  U <= 2,500,000** (V, b103 §1.6). At the floor (U <= 1,500,000) the reserve is <= 24,000,000 and the rest stays
  unspent; it is never moved to the evaluation pot automatically. Never pooled with the main study.
- **[v6: m3]** v5's option (b) (C_p = 2.00 with four retry attempts) is deleted.
- Every initiated attempt counts (settled plus held); per-assigned-cell means divide by 8 per arm.
- **[v6: B1, 82-X1; v6.1: RT-8, RT-9]** G2 no-go, each on all 16 initiated cells (no exclusion, no retry): (a) **3 or
  more of 8** songs in **either** arm end in a terminal non-answer stop (ceiling or deadline); (b) **[v6: M3]** any
  instrument failure; (c) pooled qualified count outside **2..14 of 16** (stopped and instrument cells count Q = 0).
  Operating characteristic of (a), per-song stop rate p in both arms (V, `python -I`, binomial), as P(no-go by (a)) v6
  rule 2+ / v6.1 rule 3+ / P(G1 and G2(a) both GO, v6.1): p 0.05: 0.111 / 0.012 / 0.896; p 0.10: 0.339 / 0.075 /
  0.366; p 0.15: 0.568 / 0.199 / 0.056; p 0.25: 0.865 / 0.540 / 0.000 (joint value assumes G1's synthetic rate equals
  the pilot rate; G1 does most of the screening). Why 3+: at the G1 limit (p = 0.10) the 2+ rule ended the design 34%
  of the time on 16 cells; 3+ cuts that to 7.5% and keeps 54% power at p = 0.25, while G3 guards the main study. Band (c): P(in band) about 0.47-0.49 at p 0.10 or 0.90, >= 0.994 at
  p 0.50 (V, b103 §1.3); the §16 saturation flag is the second guard.
- **[v6: m14]** Operator sees pooled cost and status only; per-arm facts go to the custodian; no Q field in any operator
  input (logged). **[v6: M5]** A no-go ends this design; a redesign is new and prospective (own F0, review, owner
  decision listing pilot facts seen, new disjoint pilot, never pooled). A second pilot only on owner authorisation
  within the remaining total, E_avail reduced and n_G recomputed.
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

- **[v6: B2]** Settled = definitive terminal state with reported usage; until then a request sits in H at w_ue.
  **S_p** = sum of B_ue (fees included) over settled requests of pot p (not billed); **H_p** = sum of w_ue over
  dispatched, unsettled requests; **R_p** = unspent reserved capacity of started, not definitively ended blocks,
  disjoint from S and H, >= 0.
- **[v6: B2]** Invariant at every atomic transition (reserve, dispatch, settle, hold, release), per pot and globally:
  **kappa(S_p + H_p) + R_p <= Cap_p** and the sum over pots **<= 400,000,000 - X** for the operating pots (§13.1).
- **[v6.1: RT-1]** Fees enter S at settlement as part of B_ue, so kappa(S + H) + R tracks the whole bill, fees
  included. Releasing R_block at block end frees only the unspent remainder: paid fees sit in S and never return as
  headroom. Reconciliation checks **billed(r) <= kappa x B_ue(r)** per settled request with F_r inside B_ue, so a
  correctly billed fee passes and only a real table error fails. If the dated price list shows no fee for the route,
  F_r = 0 is recorded with that receipt and a fixture plants a fee to show it is caught.
- **[v6: B2, "block"; v6.1: RT-4]** **One containment level, the block.** Core and extension blocks reserve **20U**
  (10 pairs), the pilot block **16U**. A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum + mU
  stays within the operating cap and the §11 headroom holds. Pairs and cells reserve nothing: dispatch moves kappa x w_ue
  from R_block to H; settlement moves w_ue out of H, B_ue into S, kappa(w_ue - B_ue) back to R_block. The cell stop keeps
  each cell within U, so a started block is **always fundable to completion**; whether it completes depends on §11
  block-level halts (a halted block is truncated, §11, §17). Block end releases R_block; unresolved H stays encumbered.
- **[v6: B2]** "spent" in any start rule := kappa(S + H). Capacity is released only on definitive termination; no
  negative entry; uncertainty is never freed.
- **[v6: m12]** w_ue uses a proven bound on the exact serialized input with the pinned tokenizer (chars/2 is not safe).
  **[v6: m17]** Price and caps re-checked before each block (and each request where price can change mid-block); a
  change invalidating U or kappa is a block-level halt (§11).
- **[v6.1: RT-3]** Reconciliation cadence and exposure. (i) Per settled request: every reported usage field must map to
  a priced class in the dated table (an unknown field, tier or fee = pricing-table error, stop before the next dispatch).
  (ii) Billed check: provider-reported charges are compared with kappa x B_ue after the first pair of every block and
  at every block end; a block does not start while the previous block's billed check is open beyond T_b (§23a), and no
  spend happens while waiting. A rate error on a known class is caught within one block (table-priced liability <= 20U);
  with true/table ratio g the undetected excess is <= (g - 1) x 20U, so X absorbs any g <= **g_max = 1 + X / (20U)**,
  stated in the registration (X 60,000,000, U 1,500,000: g_max = 3). ST's proof reads: liability <= 400,000,000 if
  every table error has g <= g_max and is caught at the next billed check; only a verified provider-side limit (§13.1)
  is unconditional, and its status is stated.
### 13.1 Contingency inside the 400 and the provider limit
- **[v6: B2, C-06; v6.1: RT-14]** Pots: pilot 40,000,000; contingency **X**; evaluation **E_avail = 400,000,000 -
  40,000,000 - X**. X is **OWED** by the owner and is fixed and dated **before the F0b-4 price receipt**, beside the
  floor record (v5 default 60,000,000); §25 Timing checks both timestamps. X is never reserved for ordinary work, never
  used for pair or block completion, never borrowed. It is drawn only for a proven pricing-table error: stop all sends,
  reconcile, disclose. v5 contingency items 2 (holds) and 3 (retries) are deleted.
- **[v6: B2; v6.1: RT-2]** Before registration every priced class has a dated published price and a kappa ratio: input,
  output, cache read, each cache-write duration, long-context or other size tiers, service/priority/batch tiers,
  regional or residency multipliers, per-request or tool fees (ratio 1, inside B_ue), rounding. A class is **excluded**
  from kappa only with a proof it cannot be triggered: a size tier above the proven serialized-input bound plus 3000
  output tokens; a tier or feature whose request field is absent in the pinned serialized-payload fixture. An excluded
  class that appears anyway fails check (i) above (exposure bounded as in RT-3). F0 fixtures plant a cache-write premium,
  a non-cache premium (size tier) and a fee and show the invariant and reconciliation hold. **An unbounded price
  contract is no-go.**
- **[v6: B2]** Provider-side key limit = defence in depth only, after scope, latency and refusal-vs-429 are verified by
  a dated receipt (U); never replaces the local journal. Neither a verified limit nor the local bound shown: no-go.
## 14. n_G rule
- **[v6: M13]** **n_G = min(P, 10 floor(E_avail / (20 U)))**, P = 150 or the sealed short count (§3.1), E_avail the
  ring-fenced evaluation pot at registration in micro-USD (no hardcoded 300). Guarantees financial capacity only
  (reservable blocks, not completed pairs).
- **[v6: m1]** At E_avail = 300,000,000, n_G = min(150, 10 floor(15,000,000 / U_micro)), truncated: 150 <= 1,000,000;
  140 <= 1,071,428; 130 <= 1,153,846; **120 <= 1,250,000**; 110 <= 1,363,636; **100 <= 1,500,000**; 1,666,666 -> 90,
  1,666,667 -> 80 (V, b102 §1.3), below the floor. Other E_avail: same formula.
- **[v6: OF, M10, C-13]** **Owner floor (rulings §93): n_G >= 100, 120 preferred, 2026-12-10 14:58 EST, before any
  pricing. No post-price waiver**: n_G < 100 is no-go (retain the money or a new prospective design); 60-90 withdrawn.
- **[v6.1: RT-15]** The floor is a **funding condition at registration**, not a guarantee of analysed pairs. If a later
  stop (m17, pricing error, §11 halt) truncates the core, it is analysed as registered: planned n_G, realized initiated
  pairs and the §17 bounds are reported; no top-up from X, no replacement briefs.
- **[v6: m2, 82-m2]** COUNTER: blocks of 10 are kept (sealed order, balanced orientation, block containment). Unused
  fundable capacity (up to **9** pairs, less than 20U; V, b103 §3.3) is disclosed, not rounded up. Pool-limited capacity
  above P pairs is disclosed separately. A non-block core needs a new prospective rule.
### 14.1 Choosing C **[v6.1: RT-10]** (rule fixed now, outcome-blind)
- Grid C_k = k x 50,000 micro-USD, k = 1, 2, ... up to the first C_k >= W; U_k and n_G(k) follow from the dated price.
  (1) Try the **largest** C_k with n_G(k) >= 120: G1 (§21 item 1) passes in both arms -> C = C_k. (2) Else the largest
  C_k with n_G(k) >= 100, same test. (3) Else no-go. At most two G1 receipts, each logged (C_k, U_k, n_G(k), stops).
- Why largest, not b110's smallest passing C: the largest fundable C minimises terminal stops and the d\* bias (§1) and
  is set by price and floor alone; the smallest passing C sits at the G1/G3 limit. Inputs: price, W, floor, G1 stop
  counts and B_ue per path; no Q value, dev outcome or pilot fact; input files logged (m14).
- **[v6: B1, C-14]** F0 does not pass by setting C artificially low: G1 (§21) bounds terminal stops at the chosen C.
## 15. Extension
- Option A (recommended): core n_G is the sole primary. A script that sees no Q value (inputs logged, **[v6: m14]**)
  then starts blocks of 10 pairs in sealed order while §13 admits 20U, up to P pairs: supplementary and pooled
  descriptive estimates, never promoted. Option B only with independent coverage verification; C: no extension.
- Never-started reserve briefs are not missing core cells. **[v6.1: RT-4]** A started block is always fundable to
  completion (§13); a block-level halt truncates it (§11).
## 16. Analysis
- Primary: paired difference with Newcombe method 10 95% interval on the core pairs with **both cells initiated**,
  estimand d\* (§1). **[v6.1: RT-5]** An **initiated pair** has at least one cell initiated; a half-initiated pair (stop
  between its two cells) has its uninitiated member administrative missing and enters the §17 worst/best bound tables;
  counts of complete, half-initiated and unstarted core pairs are printed beside the primary.
- Report numbers first ("the difference was X (95% CI a to b)"), then the four cells. **[v6: m10]** When min(f, g) <= 2
  the exact McNemar result is shown in the same sentence, with the one-sided-discordance coverage caveat.
- **[v6: m7, m8]** Decision-useful difference 0.15-0.20; precision grid row at the funded n_G shown (b98 part 2 §2/§7);
  0.10 is a discussion threshold; **no equivalence test**; an interval containing 0 does not show ineffectiveness.
- **[v6: B1, 82-X1; v6.1: RT-7, RT-8]** G3 fires if (i) the terminal non-answer share t_a (ceiling plus deadline stops
  over initiated songs) exceeds **0.10** in either arm, or (ii) t_GEN and t_P+ differ by more than **5 percentage
  points**, or (iii) the provider-side stop shares differ by more than **5 points**. If G3 fires, the primary is retained
  with per-arm counts, the workflow caveat is stated and no categorical benefit or harm claim is made. If it does not
  fire, |d\* - d| <= 0.10 < 0.15 (§1). The realized bound max(t_GEN, t_P+) is always printed next to the interval, with
  per-class counts (ceiling, deadline, provider-side).
- **[v6.1: RT-18]** **Saturation flag**: both arms' analysed qualified rates < 0.10, or both > 0.90, gives counts and
  interval only ("floor (ceiling) of the endpoint; no comparison possible"). A one-arm floor or ceiling is reported as
  such with the usual interval sentence. No outcome-dependent change of G1-G3 or the flag.
- **[v6: B1, 82-M8]** Reported beside the primary, per arm: initiated pairs; ceiling-stop, deadline, W-bound, provider/
  administrative-missing, driver-fault, instrument (§7) and truncated-block counts.
- Key secondary: qualified songs per B_ue USD per arm **[v6: B2]**. Mechanism measures descriptive.
- **Limitations** (named items): **L-brief** (§3.1); L-dstar (at-cap estimand); L-review (internal reviewers only).
## 17. Missingness
- Started and failed = Q 0. Unstarted core pairs, unstarted cells of a truncated block and uninitiated members of
  half-initiated pairs **[v6.1: RT-4, RT-5]** = administrative missing: worst/best bounds, intended/attempted/evaluable
  denominators, method 10 on each bound table **[v6: 82-m3]**; driver-fault and provider-stop cells per arm. No MAR claim.
## 18. Sensitivities
Method 8; exact McNemar; provider-side stops (song and block level) as administrative missing with bounds **[v6: M4]**
(beside the primary); instrument-excluded **[v6: M3]**; ceiling truncation at 0.75C/0.5C (exact only if
prefix-equivalence mocks pass); extension; missing-pair bounds; clustering **[v6: M9]** per §23a (OWED); no ITT rows.
## 19. Listening appendix
Optional, owner-only, after the primary; separately authorised; <= 60 min; randomized, key outside; no participant study.
## 20. Engineering prerequisites
- §9/§13: MG-1079 journal (per-song ceiling, reserve before request, single authority, replay-identical); B_ue counter
  with F_r **[v6.1: RT-1]**, kappa over every class **[v6.1: RT-2]**, block invariant, usage-field and billed checks
  **[v6.1: RT-3]**, per-request log (committed-before, w_ue, cap hash, ms); proven token bound MG-1127 **[v6: m12]**.
- Q9-Q11/§7: raw answer and tool-result logs; sidecar, NE5', PB-36, NE6'; classifier **[v6: M3]**. §2-§5/§10:
  brief-only state, critique 0, fresh workspace **[v6: M8]**, harness validation both arms **[v6: M1]**, symmetric
  repairs, backstop = driver fault **[v6.1: RT-6]**, MG-1133 census, MG-1135 (MCP wording), MG-1101 (BLOCKED).
  Pilot GO: MG-1141, MG-1142, MG-1129 goldens, MG-1096 recorded pass.
## 21. F0 acceptance
F0a (read-only design) and F0b (implementation and qualification). Exit receipts (glossary map), each PASS, FAIL or
BLOCKED/UNKNOWN with evidence. Research acceptance values:
1. **[v6: M10, OF, B1, C-14; v6.1: RT-8, RT-13]** (F0b-4) Priced bounds give U with **n_G >= 100** at the C chosen by
   §14.1, and **G1**: a synthetic ordinary path = one song through the arm's complete assigned workflow on the exact
   candidate binary, zero-send, mock provider, dev-stream briefs, usage and latency profiles per the rule below;
   "ordinary" excludes planted faults. **n_syn = 40 initiated paths per arm** (same arm-neutral specs in both);
   numerator = terminal non-answer stops (ceiling, including w-bound stops where the answer would have fitted, and
   deadline under the latency profile). **PASS iff stops <= 4 of 40 in GEN and <= 4 of 40 in P+**; else that C fails
   (§14.1). This receipt is part of B1 closure (b103 §1.7 item 5).
   **Profile rule [v6.1: RT-13]**: output and latency per request from the quantiles of a named dated non-Q source
   (usage and latency fields only of the exploratory RC1 records for the same model id, extracted by engineering, logged
   as M6 exposure; no such source: output at max_tokens); input from the proven serialized bound. Per arm, 40 paths draw
   output at the source p50 (16), p90 (16), p99 (8); GEN uses all N requests in every attempt not accepted earlier by
   the mock acceptance schedule (fixed per path, same in both arms). **RT PASS iff** profile p50 and p90 >= the source's,
   >= 24/40 paths per arm at or above source p90, latency >= source p90, and source hash and field list match the
   extraction log (data F0b-4-owed; criterion fixed now).
2. **[v6: M7; v6.1: RT-12]** (F0b-2/3) Dev set: **8 dev-stream briefs**, ids and hashes fixed in §23a before the first
   dev iteration, disjoint from pilot and evaluation streams. **Pass rule**: in each arm Q = 1 through the independent
   oracle on **>= 2 of 8** dev briefs, every Q = 0 carries a §11 class, no instrument failure, and the oracle fails
   closed on every planted negative. Both arms' texts come from one shared template. After the template, only
   **adapter bug fixes** are allowed (a defect reproduced on a planted or logged fixture); each is applied to both arms
   wherever the code path or text is shared; prompt-wording **tuning** is banned in both arms. Every iteration runs the
   whole dev set in both arms together; iterations stop when both arms pass or after K iterations (K OWED, §23a), the
   same K for both. Every change logs dev brief id, prompt/schema/handler hash and the fixture showing the bug. No arm is
   tuned toward a favourable Q; a pass is a pipeline check, not a target.
3. **[v6: B2; v6.1: RT-1, RT-2, RT-3]** (F0b-3/4) B2 zero-send fixtures pass: premium on every request, planted size
   tier and planted fee, concurrent/restart, partial and uncertain dispatch, rounding at the boundary and one micro over,
   cap refusal, block start one micro short refused, planted price rise stops, unknown usage field stops, billed-check
   wait blocks the next block; ST's written proof (numbered lemmas, §25) of the conditional bound of §13.
4. (F0a-1, F0b-1) GEN census and Q9 tool screen pass; Q9 thresholds frozen by hash on synthetic calibration only.
5. (F0b-5, I) MG-1101 conformance proven or the item stays BLOCKED (no pilot).
6. (F0a-2) The brief-writer rule (§3.1) and the §23a decision table, hashed before any brief is written.
F0 PASS means "eligible to request a pilot", never authorisation. **[v6: B1]** B1 and B2 block F0 exit, registration and
the pilot.
## 22. Independent review
- ST re-derives method 10/8, exact McNemar, coverage and d\* **[v6: B1]** with its own code (b103 `dstar_r12.py` second
  check). Q9R blind to arm outcomes; oracle-independence review of NE5' and the Q1-Q8 parser; reviewer and custodian
  inputs logged **[v6: m14]**. Research and PM give separate verdicts; the owner signs. Red teams are not peer review.
## 23. Owner choices
**[v6: M6]** Choices are made in this order: principles before F0b-4 pricing, built-route values after F0 and before the
pilot, never from realized differences. Each row logs the time, the RC1/process facts known, who had access, and
direction exposure. RC1 is exploratory design input, not confirmation.

| Choice | Status / research recommendation |
|---|---|
| V3-1 margin | 0.10 discussion threshold only; decision-useful 0.15-0.20 **[v6: m8]** |
| V3-2 treatment | GEN, conditional on F0a-1/F0b census (principle; owner confirmation OWED, B2o) |
| V3-3 ceiling stops | **[v6.1: RT-7, RT-8]** G3 numbers (§16) |
| V4-1 pilot band | **[v6.1: RT-9]** 2..14 of 16 pooled, plus 3+ of 8 terminal stops and instrument no-go |
| V4-2 N | 3; N = 4 only in both arms before seal, with §10 consequences **[v6: N4]** |
| V4-3 Q11 | uniform A; B only by prospective choice at F0 exit |
| V4-4 floor | **[v6: OF]** decided: n_G >= 100, 120 preferred, owner 2026-12-10 14:58 EST, no post-price waiver; **[v6.1: RT-21]** RC1 cost exposure at that time: yes/no and which facts, **OWED** (owner states; PM records) |
| Extension | option A (principle; owner confirmation OWED, B2o) |
| Retry | **[v6: m3]** none, pilot and main (owner confirmation OWED, B2o) |
| Q9 fallback | 9c descriptive with 9a/9b hard, decided before the pilot **[v6: M2]** |
| Onset rule; SysEx | onset rule OWED (recommend yes); exclude SysEx |
| Contingency X | **[v6.1: RT-14]** OWED, inside the 400, dated before the F0b-4 price receipt |
| Legacy 1, 2, 3, 6-11 | as v4 §13, with 9 replaced by §11 and 11 by a new dated cap and per-lane key (7A, §93) |

### 23a. Decision table (F0a-2) **[v6: M9, 82-X1, C-11; v6.1: RT-11]**
Hashed before the writer's first input. **At hash time every value is a literal** (number, yes/no or named rule);
an OWED cell blocks the hash (§25 Guards). No "rarely", "routinely", "severe" or "pending" in a rule.

| Item | Value | Fixed by / when |
|---|---|---|
| G1 | n_syn 40 per arm; <= 4/40 terminal non-answer stops in each arm; profile rule §21 item 1 | research, now |
| G2 | 3+ of 8 terminal non-answer stops in either arm; any instrument failure; pooled outside 2..14/16 | research, now |
| G3 | t_a > 0.10 in either arm; t gap > 5 points; provider-side gap > 5 points | research, now |
| Saturation flag | both arms < 0.10 or both > 0.90 | research, now |
| C rule | §14.1 grid (50,000 micro-USD steps), largest C with n_G >= 120 then >= 100, G1 pass | research, now |
| Dev set, pass rule | 8 dev-stream briefs (ids, hashes); Q = 1 on >= 2/8 per arm; bug fixes only | research, now (ids at F0a-2) |
| Retry | none (pilot and main) | research now; owner confirms (B2o) |
| Content refusal | **OWED** (research recommends assigned-policy failure, no repair) | owner, before F0b-4 pricing (B2o) |
| Iteration cap K | **OWED** (one integer, same for both arms) | owner, before first dev iteration (B3o) |
| Clustering | **OWED** (yes/no; if yes, the family definition) | owner, before F0b-4 pricing (B2o) |
| Onset rule | **OWED** (yes/no; research recommends yes) | owner, before F0b-4 pricing (B2o) |
| X | **OWED** (micro-USD) | owner, before F0b-4 pricing (B1o) |
| Reserve size | 20 briefs (pool 178); exhaustion rule §3.1 | research, now |
| Floor | n_G >= 100, 120 preferred (OF) | owner, done |
| Previous-draft policy | repair request includes the previous answer verbatim, same in both arms; "excludes" in both if the code cannot | engineering, before seal |
| Deadline, latency threshold, T_b | from mock/local route timing and provider billing lag | F0b, before pilot |
| C, kappa, U, E_avail, N, tool subset, Q9 thresholds, Q11 variant | from F0b (§14.1) and owner | before seal, disclosed |

## 24. Change table
v6 rows (B1, B2, M1-M13, m1-m17, n1, n2, 82-*, C-*, OF, N4): as v6 §24, 50 lines (V, b103 §3.1). v6.1 rows (RT -> sections):
1 -> 9, 10, 13, 20, 21; 2 -> 13, 13.1, 21; 3 -> 13, 21, 25; 4 -> 11, 13, 15, 17; 5 -> 16, 17; 6 -> 10, 11, 20; 7 -> 1, 16;
8 -> 1, 11, 12, 16, 21; 9 -> 12, 23; 10 -> 12, 14.1, 23a; 11 -> 4, 10, 23, 23a, 25; 12 -> 21, 23a; 13 -> 21; 14 -> 13.1,
23, 25; 15 -> 14; 16 -> 11; 17 -> 10; 18 -> 16; 19 -> 9, 10; 20 -> 25; 21 -> 23; 22 -> 26; 23 -> 3.1, 14, 15.
## 25. Non-writer PASS packets (per row group; b103 §3.4 step 8) **[v6.1: RT-20]**
The writer never reviews. Each reviewer records, per row, PASS or FAIL with the evidence path; prose alone closes nothing.

| Group (rows) | Reviewer | Pass condition (literal check: file, field, comparator) |
|---|---|---|
| Money: B2, M4, M13, m3, m4, m12, m13, m17, C-06, C-08, RT-1, 2, 3, 14, 16 | EL, ST, RT, PM | §13 table has exactly 8 rows, each name defined once; grep "booked" in S/H/R definitions = 0; every §21 item 3 fixture status = PASS in the fixture log; kappa table lists every class of the dated price file or an exclusion proof id; ST proof = numbered lemma list, each lemma re-run by EL against a named fixture id with PASS; key-lane headroom fixture PASS; provider-limit receipt status V or "absent"; X timestamp < F0b-4 receipt timestamp |
| Guards: B1, M5, M9, M10, m1, m2, m7, m8, 82-X1, 82-m2, C-07, C-13, C-14, RT-6..10, 15, 18 | RT, ST, PM | §23a: count of OWED or non-literal cells = 0 at hash time; pilot and main harness config hashes equal (EL); abs(dstar_ST - dstar_r12) <= 0.005 on each of the 120 b103 scenarios; m1 thresholds re-run equal; m2 bound = 9; floor record 14:58 EST < F0b-4 receipt timestamp; G1 receipt <= 4/40 per arm; §14.1 log lists at most 2 C_k, each with n_G(k) and stop counts; G2(a) OC table re-computed within 0.001 |
| Endpoint: M2, M3, m10, m11, 82-M8, 82-m3, RT-5 | Q9R, oracle-independence reviewer, ST | count of handler outputs in R = 0; every planted defect fixture classified as expected; McNemar golden with f or g = 0 equal to the reference; threshold-move log entries each name a calibration run id; half-initiated pair fixture enters the bound tables |
| Arm fairness: M1, M7, M8, M12, m6, m9, m16, 82-M1, 82-M3, 82-M4, 82-m4, C-11, RT-12, RT-17, RT-19 | EL, RT | each census fixture PASS; byte-diff of the two fixed system texts = {tool list, one GEN sentence} exactly; F16 table byte-equal in both; §10 and b98 P5 §2 cite the §11 list (grep); dev change log: every entry typed "bug fix" with a fixture id, iterations <= K, both arms same iteration count; grep "x 4/3" and "<= 9 per window" = 0 |
| Writer isolation: M11, m5, m14, m15, 82-m6, 82-m7, RT-23 | CU | access and input logs vs frozen list: 0 unlisted inputs; pool counts 150 + 8 + 20 = 178 (or the sealed short count with reason); seal timestamp < pilot timestamp; salt commitment hash present in freeze record; L-brief cross-ref resolves |
| Timing: M6, RT-13, RT-14, RT-21 | RT, PM | every principle row and X dated < F0b-4 receipt timestamp; each row has an RC1-exposure field filled (yes/no + facts); profile extraction log present with exposure entry |
| Notes: n1, n2, RT-22 | ST, RT | grep in b98 P2/P4: no "T" arm label; I label present; every §26 term used in this file resolves |
## 26. Glossary and receipt map **[v6.1: RT-22]** (I where marked; source b98 part 1 v5 unless noted)
- **draft-safe reading**: read-only GEN tools over the current draft snapshot; no metric, evaluation or validation output.
- **route-appropriate model-answer integrity (Q11)**: the final answer reached the harness through the route's wire
  schema unaltered and attributable to the model (b98 part 4 §3).
- **W-bound stop**: a ceiling stop where w_ue(next) exceeded the remaining C though the realized B_ue would have fitted.
- **double-halt** (I, b82 82-m4): one cell meeting two stop conditions at once; counted under the first in §11 order,
  the second logged. **driver fault**: a stop caused by the study's own harness or driver (e.g. backstop trip, §10).
- **prefix-equivalence mocks**: mock replays showing a capped run equals the uncapped run's request prefix up to the cap.
- Reviewers (I, per b98 §22 roles): EL engineering lead; ST statistics; RT red team; CU custodian; Q9R Q9 reviewer.
- Receipts (I; R7 table r7.md:30-36 not re-read): F0a-1 census design (item 4); F0a-2 writer rule and §23a (item 6);
  F0b-1 GEN adapter and census (item 4); F0b-2/3 sidecar, oracle, dev set (item 2) and money fixtures (item 3, with
  F0b-4); F0b-4 prices, C, G1 (item 1); F0b-5 MG-1101 (item 5).
