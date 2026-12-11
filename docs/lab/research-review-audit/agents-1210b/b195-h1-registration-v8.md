# b195: H1 registration draft v8 for the 400 USD study (GEN vs P+, F16), design v7.1 with the owner's choices

Doc-only research draft, 2026-12-10 (EST). **Draft, not the registration**: it hashes, seals, allocates and spends
nothing. Replaces b191 v7 (not edited). Sources: design `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` (cited [§n]); change lists
`b105/part-1-v6.8-changes.md`, `b105/part-1-v6.9-changes.md`, `b105/part-1-v7.0-changes.md` and
`b105/part-1-v7.1-changes.md`; readiness check `b164-v6.7-h1-readiness.md`; Q9-Q11 rule and case files
`q9-q11/q9-rule-v3.md`, `q9-cases-v3.md`, `q10-rule-v2.md`, `q10-cases-v2.md`, `q11-rule-v2.md`, `q11-cases-v2.md`
(changes in `q9-q11/q9-q11-v2-changes.md` and `q9-q11/q9-v3-changes.md`); owner literals `b136-h1-literals.md` (17:50
EST answers to b132; X exposure restated 18:03 EST; L2, L3, L6 at 18:19 EST; L6 confirmed 18:23 EST, "Keep medium";
OS-1..OS-4 accepted 18:40 EST; OS-5..OS-9 accepted 18:49 EST) [b136]; effort
note `b149-effort-vs-U.md`; legacy owner choices `b87-study400-design-v4.md` (cited b87:line); endpoint rules
`b98/part-4-endpoint.md` (cited P4:line). Outcome-blind: no run output, cell file, RC1 result or rulings file read. All
money in integer micro-USD; upper bounds on U rounded down. Where this text and v7.1 differ, v7.1 governs; this text adds no rule the design lacks.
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
- Label (legacy L2, owner 18:19 EST "Accept as proposed (Rec.)"): **Exploratory** (estimates with 95% intervals; no p
  value, alpha or verdict words in the abstract). Statistics reviewer = a fresh independent Claude review session with
  no access to the design's writers (the ST note writers b113 and b126 excluded, OS-3), its session id fixed in the H1
  lock block (named before the freeze = H1, OS-1); the PM starts it before H1 with a start message holding only the
  design path, the reviewed section list and the b103 and b113 comparison paths, and no design writer contacts it
  [§22, b183-G2]; it acts as ST. Before H1, ST reviews the design's counterparts of
  v4 sections 3-7 and its comments and dispositions are committed in the H1 commit; Annexes F and G are read before H2
  (OS-7, owner 18:49 EST) [§22]. The H1 and H2 hashes are published on a public timestamped registry before
  the first paid pilot send (OS-2); publication is approved separately, and without it no pilot send happens [§23].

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
- Matched [§9]: model, id, effort, sampling, thinking identical (legacy L6, owner 18:19 EST "Newest Opus, effort
  medium"; "Keep medium", 2026-12-10 18:23 EST, with the G1/dev no-go risk explained, b149): newest Opus, exact id pinned in the H1 lock
  block; **effort medium set explicitly in every request of both arms; adaptive thinking in both arms**; confirmed by
  the F0b-5 documentation receipt, else no-go (OS-6, owner 18:49 EST); system text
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
- **Grammar writer** = research, before H1, from the F16 table, the originality rules and the F16 form only (inputs
  logged); research writes no brief; RT, not the grammar's writer, checks it before H1 [§3.1, b183-G1].
- **Dev seed**: 32 random bytes fixing DW's grammar choices for the 8 dev briefs; made before H1 and held by the PM
  (as the salt); its sha256 is the lock-block dev seed commitment hash; DW receives it as a logged input; the PM
  reveals it in the H2 record and CU checks it against the lock-block value [§3.1, §26, b183-G3]. DW receives the 32
  raw bytes as a file, never hex text, and every hash of the seed is over those raw bytes [§3.1, b194-N2]. The PM's
  seed log records exactly one draw; a second draw voids the seed and is disclosed (before H1 in the H1 record, then
  one replacement draw in a new log (RD); after H1 a deviation entry, the voided seed is never used) [§3.1, b194-N3].
- Pre-seal checks (copying, artist imitation, grammar); failures replaced from the reserve, logged; reserve exhausted:
  pilot stream filled first, evaluation pool sealed short (P replaces 150, disclosed); no brief written after [§3.1].
- One salted sealed order; core = first n_G briefs, extension after; salt commitment in the H2 record, revealed
  after the end record; sealed arm-order rotation; sealing after H2, before any pilot [§3]. Custodian and salt holder
  (legacy L3, owner 18:19 EST "Accept as proposed (Rec.)"): custodian = a fresh PM-started session, its session id in
  the H1 lock block (OS-5, owner 18:49 EST), owner fallback (logged as a deviation entry, OS-4); the PM holds the salt and publishes its commitment.
- Clustering: **no** (owner 17:50); pairs independent [§18].

## 4. Endpoint
- Form F16 [§4]: 4 roles (named in the F16 hard-requirement table, §15 item 3; drums on channel 10), 4/4, 32 bars in 2-3 sections of 8 or 16 bars, 16 eight-bar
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
- **Q9** "no scoped reference overlap or injection under the registered rule", decided by `q9-rule-v3.md` and
  `q9-cases-v3.md` (sha256 of each in the H1 lock block; a change after H1 is a new design) [§6, §8]: 9a the oracle
  rebuilds the brief-only, note-empty initial state (a leftover note, a structure taken from a listed file, or a hidden
  native chord/motif snapshot fails); 9b no request, tool description, inlined block or snapshot contains material of
  the injection list R_inj (file bytes or a sha256-identified track block, any 16 consecutive notes of a listed track,
  or a note list that would fail 9c against R_inj); tool results are tested the same way, except that a match the logged
  call reproduces on the pinned handler is a GEN-replay coincidence (sensitivity row, not a 9b failure); R_inj holds R,
  the planted sources, the dev fixtures and the MG-060 reference as produced by the pinned final binary; 9c overlap alarm
  against the frozen synthetic reference list R (onset-group events on a sixteenth grid; exact run >= 16 or near run
  >= 24 with at most one mismatch in any 12 consecutive events, or coverage >= 50% by filtered-in runs of length >= 8;
  triviality filter; drums excluded by the sealed role map, reported only); starting values may move only upward, on
  synthetic calibration, before H2, and are frozen in H2 (F7); 9d arm-neutral tool screen on the final binary before H2.
  **Fallback (automatic)**: if Q9R has not recorded PASS on Q9-1, Q9-2 and Q9-3 before H2, 9c is descriptive in every
  cell of both arms and 9a/9b stay in Q; the H2 record states the branch; nobody chooses it and no owner words are
  needed (q9-rule-v3 §12; design §8). Never "original" or copyright clearance.
- **Q10** note lineage, decided by `q10-rule-v2.md` and `q10-cases-v2.md` (sha256 of each in the H1 lock block) (design §7): origins `model_direct`, `model_selected_tool`, `deterministic_expansion`
  qualify; `native_autonomous`, `silent_fallback` and status unattributed do not; NE5' rebuilds the final SMF multiset
  independently from accepted answers, delivered tool results and the declared transforms.
- **Q11** route-appropriate model-answer integrity, decided by `q11-rule-v2.md` and `q11-cases-v2.md` (sha256 of each in the
  H1 lock block; failing stop list fixed there at H1): every required window's accepted answer links to a
  successful, non-truncated wire result (stop reason not max_tokens/length/context-exceeded/refusal); no offline musical
  fill; no contradiction with any role outcome the route writes; a truncation recovered by a later accepted answer does
  not fail (reported).
- Q10/Q11 failures classed model- or instrument-caused by the frozen rule (q10-rule-v2 §6, q11-rule-v2 §8): a missing
  wire record is instrument-caused; an exporter defect is model-caused with a product-defect flag; `ambiguous`, the
  instrument flag and `halt` are scoring and reporting labels only. Primary keeps Q = 0; any pilot instrument-caused
  failure = no-go (G2(b)), and the rule files add no other no-go [§7]. Under variant B, Q10 keeps its own rule. An **initiated** song with missing output, receipt or log scores Q = 0; an uninitiated cell is
  administrative missing; "initiated" is the only boundary term [§6].

## 5. Money (all inside 400,000,000, usage before tax (RD))
- Quantities [§13]: billed (reconciliation only); booked (bookkeeping, never a cap input); B_ue(r) = uncached-equivalent
  charge from reported usage plus every non-token fee, rounded up; **C** = per-song allowance in B_ue units, equal in
  both arms, stop when B_ue committed + w_ue(next) > C, B_ue committed = settled B_ue plus w_ue of every unsettled (held
  or uncertain) request of the cell; w_ue(r) = proven pre-dispatch upper bound; kappa = max(1, max
  price_c / B_ue rate over every triggerable priced class); **U = ceil(kappa x C) + 144**; W = structural maximum,
  disclosure only.
- **Pots**: pilot 40,000,000, holding the **verification pot V = 5,000,000** as a sub-pot summed into the pilot pot's
  journal and **retained** (its block end releases nothing), so the pilot start test itself enforces 16U + V <=
  40,000,000 (RD; 20 live F0b requests at
  kappa x w_ue <= 250,000 each: L_bill probes 4, MG-1101 contract proof 4, provider-limit checks 6 if a limit is claimed,
  m13 error classes 4, spare 2; the L_bill probes go first and the V end check uses their L_bill) [§13.3]; contingency **X = 60,000,000** (owner, set 17:50 before the price receipt;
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
    halted); a pause over **T_pause = 168 h** is a **study-level halt** (dev phase: F0b-2/3 BLOCKED, not FAIL).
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
  Second 120-pair bound (b149): when F5 step (1) runs at U_k < U_dev, D stays at its C_dev value, so 120 pairs need
  U_k <= floor((300,000,000 - D)/240); at kappa 1: C_dev 1,250,000, U_dev 1,250,144, D 40,004,608, bound 1,083,314,
  largest grid step C_k 1,050,000 (U_k 1,050,144). Effort enters none of U, kappa, D, n_G or g_max [§14.1].
- Floor (owner 14:58 EST, no post-price waiver; exposure "no; facts: none", stated 17:50) [§14]: n_G >= 100 (120
  preferred); n_G < 100 = no-go, money retained. A funding condition at registration, not a guarantee of analysed pairs.
- **Containment level = the block** [§13]: core/extension 20U (10 pairs); pilot 16U; dev round 2sU_dev (= 16U_dev at s = 8); V
  block V. A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum + mU stays within 400,000,000 - X =
  340,000,000, the previous end billed check closed PASS, no study-level halt occurred, and the verified headroom on the
  **one study key** >= mU + kappa x H_unresolved. Dispatch moves kappa x w_ue from R to H; settlement moves B_ue to S
  and returns kappa(w_ue - B_ue) to R.
- **Journal lock** (RD) [§13]: one writer per path; a killed holder's lock ends with its process or is treated as stale
  once its recorded process id is not alive; the journal is replayed before the next check, dispatch or block start;
  an unreadable journal is a study-level halt. Fixtures: disk full, corrupt journal, killed child, counter overflow,
  each a halt with no send [§21 item 3].
- **B2 invariant** [§13]: at every reserve, dispatch, settle, hold, release, per pot and globally,
  **kappa(S_p + H_p) + R_p <= Cap_p**; "spent" := kappa(S + H); uncertainty never freed.
- Reconciliation [§13]: (i) unmapped usage field = pricing-table error, stop; (ii) billed(r) <= kappa x B_ue(r) after
  each block's first pair and at block end, closed only under F3; no dispatch while a check is open. Prices re-checked
  before each block; an m17 change invalidating U or kappa, from the F0b-4 receipt on (V and dev phase included) =
  study-level halt (RD); kappa and U are never recomputed at a new price. Unbounded price = no-go.

## 6. Order of operations [§23b]
1. Owner answers (17:50; X exposure 18:03; L2, L3, L6 18:19; L6 confirmed 18:23; OS-1..OS-4 18:40; OS-5..OS-9 18:49)
   [b136]; each OS-5..OS-9 line copied into its lock-block field (the b136 line beginning `OS-n =`; H1 is refused
   while any is unfilled); statistics reviewer and custodian sessions
   started (both by the PM); model id read from the provider's models overview (by EL, page saved and hashed; RT and PM
   check it); grammar written by research and checked by RT; dev seed made and committed by the PM; manifest and
   extraction scripts written by EL and committed (RT checks the manifest script); manifest roots made by the design's
   roots rule as EL's committed roots record, and RT's roots-completeness check PASS [§21 item 1, b194-C1]; ST's
   pre-H1 review, comments and dispositions file [§23b, b183-G1, G2, G3, G5, G6].
2. **H1 lock** under the design's byte rule [§23a]: the git blob of `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` at the H1 commit
   (`git cat-file blob`, LF, no CR byte), bytes from 0 up to and excluding the first byte of the line
   "## Appendix Z (not hashed)" (so ending with the LF of the blank line before it); only the lock-block values filled
   (manifest roots, T_cut, manifest-script and extraction-script hashes, grammar hash, dev seed commitment hash, model
   id, statistics reviewer session id, statistics review file hash, custodian session id, q9-rule, q9-cases, q10-rule,
   q10-cases, q11-rule and q11-cases hashes, OS-5 to OS-9 owner words, owner-words record, H1 time); 0 cells without a literal; **before the F0b-4
   price receipt** (RD) and before either writer's first input. The H1 commit and log line are made by research; RT
   recomputes the hash and checks every value against its source, and the PM checks every value it did not make
   [§23a, b183-G4]; roots copied from EL's roots record, chosen by no one [§23a, b194-C1]. The H1 record lists the git
   author and committer of every design commit and states "the PM wrote no design text" against that list, noting
   that one shared git identity does not tell sessions apart [§25, b194-N1]. Log line (exact):
   `H1 = sha256(git cat-file blob <commit>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <64 lowercase hex>`.
3. F0b-4 price receipt (dated price per class, kappa or exclusion proofs); V checks (L_bill probes first, MG-1101,
   rate-limit headers, provider limit, m13 classes); documentation receipt (refusal signal, effort medium and adaptive
   thinking for the pinned id, status feed or none).
4. Profile extraction by EL (manifest = all RC1 request-record files under the ⟨LOCK⟩ roots with mtime < T_cut, listed by
   the H1-hashed script, written by EL [§20, §21 item 1, b183-G5]; roots = the roots rule's (class, root) pairs: the
   key ring's lane, lane O, lane P1 and every further exploratory lane under the 7A per-lane key rule, reruns included,
   root "none" for a class with no record before T_cut [§21 item 1, b194-C1]; fields read output_tokens, latency_ms and effort; published: n, p50/p90/p99 of the first two
   and the count per effort value, no filter); F1, F2 and L_bill logged. Writers run.
5. C_dev, U_dev, D logged; pacing receipt evaluated at C_dev; dev-set log hashed; **dev phase**: rounds of 8 dev briefs
   x 2 arms; rounds 1-2 funded; round 3 only if rounds 1-2 left >= 2sU_dev (= 16U_dev at s = 8) of D; **PASS iff one complete round on one binary hash has Q = 1 on >= 2/8 in
   each arm** (every Q = 0 classed, no instrument failure, oracle fails closed on planted negatives); halted or
   incomplete rounds never pass; bug fixes only, each logged; K = 3 reached or D exhausted = F0b-2/3 FAIL = no-go.
6. Final binary: F4 input cap, W and grid end logged. **G1**: 40 synthetic zero-send paths per arm at source profiles;
   PASS iff <= 4/40 terminal non-answer stops per arm (G1 does not screen latency); F5 picks C. Other F0 receipts
   (census, Q9 screen, B2, v6.5 and v6.6 fixtures, MG-1101) PASS; pacing re-evaluated at the chosen C. F0 PASS =
   eligible to request a pilot only.
7. **H2** (L_bill, F1, F2, F4, W, dev-set log, C_dev, D, C, kappa, U, E_avail, n_G, g_max terms, V close, tool subset,
   Q9 thresholds and Q9 branch, Q9 reference-list hash, Q11 variant, previous-draft policy, pinned API version, refusal signal, effort and thinking
   confirmation, status feed, ST's Annex F and G comments file, salt commitment; each with formula id and receipt
   hashes); seal the pool; H1 and H2 hashes published (L2, OS-2; no pilot send before).
8. **Pilot** (owner-authorised): 16 cells from the pilot stream at the main settings. G2 no-go: 3+ of 8 terminal
   non-answer stops (ceiling, deadline, F2) in either arm (OS-8, differs from steer §8); any instrument failure; pooled qualified outside 2..14 of 16.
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
| External lane block | block | administrative halt |
| Billing pause past T_pause | study | administrative halt; no later block (dev phase: BLOCKED) |
| Study cancel; any X draw (RD); m17 invalidation from the F0b-4 receipt on (RD); journal unreadable or inconsistent on replay (RD) | study | administrative halt; no later block |
- **Retry = none**, pilot and main; spend or key refusal = stop, no key-switch rerun (owner 17:50). **One study key**
  (RD): after a refusal no block starts until the owner raises that key's limit (logged); a key change = new design.
- **Outage** (RD) := a status-feed incident covering the dispatch time, read by the driver script from the
  machine-readable feed named in the F0b-5 receipt (void if none exists), or k = 3 consecutive transport/5xx sends
  (script-decided). **Outage restart** (RD): the next block starts only after >= 24 h, no open feed incident and the
  start and headroom rules hold, all logged by the script; not within 168 h = study-level halt. **Cancel** only for a
  non-outcome reason, by a person who has seen no Q value and no per-arm count of any kind (the GO packet's per-arm stop
  shares go to the owner and the custodian only; the PM stays eligible), logged with who, when and why. **Q sealed** until the last end record. **Pacing** (RD): wait before dispatch until rate-limit headers
  show capacity for the request (nothing sent, not a retry); F0b pacing receipt or no-go.
- A cell whose first request is refused with definitive zero-cost no-send evidence (documented error class + absent or
  zero usage + transport receipt + reconciliation by an arm- and Q-blind reconciler, logged) is not initiated; otherwise
  initiated. A halted block is reported truncated, never resumed or refilled.
- No-go (ends this design): census fail; F0b-2/3 FAIL; G1 fail at every C tried (<= 2); n_G < 100; any G2 condition; unbounded price;
  no L_bill probe visible in 72 h; pacing receipt fail (at C_dev or at the pre-H2 re-evaluation); effort medium or
  adaptive thinking not confirmed for the pinned id (OS-6). Sequencing, not a no-go: until the H1 and H2 hashes are
  published (separately approved), no pilot send happens [§23 L2, OS-2]. BLOCKED (no verdict, money retained): MG-1101 unproven; a dev
  billing pause past T_pause. No second pilot inside this design.

## 8. Analysis [§16-§18]
- Primary: paired difference, **Newcombe (1998) method 10** 95% interval on the **analysed pairs** (core pairs with
  both cells initiated), estimand d\*; counts of complete, half-initiated and uninitiated core pairs printed beside.
- **Exact conditional McNemar** (McNemar 1947; Fagerland et al. 2013) in the primary sentence when min(f, g) <= 2, with
  the one-sided-discordance caveat (method 10 coverage 0.926-0.942 in the study's own simulation, b98 part 2 §3).
- **G3** (OS-9, stricter than steer §8): t_a = (ceiling + deadline + F2 timeout stops) / arm a cells of the analysed
  pairs. Fires if t_a > 0.10 in
  either arm, |t_GEN - t_P+| > 5 points, or provider-side stop shares (transport, 5xx, 429) differ by > 5 points. If
  fired: primary kept, per-arm counts, workflow caveat, no categorical claim. If not: "the realized |d\* - d| <= 0.10 <
  0.15, under prefix equivalence and D1-D2 (the study's lemma)". max(t_GEN, t_P+) always printed with per-class counts
  and each t_a's exact one-sided 95% Clopper-Pearson upper limit (0.164 for 10 of 100; 0.157 for 12 of 120).
- Saturation flag: both arms < 0.10 or both > 0.90 = counts and interval only.
- Missingness [§17]: initiated and failed = Q 0; uninitiated, truncated-block and half-initiated members =
  administrative missing with worst/best bounds (Horowitz and Manski 2000), method 10 on each bound table; no MAR claim.
- Sensitivities [§18]: Newcombe method 8; exact McNemar; provider-side stops (incl. 429) as administrative missing with
  bounds; instrument-excluded (ambiguous Q10/Q11 failures counted as instrument here only); ceiling truncation at 0.75C/0.5C (exact only if prefix-equivalence mocks pass);
  extension; missing-pair bounds. No clustering row (owner: no). No ITT rows.
- Secondary: qualified songs per B_ue USD per arm; mechanisms descriptive.

## 9. Reporting rules
- Numbers first ("the difference was X (95% CI a to b)"), then the four cells. Decision-useful difference 0.15-0.20;
  0.10 discussion threshold; precision row at the funded n_G; no equivalence test; an interval containing 0 does not
  show ineffectiveness.
- Per arm beside the primary: initiated pairs; ceiling, deadline, F2 timeout, W-bound, provider/admin missing, 429,
  content refusal, driver fault, instrument, truncated block, N-exhausted attempt, assigned-policy failure, pacing wait,
  billing pause counts; per-arm dev fix counts; the profile source's effort value counts (L-profile).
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
- Rows close only on non-writer PASS packets [§25] (every v6.5, v6.6, v6.7, v6.8, v6.9, v7.0 and v7.1 id in one group; greps run over the scanned
  part, the H1 bytes minus §25); ST (the L2 statistics reviewer) re-derives methods and d\* with own code; Q9R blind;
  research and PM give separate verdicts; the owner signs [§22].

## 12. Values fixed at lock time
```
H1 = sha256(git cat-file blob <commit>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <AT LOCK>
Lock block: manifest roots, T_cut, manifest-script hash, extraction-script hash, grammar hash, dev seed commitment hash, model id (+ models-overview page hash and time), statistics reviewer session id, statistics review file hash, custodian session id, q9-rule hash, q9-cases hash, q10-rule hash, q10-cases hash, q11-rule hash, q11-cases hash, OS-5 to OS-9 owner words (each the b136 line beginning `OS-n =`), owner-words record (path and commit), H1 timestamp: <AT LOCK>
Owner literals: every §23 owner cell a whole b136 line (16 cells: the lines of b136's 17:50 (with 18:03), 18:19 and 18:40 code blocks); the 18:49 block's OS-5..OS-9 lines fill the lock block, its T1-T6 line is outside the design; L6 confirmation "Keep medium" 18:23 EST; design §23
F0b-4 price receipt (file hash, date, classes, kappa); V journal close; L_bill: <H2>
L99, F1, F2; dev-set log hash; C_dev, U_dev, D; F4 input cap, W, grid end (binary hash): <H2>
G1 receipts (C_k, U_k, n_G(k), stops per arm); C, U, E_avail, g_max (each term); n_G (P if sealed short): <H2>
Tool subset, Q9 thresholds and Q9 branch (primary, or automatic fallback with "no Q9R PASS on Q9-1..Q9-3 before H2"), Q9 reference-list hash, Q11 variant, previous-draft policy, pinned API version + refusal signal, effort and thinking confirmation, status feed (or none): <H2>
ST Annex F and G comments and dispositions file hash: <H2>
H2 hash; salt commitment hash: <H2>
```

## 13. Owner rows
- Placed (owner literals, b136): X 60,000,000 (17:50; exposure restated 18:03); dev pot F8 s 8 r 2 (option d); content
  refusal = assigned-policy failure, Q = 0, no repair; K 3; clustering no; onset yes; V3-2 GEN (conditional on census);
  extension A; retry none, refusal = stop, no key-switch rerun; N 3; floor 14:58 with exposure "no; none"; L2, L3, L6
  (18:19, below); L6 confirmed 18:23 EST ("Keep medium") with the G1/dev no-go risk explained (b149); OS-1..OS-4
  (18:40, "Accept all four (Rec.)": the freeze = H1; both hashes published before the first paid pilot send; ST
  excludes earlier statistics-note sessions; owner custody fallback logged as a deviation entry).
- Research-added, accepted by the owner at 18:49 EST (b136, one line each; H1 refused until each line is recorded in its
  lock-block field): OS-5
  custodian session id fixed in the H1 lock block; OS-6 the F0b-5 no-go when effort medium or adaptive thinking is not
  confirmed; OS-7 the statistics review before the freeze restored from the accepted v4 proposal (b87:85-87); OS-8
  G2(a) "3+ of 8 terminal stops" differs from steer.md §8 (">= 2 of 8 ceiling stops"; 2+ ends 34% of designs at p
  0.10, 3+ ends 7.5%); OS-9 G3 at 0.10 and 5 points is stricter than steer §8 (20%, 10 points; steer's values are the
  minimums).
- Exposure field for the 17:50 and 18:19 rows without a separate owner statement: research's fill (RD; design §23);
  at 18:23 the facts known also include b149's explanation.
- **Legacy choices inlined** (b87:1016-1024, status per design §23): L1 arms GEN vs P+ (the v4 0 USD Qwen side table is
  not part of this design, RD); **L2** (owner 18:19, verbatim): "Accept as proposed (Rec.)": label Exploratory;
  statistics reviewer = a fresh independent Claude review session with no access to the design's writers, named before
  the freeze; its hash published before the first paid pilot send ("its hash" = the H1 and H2 hashes and "the freeze"
  = H1: OS-2 and OS-1, owner-accepted 18:40 EST); **L3** (owner 18:19, verbatim): "Accept as proposed (Rec.)":
  custodian = a fresh PM-started session, owner fallback; PM holds the salt; **L6** (owner 18:19, verbatim): "Newest
  Opus, effort medium": exact model id pinned at the freeze; effort medium; "Keep medium", 2026-12-10 18:23 EST, with
  the G1/dev no-go risk explained (b149); L7 superseded by the GEN set and fact block; L8 listening optional owner-only; L9
  replaced by §7 (retry none); L10 replaced by H1/H2 order, registration and keys approved separately (B6o); L11 new
  dated 400 USD cap and one study key under 7A.
- Research's reversible defaults (owner may restate before H1): listed in `b105/part-1-v6.5-dispositions.md` (12 items)
  plus the v6.6 defaults in `b105/part-1-v6.6-changes.md` (V retained, outage restart, status feed, cancel eligibility);
  v6.7 adds no reversible default (`b105/part-1-v6.7-changes.md`); v6.8 adds none (`b105/part-1-v6.8-changes.md`); v6.9 adds none
  (`b105/part-1-v6.9-changes.md`); v7.0 adds none: its actor choices are design text (`b105/part-1-v7.0-changes.md`);
  v7.1 adds one: after a pre-H1 second seed draw, one replacement draw in a new seed log (b194-N3,
  `b105/part-1-v7.1-changes.md`).

## 14. Options not chosen
- In design Appendix Z (outside H1): dev pot options a, a', b, b', c, c' (r = 1) incl. the 16U pilot pot formula;
  effort low; N = 4; extension B or C; second pilot.
- In the owner packet `b132-owner-packet-v6.4.md` (b199e6f17) only, not restated in the design: K = 2 or 5; r = 3;
  content refusal as repairable defect or missing; clustering yes; onset rule no; one zero-cost re-run; treatment
  change.

## 15. Rules still not inlinable
1. The brief **grammar** (F0a-2): written by research, checked by RT and hashed at lock (⟨LOCK⟩ grammar hash); no text
   exists yet.
2. The **GEN per-role tool list**: a census output (F0a-1/F0b-1), fixed in H2.
3. The **F16 hard-requirement table** values (per-role ranges, channels, required roles per section) and the **frozen
   GM drum table** of Q8: built-route artefacts frozen by hash before the pilot (b87 §5.3); not yet written.
4. **Q9 reference list** (R and R_inj, whose MG-060 row comes from the final binary) and calibrated 9c thresholds: H2
   values (reference-list hash, F7 with the Q9 branch); the rule and cases are fixed in H1 by hash (q9-rule-v3,
   q9-cases-v3).
5. **Q10 sidecar fields and NE5' fixtures** (P4:127-158) and the Q11 schema map: cited, not restated here (engineering
   artefacts, frozen before the pilot); the Q10 and Q11 rules and cases are fixed in H1 by hash (q10-rule-v2,
   q10-cases-v2, q11-rule-v2, q11-cases-v2).
6. **Engineering prerequisites** [§20] and the full **§25 pass conditions**: cited, not restated (reviewer packets).
7. The **pinned API refusal signal** (exact field value), the provider's **rate-limit header names**, the effort and
   thinking field names and the status feed: from the pinned documentation and V receipts (H2), not known now.
8. The **lock-block values** (model id, reviewer and custodian session ids, hashes, T_cut, statistics review file hash,
   the six Q9-Q11 rule and case file hashes, OS-5..OS-9 owner words): filled at the H1 commit.
