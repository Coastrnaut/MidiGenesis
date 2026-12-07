# Trace: RP-129 (C12 argument node)

Date 2026-12-03, after RP-082..RP-085 converged. Node: `docs/lab/paper/argument-nodes/C12.md` (273 words, 6 content
fields plus the Check line). `argument-map.md` read only, not edited.

Inputs read (T001-T002): `lit/C12.json` reasons C12-R1..R4 (`revised_text` unchanged since planning; argument notes now
revision 4 after RP-082..085), C12 rows of `claim-evidence-matrix.csv` (counted links), `counterarguments.md` §C12,
`experiments.md` §2 (no network or spend), §3 X4 and §4, `argument-map.md` (P5 row: "C10-C12 bound the cost of P3").
Wording change since planning: none in the reasons. One label discrepancy noted, not used: counted Li 2026 is
`indirect` in the matrix but `direct` in C12.json (RP-084 T017).

| # | Field / sentence | Source type | Key or section | Counted / merged |
|---|---|---|---|---|
| 1 | Claim: design rationale; no predictability gain measured | research D1; experiments.md §2 | C12 reasons R1-R4; "no network and no provider" | n/a (scope statement) |
| 2 | Warrant R1 | lit link | arxiv:2305.05176 (Chen), arxiv:2407.01502 (Kapoor), arxiv:2503.04697 (Aggarwal and Welleck) | counted |
| 3 | Warrant R2 | lit link | openalex:w2111087562 (Waldspurger and Weihl), arxiv:2401.00588 (Sheng) | counted |
| 4 | Warrant R3 | lit link | doi:10.1145/2080.357392 (Birrell and Nelson), doi:10.1145/568522.568525 (Elnozahy) | counted |
| 5 | Warrant R4 | lit link | doi:10.1609/aimag.v17i3.1232 (Zilberstein), doi:10.52202/085713-0793 (Qi), arxiv:2308.03688 (Liu) | counted |
| 6 | Warrant "Together" | inference from 2-5 | research D2 | counted |
| 7 | Qualifiers | lit + register | C12 reasons (preprints: arxiv:2511.17006, arxiv:2411.15997, arxiv:2611.23307); counterarguments.md §C12 (availability trade) | counted |
| 8 | Counterargument | register | counterarguments.md §C12; contrary arxiv:2305.05176 (FrugalGPT), doi:10.1145/2429069.2429100 (Ramalingam and Vaswani) | counted |
| 9 | Response, concession | register + merged contrary | counterarguments.md §C12 (throughput); C12-R3 contrary arxiv:2609.29095 (keys 28% to 4%) | merged, marked "(pending re-review)" |
| 10 | Response, rebuttal | lit + register | C12-R3 argument note; arxiv:2611.23307 contrary bearing (manual resend); counterarguments.md §C12 | counted |
| 11 | Experiments: none tests C12 | experiments.md | §2 "Network and spend" line | n/a |
| 12 | Experiments: X4 | experiments.md | §3 X4 table (80/80 per class; 8/8 workspaces in text) | n/a |
| 13 | Experiments: §4 | experiments.md | §4 (1.21 USD; reasoning 94% of output), labelled exploratory | n/a |
| 14 | Edges | argument-map.md + research D5 | P5 row and "C10-C12 bound the cost of P3"; C09, C10, C11 nodes | n/a (proposed) |

Untraced sentences: 0. The only merged item used is in sentence 9; it is marked "(pending re-review)" and sits next to
the counted concession from the register. Prohibited phrases: none (quickstart step 5 returns nothing; the claim says
"no predictability gain is measured").

Quickstart: 1 file exists; 2 fields = 6; 3 words = 273 (<= 275; above the ~250 target); 4 this table; 5 no match;
6 `argument-map.md` diff empty.

Checklist `checklists/argument.md` (0/17) stays open for the reviewer.

**Status: implemented, awaiting adversarial check.**

## Round 3 (review-round3-C12 node_review and claim_wording; lead decisions of 2026-12-03)

The node was rewritten (274 words, 6 fields plus Check). `lit/C12.json`: `revised_claim` now the reviewer's proposed
wording; `gaps` fixed (stale "C12-R2 has two works only" removed; no study tests reservation or no-resend for LLM
billing; R3 LLM-agent evidence from two groups; unread leads); both logged in `wording_log`.

| # | Field / sentence | Source type | Key or section | Status |
|---|---|---|---|---|
| 1 | Claim: "predictable and visible"; no predictability gain measured | `revised_claim`; experiments.md §2 | C12 claim | aligned with revised_claim |
| 2 | Warrant R1 | lit link | arxiv:2305.05176 (Chen), arxiv:2503.04697 (Aggarwal and Welleck) | counted |
| 3 | Warrant R2 | lit link | openalex:w2111087562, arxiv:2401.00588 | counted |
| 4 | Warrant R3 | lit link | doi:10.1145/2080.357392 (Birrell and Nelson); arxiv:2609.29095 (Exactly-Once, Abstract: 56% in flight, 74% redelivery) | counted (round 3, direct) |
| 5 | Warrant R4 | lit link | doi:10.1609/aimag.v17i3.1232 (Zilberstein), arxiv:2308.03688 (Liu) | counted |
| 6 | Warrant "Jointly" | inference from 2-5 | research D2 | n/a |
| 7 | Qualifiers | review-round3-C12 node_review; C12 links | dates and authorship in C12.json; R2 links measure TTFT/slowdown; R3 links measure tool side effects | counted |
| 8 | Counterargument: FrugalGPT | contrary | arxiv:2305.05176 (Sec 4, Table 3) | counted |
| 9 | Counterargument: callee keys 28% to 4% | contrary | arxiv:2609.29095 contrary (Abstract; Sec 1) | reviewed, accepted |
| 10 | Counterargument: false completions end normally | link entailment + contrary | arxiv:2606.09863 (Advani 2026), C12-R4 note | counted (round 3) |
| 11 | Response, concession | register + R4 note | counterarguments.md §C12 (throughput); C12-R4 note (state check) | n/a |
| 12 | Rebuttal: per call or account; no client policy exactly-once without a key | register + lit | counterarguments.md §C12; arxiv:2609.29095 (proof, Sec 1) | counted. The uncited "billable LLM calls lack idempotency guarantees" was dropped (T011) |
| 13 | Experiments | experiments.md | §2 network line; §3 X4 (80/80 per class; controls before locks, concurrency untested in the scope list); §4 | n/a |
| 14 | Edges | argument-map.md + research D5 | P5 row | proposed |

Untraced sentences: 0. No "(pending re-review)" marker remains: every cited item is counted or an accepted contrary
entry after round 3. Quickstart: fields 6; words 274 (<= 275); prohibited phrases none; `argument-map.md` diff empty.

Checklist `checklists/argument.md` (0/17) stays open for the reviewer.

**Status: round-3 fixes applied, awaiting adversarial check.**

## Red team RP-149 (2026-12-03)

Input: `docs/lab/paper/evidence/literature/redteam-C12.json` (claim_verdict **narrow**).

| Node field | Change | Source |
|---|---|---|
| Claim | spend bounded by construction; mechanically detectable incompleteness (cap, timeout, cancellation, error); cost in completion; normal-but-incomplete runs missed; no net gain measured | red team proposed_claim_wording; `revised_claim` in C12.json (wording_log) |
| Warrant | R2 "by construction"; R3 "no automatic resend means no automatic duplicate" (true by construction) | C12-R2/R3 revised_text (RP-083/084) |
| Qualifiers | caps are defaults, cap-hit rate unmeasured | `src/ai/model_parameters.cpp`; C12-R1 must_answer (RP-082) |
| Counterargument | red team's strongest: spend predictability bought with completion predictability | Budget Internalization and Chu et al. (merged, marked "(pending re-review)"); FairServe and Advani 2026 (counted) |
| Response | conceded; completion cost unmeasured | C12 gaps |
| Check | red team RP-149 answered; pending re-review | - |

Also updated in C12.json: `counterargument` (red team's plus earlier ones, conceding answer), with `wording_log` entries.
Words 271 (<= 275). Checklist `checklists/argument.md` stays open for the reviewer.

**Status: red team RP-149 answered, awaiting re-review.**

## Round 4 (review-round4-C12, 2026-12-03)

| Node field | Change | Source |
|---|---|---|
| Claim | adds "unresolved dispatch" to the visible list and "throughput" to the cost, matching `revised_claim` | review-round4-C12 node_review |
| Counterargument | reviewer's proposed line verbatim: 4B reasoner's AIME calls, unless an answer was forced; incidents every two days at the median | review-round4-C12 proposed_counterargument_line; C12-R1/R3 contrary (round-4 corrected) |
| Pending tags | both "(pending re-review)" removed | review-round4-C12 |
| Edges, Warrant, Qualifiers | trimmed for length only (no content change) | - |
| Check | round-4 re-review applied | - |

C12.json: `counterargument` aligned ("unless an answer was forced", "at the median", ECT separated from False Success),
`wording_log` entry, claim-level `redteam_response` CL-01 (b), CL-02 (c), CL-03 (b).
Words 275 (<= 275). Checklist `checklists/argument.md` stays open for the reviewer.

**Status: round-4 re-review applied.**

## Round 5 (review-round5-C12, 2026-12-03)

| Node field | Change | Source |
|---|---|---|
| Counterargument | "hard caps cut off 95-100% of a 4B reasoner's AIME calls at 2k-8k tokens, and forcing an answer at the cap recovered only part (Budget Internalization)"; response shortened, same meaning | review-round5-C12 node_review |
| Edges | qualifies C04; C05, C06 marked unreciprocated; depends on C09 (unreciprocated) and C11; qualified by C10 (matches C10's "qualifies C12"); "All proposed" dropped for length | review-round5-C12 node_review; argument-nodes C04, C05, C06, C09, C10, C11 read |
| Qualifiers, Experiments, Claim | trimmed for length only | - |
| Check | round-5 re-review applied | - |

C12.json: `counterargument` carries the same forcing fix; `wording_log` entry. Words 275 (`wc -w`, <= 275).

**Status: round-5 re-review applied.**

## Code alignment (2026-12-03, paper-code-mismatches)

| Field | Statement | Source |
|---|---|---|
| Warrant R3 | shipped paths never auto-resend uncertain calls; a tests-only library policy retries 5xx twice | lit/C12.json C12-R3 argument_note and gaps (code alignment 2026-12-03; src/workspace/retry_policy.cpp:60-63, :94; runWithRetryPolicy called only from tests) |

## Round 6 (review-round6-C12, 2026-12-03)

| Field | Statement | Source |
|---|---|---|
| Warrant R3 | a tests-only policy retries HTTP 500/502/503 twice (was "5xx") | lit/C12.json gaps (W2c); src/workspace/retry_policy.cpp:60-63, :94 at origin/main ef73eb90 |
| Counterargument | forcing an answer recovered little on AIME, most on GPQA (was "only part") | lit/C12.json counterargument (W1d); Budget Internalization App. Table 7 |
| Check | round-6 re-review applied | - |

C12.json: `counterargument` carries the same fix (wording_log); claim-level `redteam_response` CL-04 (c) answers the
round-6 findings (1)-(5). Words: 260 in the six fields with bold labels, 251 without (whitespace split, heading and
Check line excluded); <= 275. Counts R1 10/5, R2 6/4, R3 6/2, R4 7/5 (unchanged).

**Status: round-6 re-review applied.**

## Design-file refresh (2026-12-03)

contracts/node.md refreshed to match delivery: words are counted over the six field bodies with bold labels
(heading and Check line excluded), as in review-round5/6-C12; "counted over the whole block" superseded.

## Joining clause (RP-002 FR-002, checklist review 2026-12-03)

| Field | Statement | Source |
|---|---|---|
| Warrant | Reasons reordered "claim (Rn: sources)"; one closing "So, jointly, caller caps and shares bound spend (R1-R2), shipped paths never auto-resend uncertain calls (R3; a tests-only policy retries HTTP 500/502/503 twice), and stop reasons expose incompleteness (R4)" replaces the R3-only "so" | lit/C12.json revised_claim; C12-R1..R4 revised_text (caller cap before dispatch, per-role share by construction, no automatic duplicate execution, explicit stop reasons); review-round6-C12 W3 (tests-only retry wording kept) |
| Edges | "qualifies C04-C06 (roles spend); depends on C09 (records), C11 (caps)": stale "(C05, C06 unreciprocated)" and "(records; unreciprocated)" removed (RP-002 T054/T055) | C05.md and C06.md Edges "qualified by ... C12 (bounds)"; C09.md Edges "supports ... C12 (spend records)" |

Six fields 260 -> 271 words (RP-002 counting rule: whitespace tokens of the six bulleted fields with bold labels;
heading and Check excluded).

## Joining-clause review (independent reviewer, 2026-12-03)

| Field | Statement | Source |
|---|---|---|
| Warrant | "Jointly, ... and stop reasons expose detectable incompleteness (R4)" (was "So, jointly, ... expose incompleteness (R4)"; word-neutral) | lit/C12.json revised_claim ("make mechanically detectable incompleteness ... visible"; "do not reveal runs that end normally but incomplete"); C12-R4 revised_text |

Six fields 271 -> 271 words (RP-002 rule).
