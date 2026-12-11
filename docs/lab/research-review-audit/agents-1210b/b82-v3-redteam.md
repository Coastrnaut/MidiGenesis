# B82: blind red team of the 400 USD study design v3 (b75)

Date: 2026-12-10 (EST). Doc-only research agent, independent red-team lane. Inputs read: `b75-study400-design-v3.md`
(whole) and `b81-mg1141-1142-acceptance.md` (sections 1-2.5, for Q11). b54 was read only after every finding below was
written (section 5). b70 and b47 were not read. No outcome, result file, cells status, RC1 output or rulings §55 was
read. Nothing was built, run against the product, or spent. No existing file was edited.

Severity: **blocker** = must change before freeze, or the study can spend its money on a misleading or empty answer;
**major** = changes what the primary means or whether the study is funded; **minor** = wording, consistency or
reporting.

Counts: **1 blocker, 9 major, 13 minor.**

---

## 1. Recomputations

### 1.1 Newcombe method 10 goldens: confirmed

Standard-library implementation of the 6.1 text (Wilson limits without continuity correction; phi numerator
max(eh - fg - n/2, 0) when eh > fg, else eh - fg; phi = 0 when the margin product is 0; z = 1.959964), run with
`python -I`:

| Row (e, f, g, h) | Method 10 | Method 8 (plain phi) |
|---|---|---|
| (20, 12, 2, 16) | 0.056156 to 0.329207 (matches v3) | 0.061805 to 0.324162 (matches v3) |
| (35, 14, 0, 1) | 0.146074 to 0.417462 | 0.157320 to 0.414872 |
| (1, 98, 0, 1) | 0.917087 to 0.991643 | 0.917406 to 0.991584 |
| (27, 0, 0, 27) | -0.035070 to 0.035070 | 0.000000 to 0.000000 |
| (54, 0, 0, 0) | -0.066414 to 0.066414 | same |
| (0, 30, 0, 0) | 0.839468 to 1.000000 | same |
| (2, 97, 1, 0) | 0.872116 to 0.985366 | same |
| (20, 12, 2, 16) at z = 1.644854 | 0.079009 to 0.310462 | |

v3 names the §36 rows but states expected values only for the first row (minor m9).

### 1.2 Pre-run probability table (6.5): reproduced

The 6.5 model is specified well enough to re-run: per pair, T-only = (D + diff)/2, P+-only = (D - diff)/2,
both = neither = (1 - D)/2; 10,000 replicates; seed 20261210; categories with delta = 0.10. The RNG draw scheme is not
specified (I used one `random.Random(20261210)` stream, one uniform per pair, cells in the order both, T-only,
P+-only, neither), so byte equality is not expected. All 18 rows agree with v3 to within 0.01 in every column, and
the median half-widths agree to within 0.001. Example: D 0.20, diff 0, n 130 gave 0.00 / 0.02 / 0.45 / 0.50 / 0.02 /
0.00, half-width 0.077 (v3: 0.45 / 0.51). The reading text of 6.5 matches the table ("0.10 shown with 0.3-0.7": table
gives 0.34-0.74 above 0 or above delta; "0.15 with 0.65-0.99": 0.66-0.99).

Extra rows (same code; not in v3), used in finding M9:

| D | diff | n | Above d | Above 0 | Within | Unresolved | Below 0 | Below d | Half-width |
|---|---|---|---|---|---|---|---|---|---|
| 0.20 | 0 | 60 | 0.00 | 0.02 | 0.03 | 0.92 | 0.02 | 0.00 | 0.113 |
| 0.20 | 0.10 | 60 | 0.02 | 0.37 | 0.01 | 0.60 | 0.00 | 0.00 | 0.110 |
| 0.30 | 0.10 | 60 | 0.02 | 0.28 | 0.00 | 0.70 | 0.00 | 0.00 | 0.134 |
| 0.40 | 0 | 130 | 0.00 | 0.03 | 0.01 | 0.94 | 0.03 | 0.00 | 0.108 |
| 0.40 | 0.10 | 70 | 0.02 | 0.25 | 0.00 | 0.73 | 0.00 | 0.00 | 0.144 |
| 0.50 | 0 | 70 | 0.00 | 0.03 | 0.00 | 0.95 | 0.02 | 0.00 | 0.161 |
| 0.50 | 0.10 | 70 | 0.03 | 0.21 | 0.00 | 0.77 | 0.00 | 0.00 | 0.160 |
| 0.50 | 0.15 | 130 | 0.13 | 0.56 | 0.00 | 0.31 | 0.00 | 0.00 | 0.117 |

Base-rate check: the 6.5 model fixes both marginals near 0.5. Moving the "both qualified" share to 0.02 or 0.10 at the
same D changes the half-width by at most 0.003 (D 0.20, n 70: 0.110 and 0.109 against 0.105 at base 0.5 with the same
code). Results depend on D, not on the base rate, so parametrising by D is sound. The open question is the size of D
(M9).

### 1.3 n formula (4.5): arithmetic confirmed

n = 10 x floor(300 / (10 x pair cost)): low 2.275 gives 131.9, so n = 130; mid 3.791 gives 79.1, so n = 70; high 7.582
gives 39.6, so no-go. All three match the table. See M6 for the check rule, which the illustration does not apply, and
m2 for the rounding.

---

## 2. Blocker

### X1. No guard against a floor or ceiling in Q; at the floor the primary reads "within plus or minus delta"

Where: 5.2, 6.5, 7.2, 7.3.

Problem: Q needs all ten (with Q11, eleven) components on a complete 32-bar, 4-track song written entirely by the model
in 16 windows, with no native fill, and with a strict length rule (Q5: nothing after bar 32). Nothing in the design
checks before the main block that either arm can produce Q = 1 on the paid model. The pilot shows no Q value (7.2,
7.3, 8.2), and L40/NE7'' check only that fields are non-null and that a planted failure fails. If the pooled
qualification rate is near 0 (an oracle that is too strict, or a route that cannot finish), the main block spends 300
USD and produces a table near (0, 0, 0, n). Method 10 then gives about plus or minus 0.066 at n 54 (golden row
(54, 0, 0, 0) with the cells swapped) and about plus or minus 0.05 at n 70. That falls in "within plus or minus delta",
a category that reads as "no difference of 0.10 or more", when it really means "neither arm ever qualifies". The same
happens near Q = 1 for both arms. The design has no rule against it.

Fix:
1. Add to the 7.3 trigger a **sign-free pooled feasibility check** computed by the oracle on the pilot: the pooled
   qualified count over both arms (no per-arm value, no sign) must lie within a pre-set band, for example at least 2 and
   at most 14 of 16 pilot songs. Outside the band: no-go, or a recorded fix to the route or oracle followed by a new
   pilot. A pooled count reveals no direction. State it as an exception to "no Q value" in 7.2 and 8.2.
2. In 6.5: no category is assigned when the pooled analysed qualification rate is below 0.10 or above 0.90. The text
   then reports counts and the interval and says "floor (or ceiling) of the endpoint; no comparison possible".
3. Add the matching rows to the 6.5 probability table.

---

## 3. Majors

### M1. The contrast is not the owner's question as titled; T is structurally limited inside N = 3

Where: 1.1, 1.3, 1.5, 2.2, 2.3 rows 3 and 6, 2.5 option A.

Problem:
- 1.3 quotes the owner's comparison "versus the same plan-only workflow". P+ is not that workflow: it gets automatic
  harness checking with the full issue text after every draft, and it gets the song facts inlined (row 3). In effect P+
  receives the check tool's output without asking for it.
- With N = 3 and the MG-1101 final turn inside N, T has at most two tool turns per attempt. With option A, T's readers
  duplicate at least the inlined `score_summary`, and any read uses a turn that could have been a check. So T gets at
  most as many checks as P+, and fewer whenever it reads. Under these rules the expected direction favours P+ for
  structural reasons. A negative or null estimate would then be read as "tools do not help", when it measures "the model
  choosing when to read and check, versus a harness that always checks".
- The title fixes the words "typed musical tools". 1.5 says that a harness-only set (option A, harness readers,
  rv:1663-1668) is called "read-only song tools". The title then contradicts 1.5.

2.2 already labels the contrast honestly, but the label does not reach the title, the research question or the
abstract rule (6.4).

Fix: (a) Put the contrast label into 1.1, 1.3 (as the operational form, under the verbatim quote) and 6.4: "model-chosen
reading and checking through a tool loop, versus automatic check feedback, at 3 requests per attempt". (b) Make the
title follow the option V3-2 decides (option A: "read-only song tools"). (c) State in 2.3 the maximum number of checks
per attempt for each arm (P+: 2 with feedback plus a final; T: at most 2, fewer per read). (d) Consider N = 4 in both
arms so that T can read once and still check twice, and put that choice to the owner as V3-4.

### M2. An accepted draft is final in P+ but not in T

Where: 2.2 (P+ "if a draft is accepted it is final"; T has the MG-1101 final turn), 2.3 row 6, 5.5 byte-equality
field.

Problem: when T's `window_check_draft` accepts a draft, T still needs a turn to emit the answer. That turn costs a
request and can change the accepted draft. P+ stops at acceptance. This asymmetry runs against T on both cost and
correctness, and the byte-equality field only describes it after the fact.

Fix: in T, when `window_check_draft` accepts, the harness takes the checked draft as the window's answer (accept on
check), with the same final-turn rule as P+. If engineering cannot do this, name it in the contrast label (M1) and add
the per-arm count of "accepted check, different final" to 5.5 as a named mechanism measure. [engineering confirms] as
E20.

### M3. "Song facts at window start" is not defined, so the information each arm has is not fixed

Where: 2.3 row 3 ("at least the `score_summary` content"), 2.4 matched-request rule, E13.

Problem: if P+ gets only the summary, T can read notes, harmony and motifs of earlier windows that P+ never sees, so
the arms differ in information as well as in access mode. If P+ gets everything T can read, T's readers are redundant
and the treatment reduces to check timing. "At least" leaves this open until engineering answers. That decides what
delta_Q estimates.

Fix: freeze the inlined block exactly: which reader outputs, of which snapshot, with which size clip, and with the hash
of the block per window in the matched-request test. Record the choice as part of owner choice 7, with the
consequence stated: either "T has the same information, available on request" or "T has more information".

### M4. Ceilings come from maxima of 8 pilot songs per arm; the token and wall-clock ceilings follow the same rule

Where: 3.1, 3.2 item 1, 3.4.

Problem (the question "does stop = failure bias toward the cheaper arm"): yes, by construction. Stops fall on the arm
whose per-request cost is higher (T: tool definitions on every request, tool results in context, larger inputs, tool
execution time). v3 makes this part of the estimand, which is legitimate, but how often stops happen depends on a tail
estimated from 8 songs per arm. With M the maximum of 16 pooled pilot songs, a future song of the dominant arm exceeds
M with probability around 1/9 if that arm owns the tail. 1.5 x M lowers that, by an amount that depends on the
unknown tail. The input-token and wall-clock ceilings use "the same rule on their own pooled pilot maxima". Wall-clock
also moves with provider latency and time of day, which is noise unrelated to tools that still scores Q = 0. Meanwhile
C = min(W, max(F, 1.5 x M)) deliberately stays below W, the dry-run worst case that "can never bind", even when W is
affordable.

Fix: (a) Set C = min(W, 30). When W <= 30, a USD stop is then impossible, and the estimand is "equal maximum
resources" with no USD stop at all. The start rule and the contingency already protect money. (b) Set the token
ceilings from the route's structural bound (16 windows x 3 attempts x N requests x 3000 output tokens; input bounded by
the context limit) where affordable. Otherwise use 3 x the pooled pilot maximum, not 1.5 x. (c) Set the wall-clock
ceiling at least 3 x the pooled pilot maximum, and classify a wall-clock stop whose cause is provider latency (median
call time over B) as provider-side under 6.7. (d) Report ceiling stops per arm and ceiling type in the trigger output
as pooled counts only.

### M5. The ceiling-curve sensitivity is "exact" only if the route stops on booked crossing, and only USD is re-scored

Where: 3.2 item 2, 3.3, E15, E16.

Problem: 3.2 claims re-scoring at 0.5 x C and 0.75 x C is exact because the ceiling is hidden. That holds only if the
route stops a song exactly when cumulative booked USD crosses C. The project reserves budget before a request (durable
reservation; `uncertain` requests "booked at their reservation", 3.3). A route that refuses a request whose
reservation (3000 output tokens at the uncached rate) would exceed the remaining allowance stops earlier than booked
crossing. Re-scoring on booked crossing would then score some songs 1 that the route at that ceiling would have
stopped. Only the USD ceiling is re-scored. A song that would have hit a lower token ceiling is not.

Fix: E15 must state the stop rule exactly (booked crossing, or reservation before the request). The 3.2 re-scoring must
use the identical rule on the per-request log (E16 must carry the reservation per request). Re-score each ceiling type
by the same fraction, or state that only USD is re-scored.

### M6. The 4.5 check rule makes almost any right-skewed pilot no-go

Where: 4.5 ("Check: n is also computed with u_a = 1.5 x the largest eligible pilot charge of arm a, and the smaller n
is used").

Problem: n is an average-cost calculation (E / mean pair cost). The check replaces the mean with 1.5 x the maximum of
8 pilot songs. Song cost is right-skewed (repairs, tool loops). With a mean of 1.3 USD and a pilot maximum of 3 USD in
each arm, the check gives u = 4.5 per arm, a pair cost of 9, 300 / 9 = 33 and no-go. The main rule would fund 110
pairs. The illustration table does not apply the check, so the stated "about 70-130 pairs" is not what the rules
produce. The "1.5 x largest eligible charge" of 13.R3 is a per-song ceiling rule (as 3.4 uses it), not a mean
allowance. The tail is already covered by the 60 USD contingency and the start rule of 4.7.

Fix: drop the check, or replace it with a mean-based conservative check (for example u_a = pilot all-attempt mean plus
1 SD, or a 90% upper confidence limit of the mean), and recompute the illustration with the rule actually used.

### M7. Q10 (and Q1, Q2) are not independent of the product as written

Where: 5.2 Q1, Q2, Q10; 5.3; E10.

Problem: Q10 traces every exported note to an accepted model answer in the wire log. Answers are MGL (or another
schema) and become notes through the product's compiler, ingest and merge. An oracle that calls the product compiler to
make that mapping is not independent. The wire log and end record (Q1) and the index (Q2) are written by the product
harness, so a harness defect that loses or invents a line passes or fails these checks along with the product. 5.3
asks for second implementations only for Q4-Q8.

Fix: specify for Q10 an independent MGL-to-note reader in the oracle (or hand-computed goldens on planted answers),
with planted fixtures: a native-filled note, a note from a rejected draft, a transposed note. For Q1 and Q2, state the
residual dependence on the product's wire writer as a limit, and add planted log-truncation and duplicate-line
fixtures. Extend 5.3 "second implementation" to Q10.

### M8. Q11 of b81 is not integrated, and its rules interact with the arms

Where: 1.3 and 5.2 ("all ten checks"), 6.2 item 5 (0-10 failed components), 6.3 (missing, not 0), 11.1.
b81 §2.5 adds Q11 "All parts model-written" to the endpoint.

Problems:
1. v3 defines Q with ten components. b81 adds an eleventh. The endpoint must be fixed before freeze.
2. Applicability: Q11 reads Coordinator role outcomes (`generation.role_outcomes`, `all_roles_model_written`). v3's
   study route is a window route (16 window tasks, P+ via `plan_feedback`). It is not stated which Coordinator roles run
   on that route. If none do, Q11 holds trivially, or fails closed on a missing field (b81: a missing field is Q11 = 0).
   That would make every song Q = 0 through a schema gap, not through model behaviour.
3. Overlap: offline material entering the score already fails Q10 (no native-filled note). Q11 adds failure on
   `commentary_omitted`, which b81 itself says changes no notes. The endpoint is a "file-and-log property" (1.5), and
   this makes a non-musical process event a failure.
4. Arm interaction: truncation (path C, `tool.truncated`) is more likely in T. Drafts passed as tool arguments and
   tool results add tokens under the same 3000-token output limit and a growing context. Q11 then carries an arm
   difference in truncation exposure. That belongs in the estimand only if stated.
5. Fail-closed missing (Q11 = 0) and v3's "unstarted administrative rows are missing, not 0" must be reconciled for
   the case of a run that started but whose result.json is missing.

Fix: decide in v4: either add Q11 (renumber "ten" to "eleven" everywhere, 0-11 in 6.2 item 5, one more planted fixture
set, MG-1141 in 11.1), or state that Q10 subsumes it for the study route and keep Q11 descriptive. In either case:
state which roles run on the study route; count `commentary_omitted` descriptively only, unless commentary is part of
the song; report truncations per arm as a mechanism measure; and define missing result.json for a started run as
Q = 0 (started run, oracle fail-closed), distinct from unstarted rows.

### M9. The planning discordance D = 0.20-0.30 is unjustified; at likely D the study is mostly "unresolved"

Where: 6.5 table and reading; 4.5 no-go floor of 60.

Problem: D is the share of discordant pairs. If the brief explains little of the run-to-run variation, as is likely
when one stochastic run per arm decides a 16-window all-or-nothing endpoint, then D is close to 2p(1 - p) for a
qualification rate p: 0.32 at p = 0.2 and 0.50 at p = 0.5. At D = 0.40-0.50 (section 1.2 extra rows), the median
half-width is 0.11-0.16 at n 70-130. Under no true difference, "unresolved" has probability 0.94-0.95 at every funded
n, and a true difference of 0.10 is shown with probability 0.23-0.45. At the no-go floor n = 60, even D = 0.20 gives
"unresolved" 0.92 under the null. v3 says "unresolved is the expected outcome", but the table shows only the most
favourable D values.

Fix: extend the 6.5 table to D in {0.20, 0.30, 0.40, 0.50} and n in {60, 70, 100, 130}, and tie each D to the p it
implies under independence. Give the owner the probability of a non-"unresolved" category at n = 60 explicitly in the
V3-1 and owner-11 decisions. The study stays a precision estimate either way, but the owner should fund it knowing that
a half-width of about 0.15 is likely.

---

## 4. Minors

- **m1. The ordinal sensitivity counts cascades (6.2 item 5, 5.5).** Components are nested: no export fails Q2-Q10
  together, while a single range slip fails one. A paired t on the 0-10 count is dominated by the cascade. Fix: count
  components only among those evaluable (Q4-Q10 need a parsed file), report "no file" as its own level, or drop the t
  interval and report the distribution.
- **m2. Rounding n to a multiple of 10 is unnecessary (4.4, 4.5).** The (P+, T)/(T, P+) rotation is exactly balanced
  at any even n. Rounding to 10 loses up to 8 fundable pairs (mid row: 79 fundable, 70 used). Fix: n = 2 x floor(E /
  (2 x pair cost)), capped at 150.
- **m3. Missingness bounds: interval method and arm link (6.3, 6.7).** The method used for the bound intervals is not
  stated. Budget-tail pairs are missing at random (random pair order), so the bounds are conservative for them and
  should be labelled so. Driver faults are not at random: a second fault makes the cell "not run (driver)", and T's tool
  loop is the likelier source. Fix: apply method 10 to each bound table; report driver-fault cells per arm beside the
  primary; when any exist, show the bounds next to the primary, not in an appendix.
- **m4. A double provider-side halt scored Q = 0 is arm-linked (6.7).** T sends larger requests, more often near the
  time bound. Fix: report double halts per arm. If there are any, run the primary also with them as missing, labelled.
- **m5. "Blind to the tool list" cannot be met (4.2, 5.3, 12 item 4).** The tool list is in this draft, which every
  research author has read. Fix: require the tables to be frozen by hash before V3-2 is answered, or by the named
  independent reviewer. State the actual constraint (no access to any pilot or arm data).
- **m6. Salt reveal vs analyst blinding (12 item 10 vs 2.9 and 10).** Revealing the salt at freeze lets anyone derive
  the order and seeds, while 2.9 keeps seeds from the analyst and section 10 commits briefs and seeds only after the
  block. Fix: reveal a salt commitment (hash) at freeze and the salt after the end record.
- **m7. Pilot brief source is ambiguous (4.3).** "Seal about 215 grid briefs. The pilot draws 8 from a separate RNG
  stream". It is not said whether the 8 come from the pool, and 215 is not derived (8 + 150 = 158). Fix: state the
  source and the arithmetic of 215 (redraw reserve).
- **m8. Directional verb in the verbatim question (1.3 vs 1.4).** The owner's text says "increase". The estimand is
  two-sided with no direction. Fix: one sentence under the quote saying that the estimate is two-sided and that
  "increase" is the owner's wording, not a hypothesis.
- **m9. §36 golden values not written in v3 (6.1).** Only the first row has expected limits. Fix: list all rows with
  method 10 and method 8 limits (section 1.1). Note (27, 0, 0, 27): method 10 gives plus or minus 0.035070, method 8
  gives 0 to 0. That row is the one that tells the two methods apart and must be in the parity test.
- **m10. A category is assigned even with more than 10% ceiling stops (3.2 last item).** This is a defensible owner
  choice (stops are inside the estimand), but V3-3 should state the alternative (no category above the flag), and the
  pre-run table should include a stop-rate scenario. Fix: present both options in V3-3.
- **m11. P+ check configuration (2.2, E12).** P+'s harness check must run `window_check_draft` with the same
  metric-part-off strict flag as T's tool. Otherwise the feedback differs in content. Fix: add this to E12 and to the
  L39 planted test.
- **m12. Wall clock in P+ (2.3 row 12).** "Tool execution counts" covers T. Say that P+'s harness check time counts
  too, or that neither counts.
- **m13. Undefined criterion in 6.5.** "No 'lower' wording for an arm when provider-side stops explain the difference"
  gives no test for "explain". Fix: for example, "when the primary category changes on the attempt-1 ITT sensitivity or
  with double halts as missing".

---

## 5. Things checked and found sound

- Estimand identification: with both arms run on every brief, stateless requests, balanced order and outcome-blind
  pair-level stopping, delta_Q at a fixed C is identified as an average over grid briefs and model sampling. Order is
  balanced in count. Cache exposure cannot change stopping, because ceilings are on uncached-equivalent USD (row 18,
  3.1).
- Budget truncation removes a random tail of a random pair order, so the analysed set is not selected on outcome.
- Multiplicity: one primary interval; sensitivities carry no category; the secondary has no interval; the abstract cites
  only the primary. Sound.
- Categories in 6.5 are exclusive and exhaustive (checked in code). Under the null, the false "above 0" and "below 0"
  rates are about 0.02-0.03 each.
- Operator fields (2.9) and outcome-blind rules (8) are adequate. Ceiling-stop flags are correctly kept from the
  operator.
- MCP wording rule (1.5): adequate, apart from the title conflict in M1.

## 6. Which b54 findings v3 answers (checked after the findings above were written)

| b54 | v3 disposition | Verdict |
|---|---|---|
| B1 arm-differential cap scored as failure | 3.2: one pooled C, stop = failure inside the estimand, ceiling curve, unstopped pairs, 10% flag | Partly. It is answered the owner's way, but b54's "high-quantile, not pilot maximum" and "no category above the stop count" are not adopted (M4, m10), and the curve's exactness depends on the stop rule (M5) |
| B2 first attempt not isolated | Song-level endpoint; route continue/halt named and equal in both arms (2.6, E11) | Answered |
| M1 categories unreachable | 6.5 states probabilities per category | Answered for the D shown; M9 extends it |
| M2 delta on S2 | Categories on the primary only; secondary has no interval | Answered |
| M3 pilot cap vs funding | 7.2 minimum 4 pairs with pre-pilot x 2 fallback | Answered |
| M4 T cost arithmetic | Illustration only; replaced by [lead] distributions | Superseded (but see M6) |
| M5 check opportunities | Parallel calls off (E6), byte-equality recorded, contrast labelled | Partly: maximum checks per arm not stated, and the accepted-draft asymmetry is not removed (M1, M2) |
| M6 late exclusion | 4.3 and 6.6: audits before the main set; a later flag is a sensitivity | Answered |
| M7 model-caused timeouts | Bound B classifier tested on planted logs (6.7) | Answered (the "no streamed token" alternative not adopted; acceptable) |
| M8 guard picker | Guards removed from the endpoint | Moot |
| M9 private commit | Public sha256 before the pilot; reviewer before freeze | Answered |
| M10 operator leakage | 2.9 closed list; L47 grep | Answered |
| m1 C after pilot | 7.3 and 12 item 13 list C | Answered |
| m2 start vs funding rule | 4.7 one rule on u sums plus 2 x C | Answered |
| m3 cache order | Booked uncached-equivalent | Answered |
| m4, m5, m13 SD and t sizing | Cost-only n | Moot |
| m6 analysed n low | 6.3 below 60 and below 10 rules | Answered |
| m7 `--tool-turns` fork | Fixed at freeze from a mock run (2.3) | Answered |
| m8 seed control | 4.4 and E17 | Answered |
| m9 pilot vs main overlap | 4.3 A1 between pilot and main | Answered |
| m10 two-arm abstract | Two arms throughout; 6.4 | Answered |
| m11 post hoc descriptives | 5.5 last line | Answered |
| m12 driver-fault reruns | 6.7 one same-cell rerun after a deviation entry | Answered |

Summary: of b54's 2 blockers, 10 majors and 13 minors, v3 fully answers 1 blocker (B2), 7 majors and 10 minors.
It answers B1 and M5 in part. Five b54 items are moot under v3 (M8, m4, m5, m13, and M4 superseded). The new findings
here (X1, M1-M3, M6-M9) do not appear in b54. M4 and M5 here extend b54 B1, and M1 and M2 extend b54 M5.

## 7. Method note

The simulation script was standard library only, run with `python -I` in the session scratchpad (not committed).
Implementation: section 1.1 formulas; categories exactly as in 6.5 with delta = 0.10; one uniform draw per pair from
`random.Random(20261210)`, cell order both, T-only, P+-only, neither; median of (U - L)/2 over replicates.
