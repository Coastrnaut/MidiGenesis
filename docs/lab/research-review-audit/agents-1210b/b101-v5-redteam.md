# B101: hostile red team of design v5 of the 400 USD study (b98)

Date: 2026-12-10 (EST). Doc-only research agent, red-team lane. Read first, in full: `b98/part-1-design-v5.md`,
`b98/part-2-stats.md`, `b98/part-3-money.md`, `b98/part-4-endpoint.md`, `b98/part-5-requests-receipts.md`,
`b98-r8-research-input.md`, and the extension block of `b98/stats_r8_output.txt` (section 5) and `b98/stats_r8.py`
(lines 170-240, 280-284). Only after every finding in sections 1-3 was written: `b82-v3-redteam.md` and
`b89-v4-vs-r5-conflicts.md` (section 4). No earlier design draft (b75, b87, b47) was read. Outcome-blind: no RC1 or
exploratory result file, cells.jsonl status, MidiGenesis-out content or rulings file was read. Nothing was built, run,
spent or committed; no existing file was edited. One `python -I` standard-library check (n_G boundary, finding m1).

Severity: **blocker** = v5 as written can spend the money on a misleading or uncapped answer; **major** = changes what
delta_Q means, biases it by arm, or leaves a fork open; **minor** = consistency, wording, checkability.
Locations: `P1:n` = part-1 line n; `P2..P5:n` = the other parts.

**Counts: 2 blockers, 13 majors, 17 minors.**

---

## 1. Blockers

### B1. Ceiling stops can dominate delta_Q, and nothing numeric stops that before the 300 USD block

Where: P1:142 (row 13), P1:191-193 (pilot cap no-go), P1:214-215 ("C that routinely stops GEN"), P1:284 (F0 item 1
"rarely reach"), P1:237-238 ("severe ceiling concentration"), P3:59-66, P2:75-99.

Failure scenario: F0b-4 prices a C (say 1.50, usable about 1.35) that yields n_G = 100. Research's own reading (P3:59)
is that a minimum useful GEN path costs 1.3-2.9 USD there, so most GEN songs stop on C (b85r6 7.2 cited at P3:60:
57-79% of T songs capped). The pilot does not detect this: it runs at C_p = 2.50 per cell (usable 2.35, P3:82), not at
the main C, so the "2 or more of 8 capped" no-go and the 2..14 band are measured at a different ceiling. The guards
that should stop it ("rarely", "routinely", "severe") have no numbers. The main block then spends 300 USD and returns a
delta_Q that mostly measures which arm runs out of allowance. Research's own simulation shows how large that is: the
at-cap truth d* moves from the nominal d = 0.10 to between -0.33 and +0.36 depending only on the cost/outcome link
(stats_r8_output.txt lines 234-258), yet part 2's table (P2:80-86) omits the d* column, so the reader never sees it.

Fix: run the pilot at exactly the main C (fixed before the pilot, never from pilot data) and leave the rest of the 40
USD unspent; replace "rarely/routinely/severe" with numbers frozen at F0a-2 (for example: at most 10% of synthetic
ordinary GEN paths reach C at F0b-4; pilot no-go if 2 or more of 8 songs in either arm stop on C; no categorical claim if
ceiling stops exceed 20% in either arm or differ by more than 10 points), and add the d* column to part 2 section 5.

### B2. The money rules do not guarantee the 400 USD cap: U is under-bounded and "spent" is undefined

Where: P3:26 ("U = C + the largest premium term"), P1:198-202 (start rule E - spent - held >= 2U), P3:98-100
(contingency items 1-2), P3:16 (U includes holds and premiums), P1:207 (n_G from U).

Failure scenario: cache-write premiums accrue on every request, not once, so billed per song can reach about C x (the
cache-write/input ratio on the input share), not C plus one premium term. U is therefore understated, n_G overstated,
and 2U per pair does not cover the pair. The start rule's "spent" is not defined as billed, booked or uncached-equivalent;
if it is booked (cache-priced, P3:13) the pot looks fuller than the bill, pairs keep starting, and the excess lands on
contingency item 1 ("billed above booked"). Contingency item 1 and item 2 are only needed if U is not a true bound, so
their existence contradicts U's definition; and nothing caps the total of item-1 draws, which are discovered only at
reconciliation, after the provider has already charged. A 300 USD block with roughly 70% input cost and a 1.25 write
multiplier can carry tens of USD of premium; with holds and booked-at-0 classes billed after send, the 60 USD
contingency can be exceeded before anyone sees it.

Fix: define U = sum over the song's possible requests of the billed worst case (input at max(input, cache-write) rate,
every initiated request at w until reconciled, booked-at-0 classes included), and define "spent" in the start rule as
max(billed known, booked uncached-equivalent x the write multiplier) plus held; set a provider-side key spend limit equal
to the remaining cap so the cap is enforced physically, and state that contingency item 1 exists only for a proven
pricing-table error, with a pre-set ceiling.

---

## 2. Majors

### M1. GEN's access to validation is left open, and one of the two options handicaps GEN by design

Where: P1:36 ("as a tool or harness step, fixed at F0a-1"), P1:35, P1:136 (row 6).

Scenario: if validation is a GEN tool, GEN must spend one of its N = 3 requests to call it, may call it on partial drafts
(more oracle access than P+), or may skip it (a valid but unchecked draft); P+ gets it automatically after every draft.
Either direction confounds "generation assistance" with check mechanics, and the choice is made after the design is
approved.

Fix: fix it now: the ordinary validation runs as a harness step after every draft answer in both arms, identical text,
never as a tool; GEN = P+ plus the GEN tools.

### M2. Q9 9c can fail only GEN in practice, because the reference list is engine output

Where: P4:17-19 (R = MG-060 reference and every dev fixture, as produced by the pinned build), P4:97 (planted case 8:
"after freeze 9c counts it in both arms"), P4:73-79 (9d screen on defaults, boundaries and a grid sample), P4:83-85.

Scenario: GEN's helpers are the same engines that produced R. A model-chosen parameter or seed outside the 9d sample
reproduces 16 events of a dev fixture; GEN fails Q9. P+ has no route to engine output, so "both arms" is formal only.
This is differential misclassification against GEN in the primary endpoint. The 100-song calibration set does not say
which generator produced it, so it may not contain GEN-tool output at all.

Fix: build the calibration negatives from GEN tool outputs over the full declared parameter space (not only the screen
sample), exclude from R any material the frozen GEN tools can emit, and pre-specify a sensitivity with 9c failures that
replay from a GEN tool call reported separately.

### M3. Instrument failures in Q10/Q11 are scored as model failures and scale with GEN's complexity

Where: P1:113-117, P4:116-158 (sidecar, NE5', fail-closed), P4:164-168 (Q11), P4:125 (P+ reaches only two origins).

Scenario: GEN's lineage carries tool-result ids, delivery times, transform chains and handler digests; P+ carries one
answer per window. A sidecar or log defect that is rare per record is far more frequent per GEN song, and fails closed as
Q10 = 0 (or Q11 = 0 on a missing wire field). delta_Q then partly measures logging reliability by arm.

Fix: classify each Q10/Q11 failure as model-caused or instrument-caused by a frozen rule (for example, NE5' rebuild
succeeds from raw logs but the sidecar disagrees); report instrument failures per arm; make a pilot instrument-failure
count of 1 or more a no-go; add the instrument-excluded estimate as a named sensitivity.

### M4. Non-model stops score Q = 0 and their exposure grows with the request count (GEN about 2x)

Where: P1:170 (transport error Q = 0 if initiated), P1:174 (deadline/cancel), P1:141 (one deadline), P5:20 (point 2),
P1:173 and P1:176-177 (key blocks before start only).

Scenario: GEN sends about 32 requests per song against P+'s 16 (P3:52-54), so it meets about twice as many 5xx,
timeouts after send and latency-driven deadlines. Worse, a key spend limit reached mid-song is a "budget refusal" stop
(P1:155) on whichever song is in flight, and costlier songs are more often in flight (length-biased): the key limit hits
GEN disproportionately and scores it Q = 0. The deadline value has no rule, so provider latency on a slow day also lands
mostly on GEN.

Fix: require key headroom (key limit >= reserved remainder + 2U, checked by the start rule) so a mid-song key refusal is
impossible unless the provider errs; classify latency-caused deadline stops (median call time above a frozen bound) as
provider-side; pre-specify "provider-side stops as administrative missing with bounds" as the first sensitivity, shown
beside the primary whenever any exist, with counts per arm.

### M5. Pilot no-go: "fresh design" contradicts "never adjust C, N or treatment", and the re-pilot is unfunded

Where: P1:194, P1:184-187, P3:79-91.

Scenario: the pilot fails the band (k = 1). The owner needs a new design; the only levers that would help are C, N, the
treatment, the oracle or the form, and the same line forbids adjusting C, N and treatment "on observed pilot outcomes".
The 40 USD is spent, so a second pilot has no pot; it would come from E, which the n_G formula hardcodes as 300 (P1:207).

Fix: list what a post-no-go redesign may change (oracle defects, form rules, route bugs: yes; C, N, treatment: only with
a new F0 and an owner record that names the pilot facts seen) and state that a second pilot is paid from E with n_G
recomputed on the reduced E.

### M6. The design is not outcome-blind with respect to RC1, whose results arrive before the owner choices

Where: P1:7, P1:301-316 (owner choices "after F0, before freeze"), P5:65 (T6 stage 2).

Scenario: RC1's exploratory tool-vs-plan results land at T6, before F0 ends. The owner then chooses GEN vs RDR, N, Q11
variant, Q9 fallback, the 8-bar rule and the extension option knowing a related comparison's direction. "Never from
realized differences" covers only this study's data.

Fix: freeze V3-2, V4-2, V4-3 and the extension option before T6, or record for each owner choice whether RC1 results had
been seen, and disclose it in the protocol and manuscript.

### M7. Unequal development effort: arms are iterated on development briefs until both reach Q = 1

Where: P1:285-286 (F0 item 2), P1:36, P1:98.

Scenario: engineering tunes GEN's tool descriptions, adapter and the "one quoted GEN sentence" through many dev
iterations to reach Q = 1, while P+ passes early and is never tuned. The comparison is then "tuned GEN vs untuned P+" (or
the reverse).

Fix: log every prompt, schema and adapter change per arm during F0 with the dev brief it followed; freeze both arms'
texts from one template; cap or equalise the number of arm-specific revisions; disclose the counts.

### M8. Cross-cell contamination through persistent product state is not ruled out

Where: P1:51 (one worker, both arms in sequence), P1:93-94 ("stateless or bound to the draft snapshot"), P5:23 (point 7),
P4:65-67 (9a checks only the initial song state).

Scenario: the Song Workspace Service persists projects, candidates, proposals and branches. If cells share a project
directory or an engine cache, a GEN reading tool or a seeded helper can see the previous cell's output (the other arm on
the same brief, run minutes earlier). 9a checks the song's notes, not workspace-level state.

Fix: one fresh workspace per cell with a hashed empty directory listing before start; add to the F0a-1 census a planted
case where the prior cell's candidate is present and must be unreadable; log the workspace path and hash per cell.

### M9. Forking paths left in undefined thresholds and pending choices

Where: P1:156 (content refusal "pending owner"), P1:237-238 ("severe", "pre-specified flag" without values), P1:254
(clustering "if the grid has families"), P1:284 ("rarely"), P1:214 ("routinely"), P1:80 (onset rule "owner may drop"),
P1:313 (retry policy fixed for the pilot only, not the main study).

Scenario: each open term is settled after F0 dev runs or, for the claim language, after the data; the main-study retry
rule is not in the owner table at all.

Fix: one table in F0a-2 with a number or a yes/no for each item, hashed before any brief is written; add "main-study
retry: none" (or the exact rule) to section 23.

### M10. F0 acceptance contradicts the floor rule

Where: P1:284 (F0 item 1 requires n_G >= 100) vs P1:212-213 (60-90 allowed on owner acceptance) and P1:311.

Scenario: priced bounds give n_G = 60. Under section 21 F0 fails; under section 14 the owner may accept. Which document
governs decides whether 300 USD is spent.

Fix: F0 item 1 reads "n_G at or above the floor fixed in V4-4", and V4-4 is decided before F0b-4.

### M11. The brief-writer rule cannot be checked from the logs, and its counts cannot be fixed when it says

Where: P1:55-61, P1:65-66, P1:290-291, P1:49-50.

Scenario: "never sees the tuning prompts, results, endpoint details" has no evidence requirement: no transcript, no
file-access log, no list of the session's tool calls. Counts are "fixed at F0a-2 before writing", but n_G is known only
at F0b-4, so the core/extension split cannot be fixed then; "disjoint streams" for core and extension contradicts one
sealed order whose first n_G entries become core. "Reserve briefs for ... replacements" can be read as replacing missing
core pairs, which section 17 forbids.

Fix: keep the brief writer's full transcript and tool-call log, hashed with the pool; write 150 + pilot + a stated
pre-seal replacement reserve; define core = the first n_G briefs of one sealed order; state that replacements happen only
before sealing, never for a started or missing pair.

### M12. The F16 hard-requirement table is not stated to be in both arms' text; GEN helpers may embed the endpoint

Where: P1:79-81, P1:132 (row 2 "rules"), P1:135 (row 5 "no tool-only oracle"), P4:205 (Q8 pitch ranges, GM drum table).

Scenario: role ranges, channels and section-onset rules are Q6-Q8 checks. If role-native helpers propose only in-range
notes and P+ never sees the range table, GEN carries part of the endpoint as a hidden oracle, which row 5 forbids for
issue text but not for tool behaviour.

Fix: put the frozen F16 table verbatim in the fixed system text of both arms (row 2) and add to the census a check that
no helper enforces a form constraint absent from that text.

### M13. Pre-core spending has no pot, and E is hardcoded

Where: P5:35-37 (MG-1101 "owner-authorised, capped ... probe"), P1:207 (300 in the formula), P3:112-133 (no pricing
probe allowed), P1:184.

Scenario: the owner authorises the MG-1101 conformance probe or a requalification after N = 4; it is paid from E or the
contingency (neither allows it), and n_G stays computed on 300.

Fix: write n_G = min(150, 10 floor(E_avail / (20U))) with E_avail = the evaluation pot at registration, and name the pot
for any pre-registration paid probe (outside the 400, or from E with n_G recomputed).

---

## 3. Minors

- **m1. Wrong 90-pair threshold (P1:209-211, P3:37-38).** "90 at <= 1.6667" is false: U = 1.6667 gives
  floor(300/33.334) = 8, so 80 (checked: 8.99982). The boundary is U <= 1.666666. Fix: compute n_G in integer micro-USD,
  n_G = min(150, 10 floor(15,000,000 / U_micro)), and quote thresholds truncated, not rounded.
- **m2. Rounding to a multiple of 10 (P1:207)** loses up to 8 fundable pairs; b82 m2 still open. Fix: 2 floor(E/(4U)),
  or state why blocks of 10 matter for the core.
- **m3. Retry pot specified twice (P3:83 vs P3:101; P1:185).** Option (a) is labelled "r = 0" yet funds a retry inside
  the cell; contingency item 3 also funds it. Fix: one pot, one sentence.
- **m4. Quantity count (P1:198 "four" plus U; P3:8 "five", six listed).** Fix: "six quantities".
- **m5. Wrong cross-reference (P1:68):** "section 16 wording" holds no brief-writer limitation. Fix: point to a named
  limitation item.
- **m6. Overclaim (P1:68):** Claude-written briefs need not "affect both arms alike"; a plan-only Claude may benefit
  more from its own phrasing. Fix: "may affect the arms differently; direction unknown".
- **m7. Illogical sentence (P1:236):** "never an equivalence claim because the interval contains 0" (containing 0 is not
  the reason). Fix: "a discussion threshold; no equivalence test is registered".
- **m8. Margin not carried into part 1 (P2:118-126 vs P1:236, P1:305).** Part 2 finds 0.15-0.20 decision-relevant;
  part 1 still frames 0.10 only. Fix: state the resolvable difference at n_G in section 16.
- **m9. Title and question overclaim (P1:18-27).** "Full-song" vs 32 bars; title omits reading tools and the
  3-request constraint. Fix: "... under a 3-request window budget, on complete 32-bar four-role songs".
- **m10. One-sided discordance (P2:62-65):** coverage 0.926-0.942 when P+-only = 0, the regime where a positive claim
  would be made. Fix: when min(f, g) <= 2, show the exact McNemar row beside the primary in the same sentence.
- **m11. Q9 thresholds: fixed or calibrated? (P1:123 vs P4:55-58).** Fix: say the numbers are starting values and
  name which may move in calibration and in which direction.
- **m12. Input bound called safe (P3:46, P3:21):** chars/2 + overhead is an empirical ratio; dense numeric MGL or
  non-ASCII brief text can exceed it, and then w is not a bound. Fix: prove on worst-case fixtures with the pinned
  tokenizer count, or use chars/1.
- **m13. Zero-token no-send evidence (P1:172):** the logs listed in section 20 cannot show the provider billed 0. Fix:
  name the evidence (HTTP status, error type, absent usage, console day reconciliation).
- **m14. Blinding claims without logs (P1:192-193, P1:220, P1:297):** the "extension script sees no Q", custodian-only
  per-arm facts and blind calibration reviewer have no access log. Fix: log the inputs (paths and hashes) each actor
  receives.
- **m15. Salt and order reveal (b82 m6) not addressed.** Fix: publish a salt commitment at freeze, the salt after the
  end record.
- **m16. Halt list differs (P1:157 omits deadline; P5:48 includes it).** Fix: one list.
- **m17. Price drift (P3:3-5):** U uses a dated price; a price change after registration breaks the bound. Fix: re-check
  U against the current published price before each block; stop if it rises.

Also noted, not scored: part 2's extension table labels the GEN arm "T" (P2:82 via the output header); part 4 section 3
reason 3 ("Q11 should fail almost only where Q1 or Q10 also fails") is an untested expectation and should be labelled I.

---

## 4. Earlier findings: status in v5

### 4.1 b82 (red team of v3)

| b82 | Topic | v5 status | Note |
|---|---|---|---|
| X1 | floor/ceiling guard | Partly closed | Pilot band 2..14 (P1:191) and numbers-first language close most of it; the main-block floor/saturation flag still has no values (M9, B1) |
| M1 | contrast label, title, N = 3 | Partly closed | Contrast and resource label in P1:23-24, 36; title still omits it (m9); max checks per arm not stated; GEN validation mechanism open (M1) |
| M2 | accept-on-check | Closed | P1:36, row 6 |
| M3 | song facts | Partly closed | Fixed fields chosen at F0a-2 (row 3); GEN reading gives more information, only "disclosed" |
| M4 | ceilings from pilot maxima | Partly closed | USD ceiling now from U/C; wall-clock rule and latency classification not adopted (M4); pilot ceiling differs from main C (B1) |
| M5 | ceiling-curve exactness | Closed | Prefix-equivalence (P1:252-253, P5:21); "USD only" not restated (trivial) |
| M6 | 1.5 x max check rule | Closed (moot) | Replaced by n_G from U |
| M7 | Q10 independence | Closed | NE5' independent parser and multiset; Q1 limit stated (P4:195) |
| M8 | Q11 integration | Partly closed | Uniform Q11 decided; per-arm truncation exposure not listed as a mechanism measure; instrument failures (M3) |
| M9 | planning D | Closed | Part 2 grid D 0.10-0.50, n 60-150 |
| m1 | ordinal cascade | Closed (moot) | Ordinal sensitivity dropped |
| m2 | rounding to 10 | Open | m2 |
| m3 | bounds method, arm link | Partly closed | Bounds required (P1:245); interval method and per-arm driver faults unstated |
| m4 | double halts arm-linked | Partly closed | Sensitivity row exists; exposure scaling not addressed (M4) |
| m5 | "blind to tool list" | Closed | P1:297 |
| m6 | salt reveal | Open | m15 |
| m7 | pilot brief source | Partly closed | Disjoint stream stated; pool arithmetic not derived (M11) |
| m8 | directional verb | Closed | P1:22 |
| m9 | goldens listed | Closed | P2:11-25 |
| m10 | category above stop flag | Closed | V3-3 options; numbers missing (M9) |
| m11 | P+ check config | Closed | P1:35 |
| m12 | wall clock in P+ | Closed | Row 12 |
| m13 | "explain" undefined | Closed (moot) | Categories demoted; new undefined "severe" (M9) |

b82 tally: 13 closed (3 of them moot), 8 partly closed, 2 open. The blocker X1 is partly closed.

### 4.2 b89 conflicts C-01..C-15

| b89 | Topic | v5 status | Note |
|---|---|---|---|
| C-01 | tool-set names | Closed | P1:40-42, 87-89 |
| C-02 | Q9 | Closed as specified | New arm-differential issue with R's source (M2) |
| C-03 | Q10 | Closed | Instrument-failure attribution new (M3) |
| C-04 | Q11 | Closed | Uniform A, B prospective only |
| C-05 | n_G vs n_E | Closed | Boundary arithmetic error (m1), hardcoded E (M13) |
| C-06 | contingency, start rule | Partly closed | "spent" undefined, items 1-2 inconsistent with U, no item-1 ceiling (B2) |
| C-07 | pilot | Partly closed | Statuses and accounting closed; pilot ceiling differs from main C (B1); no-go path contradictory (M5) |
| C-08 | money quantities | Partly closed | Definitions closed; U = C + "largest premium" under-bounds (B2) |
| C-09 | ceiling curve | Closed | |
| C-10 | retry | Closed | Conceded; main-study retry rule missing from the owner table (M9), pot double-specified (m3) |
| C-11 | repairs | Partly closed | Answer-defect list and symmetry closed; previous-draft policy still "equal" without saying include or exclude (P5:18) |
| C-12 | byte equality | Closed | Row 3; b89's identical-answer mock byte test not restated (trivial) |
| C-13 | floor | Partly closed | Section 14 closed, contradicted by F0 item 1 (M10) |
| C-14 | F0 feasibility | Partly closed | F0a/F0b and receipts closed; "rarely reach" undefined (B1, M9) |
| C-15 | result language | Closed | |

b89 tally: 9 closed, 6 partly closed, 0 open.

---

## 5. Top 5

1. **B1** ceiling stops can dominate delta_Q (research's own simulation moves d = 0.10 to between -0.33 and +0.36); the
   pilot runs at a different ceiling and the guards have no numbers.
2. **B2** the money rules do not guarantee 400 USD: U = C + one premium under-bounds a per-request premium, and "spent" is
   undefined in the start rule.
3. **M1** GEN's validation access (tool or harness) is left open; the tool option handicaps or advantages GEN by design.
4. **M2** Q9 references are engine output, so 9c false fails fall on GEN only.
5. **M4** non-model stops (transport, key limit, deadline) score Q = 0 with exposure that roughly doubles in GEN.

Sound as written: the paired estimand and method-10 primary; numbers-first reporting; Q1-Q8 edge table; Q10 origin
scheme with an independent rebuild; halt rule (outcome-neutral for Q); option A for the extension; the concession on C-10;
part 2's goldens and coverage grid (spot-checked against the output file).
