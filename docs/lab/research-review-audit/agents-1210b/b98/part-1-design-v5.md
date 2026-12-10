# b98 part 1: design draft v5 of the 400 USD study (GEN vs P+, F16), not sealed

Doc-only research draft, 2026-12-10 (EST), for 13.R8. **Draft, not a protocol**: it registers, freezes, seals, draws,
allocates and spends nothing, and it edits no record. The registered hypotheses H2/H3 and every sealed or approved
record stay as they are; this draft sits beside them. It supersedes the conflicting proposals of v4
(`b87-study400-design-v4.md`, `96bdb808e`) only when a reviewed draft is approved prospectively (13.R7 commit table, V:
r7.md:12). Outcome-blind: no run outcome, result field, cells.jsonl status, RC1 result file or rulings §55 was read.

Sources: v4 (b87), 13.R5 (r5.md), 13.R6 research input (b85 and b85r6 parts), 13.R7 (r7.md, read in full), b89 C-01..C-15,
b81 §2.5, b82, b76/r19-07 and r19-32. Labels: **V** verified (file:line or commit), **R** research ruling (rulings §),
**I** inference or proposal, **U** unverified. "R7 §n" = 13.R7 section n. Each heading names the v4 section it replaces
and the b89 conflict rows it settles.

---

## 1. Question (v4 1.3-1.5; b89 C-01)

- Owner's question, verbatim (V, b87:91-93): "On fresh original full-song briefs, does access to a fixed set of typed
  musical tools increase the probability of delivering independently qualified MIDI under equal maximum resources
  versus the same plan-only workflow?"
- v5 estimand (I, R7 §2): **delta_Q = Pr(Q_GEN = 1) - Pr(Q_P+ = 1)**, paired by brief, over fresh F16 briefs from the
  sealed grid, under the matched resources of §9 and the endpoint of §6. Two-sided; no direction stated. It is the effect
  of **assigned access to typed in-app musical generation assistance** over a strong plan-only comparator: not an MCP
  transport effect, not the value of one tool, not musical quality, not the effect over the plain shipped workflow.
- A null speaks only to this strong comparator and this route (R7 §2, r7.md:40). A positive result cannot separate the
  engines' contribution from the model's selection (b85r6 part 6.2, I).
- Title (I): "Typed in-app musical generation assistance vs a strong plan-only comparator on complete 32-bar songs".
  No "MCP" wording unless MG-1135 passes for the exact selected handlers (R7 §7 decision 4; b97 D-01 blocker, V:
  b97:134).

## 2. P+ vs GEN (v4 2.2, 2.5; b89 C-01, C-11)

| Arm | Gets inside one window attempt (I) |
|---|---|
| **P+** strong plan-only comparator | No tools. The same ordinary non-oracle validation the product runs (acceptance check, metric part off) after each draft, with the full issue text (code, path, message, at most 20 lines, deterministic order) as a plain user turn; an accepted draft is final. At most N = 3 requests per attempt. |
| **GEN** curated generation assistance | The per-role GEN set of §5 through the tool loop, plus draft-safe reading and the same ordinary validation (as a tool or harness step, fixed at F0a-1). Accept on check: a checked valid draft ends the attempt byte for byte. Tool calls consume the same N = 3 requests and can displace checks: this is the assigned resource-constrained policy, named in the contrast label (R7 §2). |

- Both arms: the same fixed fact fields (brief-derived, chosen at F0a-2); no automatic extra facts for one arm outside
  the treatment; any information-access difference disclosed (R7 §2, r7.md:40).
- **RDR** (six read-and-check tools) is not this study. It runs only as a separate study titled "on-demand reading and
  checking tools", with its own question, accepted by the owner before any pilot (b89 C-01; R7 §7 X1). If GEN fails F0,
  keep the money (R7 §2, r7.md:38).
- No native fill, critique 0, no provider-window subset, no native repair (V: b85r6 part 5.0 F3, F6; R7 §5 point 13).

## 3. Unit (v4 4.1-4.4)

- Unit = one fresh brief with one seed, run once per arm; Q per arm; pair by brief. Windows are never units; no T1
  bench effect is used for sizing (R7 §4, r7.md:86).
- One fresh brief per pair from a generated grid, pre-sealed, in salt order; core briefs, extension-reserve briefs and
  pilot briefs come from disjoint streams (v4 4.2-4.4 carried; custodian per pending owner 3).
- Arm order inside a pair rotates by a sealed rule; one worker, concurrency 1 (v4 2.3 row 19).

### 3.1 Brief writer (owner, PM session ~13:3x EST 2026-12-10: "Yes, add it"; prospective, design only)

- **Who:** one separate, isolated agent session writes the study's fresh briefs from the frozen brief grammar (F0a-2).
  The study's operators, the arms and the analysts never edit a brief's text.
- **What it never sees:** the 30 tuning prompts, any run result or arm output, any sealed set or holdout, RC1
  or exploratory prompt lists, or this design's endpoint details (Q1-Q11, Q9 thresholds, the matched-resource table).
  Its only inputs are the frozen grammar, the F16 form table and the originality rules.
- **Pool:** one brief per pair for the core (n_G) plus reserve briefs for the extension and replacements, and the pilot
  briefs from a separate stream. Counts are fixed at F0a-2 before writing.
- **Checks before sealing:** every brief passes a copying check (no lyrics, titles or quoted melodies of existing works)
  and an artist-imitation check (no named artist, band or "in the style of" cue), plus the grammar's field validation. A
  failed brief is replaced from the reserve stream, and the replacement is logged.
- **Sealing:** each brief is hashed, and the whole pool goes into a sealed salted order before any pilot. Pilot, core
  and reserve briefs come from disjoint streams (section 3).
- **Limitation, stated:** the briefs are Claude-written and the arms are Claude, so the briefs may favour Claude's own
  style. That affects both arms alike, but it limits generalisation to human-written briefs (section 16 wording and
  manuscript limitations).
- **Scope now:** doc and design only. The briefs are written during F0, after this rule is frozen, with nothing registered.

## 4. F16 form (v4 2.6-2.7; R7 F0a-2)

- 4 roles (drums, bass, harmony, lead), 4/4, 32 bars in 2-3 sections of 8 or 16 bars, 16 eight-bar windows written by
  the model (V: b87:295-297). About one minute at the brief's tempo.
- Initial state: built from the brief's structured fields alone (tempo, meter, bars, sections, role manifest); zero
  notes; **no native chords, motifs or notes**; any brief-derived metadata (chord symbols, section labels) is declared
  as metadata, not note material, and is equal in both arms (R7 F0a-2).
- Hard form requirements are a frozen table (role -> track, channel, pitch range; section boundaries; required roles
  per section). Proposed declared requirement (I, owner may drop it before freeze): every 8-bar span has at least one
  onset (b85r6 part 5.3 Q5b). It is a form rule of F16, not general music law (R7 §3 Q1-Q8).
- SysEx excluded from the F16 deliverable prospectively (R7 §3, r7.md:68); format 1; drums channel 10.
- One fresh original brief per pair; no copied songs, no artist imitation.

## 5. Tools (v4 2.5; b89 C-01; R7 F0a-1)

- GEN = curated per-role generation-assistance set: role-native harmony, melody, rhythm helpers that **propose** notes
  for the current window plus draft-safe reading; no `metrics_catalog`, no `evaluate_*`, no helper that ranks or filters
  by guard metrics internally (transitive handlers included).
- Caps per request (V: b85r6 part 6.3 item 1 citing `role_tools.h:26`, `toolloop.h:20`, `structured.h:42-43`): at most
  16 tools per role, 20 strict tools per request, 24 optional and 16 union-typed parameters across a request's schemas,
  counted on the actual serialized request (R7 F0a-1).
- Every tool: read or propose only; no file, shell, network or project mutation; stateless or bound to the draft
  snapshot (key, meter, start bar, tempo, seed); deterministic typed output on replay.
- F0a-1 census rejects a planted over-cap schema, a hidden-state helper and a write-capable helper; no silent
  substitution of a tool after freeze.
- Arm-neutral Q9 tool screen (part 4 §1.7) before freeze; a tool that reproduces a failing run is restricted or removed
  and the loss of treatment scope is documented.

## 6. One endpoint (v4 5.2-5.3; b89 C-04)

- **Q = 1 iff Q1..Q11 all hold, for every cell, uniformly** (research verdict A, part 4 §3). If Q11's wire schema
  cannot be qualified on the candidate build at F0 exit, the owner fixes **Q = Q1..Q10 with Q11 descriptive** for every
  cell before registration (variant B); never a per-song mix, never "not estimable -> Q1..Q10" after the pilot (R7 §3).
- Q1 run integrity; Q2 export identity; Q3 SMF lifecycle; Q4 tempo and meter; Q5 span; Q6 roles and tracks; Q7 sections;
  Q8 note validity (edge rules: part 4 §4). Q9 scoped reference overlap and injection (part 4 §1). Q10 note lineage
  (part 4 §2). Q11 route-appropriate model-answer integrity (part 4 §3).
- A started song with missing output, receipt or log scores Q = 0 under the frozen rule; an unstarted cell is
  administrative missing (§17). No aesthetic judgement.

## 7. Lineage (Q10; b89 C-03; R7 §3 Q10)

Five origins: `model_direct`, `model_selected_tool`, `deterministic_expansion`, `native_autonomous`, `silent_fallback`;
plus the separate checker status **unattributed** (invalid or unknown, never coerced into an origin). Only the first
three qualify; expansion only from a qualifying root. Announced fallback = `native_autonomous` with a fallback reason;
silent fallback also records a product defect. Product sidecar keyed by stable note id; NE5' rebuilds the final SMF
multiset independently. Full rule: part 4 §2.

## 8. Leakage (Q9; b89 C-02; R7 §3 Q9)

Name: "no scoped reference overlap or injection under the registered rule". 9a empty initial state, 9b no injected
reference (process), 9c overlap alarm against the frozen synthetic reference list (thresholds calibrated before
freeze), 9d arm-neutral tool screen. 9a/9b and 9c reported separately. Never "original", "no copied material" or
copyright clearance. Fallback if 9c cannot be qualified: 9c descriptive, 9a/9b kept as the hard guard, fixed
prospectively (part 4 §1.9).

## 9. Matched resources (v4 2.3, 19 rows; R5/R6/R7 keep 19)

| # | Resource | v5 rule (changes from v4 in bold) |
|---|---|---|
| 1 | Model, id, effort, sampling, thinking | identical (pending owner 6) |
| 2 | System text, brief facts, rules, schema | fixed portions byte-identical except the tool list and one quoted GEN sentence |
| 3 | Song facts at window start | **fixed fact fields chosen at F0a-2; fixed portions byte-equal, state-dependent portions equal in definition, built by the same code, sha256 logged (b89 C-12)** |
| 4 | Initial state | identical, brief-only, note-empty (§4) |
| 5 | Validation diagnostics | identical full issue text, 20-line deterministic order; **no tool-only oracle or hidden budget leaks into issue, truncation or provider text (R7 point 9)** |
| 6 | Checks inside an attempt | **ordinary validation available to both; accept-on-check byte-identical where a check exists** |
| 7 | Repairs | **2 answer-defect repairs in both (§10)** |
| 8 | Max output tokens per request | 3000 in both (R: b47) |
| 9-10 | Cumulative output and input tokens per song | one value each, from F0b-4 bounds |
| 11 | Requests | **N = 3 per attempt including the terminal request; at most 9 per window, 144 per song only if every dispatch is counted (R7 §5)** |
| 12 | Wall clock per song | one deadline; tool execution and harness checks count; no request after expiry |
| 13 | USD per song | **C (uncached-equivalent allowance) enforced; n_G from U (§14), not C = min(W, 30)** |
| 14 | Critique | 0 |
| 15 | Native fill | none |
| 16 | Final pipeline and oracle | same code path and commit; oracle independent (NE5') |
| 17 | Stops, retries, uncertain requests | **§11 classification; one definitive no-send retry only if registered; no resend of uncertain** |
| 18 | Order and cache | balanced rotation; cost with and without cache credit |
| 19 | Workers | 1 |

## 10. Request and repair (v4 2.2, 3.3; b89 C-10, C-11; R7 §5)

- N = 3 requests per attempt, terminal request included; initial attempt plus at most 2 repairs per window; no dummy
  calls; P+ and GEN may stop early. A repair follows an **answer defect** only: unparsable, ingest-rejected, truncated,
  malformed terminal answer, tool loop exhausted without a valid answer, invalid final. Provider transport failure,
  budget refusal, cancel, deadline and unknown dispatch are **stops**, not repairs (R7 point 10).
- A valid model content refusal is an assigned-policy failure with no repair (I, pending owner confirmation).
- **Halt the song** when a required window exhausts its repairs or meets a provider, budget or cancel stop; remaining
  windows `not_attempted` (verdict: part 5 §2).
- MG-1101 terminal request with tool history: BLOCKED until official provider-contract proof for the pinned API/SDK
  version plus an offline serialized-payload test (R7 §5, r7.md:115); a terminal answer that calls a tool is an invalid
  final (repair within bounds), never dispatched. No N+1.
- The 14 contract points with R7's amendments: part 5 §1.

## 11. Operational stops (v4 6.7; b89 C-10)

| Stop | Class | Counts as (I) |
|---|---|---|
| Song reaches C, token or request ceiling | model-side ceiling stop | Q = 0 in both arms (not rescued by contingency) |
| Answer defects exhaust repairs | assigned-policy failure | Q = 0; halt |
| Provider transport error, 5xx, timeout after send | provider-side stop | Q = 0 if initiated; sensitivity row; **no automatic resend** |
| Uncertain dispatch | held | reservation held until reconciled; never resent; Q = 0 |
| Definitive zero-token no-send refusal (documented, e.g. spend refusal before acceptance) | administrative | eligible for one same-cell retry **only by a registered rule**; first attempt kept; no cap reset (R7 point 8) |
| External run/share/key block before a pair starts | administrative | pair not started: missing, inside bounds |
| Deadline or cancel | stop | Q = 0 if initiated |

- Provider 400 or latency alone is never "definitive no-send" (R7 §4 pilot). Prior lane key-switch rules (CLAUDE.md
  2026-12-10) do not authorise this study's retries (R7 §4 contingency); a new prospective funding rule is needed.
- **C-10 resolution (I, research concedes to R5/R7):** v4's "ceiling per attempt, last attempt scored" is withdrawn.
  The only retry is the definitive zero-token one above; since attempt 1 reached no model, scoring the retry is not
  selection; attempt-1 ITT is still shown.

## 12. Pilot (v4 7.2-7.3; b89 C-07; R7 §4)

- 8 pairs, 16 cells, 40 USD pot, from a separate brief stream; never pooled with the main block.
- Liability: **(a) C_p = 2.50 per cell including any eligible retry (r = 0), or (b) C_p = 2.00 per attempt with four
  extra attempts separately reserved (16 + 4 = 20 attempts x 2.00 = 40)**. Default: no retry (R7); (b) only if the owner
  approves one definitive zero-token no-send retry per cell. Accounting: part 3 §4.
- Every initiated attempt counts (booked plus worst-case held); capped attempts enter as ">= C_p", never imputed as
  measured C. Per-assigned-cell mean divides by 8 per arm; per-attempt mean shown apart.
- Statuses: the 10 kinds of part 3 §4, all accounted; no unresolved hold, unstarted cell or missing required log for GO.
- Feasibility band (V4-1): pooled qualified songs k in 2..14 of 16, direction-free (part 2 §6); outside: no-go. Cap
  no-go: 2 or more of 8 songs in either arm stop on C_p (b85r6 7.3); pooled cost and status only reach the operator;
  per-arm operational facts go to the independent custodian.
- A no-go needs a fresh owner decision and design; never adjust C, N or the treatment on observed pilot outcomes.

## 13. Reservation (v4 3.1, 4.6-4.7; b89 C-06, C-08)

- Four money quantities: billed, booked (cache-priced, in code), booked uncached-equivalent C (design; not in code at
  3190b5597, V: b85r6 7.1), per-request worst-case reservation w; plus U, the proven per-song liability bound (part 3).
- Before each pair: reserve **2U** from the evaluation pot; whole-pair and per-request atomic reservation; every request
  consumes every applicable cap; no ordinary overrun; unknown settlement held until reconciled; micro-USD rounding up.
- A pair starts only if E - spent - held >= 2U. The contingency never starts, finishes or rescues a pair (b89 C-06).
- Contingency 60 USD allow-list: part 3 §5.

## 14. n_G rule (v4 4.5; b89 C-05, C-13)

- **n_G = min(150, 10 floor(300 / (20 U)))**, U from F0b-3/4 (part 3 §1); C replaces U only if U <= C is proven.
  Guarantees financial capacity only, not execution or analysability (R7 §4).
- Thresholds (V, part 2 §7): 150 at U <= 1.00; 120 at <= 1.25; 100 at <= 1.50; 90 at <= 5/3; 80 at <= 1.875; 70 at
  <= 2.1428; 60 at <= 2.50. R7's row "1.67 -> 80" is right for 1.67 but the 90-pair boundary is 1.6667 (I: quote U to
  four decimals).
- Floor: **n_G >= 100** recommended (V4-4); 60-90 only on the owner's explicit acceptance of coarse precision, and
  research then recommends holding the money (b89 C-13). n_E (expected-cost n) is a scenario only, never "funded".
- F0 does not pass by setting C artificially low: a C that routinely stops GEN before its intended workflow is not the
  study (R7 §2, r7.md:38).

## 15. Extension (b89 C-05; R7 §4)

- **Option A (recommended):** the core n_G is the sole primary. After the core, a script that sees no Q value starts
  blocks of 10 pairs in sealed order while E - spent - held >= 20U, up to 150 pairs; each block reserved 20U in full; no
  contingency starts. Extension blocks give a separately pre-specified supplementary estimate and a pooled descriptive
  estimate; a larger favourable result is never promoted.
- Option B (combined primary) only if an independent reviewer verifies coverage under the exact cost-dependent rule;
  research's simulation finds near-nominal coverage in its models (part 2 §5), which is not that verification.
- Option C: no extension; unused money stays.
- Never-started reserve briefs are not missing core cells; a begun committed block's unstarted pairs get explicit
  missing status and bounds.

## 16. Analysis (v4 6.1, 6.4-6.5; b89 C-15)

- Primary: paired difference with Newcombe 1998 **method 10** 95% interval (Wilson without continuity correction,
  continuity-corrected phi; rulings §36, R; goldens part 2 §1), on the core.
- Report numbers first: "the difference was X (95% CI a to b)", then the four cells (both, GEN only, P+ only, neither).
  Categories only after that sentence; "within plus or minus 0.10" only if the whole interval lies inside (-0.10, 0.10)
  and that claim was pre-specified (b89 C-15). The 0.10 margin is a discussion threshold, never an equivalence claim
  because the interval contains 0 (V3-1).
- Retain the primary estimate even if more than 10% of songs stop on a ceiling; caveat the workflow reading; no
  categorical benefit claim under severe ceiling concentration or a pre-specified floor/saturation flag (V3-3).
- Key secondary: qualified songs per booked USD per arm. Mechanism measures descriptive (tool calls, repairs per window
  0/1/2/never/not_attempted, Q10 origin shares, Q9 filtered matches, stop classes).

## 17. Missingness (v4 6.3)

- Started and failed = Q 0 (never missing). Unstarted intended core pair (external block, budget, key) = administrative
  missing; report worst-case and best-case bounds for delta_Q and the intended/attempted/evaluable denominators.
- No missing-at-random claim for a cost-dependent tail (R7 §4 contingency). First-attempt sensitivity shown whenever a
  retry exists.

## 18. Sensitivities (v4 6.2)

Method 8 interval; exact McNemar on the discordant pairs; attempt-1 ITT; provider-side stops counted as failures vs
excluded (descriptive); recorded-trajectory truncation at 0.75C and 0.5C (exact for the recorded path only if the
prefix-equivalence mocks pass, else labelled "trajectory sensitivity", b89 C-09); extension supplementary and pooled
(option A); bounds for missing pairs; brief-family clustering if the grid has families (I).

## 19. Listening appendix (v4 6.8)

Optional, owner-only, after the primary is fixed; separately authorised; at most 60 minutes; randomized order with the
key outside the folder; equal pad length and counts per arm; tool-cue flags; no participant study; no effect claim from
one listener (R7 §7, r7.md:145).

## 20. Engineering prerequisites (v4 11; b76/r19-32 E-35..E-39; R7 §2, §6)

| Item | Needed for | Source |
|---|---|---|
| Per-song ceiling layer, reservation-before-request rule, single authority, replay-identical | §9 row 13, §13 | b85r6 9.3 points 1-3 |
| Uncached-equivalent counter and per-request log (committed-before, w, cap hash, ms time) | §13, §18 | b89 C-08 |
| Raw answer log and tool-result log on every request | Q9, Q10, Q11 | b85r6 5.0 F5 |
| Brief-only initial-state builder; critique 0; no provider subset | §4, Q9a, Q10 | F2, F3, F6 |
| P+ validation path; GEN accept-on-check; symmetric answer-defect repairs | §2, §10 | v4 E20; b85r6 9.1 fact 6 |
| MG-1101 terminal request conformance | §10 | R7 §5 (BLOCKED) |
| GEN adapter and census (MG-1133, FS-D) | §5 | R7 F0b-1 |
| Note sidecar; NE5' independent oracle; PB-36; NE6' | Q10, §13 | R7 F0b-2/3 |
| MG-1141 role outcomes, MG-1142 skip propagation | Q11, records | b81; R7 §1 |
| MG-1129 true method 10 with goldens | §16 | b11; rulings §36 |
| MG-1096 pop milestone recorded pass | pilot GO | R7 §6 |

## 21. F0 acceptance (b89 C-14; R7 §2)

F0a (read-only design) and F0b (implementation and qualification, after release and build holds). Exit receipts
F0a-1, F0a-2, F0b-1..F0b-5 as in R7's table (r7.md:30-36), each PASS, FAIL or BLOCKED/UNKNOWN with exact evidence;
local Qwen optional for plumbing only. Research-specific acceptance values:

1. Priced bounds give U with n_G >= 100 at a C that ordinary synthetic GEN and P+ paths rarely reach (part 3 §6).
2. Both arms reach Q = 1 on development briefs through the independent oracle (mock or local), and the oracle fails
   closed on every planted negative (parts 4 §1.8, §2.4).
3. Reservation stop, uncached counter, held-reservation accounting and prefix-equivalence pass on planted logs.
4. GEN census and Q9 tool screen pass; Q9 thresholds frozen by hash on synthetic calibration only.
5. MG-1101 conformance proven or the item stays BLOCKED (no pilot).
6. F0a-2 also fixes the brief-writer rule (section 3.1): the grammar, the pool sizes, the isolation inputs list and the
   copying and imitation checks, all hashed before any brief is written.
F0 PASS means "eligible to request a pilot", never authorisation.

## 22. Independent review

- Statistics reviewer: re-derives method 10/8 on the Table III goldens, exact McNemar, coverage at D up to 0.50 and the
  chosen extension option (part 2). Q9 calibration reviewer: blind to arm outcomes, sees the tool inventory only for
  fairness. Oracle independence review of NE5' and the Q1-Q8 parser. Research and PM give separate verdicts; owner signs.
  Internal red teams are not external peer review (b85r6 1.2 receipt 2).

## 23. Owner choices (v4 13; after F0, before freeze, never from realized differences)

| Choice | Research recommendation (I) |
|---|---|
| V3-1 margin | 0.10 as discussion threshold only |
| V3-2 treatment | GEN, conditional on F0a-1/F0b census |
| V3-3 ceiling stops | primary kept; saturation/concentration caveat; no categorical claim under flag |
| V4-1 pilot band | 2..14 of 16 pooled, direction-free |
| V4-2 N | 3 (N = 4 in both only prospectively after priced F0, requalify n_G) |
| V4-3 Q11 | uniform Q1..Q11 (A); B only by prospective choice at F0 exit |
| V4-4 floor | n_G >= 100; 60-90 only with explicit acceptance, research would hold the money |
| New: extension | option A |
| New: pilot retry | none (r = 0, C_p 2.50 per cell) |
| New: Q9 fallback | 9c descriptive with 9a/9b hard, only if calibration fails |
| New: 8-bar onset form rule; SysEx | declare the onset rule; exclude SysEx |
| Legacy 1, 2, 3, 6-11 | as v4 §13, with 9 replaced by §11 and 11 by a new dated cap and keys |
