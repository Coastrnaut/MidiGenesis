# b141: H1 registration draft for the 400 USD study (GEN vs P+, F16), design v6.4 with the owner's choices

Doc-only research draft, 2026-12-10 (EST). **Draft, not the registration**: it hashes, seals, allocates and spends
nothing. Sources: design `b105/part-1-design-v6.4.md` (cited as [§n]); owner literals `b136-h1-literals.md` (owner
answers to packet b132, 17:50 EST, cited [b136]); wording fix from `b132-owner-packet-v6.4.md` Mismatch 1 [b132].
Outcome-blind: no run output, cell file, RC1 result or rulings file was read. All money in integer micro-USD.
Where this text and v6.4 differ, v6.4 governs until a reviewer (§11 here) closes the difference.

## 1. Hypotheses and estimand
- Question (owner, verbatim [§1]): "On fresh original full-song briefs, does access to a fixed set of typed musical tools
  increase the probability of delivering independently qualified MIDI under equal maximum resources versus the same
  plan-only workflow?"
- H0: delta_Q = 0; H1: delta_Q != 0 (two-sided) [§1].
- Estimand **delta_Q = P(Q_GEN = 1) - P(Q_P+ = 1)** over the sealed brief population, paired by brief; Q_a is the
  qualified-completion indicator of arm a's **complete assigned workflow** (C, U, N, tool set, validation, repair
  policy, deadline, §8 stop list). Every terminal stop scores Q = 0, so the target is the **at-cap quantity d\***, not
  the unstopped effect d; the paper says so [§1].
- **d\* lemma** (the study's own, ST b113) [§1]: with t_a = arm a's realized terminal non-answer share (ceiling plus
  deadline stops) on the analysed pairs, |d\* - d| <= max(t_GEN, t_P+) when stopped runs share the unstopped prefix,
  provided **D1** no remaining-time or remaining-allowance value enters any request or harness rule, and **D2** every
  deadline-caused halt (a request in flight included) is booked as a deadline stop; D3 is met by §8. The bound is on
  realized shares, not population probabilities.
- Scope [§1]: not an MCP transport effect, one tool's value or musical quality; a null speaks only to this comparator.
  Title per [§1] (N = 3, 32-bar four-role songs; no "full songs"; no "MCP" unless MG-1135 passes).

## 2. Arms and treatment
- **P+** [§2]: no tools; after every draft the harness validates (metric part off) and returns the full issue text
  (<= 20 lines, deterministic) as a user turn; an accepted draft is final; <= N = 3 requests per attempt.
- **GEN** [§2, §5; owner: V3-2 = GEN, conditional on the F0a-1/F0b census, b136]: P+ plus the curated per-role GEN set
  (role-native harmony, melody, rhythm helpers that propose notes for the current window) and draft-safe reading. The
  same validation runs after every draft, identical in text, order and acceptance; it is never a tool and never runs on
  partial drafts; `window_check_draft`, `metrics_catalog`, `evaluate_*`, any validation tool and any helper ranking or
  filtering by guard metrics (transitive handlers included) are excluded. Tool calls consume the same N.
- Tools [§5]: <= 16 per role, 20 strict, 24 optional / 16 union-typed parameters; read or propose only, snapshot-bound,
  replay-deterministic, stateless, local, unpriced; no oracle access; no substitution after freeze. Census fail: no
  study, money kept [§2].
- Matched [§9]: same model settings; system text byte-identical but the tool list and one GEN sentence; F16 table in
  both; fixed fact block without elapsed/remaining time or allowance (D1); same note-empty start, issue text, 2 repairs
  and previous-draft policy; max_tokens 3000; <= 9 requests per window, 144 per song; one F1 deadline; equal C;
  critique 0; no native fill; one worker; same pipeline, commit and oracle NE5'; fresh workspace per cell [§3].

## 3. Units and sampling
- Unit = one fresh brief with one seed, run once per arm; pair by brief; windows are never units [§3].
- Pool fixed before writing: 150 evaluation + 8 pilot (disjoint stream) + 20 pre-seal reserve = 178 [§3.1]. Dev briefs
  (8) come from a separate dev stream, ids and hashes fixed in H1 [§21 item 2].
- One isolated brief-writer session writes from the frozen grammar; inputs = grammar, F16 table, originality rules,
  neutral instructions only; transcript, access log and input hashes kept restricted; safe receipt published; CU attests.
  H1 precedes the writer's first input hash [§3.1].
- Pre-seal checks (copying, artist imitation, grammar); failures replaced from the reserve, logged; reserve exhausted:
  pilot stream filled first, evaluation pool sealed short (count P replaces 150, disclosed) [§3.1].
- One salted sealed order; **core = first n_G briefs**, extension after; salt hash in the freeze record, revealed after
  the end record; sealed arm-order rotation; sealing after H2, before any pilot [§3, §3.1, §21 item 6].
- Clustering: **no** (owner, b136); pairs independent, no family defined [§18, §23a].

## 4. Endpoints and the onset rule
- Form F16 [§4]: 4 roles, 4/4, 32 bars in 2-3 sections of 8 or 16 bars, 16 eight-bar windows written by the model;
  SysEx excluded; format 1; drums channel 10; hard-requirement table in both arms' fixed text.
- **Q = 1 iff Q1..Q11 all hold** in every cell (A); B (Q11 descriptive) iff Q11's F0 exit receipt is not PASS; never
  mixed [§6]. Q1-Q8 as v5; Q9 = 9a-9d, 9c descriptive in both arms if its fairness is unshown before freeze [§8]; Q10:
  only `model_direct`, `model_selected_tool`, `deterministic_expansion` qualify [§7]; Q11 answer integrity [§6].
- **Onset rule = yes** (owner, b136) [§4]: each aligned onset span j = 1..4 (bars 1-8, 9-16, 17-24, 25-32) has >= 1
  note-on with velocity > 0 (any role or channel) at a tick t with 32 x PPQ x (j - 1) <= t < 32 x PPQ x j; notes held
  from an earlier span do not count. One sentence states it in both arms' F16 text; NE5' checks it.
- A started song with missing output, receipt or log scores Q = 0; an unstarted cell is administrative missing [§6].
- Q10/Q11 failures are classed model- or instrument-caused by a frozen rule; primary keeps Q = 0 [§7].

## 5. Money (all inside 400,000,000)
- Quantities [§13]: billed (reconciliation only); booked (bookkeeping, never a cap input); B_ue(r) = uncached-equivalent
  charge from reported usage plus every non-token fee F_r, rounded up; **C** = per-song allowance in B_ue units, equal in
  both arms, stop when B_ue committed + w_ue(next) > C; w_ue(r) = proven pre-dispatch upper bound; kappa = max(1, max
  price_c / B_ue rate over every triggerable priced class); **U = ceil(kappa x C) + 144**; W = structural maximum,
  disclosure only.
- **Pots** [§13.1, §13.2]: pilot 40,000,000; contingency **X = 60,000,000** (owner, b136); dev **D** (F8); evaluation
  **E_avail = 400,000,000 - 40,000,000 - X - D = 300,000,000 - D**. X is never reserved or borrowed; drawn only for a
  proven pricing-table error (stop all sends, reconcile, disclose). Unspent pilot reserve and unspent D never move.
- **Formulas** (H1 literals [§23a]; N = 3, s = 8, r = 2, K = 3):
  - F1 deadline: D_song = 16 x 3N x (2 x L99 + 5,000) ms = 144 x (2 x L99 + 5,000); L99 = source latency p99;
    120,000 ms only if the manifest yields n = 0 [§23a].
  - F2: 2 x L99 ms per request, over it after send = provider-side timeout, plus "unknown" [§11]. F3 T_b: 24 h [§23a].
  - F4 token caps: output 16 x 3N x 3000 = 432,000; input = sum of proven per-request input bounds at maximum size;
    trip = driver fault [§9, §10].
  - F5 C rule: grid C_k = k x 50,000 up to the first C_k >= W; largest C_k <= C_dev with n_G(k) >= 120 and G1 pass in
    both arms, else C_dev with G1 pass, else no-go; at most two G1 receipts; no slack block [§14.1].
  - F6 money: kappa, U, E_avail, n_G by [§13-14] from the dated price receipt and X; **n_G = min(P, 10 floor(E_avail /
    (20U)))**; **g_max = 1 + X / max(20U, 2sU_dev, 16U_pilot)** with each term stated, U_pilot = U; 2sU_dev = 16U_dev
    at s = 8 (wording fix [b132 Mismatch 1]; [§13, §23a GM]).
  - F7 Q9 thresholds: synthetic calibration rule; the log names which may move and which way [§8].
  - F8 dev pot: **D = 2 s r U_dev = 32 U_dev**; U_dev = U at C_dev, the largest C_k with U_k <= (360,000,000 - X) /
    (200 + 2sr) = 300,000,000 / 232, i.e. **U_dev <= 1,293,103** (truncated) [§13.2, §14].
- Floor (owner 2026-12-10 14:58 EST, no post-price waiver) [§14]: **n_G >= 100** (120 preferred) iff E_avail >= 200U;
  n_G < 100 = no-go, money retained. At U = U_dev: 100 at U <= 1,293,103; 120 needs U_dev <= 1,102,941 (b132); U 1.50
  gives 80 (no-go). The floor is a funding condition at registration, not a guarantee of analysed pairs [§14].
- **Containment level = the block** [§13]: core/extension block 20U (10 pairs); pilot 16U; dev round 2sU_dev = 16U_dev.
  A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum + mU stays within 400,000,000 - X, the
  previous block's end billed check closed PASS, and verified key-lane headroom >= mU + kappa x H_unresolved (m = 20;
  pilot 16; dev 2s at U_dev) on a dedicated study key lane with no other spend [§11, §13]. Pairs and cells reserve
  nothing; dispatch moves kappa x w_ue from R to H; settlement moves B_ue to S and returns kappa(w_ue - B_ue) to R.
- **B2 invariant** [§13]: at every reserve, dispatch, settle, hold, release, per pot and globally,
  **kappa(S_p + H_p) + R_p <= Cap_p**, and the sum over the operating pots <= **400,000,000 - X = 340,000,000**.
  "Spent" := kappa(S + H); capacity released only on definitive termination; uncertainty never freed.
- Reconciliation [§13]: (i) unmapped usage field = pricing-table error, stop; (ii) billed(r) <= kappa x B_ue(r) after
  each block's first pair and at block end; **no dispatch while a billed check is open**; open past T_b = halt. X
  absorbs g <= g_max: 3.32 at U = U_dev = 1,293,103; 3.90 if F5 picks U_k <= 1,034,482. Prices re-checked before each
  block (m17). Dated price per class, exclusion only by proof, unbounded price = no-go [§13.1]. Pilot reserve 16U
  (<= 20,689,648 at the edge); the rest of the pilot pot unspent, never pooled [§12].

## 6. Order of operations
1. Owner H1 literals recorded, X dated before the F0b-4 price receipt (done 17:50 EST, b136) [§23].
2. **F0b-4 price receipt**: dated published price for every class, kappa table or exclusion proofs [§13.1, §21 item 1].
   (v6.4 requires only X before the receipt; it places H1 before the writer's first input, not relative to prices.)
3. **H1 lock**: every §23a cell a literal; 0 OWED cells; includes manifest hash, T_cut (< H1), extraction script hash,
   dev brief ids and hashes [§21 item 1, §23a]. Writer may start only after H1 [§3.1].
4. Profile extraction by EL (n, p50/p90/p99 of output_tokens and latency_ms only); F1, F2, F4 values logged [§21].
5. C_dev, U_dev, D (F8) logged; then the **dev phase**: rounds of 8 dev briefs x 2 arms; rounds 1-2 guaranteed, round 3
   only if D's free capacity >= 16U_dev; pass iff each arm has Q = 1 on >= 2/8 with every Q = 0 classed, no instrument
   failure, oracle fails closed on planted negatives; one shared template, bug fixes only (no tuning), each logged;
   K = 3 reached or D exhausted without both passing = F0b-2/3 FAIL = no-go [§13.2, §21 item 2].
6. **G1** on the final binary: 40 synthetic zero-send paths per arm; PASS iff <= 4/40 terminal non-answer stops in each
   arm; F5 picks C (<= 2 receipts) [§14.1, §21 item 1]. Other F0 receipts (census, Q9 screen, B2 fixtures, MG-1101)
   PASS [§21 items 3-5]. F0 PASS = eligible to request a pilot, not authorisation [§21].
7. **H2 hash** (C_dev, D, C, kappa, U, E_avail, n_G, F1/F2/F4 values, tool subset, Q9 thresholds, Q11 variant,
   previous-draft policy, each with formula id and receipt hashes); then seal the pool [§23a].
8. **Pilot** (owner-authorised): one 16-cell block from the pilot stream at the main C, U, N, tools, deadline, repair,
   stop policies. G2 no-go if 3+ of 8 songs in either arm end in a terminal non-answer stop, any instrument failure,
   or pooled qualified count outside 2..14 of 16; the GO packet prints each arm's terminal-stop share [§12].
9. **Core**: blocks of 10 pairs in sealed order up to n_G [§14]. 10. **Extension** (option A, owner): a script that sees
   no Q value starts further 10-pair blocks while §13 admits 20U, up to P pairs; descriptive, never promoted [§15].

## 7. Stopping and failure rules [§10, §11]
| Stop | Level | Counts as |
|---|---|---|
| Ceiling C | song | terminal non-answer, Q = 0 |
| Deadline F1 (incl. request in flight) | song | terminal non-answer, Q = 0 |
| Answer defects (incl. N used, no accepted draft) exhaust 2 repairs | song | assigned-policy failure, Q = 0 |
| Valid content refusal (owner, b136) | song | assigned-policy failure, Q = 0, no repair |
| Request backstop (144) or F4 cap trip | song | driver fault, Q = 0 if initiated |
| Transport, 5xx, latency over F2 after send | song | provider-side, Q = 0 if initiated; no resend |
| Uncertain dispatch | song | held at w_ue until reconciled; never resent; Q = 0 |
| Spend or key refusal, provider outage | block | in-flight Q = 0; unstarted admin. missing; never rerun |
| Cancel, lane block, m17 price stop, pricing error, billed check past T_b | block | administrative halt; as above |
- **Retry = none**, pilot and main; spend or key refusal = stop, no key-switch rerun (owner, b136); the exploratory
  per-lane same-cell rerun never applies to study cells (pilot, dev, core, extension) [§11 SR]. A halted block is
  reported truncated, never resumed or refilled. A cell whose first request is refused with definitive zero-cost
  no-send evidence (documented error class + absent/zero usage + transport receipt + authorised reconciliation) is not
  initiated; otherwise initiated [§11]. Any terminal stop halts the song; remaining windows `not_attempted` [§10].
- No-go (ends this design; a redesign is new and prospective): census fail; F0b-2/3 FAIL; G1 fail at both C; n_G <
  100; any G2 condition; unbounded price [§12, §13.1, §14].
- MG-1101 terminal request with tool history stays BLOCKED (no pilot) until proven; a tool call in a terminal answer is
  an invalid final; no N+1 [§10, §21 item 5].

## 8. Analysis
- Primary [§16]: paired difference with **Newcombe (1998) method 10** 95% interval on the **analysed pairs** (core pairs
  with both cells initiated), estimand d\*. Counts of complete, half-initiated and unstarted core pairs printed beside.
- **Exact conditional McNemar** (McNemar 1947; Fagerland et al. 2013, conservative): in the primary sentence when
  min(f, g) <= 2, with the one-sided-discordance caveat (method 10 coverage 0.926-0.942 in the study's own simulation,
  b98 part 2 §3); always also a sensitivity [§16, §18].
- **G3** [§16]: t_a = (ceiling + deadline stops) / arm a cells of the analysed pairs. Fires if t_a > 0.10 in either arm,
  or |t_GEN - t_P+| > 5 points, or provider-side stop shares differ by > 5 points. If fired: primary kept with per-arm
  counts, workflow caveat, no categorical claim. If not: "the realized |d\* - d| <= 0.10 < 0.15, under prefix
  equivalence and D1-D2 (the study's lemma)". max(t_GEN, t_P+) always printed with per-class counts and each t_a's exact
  one-sided 95% **Clopper-Pearson** upper limit as information only (0.164 for 10 of 100; 0.157 for 12 of 120).
- Saturation flag: both arms < 0.10 or both > 0.90 = counts and interval only [§16].
- Missingness [§17]: started and failed = Q 0; unstarted, truncated-block and half-initiated members = administrative
  missing with worst/best bounds (Horowitz and Manski 2000), method 10 on each bound table; no MAR claim.
- Sensitivities [§18]: Newcombe method 8; exact McNemar; provider-side stops as administrative missing with bounds;
  instrument-excluded; ceiling truncation at 0.75C/0.5C (exact only if prefix-equivalence mocks pass); extension;
  missing-pair bounds. No clustering row (owner: no). No ITT rows.
- Secondary: qualified songs per B_ue USD per arm; mechanisms descriptive [§16].

## 9. Reporting rules
- Numbers first ("the difference was X (95% CI a to b)"), then the four cells [§16]. Decision-useful difference
  0.15-0.20, 0.10 discussion threshold, precision row at the funded n_G; no equivalence test; an interval containing 0
  does not show ineffectiveness [§16].
- Per arm beside the primary: initiated pairs; ceiling, deadline, W-bound, provider/admin missing, driver-fault,
  instrument, truncated-block, N-exhausted attempt, assigned-policy-failure counts; latency, transport, cancel,
  key-stop, double-halt counts [§11, §16]. Per-arm dev fix counts [§21 item 2].
- Planned n_G, realized initiated pairs and §17 bounds if the core is truncated; unused fundable capacity (<= 9 pairs)
  and pool-limited capacity disclosed [§14]. g_max stated with each term [§13].
- Limitations L-brief, L-dstar, L-review, L-N, L-profile [§16]; exposure literals and research's note verbatim [b136];
  Q9 wording only "no scoped reference overlap or injection under the registered rule" [§8]; listening optional [§19].

## 10. Deviations procedure
- After H1 any change to an H1 cell is a new design [§10, §23a]; F1-F4 never change after a dev, G1 or pilot result
  [§14.1]; built-route values come only from H1 formulas into H2, never from realized differences [§23].
- Dev-phase changes: bug fixes only, each logged (dev brief id, hashes, fixture, arms touched, arm-only vs shared) [§21].
- Pricing-table error: stop all sends, reconcile, draw X, disclose [§13.1]; truncation analysed as registered, no top-up,
  no replacement briefs [§14]. Second pilot only by owner authorisation within the remaining total [§12].
- Every deviation is disclosed in the paper with time, trigger and who saw which facts (exposure field) [§23].

## 11. Review and closure
- Rows close only on non-writer PASS packets [§25]; ST re-derives the methods and d\* with own code; Q9R blind;
  research and PM give separate verdicts; the owner signs [§22].

## 12. Values fixed at lock time
```
H1 hash, timestamp; manifest hash, T_cut, script hash; 8 dev brief ids+hashes: <TO BE FILLED AT LOCK>
F0b-4 price receipt (file hash, date, classes, kappa); model id/effort/sampling/thinking; key lane: <TO BE FILLED AT LOCK>
L99, F1, F2, F4; C_dev, U_dev, D; G1 receipts (C_k, U_k, n_G(k), stops per arm): <TO BE FILLED AT LOCK>
C, U, W, E_avail, g_max (each term); n_G (P if sealed short): <TO BE FILLED AT LOCK>
Tool subset, Q9 thresholds, Q11 variant, previous-draft policy: <TO BE FILLED AT LOCK>
H2 hash; salt commitment hash: <TO BE FILLED AT LOCK>
```

## 13. Options not chosen (one line)
Dev pot (a)/(a')/(b)/(b')/(c)/(c') incl. the 16U pilot pot formula; N = 4; K = 2 or 5; r = 1 or 3; content refusal as
repairable defect or missing; clustering yes; onset rule no; extension B or C; one zero-cost re-run; treatment change.

## 14. Rules not placed, and contradictions found
Not placed (not self-contained in v6.4): legacy owner choices 1, 2, 3, 6-11 "as v4 §13" [§23]; Q1-Q8 definitions and
edge rules (v5, b98 part 4 §4); the GEN per-role tool list (census output); the grammar; engineering prerequisites
[§20] and the full §25 pass conditions (cited, not restated); glossary [§26] terms used without definition here.
1. b136 says "120 is unreachable" at X 60, r 2; §14's table gives 120 at U 1.10 (r 2), and b132 gives the 120 edge
   U_dev <= 1,102,941. Reads true only at U 1.25; suggest "120 needs U_dev <= 1,102,941".
2. §11's one stop list has no content-refusal row; §10 and the owner literal make it an assigned-policy failure.
   Placed above as a song-level row; v6.4 §11 should list it.
3. §4 makes the onset rule part of qualification but names no Q item (Q1..Q11) that carries it.
4. §11 headroom "dev round 16", §13 "16U_dev" and §13.2 "16 cells, m = 16" are s = 8 forms; F6 uses 2sU_dev (b132).
   No value change at s = 8.
5. v6.4 does not fix whether H1 precedes or follows the F0b-4 price receipt (only X must precede it); §6 here follows
   the brief's order. No general deviation-log format exists in v6.4; §10 here assembles it from scattered rules.
