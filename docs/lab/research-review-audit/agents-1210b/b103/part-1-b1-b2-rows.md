# b103 part 1: B1 guards and d*, B2 research side, and the 48 scored rows (13.R12, answering R11 §11, §13.6-13.8)

Doc-only research agent, 2026-12-10 EST. Inputs: R11 §11, §13.6-13.8 in full (rest skimmed); b102 part 1 in full; b101 B1/B2; b98 P1
§12-14, P2 §5, P3 §1, stats_r8.py §5 (read only to avoid copying it). Outcome-blind: no RC1 result, cells.jsonl, MidiGenesis-out or
rulings file read; nothing built, spent, registered, committed or edited. New stdlib script `b103/dstar_r12.py` (seeds 20261210, 20261211)
-> `b103/dstar_r12_output.txt`. Labels: **V** verified here, **R** reported ruling/prior review, **I** proposal/inference, **U** unknown.
Nothing here closes B1, B2 or any row: each closes only with the named non-writer reviewer's PASS and the named evidence (b102 §1.0).

## 1. B1 (R11 §13.6): guards, estimand, d*, pilot, floor
### 1.1 Three resource quantities kept distinct (I wording for P3 §1; replaces b98 P3:8-40 where they differ)

- **W** (structural maximum, disclosure only, never reserved or funded): sum of w_ue at maximum size over every admissible request
  (16 windows x 3 attempts x N = 144 at N = 3, 192 at N = 4; V script §5). **C** (allowance): per-song, integer uncached-equivalent
  micro-USD, equal in both arms, stop when B_ue committed + w_ue(next) > C; fixed at F0 exit before the pilot, never from pilot data.
  **U** (funded bound) = ceil(kappa * C) + rho (b102 §1.2): reservation and n_G basis; kappa * (S_c + H_c) <= U per cell by the stop
  rule; W > C in any useful design; funded capacity counts reservable pairs, never completed pairs (R11 §5, R).

### 1.2 G1: synthetic ceiling-stop guard at F0b-4, each arm (I; frozen in the F0a-2 decision table)
- **Domain.** A synthetic ordinary path = one song run through the arm's complete assigned workflow (16 windows, up to 3 attempts per
  window, up to N requests per attempt, the arm's frozen tool set, the identical harness validation and repair policy, deadline and stop
  list m16) on the exact candidate binary, zero-send, against a mock provider. Briefs come from the dev stream of the frozen F16 grammar
  (never the sealed pool or the pilot stream). Mock answers follow declared usage profiles (per-request input and output token counts,
  repair rates, tool-call counts per attempt), each profile's source logged under M6. "Ordinary" excludes planted fault and adversarial
  fixtures (those belong to B2 and m13).
- **Denominator.** n_syn = 40 initiated paths **per arm** (I default; the integer is set in the decision table before F0b-4 pricing), the
  same 40 brief/profile specifications in both arms where the spec is arm-neutral. Every initiated path stays in the denominator whatever
  its stop class.
- **Numerator.** Paths whose terminal stop is the ceiling rule (B_ue committed + w_ue(next) > C), including stops triggered by the w bound
  when the actual answer would have fitted; W-bound and other stops reported beside it.
- **Rule.** PASS iff cap-stops <= floor(0.10 * n_syn) = **4 of 40 in GEN and 4 of 40 in P+**. Either arm over: F0 no-go for that C (R11
  §4: "both arms"; R10 omitted P+, R).
- **Representativeness.** RT (not EL, who builds the paths) records PASS/FAIL on whether the profiles cover the declared domain; no
  exhaustiveness claim.
- **Why 10% matters (V, script §1).** In any model, d* - d = L_P - L_T with 0 <= L_a <= c_a (L_a = share of songs that would succeed
  uncapped but stop on C; c_a = arm a's cap-stop share), so **|d* - d| <= max(c_T, c_P)**. Representative G1 therefore bounds the estimand
  shift near 0.10; the bound transfers only as far as the synthetic profiles do.

### 1.3 G2: pilot no-go and pooled band (I; R11 recommends 2..14 of 16)
No-go, each checked on all 16 initiated cells (no exclusion, no retry): (a) 2 or more of 8 songs in **either** arm stop on C; (b) any
instrument failure (M3 rule); (c) pooled qualified count outside **2..14 of 16** (cap-stopped and instrument cells count Q = 0).
**Verdict: ACCEPT 2..14** (R11 recommendation; already V4-1 in b98 P1:308, R). Operating characteristic (V, script §2, 20,000 reps, arms
equal p, latent pair correlation r 0/0.5/0.8): P(in band) is 0.19-0.23 at p 0.05 or 0.95, 0.47-0.49 at p 0.10 or 0.90, 0.79-0.86 at p 0.20
or 0.80, >= 0.994 at p 0.50. The band only catches gross saturation; the main-study saturation flag (§1.4) stays the second guard. A no-go
ends this design (M5); **no automatic second pilot**; any redesign is a new prospective design with its own F0 and owner decision.

### 1.4 G3: the main-study guard and the estimand stated exactly (I)
- **Estimand (assigned workflow).** delta_Q = P(Q_GEN = 1) - P(Q_P+ = 1) over the sealed brief population, where Q_a is the
  qualified-completion indicator (Q1..Q11 as frozen) of the song produced by arm a's **complete assigned workflow** (its C, U, N, tool
  set, harness validation, repair policy, deadline and m16 stop list). Every terminal stop, the ceiling included, scores Q = 0. Primary:
  all initiated pairs of the fixed core n_G (option A). This is the at-cap quantity d*, not the uncapped d; the paper must say so.
- **Reported beside it.** Initiated pairs; per-arm ceiling-stop, W-bound, provider/administrative-missing (M4 sensitivity with bounds),
  instrument (M3) and truncation counts (b82 M8).
- **Rule.** If ceiling stops exceed 20% of initiated songs in either arm, or the arms' shares differ by more than 10 percentage points:
  primary retained with per-arm counts, workflow caveat stated, no categorical benefit/harm claim.
- **Saturation flag.** Pooled analysed qualified rate < 0.10 or > 0.90: counts and interval only, "floor (ceiling) of the endpoint; no
  comparison possible". No equivalence claim anywhere (m7). No outcome-dependent change of G1-G3.

### 1.5 Independent d* reproduction (V for the model; I for its relevance)
New code, different model from b98 (Gaussian copula instead of b98's mean-preserving lognormal split): per pair, outcome latents with
correlation r in {0, 0.5, 0.8} (discordance falls as r rises); log cost = log m_a + 0.55 * (rho_a Z_a + sqrt(1 - rho_a^2) e_a) with
cost/outcome dependence rho in {0, +-0.6} same-sign and arm-opposite; C = 1; four cost levels (mT/mP 0.40/0.30 to 1.00/0.70); nominal d =
0.10 (pT 0.50, pP 0.40) and d = 0 (0.45/0.45); 60,000 pairs per row, 120 rows. Results (`dstar_r12_output.txt` §1):

All 120 rows: d* - d from -0.325 to +0.083 (at d = 0.10, d* from -0.225 to +0.160). G1 met in both arms (30 rows, cap shares about
0.05 GEN / 0.01 P+): -0.046 .. +0.011. G1 failed, G3 not flagged (30; about 0.10 / 0.05): -0.093 .. +0.040. G3 flagged (60; GEN 0.34-0.51):
-0.325 .. +0.083. The identity |d* - d| <= max cap share held on all 120 rows (within MC error; the algebraic residual printed per row is <= 5.6e-17). The
largest shifts come from arm-opposite dependence (GEN successes costly, P+ failures costly) and do not shrink with r. This independently
reproduces b101's point (b98 output 234-258 gave d* -0.33..+0.36, R) by a different route: cost/outcome dependence under the ceiling, not
uncapped quality, can decide the sign. ST must still repeat it (closure below).

### 1.6 Identical pilot, reserve, floor
- **Pilot = one 16-cell block** (8 pairs) at the main C, U, N, tool set, deadline, repair and stop policies; retry none; reserve 16U
  before the first dispatch; **16U <= 40,000,000 micro-USD iff U <= 2,500,000** (V script §4). At floor 100 (U <= 1,500,000) the reserve
  is <= 24,000,000 and >= 16,000,000 stays unspent; at 120, <= 20,000,000. The remainder is never transferred to the evaluation pot
  automatically.
- **Floor.** Research recommends n_G >= **100, 120 preferred** (U <= 1,500,000 or <= 1,250,000 at E_avail 300,000,000, b102 §1.3, V); it
  **awaits the owner's dated decision before F0b-4 pricing** (R11 §5: recommendation, not approval). Coarse 60 only if the owner picks it
  before pricing, with its precision disclosed. **No post-price waiver**: a U above the floor's threshold is no-go (retain the money, or a
  new prospective design).

### 1.7 What closes B1, and who produces it
| # | Evidence | Producer | Reviewer (non-writer) |
|---|---|---|---|
| 1 | v6 text: G1-G3 numbers, §1.2 domain/denominator, band, estimand, W/C/U, pilot, floor rule; no "rarely/routinely/severe" | writer | RT PASS |
| 2 | Decision-table (F0a-2) hash with n_syn, thresholds, band, saturation flag, timed before the writer's first input | writer + PM | RT, PM timestamp |
| 3 | Independent d* reproduction under the registered rule (own code; may use b103 as a second check) | ST | ST record, RT reads |
| 4 | Same-ceiling mock: pilot and main harness configs hash-equal on C/U/N/tools/deadline/repairs/stops | EL | RT |
| 5 | **F0b-4 G1 receipt**: candidate binary digest, dated price table, C, kappa, U, n_syn per arm, per-path stop class and B_ue, cap-stops <= 4/40 in **each** arm, zero-send proof | **EL** (exact candidate, zero-send) | RT representativeness PASS; PM records |
| 6 | Owner floor record dated before item 5's price date | owner via PM | PM |
Correction to b102 §1.4 row B1: "The F0b-4 G1 PASS itself is an F0 receipt, not this closure" is withdrawn. Per R11 §13.6, item 5 is part
of B1 closure. B1 blocks F0 exit, registration and the prospective pilot.

## 2. B2: research side
### 2.1 S wording (R11 says R10 misstated it: confirmed, with one further correction)

V `b102/part-1-methods.md` §1.2: S_p = "sum of B_ue over settled requests of p" and B_ue(r) = "booked uncached-equivalent charge (every
input, cache-read and cache-write token at the uncached input rate, plus output; classes the key ring books at 0 are counted in full)". So
S is **not billed**; R11 is right and R10 §4 was wrong (R). Further correction (I): the word "booked" clashes with P3 §1's "booked" (the
key ring's charge at cache rates, 0 for unbilled classes). Replacement text:

> **B_ue(r)**: the uncached-equivalent charge of request r in integer micro-USD, computed from r's reported token usage
> with every input, cache-read and cache-write token at the uncached input rate and output at the output rate, rounded
> up; classes the key ring books at 0 are included in full. It is neither billed nor the key ring's booked amount.
> **Settled** = definitive terminal state with reported usage; until then the request sits in H at w_ue.
> **S_p** = sum of B_ue(r) over settled requests r of pot p. **H_p** = sum of w_ue(r) over dispatched, unsettled requests.
> **billed** stays separate (reconciliation only): billed(r) <= kappa * B_ue(r) is checked per settled request.

m4's "six quantities" becomes eight with one definition each: billed, booked, B_ue, C, w_ue, U, W, kappa.

### 2.2 Containment level: one level, the block (I recommendation)
- Reservation unit = **block**: m = 20 U (10 pairs) for core and extension blocks, m = 16 U for the pilot block. A block starts iff Cap_p minus
  [kappa(S_p + H_p) + R_p] >= m U and the global sum + m U <= 400,000,000.
- Pairs and cells reserve nothing: inside the block, dispatch moves kappa * w_ue from R_block to H, settlement moves w_ue out of H, B_ue
  into S and kappa * (w_ue - B_ue) back to R_block. The cell ceiling (stop rule) keeps each cell within U, so a started block can always
  finish its 10 pairs. Definitive block end releases R_block; unresolved H stays encumbered. b102's "m_c = 1 per cell, 2 per pair, 20 per
  block" is replaced (R11: no 2U/1U added again).
- Why block, not pair: the sealed order, balanced orientation and m2 all work in blocks; with block reservation a started block cannot
  stop mid-way for money, so no partial block enters the analysis. Cost: up to 9 pairs of unreserved capacity at the end (m2, §3.3),
  disclosed. Pair-level would also be safe but needs a second rule for block completion; one level is simpler to prove.

### 2.3 What changes at N = 4 (V counts; I consequences)
Max requests per song 144 -> **192**; rho (1 micro per request plus per-request fee bound) 144 -> 192 micro-USD plus fees; W x 4/3;
fixtures and dispatch-count tests must cover 192 and no stale "144" may remain; the G1 synthetic paths are regenerated at N = 4; b82 M1's
"at most 3 validations per attempt" becomes "at most N"; C probably rises for a useful path, so U and n_G are recomputed (the m1 table
applies to the new U); N changes in **both** arms only, decided before seal, never from pilot data; MG-1101's terminal request covers the
N-th request.

### 2.4 Contingency inside the 400 and the provider limit
- Pots: pilot 40,000,000; contingency X (owner number before registration; b98 default 60,000,000, R); evaluation E_avail = 400,000,000 -
  40,000,000 - X. The operating pots' invariant runs against 400,000,000 - X, so X is never reserved for ordinary work, never used for
  pair completion and never borrowed.
- X is drawn only for a **proven pricing-table error** (billed > kappa * B_ue on a settled request): stop all sends, reconcile, disclose.
  A breach above X with no verified external limit is uncovered liability: therefore before registration every priced class (input,
  output, cache read, each cache-write duration, per-request or tool fees, rounding) must have a dated published price inside kappa; an
  **unbounded price contract is no-go** (R11 §13.6, R).
- Provider limit = **defence in depth only**: a dedicated key/workspace spend limit at the remaining authorised amount, used only after
  its scope (key, workspace or organisation-shared with other lanes), enforcement latency (in-flight overshoot) and refusal-vs-429
  behaviour are verified with a dated receipt. Status **U**. Never a substitute for the local transaction (MG-1079 FR-002 durable journal,
  reserve before send, fail closed). B2 closure stays with EL (fixtures), ST (arithmetic) and RT (adversarial), PM for pots; research
  supplies this text and reviews wording only.

## 3. The 48 scored rows and 2 notes (b102 §1.4-1.6)
### 3.1 Header count (V)

b102's summary says "48 rows planned for closure (B1, B2, M1-M13, m1-m17, 2 unscored notes, 10 b82 and 6 b89 partial rows)", which lists
50 items under "48". Exact statement: **48 scored rows** = 32 from b101 (2 blockers, 13 majors, 17 minors) + 16 inherited partial rows (10
b82: X1, M1, M3, M4, M8, m2, m3, m4, m6, m7; 6 b89: C-06, C-07, C-08, C-11, C-13, C-14), **plus 2 unscored notes** (n1, n2) = **50 tracked
lines**. Dispositions of the 48: 43 ACCEPT, 3 ACCEPT WITH AMENDMENT (M2, M4, M5), 2 COUNTER (m2, b82 m2). The "Count to close" line in
b102 §1.6 should read "(48 scored rows plus 2 unscored notes = 50 lines; no new IDs)". This matches R11 §2 and §13.8 ("50 tracked lines",
R).

### 3.2 Closure evidence per row (each = v6 text + named PASS + cited evidence; prose alone closes nothing)
| Row | Closure evidence (beyond the v6 text) | Reviewer |
|---|---|---|
| B1 | §1.7 items 1-6 | RT, ST, PM |
| B2 | §2 text; zero-send fixture set of R11 §13.6; ST written liability proof; provider-limit receipt or "absent" | EL, ST, RT, PM |
| M1, M8, M12 | census: no validation tool in GEN, one identical validation per draft in both arms; planted prior-cell candidate unreadable; byte-diff shows the F16 table, hidden-range helper rejected | EL (M1 also RT) |
| M2, m11 | Q9 calibration report: R provenance (no handler output), declared domain, dated 9c fallback; log of each threshold move | Q9R |
| M3 | hashed classification rule; planted instrument- and model-defect fixtures | EL, oracle-ind. reviewer |
| M4 | start-rule fixture one micro short refuses; deadline and latency threshold in decision table | PM, EL |
| M5, M13 | v6 text and owner packet item; registration template names E_avail (§2.4) | PM |
| M6 | timestamped choice log, every principle dated before F0b-4 pricing | RT, PM |
| M7, M9 | hashed per-arm change log at F0 exit, revisions <= K; decision-table hash precedes writer's first input hash | RT |
| M10 | owner floor record dated before F0b-4 (§1.6) | PM |
| M11, m14, m15 | CU attestation, access and input logs (no Q field), 150 + 8 + 20 = 178, seal before pilot, salt commitment hash in freeze record | CU |
| m1, m2 | boundary script re-run matches b102 §1.3; COUNTER text with **up to 9 pairs** (§3.3) | ST |
| m3, m4, m5, m6, m9, m16 | one retry sentence; one definition each of eight quantities (§2.1); cross-ref; symmetry wording; title; one stop list at P1:157 and P5:48 | RT |
| m7, m8, m10 | margin text; precision grid row at funded n_G; golden with f or g = 0 | ST |
| m12, m13, m17 | worst-case tokenizer fixtures; no-send class fixtures; planted price-rise stop | EL (m17 also PM) |
| n1, n2 (unscored) | grep T -> GEN; I label on P4 §3 reason 3 | ST, RT |

**Inherited 16 rows** (R11 §13.6: "All independent closure"; a cross-reference closes nothing on its own):

| Row | Own residual gap | Closure evidence specific to the row | Reviewer |
|---|---|---|---|
| b82 X1 | floor/saturation numbers | decision table carries the 0.10/0.90 flag and G1-G3 (§1.4) | RT |
| b82 M1 | title, checks per arm, GEN validation | m9 title + M1 fixture + "at most N validations per attempt, counts per arm" (§2.3) | RT |
| b82 M3 | GEN reads more | fixed fact block listed in decision table; contrast label "GEN has additional song information on request" | RT |
| b82 M4 | wall clock, latency class, pilot C | M4 fixture + same-ceiling mock (§1.7 item 4) | EL |
| b82 M8 | truncation exposure, instrument | per-arm truncation counts in §1.4 report list + M3 fixtures | RT |
| b82 m2 | rounding to 10 | as m2, with the corrected bound 9 | ST |
| b82 m3 | bounds method, driver faults | method-10 golden on a bound table; driver-fault cells per arm in P1 §17 | ST |
| b82 m4 | arm-linked double halts | per-arm double-halt count + M4 sensitivity row | RT |
| b82 m6 | salt reveal | m15 commitment hash; reveal after end record | CU |
| b82 m7 | pool arithmetic | M11 count 178 | CU |
| b89 C-06 | "spent", items 1-2, item-1 ceiling | §2.1 definitions; item 2 deleted; owner number X recorded (§2.4) | EL, ST |
| b89 C-07 | pilot C, no-go path | §1.6 pilot = main C; M5 text | RT, PM |
| b89 C-08 | U under-bounds premium | ST proof that kappa covers every priced class on every request | ST |
| b89 C-11 | previous-draft policy | decision-table line + fixture asserting identical repair payload shape per arm | EL |
| b89 C-13 | F0 item 1 vs floor | M10 owner record | PM |
| b89 C-14 | "rarely reach" | G1 receipt numbers (§1.7 item 5) | RT |

### 3.3 m2 counter: 9, not 8 (V)
Unused fundable pairs = floor(E/(2U)) - n_G with n_G = 10 floor(E/(20U)) (below the 150 pool cap). With y = E/(20U), this is floor(10y) -
10 floor(y), which takes every value 0..9. Script §3 at E = 300,000,000: U = 1,363,637 gives 109 fundable, n_G 100, **9 unused**; U =
1,666,667 gives 89 vs 80, 9 unused. So the m2 text reads "unused fundable capacity (up to **9** pairs, less than 20U) is disclosed, not
rounded up"; b102 §1.5 "up to 8" is wrong. Pool-limited capacity above 150 pairs (U <= 1,000,000) is disclosed separately, not as
"unused".

### 3.4 v6 plan (what changes, in order; I)
1. Fix the counts and wording carried from b102 (§3.1, §3.3, §2.1 "booked", B1 closure scope §1.7).
2. Draft the F0a-2 decision table (G1 n_syn and 4/40 per arm, band 2..14, saturation flag, G3, retry none, previous-draft policy, K,
   deadline/latency placeholders, floor placeholder awaiting owner); hash it **before** any writer input.
3. P3 money rewrite: eight quantities, B2 invariant at block containment, N-dependent rho, contingency X, provider-limit status U,
   unbounded-price no-go.
4. P1 corrections: B1, M1-M13, minors, estimand text (§1.4), pilot block (§1.6).
5. P2: d* column (b98 model) plus a pointer to b103 as a second model; ST's own reproduction later.
6. P4 endpoint: M2, M3, m11. P5: m16 citation.
7. Refresh the b76 register per R11 §13.6 (drop prior retry O-07, public registration/seal language, L-11 salt reveal wording, old
   references; add no-main/no-pilot retry, salt commitment before pilot and reveal after end, Q9/Q11/F0).
8. Non-writer review by group, each PASS cited per row: money (B2, M4, M13, m3, m4, m12, m13, m17, C-06, C-08) EL/ST/RT/PM; guards (B1,
   M5, M9, M10, m2, m7, m8, X1, b82 m2, C-07, C-13, C-14) RT/ST/PM; endpoint (M2, M3, m10, m11, b82 M8, b82 m3) Q9R/oracle-independence
   reviewer/ST; arm fairness (M1, M7, M8, M12, m6, m9, m16, b82 M1/M3/M4/m4, C-11) EL/RT; writer isolation (M11, m5, m14, m15, b82 m6/m7)
   CU; timing (M6) RT/PM; notes n1/n2 ST/RT.
9. Runtime receipts (F0b-4 G1, B2 fixtures, provider-limit status) after F0 is built; these are engineering-produced.

## Summary
- B1: G1 = cap-stops <= 4 of 40 declared synthetic ordinary paths in **each** arm; G2 band 2..14/16 accepted; G3 + saturation flag; estimand = at-cap d*.
- Independent script: d* - d from -0.325 to +0.083, |d* - d| <= max cap share proven, shift <= 0.046 where G1 held; closure needs EL's F0b-4 both-arm receipt + ST d*.
- Pilot = one 16U block at main C/U/N (16U <= 40,000,000 iff U <= 2,500,000); floor 100/120 awaits owner, no post-price waiver, no second pilot.
- B2: S = uncached-equivalent charge of settled requests, not billed (R11 right; drop "booked"); one containment level = block; N = 4 -> 192 dispatches.
- Contingency X inside the 400, unbounded price = no-go, provider limit defence in depth only (U). Rows: 48 scored + 2 notes = 50 (43/3/2).
- m2: unused fundable capacity is up to 9 pairs, not 8. Nothing here closes a row; each needs its named non-writer PASS.
