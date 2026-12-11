# b143: H1 registration draft v2 for the 400 USD study (GEN vs P+, F16), design v6.5 with the owner's choices

Doc-only research draft, 2026-12-10 (EST). **Draft, not the registration**: it hashes, seals, allocates and spends
nothing. Replaces b141 (not edited). Sources: design `b105/part-1-design-v6.5.md` (cited [§n]); dispositions
`b105/part-1-v6.5-dispositions.md`; owner literals `b136-h1-literals.md` (17:50 EST answers to b132; X exposure restated
18:03 EST) [b136]; legacy owner choices `b87-study400-design-v4.md` (cited b87:line); endpoint rules
`b98/part-4-endpoint.md` (cited P4:line). Outcome-blind: no run output, cell file, RC1 result or rulings file read. All
money in integer micro-USD; upper bounds on U rounded down. Where this text and v6.5 differ, v6.5 governs.
Research's reversible defaults are marked (RD).

## 1. Hypotheses and estimand
- Question (owner, verbatim [§1]): "On fresh original full-song briefs, does access to a fixed set of typed musical tools
  increase the probability of delivering independently qualified MIDI under equal maximum resources versus the same
  plan-only workflow?"
- H0: delta_Q = 0; H1: delta_Q != 0 (two-sided), reported as an estimate with a 95% interval [§1, §16].
- Estimand **delta_Q = P(Q_GEN = 1) - P(Q_P+ = 1)** over the sealed brief population, paired by brief; Q_a is the
  qualified-completion indicator of arm a's **complete assigned workflow** (C, U, N, tools, validation, repair policy,
  deadline, §7 stop list). Every terminal stop scores Q = 0, so the target is the **at-cap quantity d\***, not d [§1].
- **d\* lemma** (the study's own, ST b113) [§1]: with t_a = arm a's realized terminal non-answer share (**ceiling,
  deadline and F2 latency-timeout stops**) on the analysed pairs, |d\* - d| <= max(t_GEN, t_P+) when stopped runs share
  the unstopped prefix, provided D1 (no remaining-time or remaining-allowance value in any request or harness rule) and
  D2 (every deadline-caused halt, a request in flight included, booked as a deadline stop). Bound on realized shares.
- Scope: not an MCP transport effect, one tool's value or musical quality; a null speaks only to this comparator.
  Title [§1]: "Typed in-app musical generation assistance (fixed GEN set plus draft-safe reading) vs a strong plan-only
  comparator, under N = 3 requests per window attempt, on complete 32-bar four-role songs"; no "full songs"; no "MCP"
  unless MG-1135 passes; contrast label adds "GEN has additional song information on request" (legacy L7).
- Label (legacy L2, b87:1017, b87:79-87): **Exploratory** (research proposal; owner literal required before H1, §13).

## 2. Arms and treatment
- **P+** [§2]: no tools; after every draft the harness validates (metric part off) and returns the full issue text
  (code, path, message, <= 20 lines, deterministic order) as a user turn; an accepted draft is final; <= N = 3 requests
  per attempt.
- **GEN** [§2, §5; owner: V3-2 = GEN, conditional on the F0a-1/F0b census, 17:50]: P+ plus the curated per-role GEN set
  (role-native harmony, melody, rhythm helpers that propose notes for the current window) and draft-safe reading. The
  same validation runs after every draft, identical in text, order and acceptance; never a tool, never on partial
  drafts; `window_check_draft`, `metrics_catalog`, `evaluate_*`, any validation tool and any helper ranking or filtering
  by guard metrics (transitive handlers included) are excluded. Tool calls consume the same N.
- Tools [§5]: <= 16 per role, 20 strict, 24 optional / 16 union-typed parameters; read or propose only, snapshot-bound,
  replay-deterministic, stateless, local, unpriced; no oracle access; no substitution after freeze; census fail = no
  study, money kept. The per-role tool list is a census output (H2), not an H1 literal.
- Matched [§9]: model, id, effort, sampling, thinking identical (legacy L6, owner literal required, §13); system text
  byte-identical but the tool list and one GEN sentence; F16 table verbatim in both; fixed fact block without
  elapsed/remaining time or allowance (D1); note-empty brief-only start; identical issue text; 2 answer-defect repairs
  with the same previous-draft policy; max_tokens 3000; <= 9 requests per window, 144 per song (backstop); one F1
  deadline; equal C; critique 0; no native fill; one worker; same pipeline, commit and independent oracle NE5'; fresh
  isolated workspace per cell [§3].

## 3. Units, writers and sampling
- Unit = one fresh brief with one seed, run once per arm; pair by brief; windows are never units [§3].
- Pool fixed before writing: 150 evaluation + 8 pilot (disjoint stream) + 20 pre-seal reserve = 178 [§3.1].
- **Evaluation writer**: one isolated session after H1, from the frozen grammar; inputs = grammar, F16 table,
  originality rules, neutral instructions only; transcript, access log and input hashes restricted; safe receipt; CU
  attests. **Dev-brief writer DW** (RD): a second isolated session after H1 writes the 8 dev-stream briefs under the same
  rules; neither writer sees the other's briefs; H1 holds the dev-stream rule (8 briefs, DW, grammar hash and dev seed
  commitment hash ⟨LOCK⟩); dev ids and hashes go into the dev-set log, hashed before the first dev dispatch, then H2
  [§3.1, §21 item 2].
- Pre-seal checks (copying, artist imitation, grammar); failures replaced from the reserve, logged; reserve exhausted:
  pilot stream filled first, evaluation pool sealed short (P replaces 150, disclosed); no brief written after [§3.1].
- One salted sealed order; core = first n_G briefs, extension after; salt commitment in the freeze record, revealed
  after the end record; sealed arm-order rotation; sealing after H2, before any pilot [§3]. Custodian and salt holder:
  legacy L3 (b87:1018, b87:436-451; research proposal: fresh PM-started custodian session, PM holds the salt; owner
  literal required, §13).
- Clustering: **no** (owner 17:50); pairs independent [§18].

## 4. Endpoint
- Form F16 [§4]: 4 roles (drums, bass, harmony, lead), 4/4, 32 bars in 2-3 sections of 8 or 16 bars, 16 eight-bar
  windows written by the model; initial state from the brief's structured fields only, zero notes; SysEx excluded;
  format 1; drums channel 10; hard-requirement table (role -> track, channel, pitch range; section boundaries; required
  roles per section) verbatim in both arms' fixed text.
- **Q = 1 iff Q1..Q11 all hold** in every cell (variant A); B (Q1..Q10, Q11 descriptive, every cell) iff the Q11 F0 exit
  receipt is not PASS; rule in H1, outcome in H2; never per song [§6].
- **Q1-Q8** (inlined; component from b87:537-544, edge rules from P4:195-207; also design §6.1):
  - Q1 run integrity: normal end record; unresolved uncertain request, ceiling stop, halt or missing end record = 0
    (P4:195's "registered zero-token retry" clause is void: retry none). Independence limited (driver receipts).
  - Q2 export identity: exactly one export; sha256 equals the recorded hash; zero bytes or a second export = 0.
  - Q3 SMF parse (MG-1037/1038 oracle): format 1 only; any PPQ; SMPTE division fails; malformed events fail;
    velocity-0 note-on = off; every note-on closed on the same channel and pitch before its track's EOT (unmatched on
    fails; orphan off reported, passes); exactly one EOT per track, nothing musical after it; same-tick off-before-on
    valid, on-before-off read as the abutting pair; any SysEx or unexpected meta event fails; CC, program change and
    pitch bend ignored; parser inert.
  - Q4 tempo and meter: tick-0 tempo = round(60,000,000 / BPM) +-1 microsecond; identical duplicate passes (reported);
    conflicting or later tempo fails; 4/4 at tick 0, any other time signature fails.
  - Q5 span: E = 32 x 4 x PPQ; note-on at or after E, or note-off after E, fails; **onset rule** (owner: yes, 17:50):
    each span j = 1..4 (bars 1-8, 9-16, 17-24, 25-32) has >= 1 note-on with velocity > 0 (any role or channel) at a raw
    tick t with 32 x PPQ x (j - 1) <= t < 32 x PPQ x j, PPQ = SMF division; held notes do not count; one velocity-1
    note suffices (intended); a row of the F16 table, reported by the harness in both arms, checked by NE5' [§4].
  - Q6 roles and tracks: role map from the sealed manifest; drums on channel 10 only; other roles one distinct
    non-percussion channel each; a role over two tracks/channels fails; conductor track tempo/meter only; extra empty
    tracks pass (reported), extra non-empty track fails, required role empty fails.
  - Q7 sections: boundaries from the brief; a required role with zero onsets in a section the table marks required
    fails; marker text reported only.
  - Q8 notes: same-pitch overlap on one track/channel fails (drums exempt); same-pitch same-onset fails; zero-length
    fails; velocity 1-127; pitches in the role range table; drums in the frozen GM table.
  - Each Q1-Q8 row has positive and negative planted fixtures and a second implementation for Q3-Q8 and Q10
    (b87:590, P4:190-191).
- **Q9** "no scoped reference overlap or injection under the registered rule" (P4:9-110, design §8): 9a the oracle
  rebuilds the brief-only, note-empty initial state (a hidden native chord/motif snapshot fails) (P4:65-67); 9b no
  request, tool description, tool result, inlined block or snapshot contains listed reference note material (sha256 per
  block, rolling hash over 16-note windows and over any listed block) (P4:68-71); 9c overlap alarm against the frozen
  synthetic reference list R (onset-group events on a sixteenth grid; exact run >= 16 or near run >= 24 with at most one
  mismatch per 12 events, or filtered-run coverage >= 50%; triviality filter; drums descriptive) (P4:15-62), starting
  values frozen in H2 on synthetic calibration (F7); 9d arm-neutral tool screen before freeze (P4:73-79). Fallback (owner
  rule, decided before the pilot): 9c descriptive in both arms, 9a/9b hard (P4:103-108). Never "original" or copyright
  clearance.
- **Q10** note lineage (P4:112-158, design §7): origins `model_direct`, `model_selected_tool`, `deterministic_expansion`
  qualify; `native_autonomous`, `silent_fallback` and status unattributed do not; NE5' rebuilds the final SMF multiset
  independently from accepted answers, delivered tool results and the declared transforms.
- **Q11** route-appropriate model-answer integrity (P4:164-168): every required window's accepted answer links to a
  successful, non-truncated wire result (stop reason not max_tokens/length/context-exceeded/refusal); no offline musical
  fill; no contradiction with any role outcome the route writes; a truncation recovered by a later accepted answer does
  not fail (reported).
- Q10/Q11 failures classed model- or instrument-caused by a frozen rule; primary keeps Q = 0; any pilot instrument
  failure = no-go [§7]. An **initiated** song with missing output, receipt or log scores Q = 0; an uninitiated cell is
  administrative missing; "initiated" is the only boundary term [§6].

## 5. Money (all inside 400,000,000, usage before tax (RD))
- Quantities [§13]: billed (reconciliation only); booked (bookkeeping, never a cap input); B_ue(r) = uncached-equivalent
  charge from reported usage plus every non-token fee, rounded up; **C** = per-song allowance in B_ue units, equal in
  both arms, stop when B_ue committed + w_ue(next) > C; w_ue(r) = proven pre-dispatch upper bound; kappa = max(1, max
  price_c / B_ue rate over every triggerable priced class); **U = ceil(kappa x C) + 144**; W = structural maximum,
  disclosure only.
- **Pots**: pilot 40,000,000, holding the **verification pot V = 5,000,000** (RD; 20 live F0b requests at
  kappa x w_ue <= 250,000 each: L_bill probes 4, MG-1101 contract proof 4, provider-limit checks 6 if a limit is claimed,
  m13 error classes 4, spare 2) [§13.3]; contingency **X = 60,000,000** (owner, set 17:50 before the price receipt;
  exposure **yes; facts: O 48.68 USD for 80 songs, P1 about 1 USD per song (exploratory, PM session 15:58 and 17:43);
  restated 18:03**); dev **D** (F8); evaluation **E_avail = 400,000,000 - 40,000,000 - X - D = 300,000,000 - D**. X is
  never reserved or borrowed; drawn only for a proven pricing-table error, and **any draw halts the whole study** (RD).
- **Formulas** (H1; N = 3, s = 8, r = 2, K = 3):
  - F1 deadline: D_song = 144 x (2 x L99 + 5,000) ms; L99 = source latency p99; 120,000 ms only if the manifest yields
    n = 0; pacing waits count.
  - F2: 2 x L99 ms per request; over it after send = **F2 latency timeout**, a terminal non-answer (in t_a, G1, G2(a)).
  - F3 billing (RD): L_bill = 2 x the largest posting lag over the 4 V probes, rounded up to the report bucket (>= 1
    bucket); no probe visible within 72 h = no-go. A billed check closes only on a report covering t_last + L_bill with
    no held request of its interval; T_b = 24 h after t_last + L_bill, then a **billing pause** (no dispatch, nothing
    halted); a pause over **T_pause = 168 h** halts the running block and ends the study (dev phase: F0b-2/3 BLOCKED,
    not FAIL).
  - F4 token caps: output 432,000; input = sum of proven per-request input bounds at maximum size **on the final
    binary**, logged with binary and schema hashes before the first G1 receipt (H2); trip = driver fault.
  - F5 C rule: grid C_k = k x 50,000 up to the first C_k >= W (W on the final binary); largest C_k <= C_dev with
    n_G(k) >= 120 and G1 pass in both arms, else C_dev with G1 pass, else no-go; at most two G1 receipts; no slack block.
  - F6 money: **n_G = min(P, 10 floor(E_avail / (20U)))**; **g_max = 1 + X / max(20U, 2sU_dev, 16U_pilot, V)** with
    each term stated; 2sU_dev = 16U_dev at s = 8; U_pilot = U.
  - F7 Q9 thresholds: synthetic calibration rule; the log names which may move and which way.
  - F8 dev pot: **D = 2 s r U_dev = 32 U_dev**; U_dev = U at C_dev, the largest C_k with U_k <= (360,000,000 - X) /
    (200 + 2sr) = 300,000,000 / 232, i.e. **U_dev <= 1,293,103**.
- **Recomputed values** (`python -I`, exact): at the edge U = U_dev = 1,293,103: D 41,379,296, E_avail 258,620,704,
  n_G 100 (90 at 1,293,104); 120 pairs need U_dev <= 1,102,941; U 1.50 gives 80 (no-go); pilot reserve 16U <=
  20,689,648; pilot condition 16U + V <= 40,000,000 (U <= 2,187,500, was 2,500,000 without V); idle pilot remainder after
  V >= 14,310,352 (was 19,310,352); g_max 3.32 at the edge, 3.90 if F5 picks U_k <= 1,034,482; V's own term 1 + X/V = 13.
- Floor (owner 14:58 EST, no post-price waiver; exposure "no; facts: none", stated 17:50) [§14]: n_G >= 100 (120
  preferred); n_G < 100 = no-go, money retained. A funding condition at registration, not a guarantee of analysed pairs.
- **Containment level = the block** [§13]: core/extension 20U (10 pairs); pilot 16U; dev round 2sU_dev = 16U_dev; V
  block V. A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum + mU stays within 400,000,000 - X =
  340,000,000, the previous end billed check closed PASS, no study-level halt occurred, and the verified headroom on the
  **one study key** >= mU + kappa x H_unresolved. Dispatch moves kappa x w_ue from R to H; settlement moves B_ue to S
  and returns kappa(w_ue - B_ue) to R.
- **B2 invariant** [§13]: at every reserve, dispatch, settle, hold, release, per pot and globally,
  **kappa(S_p + H_p) + R_p <= Cap_p**; "spent" := kappa(S + H); uncertainty never freed.
- Reconciliation [§13]: (i) unmapped usage field = pricing-table error, stop; (ii) billed(r) <= kappa x B_ue(r) after
  each block's first pair and at block end, closed only under F3; no dispatch while a check is open. Prices re-checked
  before each block; an m17 change invalidating U or kappa = study-level halt (RD). Unbounded price = no-go.

## 6. Order of operations [§23b]
1. Owner literals (17:50; X exposure 18:03) [b136]. **Still owed: legacy L2, L3, L6 (§13)**.
2. **H1 lock** = sha256 of `agents-1210b/b105/part-1-design-v6.5.md` before "## Appendix Z" at the H1 commit, with only
   the ⟨LOCK⟩ fields filled (manifest roots, T_cut, manifest-script and extraction-script hashes, grammar hash, dev seed
   commitment hash, H1 time); 0 OWED or non-literal cells; **before the F0b-4 price receipt** (RD) and before either
   writer's first input.
3. F0b-4 price receipt (dated price per class, kappa or exclusion proofs); V checks (L_bill, MG-1101, pacing receipt,
   provider limit, m13 classes; refusal signal from the pinned documentation).
4. Profile extraction by EL (manifest = all RC1 request-record files under the ⟨LOCK⟩ roots with mtime < T_cut, listed by
   the H1-hashed script; n, p50/p90/p99 of output_tokens and latency_ms only); F1, F2 and L_bill logged. Writers run.
5. C_dev, U_dev, D logged; dev-set log hashed; **dev phase**: rounds of 8 dev briefs x 2 arms; rounds 1-2 funded; round
   3 only if rounds 1-2 left >= 16U_dev of D; **PASS iff one complete round on one binary hash has Q = 1 on >= 2/8 in
   each arm** (every Q = 0 classed, no instrument failure, oracle fails closed on planted negatives); halted or
   incomplete rounds never pass; bug fixes only, each logged; K = 3 reached or D exhausted = F0b-2/3 FAIL = no-go.
6. Final binary: F4 input cap, W and grid end logged. **G1**: 40 synthetic zero-send paths per arm at source profiles;
   PASS iff <= 4/40 terminal non-answer stops per arm (G1 does not screen latency); F5 picks C. Other F0 receipts
   (census, Q9 screen, B2 and v6.5 fixtures, MG-1101) PASS. F0 PASS = eligible to request a pilot only.
7. **H2** (L_bill, F1, F2, F4, W, dev-set log, C_dev, D, C, kappa, U, E_avail, n_G, g_max terms, V close, tool subset,
   Q9 thresholds, Q11 variant, previous-draft policy, pinned API version and refusal signal; each with formula id and
   receipt hashes); seal the pool.
8. **Pilot** (owner-authorised): 16 cells from the pilot stream at the main settings. G2 no-go: 3+ of 8 terminal
   non-answer stops (ceiling, deadline, F2) in either arm; any instrument failure; pooled qualified outside 2..14 of 16.
   **GO is mechanical** (G2 values and receipt statuses only); any post-GO abort is reported with reason and facts seen.
9. **Core**: 10-pair blocks in sealed order up to n_G. 10. **Extension** (option A, owner 17:50): a Q-blind script starts
   further 10-pair blocks while §13 admits 20U, up to P; descriptive, never promoted. 11. Last end record, then Q.

## 7. Stopping and failure rules [§10, §11]
| Stop | Level | Counts as |
|---|---|---|
| Ceiling C | song | terminal non-answer, Q = 0, in t_a |
| Deadline F1 (incl. request in flight) | song | terminal non-answer, Q = 0, in t_a |
| F2 latency timeout after send | song | terminal non-answer, Q = 0 if initiated, in t_a |
| Answer defects (incl. N used, no accepted draft) exhaust 2 repairs | song | assigned-policy failure, Q = 0 |
| Content refusal = pinned API refusal stop_reason only (owner 17:50) | song | assigned-policy failure, Q = 0, no repair |
| Request backstop (144) or F4 cap trip | song | driver fault, Q = 0 if initiated |
| Transport failure or 5xx after send | song | provider-side, Q = 0 if initiated; no resend |
| HTTP 429 on a sent request (RD) | song | provider-side, Q = 0 if initiated; no resend, no key switch |
| Uncertain dispatch | song | held at w_ue until reconciled; never resent; Q = 0 |
| Spend or key refusal; provider outage | block | in-flight Q = 0; uninitiated admin. missing; never rerun |
| External lane block; billing pause past T_pause | block | administrative halt (pause past T_pause also ends the study) |
| Study cancel; any X draw; m17 invalidation (RD) | study | administrative halt; no later block |
- **Retry = none**, pilot and main; spend or key refusal = stop, no key-switch rerun (owner 17:50). **One study key**
  (RD): after a refusal no block starts until the owner raises that key's limit (logged); a key change = new design.
- **Outage** (RD) := a provider status incident covering the dispatch time, or k = 3 consecutive transport/5xx sends
  (script-decided). **Cancel** only for a non-outcome reason, by a person with no Q or per-arm access, logged with who,
  when and why. **Q sealed** until the last end record. **Pacing** (RD): wait before dispatch until rate-limit headers
  show capacity for the request (nothing sent, not a retry); F0b pacing receipt or no-go.
- A cell whose first request is refused with definitive zero-cost no-send evidence (documented error class + absent or
  zero usage + transport receipt + reconciliation by an arm- and Q-blind reconciler, logged) is not initiated; otherwise
  initiated. A halted block is reported truncated, never resumed or refilled.
- No-go (ends this design): census fail; F0b-2/3 FAIL; G1 fail at both C; n_G < 100; any G2 condition; unbounded price;
  no L_bill probe visible in 72 h; pacing receipt fail. BLOCKED (no verdict, money retained): MG-1101 unproven; a dev
  billing pause past T_pause. No second pilot inside this design.

## 8. Analysis [§16-§18]
- Primary: paired difference, **Newcombe (1998) method 10** 95% interval on the **analysed pairs** (core pairs with
  both cells initiated), estimand d\*; counts of complete, half-initiated and uninitiated core pairs printed beside.
- **Exact conditional McNemar** (McNemar 1947; Fagerland et al. 2013) in the primary sentence when min(f, g) <= 2, with
  the one-sided-discordance caveat (method 10 coverage 0.926-0.942 in the study's own simulation, b98 part 2 §3).
- **G3**: t_a = (ceiling + deadline + F2 timeout stops) / arm a cells of the analysed pairs. Fires if t_a > 0.10 in
  either arm, |t_GEN - t_P+| > 5 points, or provider-side stop shares (transport, 5xx, 429) differ by > 5 points. If
  fired: primary kept, per-arm counts, workflow caveat, no categorical claim. If not: "the realized |d\* - d| <= 0.10 <
  0.15, under prefix equivalence and D1-D2 (the study's lemma)". max(t_GEN, t_P+) always printed with per-class counts
  and each t_a's exact one-sided 95% Clopper-Pearson upper limit (0.164 for 10 of 100; 0.157 for 12 of 120).
- Saturation flag: both arms < 0.10 or both > 0.90 = counts and interval only.
- Missingness [§17]: initiated and failed = Q 0; uninitiated, truncated-block and half-initiated members =
  administrative missing with worst/best bounds (Horowitz and Manski 2000), method 10 on each bound table; no MAR claim.
- Sensitivities [§18]: Newcombe method 8; exact McNemar; provider-side stops (incl. 429) as administrative missing with
  bounds; instrument-excluded; ceiling truncation at 0.75C/0.5C (exact only if prefix-equivalence mocks pass);
  extension; missing-pair bounds. No clustering row (owner: no). No ITT rows.
- Secondary: qualified songs per B_ue USD per arm; mechanisms descriptive.

## 9. Reporting rules
- Numbers first ("the difference was X (95% CI a to b)"), then the four cells. Decision-useful difference 0.15-0.20;
  0.10 discussion threshold; precision row at the funded n_G; no equivalence test; an interval containing 0 does not
  show ineffectiveness.
- Per arm beside the primary: initiated pairs; ceiling, deadline, F2 timeout, W-bound, provider/admin missing, 429,
  content refusal, driver fault, instrument, truncated block, N-exhausted attempt, assigned-policy failure, pacing wait,
  billing pause counts; per-arm dev fix counts.
- Planned n_G, realized initiated pairs and §17 bounds if truncated; unused fundable capacity (<= 9 pairs) and
  pool-limited capacity disclosed. g_max with each term. Tax reported separately (outside the cap).
- Limitations L-brief, L-dstar, L-review, L-N, L-profile. Exposure literals verbatim (X: the 18:03 restatement; floor:
  "no; facts: none", stated 17:50) with research's context note beside them [b136]; the paper does not call X or the
  dev-pot option price-blind. Q9 wording only "no scoped reference overlap or injection under the registered rule".
  Listening appendix optional, owner-only (legacy L8).

## 10. Deviations procedure [§23b]
- After H1 any change to an H1 cell is a new design; formulas never change; F1-F3 values never change after the first
  dev dispatch, F4/W after the first G1 receipt; built-route values come only from H1 formulas into H2.
- **Deviation log** (one append-only file, hashed per entry): id; EST time; trigger (§ and rule); what happened; level
  (song, block, study); cells (arm only in the restricted copy); who decided and which facts they had seen; money effect
  (pot, micro-USD); disclosure text. Every block- or study-level halt, billing pause, cancel, X draw, post-GO abort and
  post-H1 correction is an entry.
- Pricing-table error: stop all sends, reconcile, draw X, disclose; the study ends; truncation analysed as registered.

## 11. Review and closure
- Rows close only on non-writer PASS packets [§25] (GM and ZM now in Money; every v6.5 id in one group); ST re-derives
  methods and d\* with own code; Q9R blind; research and PM give separate verdicts; the owner signs [§22].

## 12. Values fixed at lock time
```
H1: sha256 of b105/part-1-design-v6.5.md[1..Appendix Z)@<commit>, timestamp: <TO BE FILLED AT LOCK>
⟨LOCK⟩: manifest roots, T_cut, manifest-script hash, extraction-script hash, grammar hash, dev seed commitment: <TO BE FILLED AT LOCK>
Owner B4o literals (L2 label + reviewer, L3 custodian + salt holder, L6 model id rule + effort): <OWNER, BEFORE LOCK>
F0b-4 price receipt (file hash, date, classes, kappa); V journal close; L_bill: <H2>
L99, F1, F2; dev-set log hash; C_dev, U_dev, D; F4 input cap, W, grid end (binary hash): <H2>
G1 receipts (C_k, U_k, n_G(k), stops per arm); C, U, E_avail, g_max (each term); n_G (P if sealed short): <H2>
Tool subset, Q9 thresholds, Q11 variant, previous-draft policy, pinned API version + refusal signal: <H2>
H2 hash; salt commitment hash: <H2>
```

## 13. Owner rows and what is still owed
- Placed (owner literals, b136): X 60,000,000 (17:50; exposure restated 18:03); dev pot F8 s 8 r 2 (option d); content
  refusal = assigned-policy failure, Q = 0, no repair; K 3; clustering no; onset yes; V3-2 GEN (conditional on census);
  extension A; retry none, refusal = stop, no key-switch rerun; N 3; floor 14:58 with exposure "no; none".
- Exposure field for the 17:50 rows without a separate owner statement: research's fill (RD; design §23).
- **Legacy choices inlined** (b87:1016-1024, status per design §23): L1 arms GEN vs P+ (the v4 0 USD Qwen side table is
  not part of this design, RD); **L2** label Exploratory, public hash before the first paid pilot send, independent
  statistics reviewer named by the owner before freeze (b87:79-87) - **owner literal required**; **L3** custodian = fresh
  PM-started session, owner fallback, PM holds the salt and publishes the commitment (b87:436-451; pool now 178) -
  **owner literal required**; **L6** newest Opus by exact id pinned at freeze, effort as the owner sets (b47 recommended
  low) - **owner literal required**; L7 superseded by the GEN set and fact block; L8 listening optional owner-only; L9
  replaced by §7 (retry none); L10 replaced by H1/H2 order, registration and keys approved separately (B6o); L11 new
  dated 400 USD cap and one study key under 7A.
- Research's reversible defaults (owner may restate before H1): listed in `b105/part-1-v6.5-dispositions.md` (12 items).

## 14. Options not chosen (one line; full text in design Appendix Z, outside H1)
Dev pot (a)/(a')/(b)/(b')/(c)/(c') incl. the 16U pilot pot formula; N = 4; K = 2 or 5; r = 1 or 3; content refusal as
repairable defect or missing; clustering yes; onset rule no; extension B or C; one zero-cost re-run; treatment change;
second pilot.

## 15. Rules still not inlinable
1. The brief **grammar** (F0a-2): written and hashed at lock (⟨LOCK⟩ grammar hash); no text exists yet.
2. The **GEN per-role tool list**: a census output (F0a-1/F0b-1), fixed in H2.
3. The **F16 hard-requirement table** values (per-role ranges, channels, required roles per section) and the **frozen
   GM drum table** of Q8: built-route artefacts frozen by hash before the pilot (b87 §5.3); not yet written.
4. **Q9 reference list R** and calibrated 9c thresholds: H2 values (F7); only the rule and starting values are inlined.
5. **Q10 sidecar fields and NE5' fixtures** (P4:127-158) and the Q11 schema map: cited, not restated here (engineering
   artefacts, frozen before the pilot).
6. **Engineering prerequisites** [§20] and the full **§25 pass conditions**: cited, not restated (reviewer packets).
7. **Legacy L2, L3, L6**: inlined as research proposals, but they are owner literals still owed before H1.
8. The **pinned API refusal signal** (exact field value) and the provider's **rate-limit header names**: from the
   pinned documentation and V receipts (H2), not known now.
