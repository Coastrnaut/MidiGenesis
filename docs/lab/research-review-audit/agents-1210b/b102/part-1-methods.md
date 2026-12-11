# b102 part 1: methods closure plan for b101, X13 split, and the methods side of the 8-role PM challenge (13.R10)

Doc-only research agent, 2026-12-10 (EST). Inputs read: 13.R9 (`MidiGenesis-tmp/r6/r9.md`) §1, §5, §6, §7, §9 in full;
design v5 (`b98/part-1-design-v5.md` in full; parts 2-5 at the cited sections); `b101-v5-redteam.md` in full;
`b82-v3-redteam.md` (partial rows); `b89-v4-vs-r5-conflicts.md` (partial rows). Outcome-blind: no RC1 or exploratory
result, cells.jsonl, MidiGenesis-out content or rulings file was read. Nothing was built, run, spent, registered or
committed; no existing file was edited. One `python -I` stdlib check (m1 boundaries). Labels: **V** verified here
(file:line or arithmetic), **R** reported ruling or prior review, **I** proposal or inference, **U** unknown.
`P1 §n` = v5 part 1 section n; `P2..P5 §n` = the other parts. Every correction below is **I** text for the next draft
of the b98 files (R9 §5: existing files, no competing plan). Nothing here closes a finding: each closes only when its
named reviewer records the named evidence. **B1/B2 block any registration or paid pilot** (R9 §5, R).

## 1. b101 closure plan

### 1.0 Reviewer roles (none is the writer)

Writer = the research design lane that drafts the next b98 revision. Reviewers:
**RT** a fresh red-team session (not the writer, not the b101 session; keeps b101's wording as the test);
**EL** the engineering lead (software acceptance, fixtures, census); **ST** the independent statistics reviewer (P1
§22); **Q9R** the Q9 calibration reviewer (blind to arm outcomes); **CU** the independent custodian (writer logs,
per-arm facts); **PM** the PM session (authority, pots, owner packet, timestamps). A row closes when (a) the v6 text
carries the correction, (b) the named reviewer records PASS against the closure condition, and (c) the row cites both.

### 1.1 B1 numeric guards (R9 §5, adopted as I; frozen in the F0a-2 decision table of M9)

- G1 F0b-4: at most **10%** of the declared synthetic ordinary GEN paths (and of P+ paths) reach C.
- G2 pilot: no-go if **2 or more of 8** songs in **either** arm stop on C (pilot runs at the main C and U).
- G3 main: if ceiling stops exceed **20%** in either arm, or the arms' ceiling-stop shares differ by more than **10
  percentage points**, the primary is retained with per-arm counts, the workflow caveat is stated, and no categorical
  benefit or harm claim is made. No outcome-dependent change of G1-G3.
- P2 §5 gains a **d\*** column (at-cap estimand per scenario) so the cap-induced estimand shift (R: d = 0.10 moving to
  -0.33..+0.36 in `stats_r8_output.txt` 234-258, per b101) is visible beside bias and coverage.

### 1.2 B2 invariant (I), in booked uncached-equivalent micro-USD

All amounts integer micro-USD. For request r: **B_ue(r)** = booked uncached-equivalent charge (every input, cache-read
and cache-write token at the uncached input rate, plus output; classes the key ring books at 0 are counted in full);
**w_ue(r)** = its pre-dispatch upper bound (proven input bound per m12, output at max_tokens), rounded up.
**kappa** = max(1, highest cache-write rate the route can trigger / uncached input rate), from the dated published price
(U now). Then billed(r) <= kappa * B_ue(r) per request (output and cache-read cost no more than in B_ue; every
cache-write token at most kappa times its B_ue price), so the premium is cumulative over **every** request, not one term.

For each pot p (pilot, evaluation, contingency) at **every atomic transition** (reserve, dispatch, settle, hold, release):

> **kappa * (S_p + H_p) + R_p <= Cap_p**, and **sum over p of [kappa * (S_p + H_p) + R_p] <= 400,000,000**

- S_p = sum of B_ue over settled requests of p; H_p = sum of w_ue over dispatched, unresolved requests of p (any
  provisional booked charge of such a request is inside its w_ue, never added twice);
- R_p = sum over started, not definitively terminated cells/pairs/blocks c of (m_c * U - kappa * (S_c + H_c)), the unspent
  reserved capacity, disjoint from S and H (m_c = 1 per cell, 2 per pair, 20 per block); R_p >= 0 always.
- **U** = ceil(kappa * C) + rho, rho = one micro-USD per admissible request of the song (144) plus any per-request fee
  bound, or a mathematically proven tighter cumulative bound. The song stop (B_ue committed + w_ue(next) > C) then gives
  kappa * (S_c + H_c) <= U per cell, so a dispatch only moves capacity from R to H.
- **Start rule**: a pair starts iff the left side + 2U <= Cap_E and the global sum + 2U <= 400,000,000; a block iff
  + 20U. "spent" in P1 §13 := kappa * (S_E + H_E). Capacity is released only on definitive termination; no negative
  entry; no freeing of uncertainty. Reconciliation: billed(r) <= kappa * B_ue(r) checked per settled request; a breach
  is a pricing-table error: stop, draw only the pre-authorised bounded contingency item 1, never repair a reservation.
- External limit: a provider-side key spend limit set to the remaining authorised amount **only if** its scope and latency
  are verified (U now); never claimed as a guarantee without proof. If neither a verified external limit nor this local
  bound can be shown: **no-go**.

### 1.3 m1 arithmetic (V, `python -I`)

n_G = min(150, 10 * floor(E_avail / (20 * U_micro))); with E_avail = 300,000,000: n_G = min(150, 10 * floor(15,000,000 /
U_micro)). Thresholds in whole micro-USD, **truncated**: 150 <= 1,000,000; 140 <= 1,071,428; 130 <= 1,153,846; 120 <=
1,250,000; 110 <= 1,363,636; 100 <= 1,500,000; **90 <= 1,666,666**; 80 <= 1,875,000; 70 <= 2,142,857; 60 <= 2,500,000.
**U = 1,666,666 -> 90; 1,666,667 -> 80; 1,666,700 -> 80** (floor(15,000,000/1,666,700) = 8). v5's "90 at <= 1.6667"
(P1:209-211, P3:37-39) and "70 at <= 2.1428" are replaced by these integers; R7's "1.67 -> 80" was right (R9 §6, R).
Recorded as an R10 correction; R8 is not edited.

### 1.4 Blockers and majors

| ID | Disp. | Correction (section: replacement wording) | Reviewer | Closure condition |
|---|---|---|---|---|
| B1 | ACCEPT | P1 §12 b2: "The pilot uses the main study's C and U and the same N, repair, tool, deadline and stop policies; C is fixed at F0 exit before the pilot and never from pilot data. 16 x U is reserved from the 40 USD pilot pot; the rest stays unspent. Retry: none." P1 §12 b4: "Cap no-go: 2 or more of 8 songs in either arm stop on C." P1 §14 b4 and §21 item 1: G1 text (1.1). P1 §16 b3: G3 text. P2 §5: add d\*. P3 §4 option (b) and P1 §23 "pilot retry" row: deleted. | RT (text), ST (d\*), RT (synthetic representativeness, independent of EL who builds the paths) | v6 diff shows G1-G3 numbers and the d\* column; ST reproduces d\* from the stats_r8 extension model; no "rarely/routinely/severe" left. The F0b-4 G1 PASS itself is an F0 receipt, not this closure. |
| B2 | ACCEPT | P3 §1 U row and "Relations" b1: replace "U = C + the largest premium term" with 1.2 (kappa, U, invariant). P1 §13: "six quantities" (m4), start rule and "spent" per 1.2. P3 §5: item 1 = "a proven pricing-table error only, at most X USD (owner number before registration), inside the 400"; item 2 deleted (holds sit inside reservations by the invariant); item 3 deleted (m3). | EL (implementation), ST (independent arithmetic), RT (adversarial) | Zero-send fixtures pass: premium on every request, concurrent/restart, partial and uncertain dispatch, rounding at the boundary and one micro over, cap refusal; written proof that liability cannot exceed 400,000,000; external-limit status V or explicitly absent. MG-1079/PB-36/MG-1127/NE6' acceptance cites them. |
| M1 | ACCEPT | P1 §2 GEN row: "...plus draft-safe reading. The ordinary validation runs as a harness step after every draft answer, identical to P+ (text, order, acceptance semantics), never as a tool and never on partial drafts; window_check_draft is not in GEN's set." P1 §9 row 6: "harness validation after every draft in both arms; accept-on-check identical". | EL, RT | F0a-1 census lists no validation tool in GEN; mock shows one identical validation per draft in both arms; no primary-oracle feedback in issue text. |
| M2 | ACCEPT W/ AMEND | P4 §1.1: "R holds only synthetic references built independently of the offered GEN handlers' outputs." P4 §1.7: "The screen covers the full finite enumerated parameter space where finite; otherwise a declared bounded domain/grid plus independent collision controls; no exhaustiveness claim for continuous or unbounded seeds." P1 §8/P4 §1.9: "If 9c fairness cannot be shown before freeze, 9c is descriptive in both arms; 9a/9b stay hard. Replay-confirmed GEN-tool coincidences are reported separately, never reclassified in the primary." | Q9R | Calibration report shows R provenance (no handler output), screen domain, fallback decision dated before freeze. |
| M3 | ACCEPT | P1 §7 add: "Each Q10/Q11 failure is classified model-caused or instrument-caused by a frozen rule (instrument = NE5' rebuilds from raw logs but the sidecar or a wire field disagrees or is missing). Per-arm instrument counts are reported. Any pilot instrument failure = no-go. The primary keeps Q = 0 for initiated songs; the instrument-excluded estimate is a descriptive sensitivity with bounds; no relabelling after unblinding." P1 §12, §18 cross-refer. | EL, oracle-independence reviewer (P1 §22) | Rule hashed in the decision table; planted instrument-defect and model-defect fixtures classify correctly. |
| M4 | ACCEPT W/ AMEND | P1 §11/§13: "Before each pair the verified key headroom covers the reserved remainder + 2U; one worker; a dedicated key lane with no other spend. Provider error is not claimed impossible. One wall deadline, fixed before freeze. Reported per arm: provider latency, transport, cancel and key-stop counts. Latency stops use a fixed threshold plus an 'unknown' class (no post hoc median rule). Sensitivity: provider-side stops as administrative missing with bounds, beside the primary, never replacing it." | PM (key lane), EL | Start-rule fixture refuses a pair at headroom one micro short; deadline and latency threshold in the decision table. |
| M5 | ACCEPT W/ AMEND | P1 §12 last b: "A pilot no-go ends this design. Any redesign is a new prospective design with its own F0, independent review and owner decision that lists the pilot facts seen, and a new disjoint pilot; pilots are never pooled. No automatic second pilot. A second pilot is paid only if the owner authorises it within the remaining total; E_avail is then reduced and n_G recomputed; otherwise no spend." | PM | v6 text; owner packet (R9 §8 item 1) carries it. |
| M6 | ACCEPT | P1 §23 heading: "Choices are made in the order of §3 below (principles now; built-route values after F0, before pilot). Each row logs time, the RC1/process facts known, who had access, and direction exposure. RC1 is exploratory design input, not independent confirmation." | RT, PM | Choice log with timestamps exists for every principle before F0b-4 pricing. |
| M7 | ACCEPT | P1 §21 item 2 add: "Both arms' texts come from one template; arm-specific revisions are capped at K per arm (decision table) with equal opportunity; every change logs dev brief id, prompt/schema/handler hash, reason, and 'adapter bug fix' vs 'tuning'. No arm is optimised until a favourable Q." | RT (log audit) | Hashed change log at F0 exit with per-arm counts; RT finds no unlogged or over-cap revision. |
| M8 | ACCEPT | P1 §3 b3 and §5 b3, P5 point 7: "Each cell runs in a fresh isolated workspace with a scoped cache; the clean initial listing on approved scratch paths is hashed; the prior cell's candidates are unreadable; stale or cross-arm receipts are refused; path and hash logged per cell." | EL | Planted prior-cell candidate is inaccessible in a zero-send census fixture; no protected directory touched. |
| M9 | ACCEPT | New P1 §23a "Decision table (F0a-2)": a number or yes/no for G1-G3, pilot band 2..14, cap and instrument no-go, content-refusal rule, main and pilot retry (none), clustering (yes/no, family definition), saturation flag (no category if pooled analysed rate < 0.10 or > 0.90, b82 X1), Q9/Q11 rule, onset rule, deadline, latency threshold, revision cap K, reserve size, previous-draft policy (C-11). Feasibility-dependent values (C, U, kappa, N, tool subset, Q9 thresholds) are fixed before seal and disclosed. Hashed before any brief is written. | RT | Table hash precedes the writer's first input hash; v6 contains no "rarely", "routinely", "severe", "pending". |
| M10 | ACCEPT | P1 §21 item 1: "n_G >= the V4-4 floor chosen before F0b-4." P1 §14 floor b and §23 V4-4: "Floor 100, chosen before pricing. 60 only as the owner's explicit coarse alternative chosen before F0b-4, quoted with half-width about 0.179 (n 60) vs 0.139 (n 100) at D 0.5 (R9 §6, R); never a post-pricing waiver." | PM | Owner floor record dated before F0b-4; no second exception path in v6. |
| M11 | ACCEPT | P1 §3.1: inputs = frozen grammar, F16 table, originality rules, permitted neutral instructions only; full transcript, tool/file-access log and input hashes kept in a permitted restricted store; only a safe receipt published; CU attests. Pool = 150 evaluation + 8 pilot (disjoint stream) + a pre-seal rejection reserve of 20 (fixed before writing) = 178. One random sealed order; core = first n_G; extension blocks follow in that order; replacements only before sealing; never for a started or missing pair. P1 §3 b2: "disjoint" applies to the pilot stream only. | CU | Access log and input hashes match the frozen list; count arithmetic 150 + 8 + 20; seal precedes any pilot. |
| M12 | ACCEPT | P1 §9 row 2: "The frozen F16 hard-requirement table appears verbatim in the fixed system text of both arms." P1 §5 add: "Helpers may suggest; none enforces a constraint absent from that table; no primary-oracle access." | EL | Byte-diff of both arms' fixed text shows the table; planted helper enforcing a hidden range is rejected by the census. |
| M13 | ACCEPT | P1 §14: "n_G = min(150, 10 floor(E_avail / (20 U)))", E_avail = the ring-fenced evaluation pot at registration in micro-USD. "P5's 5 USD is separate and outside; any later probe or re-pilot is a new dated allocation outside the 400 or an explicit reduction of E_avail." | PM | Registration template names E_avail; no hardcoded 300 left. |

### 1.5 Minors

| ID | Disp. | Correction | Reviewer | Closure |
|---|---|---|---|---|
| m1 | ACCEPT | P1 §14 b2, P3 §2 note 1: integer table of 1.3. | ST | Re-run of the boundary script matches 1.3. |
| m2 | COUNTER | Keep blocks of 10 (sealed order, balanced orientation, extension comparability); P1 §14 adds "unused fundable capacity (up to 8 pairs) is disclosed, not rounded up; a non-block core needs a new prospective rule". | ST | Text present; reason accepted by ST. |
| m3 | ACCEPT | One retry rule, one pot: none in pilot and main; P3 §4 (b) and §5 item 3 deleted; any later zero-cost retry needs a prospective rule with zero-token proof and no duplicate reserve. | RT | Single sentence in P1 §11; no second retry pot. |
| m4 | ACCEPT | P1 §13, P3 §1: "Six quantities: billed, booked, C, w, U, W", each defined once. | RT | Grep finds one definition each. |
| m5 | ACCEPT | P1 §3.1 limitation points to a named item "§16 Limitations, L-brief (brief authorship)". | RT | Cross-ref resolves. |
| m6 | ACCEPT | P1 §3.1: "Claude-written briefs may affect the arms differently; direction unknown. Isolation and one grammar limit contamination; they do not guarantee symmetry." | RT | Text. |
| m7 | ACCEPT | P1 §16 b2 end: "The 0.10 margin is a discussion threshold; no equivalence test is registered. An interval containing 0 does not show ineffectiveness." | ST | Text. |
| m8 | ACCEPT | P1 §16: "Decision-useful difference 0.15-0.20; 0.10 discussion only", with the P2 §2/§7 precision grid at the funded n_G. | ST | Grid row for n_G present. |
| m9 | ACCEPT | P1 §1 title: "Typed in-app musical generation assistance (fixed GEN set plus draft-safe reading) vs a strong plan-only comparator, under N = 3 requests per window attempt, on complete 32-bar four-role songs". No "full songs", no "MCP". | RT | Title and question match. |
| m10 | ACCEPT | P1 §16: "When min(f, g) <= 2, the exact McNemar result is shown in the same sentence as the method-10 interval", with the one-sided-discordance coverage caveat; independent goldens (P2 §1). | ST | Golden row with f or g = 0 checked. |
| m11 | ACCEPT | P1 §8/P4 §1.5: thresholds are calibration starting values; name which may move and in which direction; frozen by hash; 9c descriptive fallback decided before the pilot; no outcome-driven change. | Q9R | Calibration log lists each move. |
| m12 | ACCEPT | P3 §3/§6 (MG-1127): w uses a proven bound on the exact serialized provider input (Unicode, JSON, schemas, overhead) with the pinned tokenizer; chars/2 is not safe; a bytes-only bound also needs a documented tokenizer proof. | EL | Worst-case fixtures (dense numeric MGL, non-ASCII brief) never exceed the bound. |
| m13 | ACCEPT | P1 §11 row 5: definitive zero-cost no-send = documented error class + absent/zero usage + transport receipt + authorised reconciliation; HTTP code alone is not enough; anything else is held. | EL | Fixture per class. |
| m14 | ACCEPT | P1 §12, §15, §22: input logs (paths, hashes) for writer, Q9R, cost custodian and extension script; no Q field in any operator decision input. | CU | Logs exist and contain no Q. |
| m15 | ACCEPT | P1 §3: salt commitment (hash) published at freeze; salt revealed after the end record; sealed order never exposed earlier. | CU | Commitment hash in freeze record. |
| m16 | ACCEPT | One terminal-stop list in P1 §11, cited by §10 and P5 §2: ceiling (C, token, request), answer defects exhausted, transport/5xx/timeout after send, uncertain dispatch, budget refusal, deadline, cancel; same in both arms. | RT | P1:157 and P5:48 cite the same list. |
| m17 | ACCEPT | P1 §13: dated published price and caps re-checked before each block (and each request where price can change mid-block); stop if the change invalidates U or kappa; no silent extra liability. | EL, PM | Start-rule fixture stops on a planted price rise. |
| n1 | ACCEPT | Unscored: rename T to GEN in P2 §5 and the stats output header. | ST | Grep. |
| n2 | ACCEPT | Unscored: P4 §3 reason 3 (Q11 overlap with Q1/Q10) labelled I, not a result. | RT | Label. |

### 1.6 b82 and b89 partial or open rows (from b101 §4; closed only by the row's evidence, not by prose)

| Row | Remaining gap | Disposition and correction | Reviewer | Closure |
|---|---|---|---|---|
| b82 X1 | main-block floor/saturation values | ACCEPT: decision-table saturation flag (pooled analysed rate < 0.10 or > 0.90: counts and interval only, "floor (or ceiling) of the endpoint; no comparison possible") plus G1-G3. | RT | M9 table hash; P1 §16 text. |
| b82 M1 | title; max checks per arm; GEN validation | ACCEPT: m9 title; M1 harness validation; P1 §2 adds "at most 3 validations per attempt in both arms, counts reported per arm". | RT | Text plus M1 fixture. |
| b82 M3 | GEN reading gives more information | ACCEPT: decision table lists the fixed fact block (fields, snapshot, clip, hash); contrast label states "GEN has additional song information on request". | RT | Label in P1 §1 and §2. |
| b82 M4 | wall-clock rule, latency class, pilot C | ACCEPT: M4 deadline/threshold/unknown class; B1 pilot at main C. | EL | As M4, B1. |
| b82 M8 | per-arm truncation exposure; instrument failures | ACCEPT: P1 §16 mechanism list adds truncation counts per arm; M3 rule. | RT | Text; M3 fixtures. |
| b82 m2 | rounding to 10 | COUNTER as m2. | ST | m2. |
| b82 m3 | bounds method; driver faults | ACCEPT: P1 §17 "method 10 on each bound table; driver-fault and provider-stop cells per arm beside the primary". | ST | Text and golden check. |
| b82 m4 | arm-linked double halts | ACCEPT: per-arm counts plus M4 sensitivity. | RT | M4. |
| b82 m6 | salt reveal | ACCEPT as m15. | CU | m15. |
| b82 m7 | pool arithmetic | ACCEPT as M11 (150 + 8 + 20). | CU | M11. |
| b89 C-06 | "spent" undefined; items 1-2; item-1 ceiling | ACCEPT as B2. | EL, ST | B2. |
| b89 C-07 | pilot C differs; no-go path | ACCEPT as B1 and M5. | RT, PM | B1, M5. |
| b89 C-08 | U under-bounds premium | ACCEPT as B2 (cumulative kappa bound). | ST | B2 proof. |
| b89 C-11 | previous-draft policy unstated | ACCEPT: decision table states "the repair request includes the previous answer verbatim, the same in both arms" (I; if the code cannot, "excludes" in both, decided before seal). | EL | Fixture asserts identical repair payload shape per arm. |
| b89 C-13 | F0 item 1 vs floor | ACCEPT as M10. | PM | M10. |
| b89 C-14 | "rarely reach" undefined | ACCEPT as G1 and M10. | RT | B1, M10. |

Count to close: 2 + 13 + 17 b101 rows, 2 unscored notes, 10 b82 rows, 6 b89 rows (48 rows; no new IDs).

## 3. X13: what can be fixed now, before F0b-4 pricing, and what waits

**Fix now (I; each needs only design reasoning, not route prices or outcomes; timestamped per M6):**
- Two arms, GEN conditional vs strong P+ — the question cannot depend on what is affordable.
- Equal resource policy and automatic harness validation in both arms (M1) — fairness is price-independent.
- Single paired binary qualified-completion endpoint; uniform Q1..Q11 if Q11 qualifies, B only prospectively — an
  endpoint chosen after pricing invites fitting it to the budget.
- No silent fallback, no RDR substitution — a different question, never a rescue.
- Fixed core primary, Option A extension — the analysis rule must precede knowledge of the funded n.
- Same main and pilot C/U and policies (B1); pilot band 2..14 and G1-G3 numbers; cap and instrument no-go — guards set
  after seeing feasibility would be tuned to pass it.
- All-attempt accounting, the B2 invariant, no routine contingency, retry none, no uncertain resend — safety rules.
- Stop classes (m16), margin and report language (m7, m8, G3) — wording chosen after data is a forking path.
- Writer isolation, grammar, pool 150 + 8 + 20, sealing, salt commitment, custodian and access logs (M11) — they
  must precede any brief; the owner already approved isolation (R).
- Revision cap K and change-log rule (M7) — must hold from the first F0 dev iteration.
- **No-go floor: n_G >= 100, chosen now** so F0 tests it; 60 only as the owner's explicit coarse alternative chosen
  now as well, never a post-pricing waiver (M10) — a floor picked after the price is known is outcome-adjacent.
**Wait for built F0 and independent review, then freeze before the pilot (never from pilot outcomes):**
- Exact C, kappa, U, n_G and E_avail — need dated price and the proven input bound (B2, m12).
- N = 3, or N = 4 in both only if F0 shows N = 3 cannot fit finalisation (requalify n_G) — depends on MG-1101.
- Exact GEN tool subset — depends on the F0a-1 census and the Q9 screen.
- Q9 thresholds and the 9c descriptive fallback — need calibration on the built handlers (M2, m11).
- Q11 variant A or B — needs the wire schema qualified on the candidate build.
- Wall deadline and latency threshold values — need measured route timing on mocks/local plumbing.
- Contingency item-1 ceiling X and the external key-limit status — need owner number and verified provider scope.

## 6. 8-role PM challenge: research and methods side

**Unresolved method risks, ranked (I):**
1. **Feasibility vs ceiling (B1, R9 §6).** P3 §3 reads a useful GEN path at 1.3-2.9 USD at planning prices (I); with
   kappa > 1, U = kappa C pushes n_G below 100 for any C a GEN path rarely reaches. Most likely F0 outcome: no-go or the
   owner's coarse 60. Pressure to lower C or weaken the endpoint must be refused in writing.
2. **B2 provability.** kappa, fees and a verified provider-side limit are U; without a proven bound the study is no-go.
3. **Q9 fairness (M2).** Independent references may still collide with GEN handler output; 9c may fall back to
   descriptive, weakening the injection guard to 9a/9b.
4. **Instrument asymmetry (M3, b82 M8).** GEN's richer lineage raises instrument-failure and truncation exposure; the
   classification rule is untested.
5. **MG-1101 terminal request** still BLOCKED (P5 §1); without it N = 3 is unprovable.
6. **Unequal tuning and forking (M7, M9) and RC1 exposure (M6)** are controlled by logs and disclosure only, not removed.
7. **Precision.** Delta 0.10 is out of reach at any funded n (P2 §7, V there); 0.15-0.20 at n 100; a null is likely
   inconclusive and must be reported as such.
8. **Brief authorship (m6)** limits generalisation to human-written briefs; direction unknown.
9. **Pilot band** passes pooled rates of 0.10 or 0.90 about half the time (P2 §6); the saturation flag is the second guard.
10. **Review independence.** All reviewers are internal; no external peer review is implied (P1 §22).

**R11 must review before sign-off:**
1. The 48-row closure table above, each row with reviewer name, PASS/FAIL and evidence path; reviewer is never the writer.
2. B2: the written invariant proof, kappa source and date, U formula, zero-send adversarial fixture results, external
   limit status; ST's independent arithmetic that liability cannot exceed 400,000,000.
3. B1: G1-G3 in the decision table, the d\* column, and RT's synthetic-representativeness note.
4. The m1 integer thresholds as an R10 correction (R8 untouched).
5. The F0a-2 decision table hash and its timestamp relative to the writer's first input hash.
6. The X13 split as executed: principle and floor records dated before F0b-4, with RC1 facts known per choice.
7. Writer isolation evidence (CU attestation, access log, pool arithmetic, seal, salt commitment).
8. Q9 R provenance and fallback decision; M3 classification rule and fixtures; M8 and M12 census fixtures.
9. MG-1101, MG-1127, MG-1133, MG-1134, MG-1079, PB-36, NE5', NE6', MG-1096 status as receipts, not claims.
10. P5 separation from E_avail and from the 400 (R9 §1, R); no spend, registration or allocation implied by any of the above.

## Summary

- 48 rows planned for closure (B1, B2, M1-M13, m1-m17, 2 unscored notes, 10 b82 and 6 b89 partial rows): 46 ACCEPT
  (3 with amendment), 2 COUNTER (m2 and b82 m2, keep blocks of 10); each with v6 text, a non-writer reviewer, evidence.
- B2 invariant: kappa (S_p + H_p) + R_p <= Cap_p and the global sum <= 400,000,000 micro-USD, U = ceil(kappa C) + rho.
- m1: 90 pairs iff U_micro <= 1,666,666; 1,666,667 and 1,666,700 give 80.
- X13: principles, guards, writer rules and floor 100 fixed now; C/U/kappa, N, tools, Q9, Q11, deadline after built F0.
- Top method risk: no useful GEN path fits U <= 1.50; B1/B2 still block any registration or paid pilot.
