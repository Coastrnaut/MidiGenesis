# b110: independent red team of design v6 (b105 part 1), 400 USD study (GEN vs P+, F16)

Doc-only research review, 2026-12-10 (EST). Reviewer did not write v6. Read first, and findings formed from, only
`b105/part-1-design-v6.md` (cited "v6 Lnn") and `b105/part-1-v6-changes.md` ("chg Lnn"); afterwards checked against
`b103-r12-research-input.md` (summary only). Outcome-blind: no run output, cells.jsonl, MidiGenesis-out or rulings file
read. Nothing built, run, spent or committed; no existing file edited. Arithmetic recomputed with `python -I` (stdlib).

## A. Arithmetic recomputed (all stated bounds hold)
| Claim (v6 line) | Recomputed | Status |
|---|---|---|
| 16U <= 40,000,000 iff U <= 2,500,000 (L170) | 16 x 2,500,000 = 40,000,000 | holds |
| floor reserve <= 24,000,000 at U <= 1,500,000 (L171) | 16 x 1,500,000 = 24,000,000 | holds |
| n_G thresholds at E_avail 300M (L231-234) | 150/140/130/120/110/100 at 1,000,000 / 1,071,428 / 1,153,846 / 1,250,000 / 1,363,636 / 1,500,000; one micro above each drops a band; 1,666,666 -> 90, 1,666,667 -> 80 | holds |
| m2 unused capacity <= 9 pairs (L240) | leftover < 20U = 10 pairs of 2U, so <= 9 | holds |
| rho 144 / 192 (L122, L196) | 16 windows x 3 attempts x N = 144 (N 3), 192 (N 4) | holds |
| G2 band OC (L177-178) | P(2..14 of 16): 0.4853 at p 0.10, 0.99948 at p 0.50 | holds |
| Block bookkeeping (L207-209) | dispatch R -> H (kappa w), settle H -> S + R (kappa(w - B)): kappa(S+H)+R unchanged | conserved |
| d\* bound (L20) | if capped runs share the uncapped prefix, d - d\* in [-c_P+, c_GEN], so abs <= max | holds (under that assumption) |
| chg count (chg L64) | 9 + 7 + 10 + 6 = 32; §25 packets cover all 50 ids exactly once | holds |

The arithmetic is clean. The problems are in definitions, guard logic and checkability.

## B. Findings
### 1. Per-request fees sit outside S, so the invariant does not bound billed spend (blocker)
Location: §13 table (L192, L196), invariant L202-204, settlement L208-209, §13.1 L223.
Evidence: U includes "any per-request fee bound" inside rho, but S_p is the sum of B_ue, and B_ue counts only tokens
(L192). A fee is never moved into S. At block end R_block is released (L209), so money actually paid as fees comes
back as headroom and can be reserved again. Reconciliation (L204) checks billed(r) <= kappa x B_ue(r), which a
legitimate fee breaks, so a correct bill is classed as a "pricing-table error" and draws X.
Fix: define B_ue(r) to include every per-request and tool fee at its dated price (or add a fee term F_r to S and H),
so kappa(S+H)+R tracks the full bill. If the route has no fees, state "fee = 0, verified by dated price receipt" and
remove the rho fee clause.

### 2. kappa covers only the cache-write premium, but §13.1 requires every priced class "inside kappa" (major)
Location: L195 vs L223-224.
Evidence: kappa = max(1, cache-write rate / uncached input rate). Any other premium (long-context input or output
tier, batch or priority surcharge, tool fee) is not covered by this ratio, yet L223 asserts every priced class is
"inside kappa". The two statements disagree whenever another premium exists.
Fix: kappa := max over every priced class c of (price_c / the rate B_ue applies to class c), from the dated price;
the F0 fixture plants a non-cache premium (e.g. a long-context tier) and shows the invariant still holds.

### 3. Liability proof relies on a correct price table; X has no exposure bound (major)
Location: L203-204, L219-222, §21 item 3 (L303-304).
Evidence: X is drawn "only for a proven pricing-table error", but nothing bounds how much can be overspent before the
error is detected. Reconciliation timing is not stated; if billed usage lags (dashboard or invoice delay), many
requests can run on a wrong table. ST's proof "liability cannot exceed 400,000,000" (L304) is then conditional on the
very table it is meant to guard.
Fix: state the reconciliation cadence (per settled request from reported usage, plus a billed check at every block
end); bound the worst exposure as (requests between billed checks) x max excess per request, and require that bound
<= X. The proof is stated as "<= 400,000,000 given price-table error detected within k requests".

### 4. "A started block always completes" conflicts with operational stops (major)
Location: L208-209, L249 vs §11 L147, L155-156, CLAUDE.md per-lane key rule (last-key refusal stops the lane).
Evidence: block containment guarantees money, not completion. A budget/key refusal, deadline, cancel or provider
outage mid-block stops the run; v6 says "no partial block enters the analysis" (L209) yet §16 analyses "all initiated
pairs of the core" (L251) and §11 scores initiated cells Q = 0. A refusal on the lane's last key is "administrative"
only "before a block starts" (L156); mid-block it is Q = 0. The same external event is scored two ways by timing.
Fix: replace "always completes" with "is always fundable to completion"; add a rule for an operational halt
mid-block: initiated cells keep their §11 class, never-started pairs of the block are administrative missing in §17
bounds, the block is reported as truncated, and key refusal is classed provider-side (sensitivity) whether before or
inside a block.

### 5. Half-initiated pairs are undefined (major)
Location: §16 L251 ("all initiated pairs"), §17 L267-268.
Evidence: with one worker and rotated arm order, a stop can fall between the two cells of a pair. Method 10 needs both
members. §17 defines only "unstarted intended core pair".
Fix: define "initiated pair" = at least one cell initiated; the uninitiated member is administrative missing and the
pair enters the §17 worst/best bound tables; the primary uses pairs with both cells initiated, with counts shown.

### 6. Request-ceiling stop vs "tool loop exhausted" answer defect: the same event has two classes (major)
Location: §10 L133-135 vs §11 L146-151, G1 numerator L295.
Evidence: exhausting N requests with no valid answer is an answer defect (repair follows, L135), but "request" is
also listed under the ceiling class (L146, L151). GEN spends N on tool calls, so this event is GEN-heavy. Which class
it takes decides whether it counts toward G1, G2(a) and G3 or toward assigned-policy failure. The guards can be passed
or failed by classification alone.
Fix: one rule in §23a: within an attempt, N exhausted = answer defect (repairable); "request ceiling" means only the
per-song cap (144/192) reached, and it is a ceiling stop. Add a fixture for each.

### 7. G3 lets a large at-cap bias through with full claims (major)
Location: §16 L257-261, §1 L19-20.
Evidence: G3 fires only above 20% ceiling stops in an arm or a gap above 10 points. At 19% (GEN) and 10% (P+) the
primary stands with categorical claims, while |d\* - d| may reach 0.19, about the decision-useful difference
(0.15-0.20, L254). b103's 0.046 bound assumes G1 holds, but G1 is synthetic (§21 item 1); nothing ties the realized
main-study share to it.
Fix: make G3's single-arm trigger consistent with G1 (e.g. > 10% in either arm, or the upper 95% bound of either arm's
cap share above 0.15), and always print the realized bound max(c_GEN, c_P+) next to the interval.

### 8. Deadline and provider stops are differential by arm and unguarded (major)
Location: §9 row 12 (L123), §11 L153-155, §16 L257-263.
Evidence: tool time counts against the deadline and GEN makes more requests, so GEN meets more deadline stops and more
transport/5xx exposure per song. Both score Q = 0 in the primary and both lie outside G1-G3, which count only ceiling
stops. A real deadline-stop gap biases d\* against GEN with no guard. Provider-side stops are not "assigned workflow"
yet enter the estimand.
Fix: extend G1 and G3 to "terminal non-answer stops" (ceiling + deadline), with per-class counts; keep provider stops
as the stated sensitivity but add a gap trigger (e.g. > 5 points) that adds the workflow caveat.

### 9. Pilot G2(a) is much stricter than G1 and ends the design for good (major)
Location: L175-176, L181-184 vs G1 L295-296.
Evidence: at a true cap rate of 10% (the G1 limit) P(2+ of 8 in an arm) = 0.187, and in either arm 0.339; at 12.5%
(G2 tolerance) 0.458. A pilot no-go "ends this design" (L181). G1 itself passes both arms only 0.40 of the time at a
true 10%, so G1 and G2 apply different evidence standards to one quantity, and the costly no-go sits on the 8-song
test.
Fix: state the joint operating characteristic of G1 then G2(a) in §12 (as was done for the band), and either set
G2(a) to 3+ of 8, or accept the 0.34 no-go chance at 10% explicitly in §23a with the owner's sign-off before pricing.

### 10. The rule for choosing C is not stated (major)
Location: L169 ("C is fixed at F0 exit"), §14 L242, §21 item 1 L296 ("no-go for that C").
Evidence: C trades n_G (larger C -> larger U -> smaller n_G) against G1 cap stops. "No-go for that C" implies trying
several C values; the search space, order and stopping rule are missing, so C could be steered by anyone who sees
F0 dev results (including dev-brief Q, §21 item 2).
Fix: in §23a fix a C grid and rule now: "the smallest grid C whose G1 receipt passes in both arms; if it gives
n_G < 100, no-go". Logged per C tried.

### 11. §23a marks unfilled items as fixed "now" (major)
Location: L337, L346, L348-350 vs chg L27-28.
Evidence: Content refusal says "(recommended)"; Revision cap K says "integer per arm"; Clustering "yes/no and family
definition"; Onset rule "yes/no" - each with "Fixed when: now". The changes file (B2o, B3o) lists all four as still
owed by the owner. L337 claims no "pending" remains, but these are pending by content. The table cannot be hashed
before the writer's first input (§3.1 L63, §21 item 6) in this state.
Fix: change the column to "Fixed by: owner, before F0b-4 pricing (B2o/B3o)" with an empty value, and add a §25 check
"every §23a value is a literal (number, yes/no, named rule) at hash time".

### 12. Dev-brief tuning (§21 item 2) is outcome-driven and can be asymmetric (major)
Location: §21 item 2 L298-301, §23a K row L348.
Evidence: "Both arms reach Q = 1 on dev briefs" gives no count or fraction of dev briefs, so it is not checkable.
Revisions run until Q = 1 per arm, capped at K: an arm that reaches Q = 1 early stops while the other uses up to K
revisions, so tuning effort differs by arm and follows Q. "No arm is optimised until a favourable Q" is ambiguous
(does it forbid tuning until, or stop tuning at, a favourable Q?).
Fix: fix the dev set (ids, size) and the pass rule (e.g. Q = 1 on >= m of d dev briefs in each arm); allow only
"adapter bug fix" changes after the shared template, each mirrored in both arms where applicable; "tuning" changes are
either banned or equal in count per arm; reword the last sentence.

### 13. G1 usage profiles are designer-declared; representativeness is a judgement (major)
Location: §21 item 1 L292-297.
Evidence: the mock provider replays "declared usage profiles". Short declared outputs pass G1 at any C. RT's
representativeness PASS/FAIL has no stated criterion.
Fix: derive profiles before pricing from a named non-Q source (e.g. token-usage quantiles from dated exploratory
records, recorded as exposure under M6), including an upper tail (>= 90th percentile output per request), and give RT
a numeric criterion.

### 14. X and the floor are not pinned in the same order (minor)
Location: L219 (X "before registration"), L235-236 (floor before pricing), L229 (n_G uses E_avail = 360M - X).
Evidence: X can be chosen after the F0b-4 price is known, so X moves n_G across the 100 floor after pricing - the
very discretion the dated floor removes.
Fix: X fixed and dated before F0b-4 pricing, beside the floor record; §25 Guards checks both timestamps.

### 15. Mid-study price change or stop shrinks the core below the floor with no rule (minor)
Location: §13 L215-216, §14 L229-237.
Evidence: m17 stops the study if a price change invalidates U or kappa; the floor binds only at registration. The
realized core can fall under 100 pairs.
Fix: state that a truncated core is analysed as registered, with the planned n_G, realized pairs and bounds reported,
and that the floor is a funding condition, not an analysed-n guarantee.

### 16. Key headroom term "remaining reserved capacity" is undefined and omits unresolved H (minor)
Location: §11 L162-163.
Evidence: with one worker only one block runs; held uncertain requests from earlier blocks (L210) still need cover.
Fix: headroom >= mU + kappa x H_unresolved (all pots on the lane).

### 17. Validation-feedback turns vs repairs are not separated (minor)
Location: §2 L30-31, §10 L133-135, §9 rows 6-7.
Evidence: after a rejected draft the harness returns issue text as a user turn; it is unclear whether this is the next
request in the same attempt or an "ingest-rejected" answer defect starting a repair.
Fix: one sentence in §10: "a validation rejection returns issues inside the attempt; only N exhausted without an
accepted draft makes the attempt an answer defect."

### 18. Saturation flag is pooled and can hide an arm contrast (minor)
Location: L259-260.
Evidence: GEN 0.18 / P+ 0.00 pools to 0.09 and triggers "no comparison possible".
Fix: flag on both arms (each < 0.10 or each > 0.90), or keep the pooled flag but report the interval with its usual
sentence.

### 19. Row 11 and W under N = 4 (minor)
Location: §9 row 11 L122 ("<= 9 per window"), §10 L142 ("W x 4/3").
Evidence: at N = 4 the per-window cap is 12; W grows by more than 4/3 because later requests carry longer histories.
Fix: write "<= 3N per window"; "W recomputed" instead of "x 4/3".

### 20. PASS packets with non-objective conditions (minor)
Location: §25 L390-396.
Evidence: Guards "no undefined guard word" is a judgement; "d\* reproduced ... within MC error" names neither the
quantity reproduced nor a tolerance; Money "ST proof" has no acceptance form; Arm fairness checks "F16 table in both"
but not that the byte-diff shows only the two allowed differences (L114); M5, M9, m7, m8 sit in Guards with no listed
check; Timing "precedes any price" should say "precedes the F0b-4 receipt timestamp".
Fix: per row, a literal check (file, field, comparator): e.g. "dstar_ST - dstar_r12 <= 0.005 on the 120 b103
scenarios"; "byte-diff = {tool list, GEN sentence}"; "§23a all literals"; ST proof as a numbered lemma list re-checked
by EL against the fixtures.

### 21. Floor record exposure (minor)
Location: L235-236, §23 L316-318.
Evidence: "before any pricing" means before F0b-4; the owner had RC1 per-song cost exposure. M6 requires exposure on
every principle row but the floor row (L328) lists none.
Fix: add "RC1 cost exposure: yes/no, which facts" to the floor row.

### 22. Undefined or off-page terms (minor)
Location: L22 "draft-safe reading", L90 "route-appropriate model-answer integrity", L262 "W-bound", "double-halt"
(L165), "driver-fault" (L268), "prefix-equivalence mocks" (L272), F0a-1/F0b-1..F0b-5 contents (L289-290; only F0b-4
mapped), reviewer codes EL/ST/RT/CU/Q9R.
Fix: a 10-line glossary in v6.1 or exact cross-references to b98 sections; map §21 items 1-6 to receipt ids.

### 23. Pool reserve exhaustion (minor)
Location: §3.1 L56-59.
Evidence: no rule if more than 20 briefs fail pre-seal checks.
Fix: "if the reserve runs out, the evaluation pool is sealed short and the 150 cap in §14 becomes the sealed count".

## C. Guard question: can a study pass every guard and still be biased?
Yes, through findings 6, 7 and 8: a GEN-heavy request-exhaustion or deadline class outside the ceiling count, or a
ceiling share just under 20% with a sub-10-point gap, passes G1-G3 and the flag while d\* differs from d by up to the
size of the decision-useful effect. Finding 12 (asymmetric dev tuning) and 10 (unruled C choice) are the two places
where an observed outcome can still shape a design value before the pilot.

## D. Counts and verdict
Findings 23: blocker 1 (1), major 12 (2-13), minor 10 (14-23). All stated arithmetic holds (§A).
Verdict: **needs-v6.1**. Finding 1 must close before B2 can PASS; findings 2-13 are text-level fixes to §10-§16,
§21, §23a and §25 and do not change the estimand or any number already checked.
