# B87: design v4 of the 400 USD study (complete qualified songs, read-only song tools against a strong plan-only comparator, equal maximum resources)

Date: 2026-12-10 (EST). Doc-only research agent, study-design lane, for the research lead. This is a **DRAFT for owner
decision**. It freezes, registers, seals, draws and spends nothing. Nothing was built or run against the product. No
existing file is edited. No RC1 outcome, adherence value, cells status, result file, analysis output or study output was
read or is stated. Every number is a planning value, a code constant cited from b70 part 4, a published golden row, a
code fact read at `3190b5597` (named where used) or a simulation on assumed parameters (section 6.5, method stated).

Governing inputs:

- `b75-study400-design-v3.md` (v3). v4 starts from it. Every section says **carried from v3 §x** (unchanged or with
  the edits named) or **new**.
- `b82-v3-redteam.md` (b82): 1 blocker, 9 majors, 13 minors. Every finding is answered; the disposition table is
  section 15.
- `b81-mg1141-1142-acceptance.md` §2.5 (Q11) and §1.1-1.2 (truncation paths, wire `result` event fields).
- The research lead's dispositions for b82 (X1, M1-M9, mechanical minors), relayed in the brief for this note.
- Through v3: `b70/part-4-study400-verdict.md`, `b47-study400-prereg-draft.md` rev 2, steer.md 13.R3 sections 3B and 4
  (40/300/60), `b70/part-5-7-8-9-11.md` §7 and rulings §67 (listening appendix).

Code citations are part 4's, at `3190b5597`: `rv:` = `tests/tools/real_validation.cpp`, `fsw:` =
`src/orchestration/full_song_workflow.cpp`. One new code read for M3: the harness reader `score_summary` and
`score_sections` output fields in `windowTools` (rv, `git show 3190b5597:tests/tools/real_validation.cpp`, the block
after the "MG-375 effort-medium run" comment). Nothing else was re-read.

Markers (as v3):

- **[engineering confirms]**: the route or a tool must behave a stated way; the paid pilot is blocked until engineering
  answers in writing on the study build. All are in 11.2 (E1-E24).
- **[pending owner N]**: an owner choice; N is the b42 number, `V3-k` from v3 or `V4-k` new in v4 (section 13).
- **[lead]**: a planning input from the lead's engineering lookup.

---

## 0. What v4 changes (new)

v3 replaced b47 rev 2 with the owner's question (section 14 of v3 keeps the b47 trace; it is carried unchanged as
section 14 here). v4 changes v3 in ten places, all from b82:

1. A direction-free **pilot feasibility gate** on the pooled qualified count, and **no category** when the pooled
   analysed qualified rate is below 0.10 or above 0.90 (X1; 6.5, 7.3).
2. P+ is named plainly as a **strong plan-only comparator**, not the owner's "same plan-only workflow"; title, question
   and abstract rule carry the contrast label (M1; 1.1, 1.3, 2.2, 6.4).
3. **Equal check budget:** T's accepted checked draft is final with no extra turn (accept on check), so both arms have
   at most three checked drafts per attempt (M2; 2.2, 2.3).
4. The **inlined song facts** are a fixed field list, identical in both arms (M3; 2.3 row 3, 2.4).
5. **C = min(W, 30)**: no USD stop when the dry-run worst case fits. Token, request and wall-clock ceilings are
   structural or 3 x the pooled pilot maximum. Latency-caused stops are provider-side. Stops are reported per arm (M4;
   3.1-3.4, 6.7).
6. The **ceiling-curve sensitivity** is called exact only if the route stops on booked spend; otherwise it is labelled
   approximate (M5; 3.2).
7. **n planning** uses the pilot all-attempt mean with a stated 25% upper allowance; the 1.5 x maximum check is dropped;
   n is any even number (M6, m2; 4.5).
8. Q1, Q2 and Q10 are named **product-dependent**; Q10 gets an independent cross-check; Q1 and Q2 are marked and get
   planted log fixtures (M7; 5.2, 5.3).
9. **Q11** is check 11 (eleven checks), defined on file-level wire facts, with a schema-gap rule (not estimable, not
   fail); dropped commentary does not fail (M8; 5.2).
10. Planning discordance **D up to 0.5**; the probability table is recomputed on a 4 x 3 x 4 grid plus floor rows, with
    seed and method stated; n and the no-go floor are restated with the half-widths they buy (M9; 4.5, 6.5).

---

## 1. Study information

### 1.1 Title (carried from v3 §1.1, reworded for M1)

"Does access to read-only song tools change the probability of delivering a complete, independently qualified MIDI
song, compared with a strong plan-only workflow that receives automatic check feedback, under equal maximum resources?
An exploratory paired two-arm comparison of Claude [model id pinned at freeze] at [effort pinned at freeze], one route,
one four-track template, one tool set." [pending owner 1] [pending owner 6]

- The tool words follow owner choice V3-2: option A (recommended) gives "read-only song tools"; option B gives
  "generation-assistance tools". The title never says "typed musical tools" for a harness-only set, and never "MCP"
  (1.5).
- The five limits (one model, one route, one template, one effort, one tool set) stay in the title.
- **Contrast label** (used verbatim in 1.3, 2.2, 6.4 and the abstract): "model-chosen reading and checking through a
  tool loop, versus automatic check feedback after every draft, at the same three requests and at most three checked
  drafts per window attempt".

### 1.2 Label and registration (carried from v3 §1.2, unchanged)

- **Exploratory.** Estimates with 95% intervals. No p value, no alpha, no verdict words in the abstract.
  [pending owner 2]
- The frozen protocol is committed on research/paper with its sha256 and an EST time. The sha256 is posted on a public
  timestamped registry before the first paid pilot send. The text may stay embargoed until the paper.
- An independent statistics reviewer (not the research lead, not engineering, not the custodian) is named by the owner
  before freeze and reads sections 3-7 and Annexes F and G before freeze. Comments and dispositions are committed with
  the frozen protocol. [pending owner 2] [pending owner 10]

### 1.3 Research question (carried from v3 §1.3, edited for M1 and m8)

The owner's question, verbatim as quoted in part 4 §1: "On fresh original full-song briefs, does access to a fixed set
of typed musical tools increase the probability of delivering independently qualified MIDI under equal maximum
resources versus the same plan-only workflow?"

What v4 actually estimates, stated plainly:

- **The comparator is not "the same plan-only workflow".** The shipped plan-only workflow gives the model no check
  feedback inside a window attempt. v4's comparator P+ gets the product's acceptance check run automatically after every
  draft, with the full issue text, and the song facts inlined. That is a **strong plan-only comparator**. It is chosen
  so that T's advantage cannot come from feedback alone, but it means the study answers a narrower question than the
  verbatim one: whether letting the model choose when to read the song and when to check a draft helps **over a
  workflow that already checks every draft**. A null or negative estimate does **not** show that tools fail to help
  over the plain plan-only workflow. The plain workflow (b47's P) is not run in the paid study; a P vs P+ split is at
  most a 0 USD local Qwen side table, never pooled [pending owner 1].
- **Operational form:** for a new brief, run once with read-only song tools (T) and once as the strong plan-only
  comparator (P+), under the same ceilings and the same check budget; estimate the difference in the probability that
  the run ends with one complete song that passes all **eleven** independent checks of section 5.2. Contrast label as
  1.1.
- **Direction:** "increase" is the owner's wording, not a hypothesis. The estimate is two-sided with no direction stated
  in advance (m8).

### 1.4 Estimand (carried from v3 §1.4, edited)

- **Primary estimand:** delta_Q = Pr(Q_T = 1) - Pr(Q_P+ = 1), the paired difference in the probability that a song is
  qualified (section 5.2, eleven checks), over briefs drawn from the grid of 4.2, at the equal ceilings of section 3
  and the equal check budget of 2.3.
- It is the effect of **assigned access** to the tool set, over the strong comparator, under the contrast label of 1.1.
  It is not the value per tool call, not a transport effect, not musical quality, and not the effect over the plain
  plan-only workflow.
- No direction is stated in advance. The study is an estimate with an interval, not a test.
- **Smallest difference of interest:** delta = 0.10, used only to name the result category (6.5). At the planning
  discordance of 6.5 the category "within plus or minus delta" is close to unreachable at D >= 0.30; this is stated to
  the owner with the choice. [pending owner V3-1]

### 1.5 What the study does not claim; MCP wording rule (carried from v3 §1.5, unchanged apart from the title rule)

- The endpoint is a file-and-log property checked by an oracle. Eight of its eleven checks are independent of the
  product; three (Q1, Q2, Q10) depend in part on product-written logs and are marked so (5.2). It is not musical
  quality. Under the no-participant rule no listener outcome is evidence of quality.
- Results cover one model, one route, one template, one effort and one tool set. A same-design local Qwen run, if made,
  is a separate table and is never pooled.
- **MCP wording rule (part 4 §4).** The arm is called "read-only song tools" (option A) or "generation-assistance
  tools" (option B). No sentence in the protocol, results, paper or abstract says "MCP tools", "MCP transport" or "over
  MCP" unless **MG-1135** (proposed, not allocated: in-app adapter vs stdio MCP parity, pinned allowlist, schema and
  handler digests, transport label) is recorded pass on the study build. Even then the paper may say only "the same
  handlers and schemas as the stdio MCP server". Under option A the readers are harness tools (rv:1663-1668), so
  MG-1135 cannot apply to them and the MCP wording is never available. No sentence may say anything about Claude Code
  over MCP. The steer 13.4 item 3 line is reworded in the amendment.

---

## 2. Design plan

### 2.1 Study type (carried from v3 §2.1, unchanged)

Paired within-brief experiment. Each brief, with one seed, runs once in each of **two arms** (a pair). No human
participants. The plain plan-only arm P of b47 is dropped from the paid study (1.3). [pending owner 1]

### 2.2 Arms (carried from v3 §2.2, rewritten for M1, M2, m11)

| Arm | Name | What it gets inside one attempt at a window |
|---|---|---|
| P+ | strong plan-only comparator with automatic check feedback | No tools. After each draft the harness runs the acceptance check of `window_check_draft` with the **same strict metric-part-off flag** as T's tool (m11) and, if it rejects, returns the full issue text (code, path, message, at most 20 lines) as a plain user turn. An accepted draft is final. The third draft is final whether accepted or not; the route's window acceptance then decides. At most N = 3 provider requests. |
| T | read-only song tools | The tool set of 2.5 through the provider tool loop, one tool call per turn. **Accept on check:** when `window_check_draft` accepts a draft, the harness takes that checked draft byte for byte as the attempt's answer and ends the attempt with no further request [engineering confirms E20]. The MG-1101 final no-tool turn is used only when the request ceiling would otherwise be reached without an accepted check; it counts inside N, and its answer goes to the route's window acceptance as P+'s third draft does. At most N = 3 provider requests. |

**Check budget per window attempt (equal by construction):**

| | P+ | T |
|---|---|---|
| Provider requests | at most 3 | at most 3 |
| Checked drafts | at most 3 (harness check after drafts 1 and 2, route acceptance on draft 3) | at most 3 (tool check on requests 1 and 2, route acceptance on the final no-tool answer), **minus one for each read call** |
| Accepted draft | final, no further request | final, no further request (accept on check) |
| Check cost | harness check costs no request | a check call costs the request that carries it; the check itself costs no extra request |

So T has the same check budget as P+ when it does not read, and spends one checked draft per read. That trade is the
treatment and is named in the contrast label. If engineering cannot deliver accept on check (E20), the asymmetry is
named in the contrast label ("T needs one more request to finalise an accepted draft") and "accepted check, different
final answer" per arm becomes a named mechanism measure (5.5).

Both arms: repairs 2 after a failed attempt, with the same full issue text. Critique 0. No native fill.

Primary contrast: **T vs P+**, labelled as 1.1. For each attempt the result file records whether the final answer is
byte-equal to the last checked draft (descriptive; with accept on check it is equal by construction whenever a check
accepted).

**N = 4 alternative** [pending owner V4-2]: N = 4 in both arms would let T read once and still have three checked
drafts. It raises cost per pair by up to a third and lowers the fundable n. Recommended: **N = 3**, because the equal
check budget already holds and the read-for-check trade is the treatment the owner asked about; N = 4 is listed so the
owner can choose a treatment where a read is free of check cost.

### 2.3 Matched resources (carried from v3 §2.3, rows 3, 6, 11-13 edited)

| # | Resource | Rule |
|---|---|---|
| 1 | Model, provider, exact model id, effort, sampling (provider default temperature), thinking budget | identical [pending owner 6] |
| 2 | System text and brief facts (key, tempo, meter, form, sections, roles, MGL and result schema, rules) | byte-identical apart from the tool list and one quoted T-only sentence (2.4) |
| 3 | **Song facts at window start** | The **inlined song-facts block** of 2.4 (fixed field list), built from the same snapshot T's readers read, canonical JSON, identical in both arms; its sha256 per window is in the matched-request test. [pending owner 7] |
| 4 | Initial state | identical empty song built from the brief's fields only (2.6) |
| 5 | Validator diagnostics | identical full issue text between and inside attempts; P+ harness check runs with T's strict flag |
| 6 | Check budget inside an attempt | at most 3 checked drafts in both arms (2.2); an accepted draft is final in both; no forced wasted calls |
| 7 | Repairs after a failed attempt | 2 in both |
| 8 | Max output tokens per request | 3000 in both |
| 9 | Cumulative output-token ceiling per song | one value, structural (3.4) |
| 10 | Cumulative input-token ceiling per song (tool definitions and tool results count) | one value (3.4) |
| 11 | Provider requests per window attempt (N = 3) and per song (structural, 144) | one value each; tool turns and the MG-1101 final turn count inside |
| 12 | Wall-clock ceiling per song | one value (3.4); T's tool execution and P+'s harness check time both count (m12) |
| 13 | USD ceiling per song C, booked uncached-equivalent | C = min(W, 30), one value for both arms (3.4) |
| 14 | Critique rounds | 0 |
| 15 | Native fill | none |
| 16 | Final pipeline: compile, ingest, merge, export, oracle | identical code path and commit |
| 17 | Provider-side rerun rule, key switching, no resend of uncertain requests | identical (6.7) |
| 18 | Order and cache exposure | balanced rotation (4.4); cost reported with and without cache credit |
| 19 | Workers and concurrency | 1 |

N = 3 provider requests per attempt, the MG-1101 final turn included. The `--tool-turns` value that gives exactly N in
T and the P+ setting that gives at most N are fixed at freeze from a recorded 0 USD mock run of both arms with its log
hash quoted. [engineering confirms E5] At most one tool call per turn in T. [engineering confirms E6]

### 2.4 Fixed strings, the inlined song-facts block and the matched-request rule (carried from v3 §2.4, block added for M3)

- Shared, both arms: "Before answering, make sure the window follows every rule above."
- T only (the only text difference besides the `tools` list): "You may use the listed tools to read the song and to
  check a draft."
- P+ feedback turn: "The draft was checked and has these issues: <issue lines>. Fix them and answer again."

**Inlined song-facts block (M3), identical in both arms, recommended option 7a** [pending owner 7]:

- Source snapshot: the window job's base snapshot, the same snapshot T's readers read (rv, `windowTools(..., base,
  ...)`), at the start of the window attempt. For a repair attempt the snapshot is unchanged (a failed attempt adds no
  notes).
- Content: exactly two objects, in this order, under the header line "Song facts (read only):".
  1. `score_summary`: `key_tonic_pc`, `key_scale`, `bpm`, `meter`, `ppq`, `bars`, `sections` (count), and `tracks`, one
     entry per track with `name`, `role`, `program`, `notes` (count), `low`, `high` (lowest and highest pitch, -1 when
     the track is empty).
  2. `score_sections`: `sections`, one entry per section with `label`, `type`, `start_bar` (1-based), `bars`, `energy`,
     `tension`.
- Encoding: the same handler output T would receive from those two tools, serialised as canonical JSON (sorted keys, no
  insignificant whitespace, UTF-8). No clip is needed: four tracks and at most three sections bound its size.
- Not inlined: `score_notes`, `score_harmony`, `score_motifs`. T can read them on request.
- Consequence, stated in the protocol and the paper: **"T has the same structural facts as P+, and in addition can read
  notes, chords and motifs of the song so far on request, at the cost of one checked draft per read."** The arms differ
  in information available on request as well as in access mode; both are inside the treatment.
- **Option 7b** (not recommended): also inline the full output of `score_notes` for every track over every written bar
  (200-note clip per call, as the tool), `score_harmony` over every bar and `score_motifs`. The arms would then have
  the same information and T's readers would be redundant; the treatment would reduce to check timing. Larger inputs in
  both arms raise cost and lower n.
- If the summary or sections handler output changes on the study build, the field list is re-read from the study build
  and frozen in Annex F before the pilot [engineering confirms E13].

**Matched-request rule:** after removing the `tools` list, the T-only sentence and the P+ feedback turns, the first
request of every attempt is byte-equal across arms, window by window, including the inlined block; the block's sha256
per window is logged in both arms and compared. A planted one-character change in the block, and separately in the
system text, must fail the test. [engineering confirms E14]

### 2.5 Tool set (carried from v3 §2.5, unchanged apart from names)

The tool set is an owner choice between two shapes. [pending owner V3-2]

**Option A (recommended): read-and-check set, "read-only song tools".** `score_summary`, `score_sections`,
`score_notes`, `score_harmony`, `score_motifs` (harness readers with the meaning of the registry's score readers;
they read the window job's base snapshot, rv:1663-1668) and `window_check_draft` with its metric part off by a strict
flag. `metrics_catalog` and the three `evaluate_*` tools are **not** offered (b15 F1(a);
`durable_critique.cpp:428-447`).

- Needs either a new fixed-subset strict flag (FS-D / MG-1133), or `--rich-tools yes` plus a strict flag that removes
  `metrics_catalog` and the `evaluate_*` tools. `--rich-tools no` does **not** give this set (rv:2029, 2041-2044;
  fsw:396). [engineering confirms E1]
- Six tools: inside the 16-per-role and 20-per-request caps.
- Two of the six (`score_summary`, `score_sections`) return what the inlined block already holds (2.4). They stay
  offered so the tool list is the shipped harness set; calls to them are counted per arm (5.5).

**Option B: generation-assistance set** (the 23-tool candidate, cut to fit). As v3 §2.5: 23 > 16 per role
(`role_tools.h:26`) and 23 > 20 strict per request (`toolloop.h:20`); per-request caps of 24 optional and 16
union-typed parameters (`structured.h:42-43`); nine of the 23 in no role set (`role_tools.cpp:31-94`); registry
`score.*` readers cannot read a draft branch (rv:1664-1666); a different treatment and title. Needs a cut and bindings.
[engineering confirms E2, E3]

Before the tool set is frozen, engineering supplies (part 4 §6.4) the role binding; the per-role, per-stage list with
cap and parameter counts; per tool its source, handler entry, schema sha256, handler digest, side-effect class and
snapshot read; the loop settings; MG-1135 status and the permitted label; and a 0 USD mock census of the tools offered
per request in each arm, hash-matched to the protocol. [engineering confirms E3, E4, E7, E8]

### 2.6 Complete new songs only (carried from v3 §2.6, item 6 added for M8)

- The route as shipped composes against the MG-060 reference with a hard-coded system text (rv, `WindowContextProvider`
  states "five-minute, seven-track progressive trance study in D minor at 128 BPM"); its tools call the reference "the
  song you are writing against" (rv:2022-2024); every window is written into a base snapshot (fsw:381-412). The study
  does not use it as shipped.
- Study route requirements (MG-1133 brief input plus a new acceptance item): [engineering confirms E9-E11, E21]
  1. Start from an empty song built only from the brief's structured fields.
  2. No reference notes or reference facts in any snapshot, request, system text or tool text. A planted test with the
     MG-060 reference loaded must fail.
  3. Every note in the exported MIDI comes from an accepted model answer in this run (Q10).
  4. No native fill.
  5. One complete export per song.
  6. Engineering states which Coordinator roles, if any, run on the study route besides the window tasks, and whether
     the route writes `generation.role_outcomes` (MG-1141). This decides only the cross-check part of Q11 (5.2).
- "Complete" is a property of the MIDI file (Q4-Q7), not "every window task accepted". Window acceptance is a process
  event and stays a mechanism measure (5.5).
- After a window exhausts its repairs, the route either continues with the next window or halts the song, the **same
  in both arms**, named at freeze. [engineering confirms E11]

### 2.7 Form (carried from v3 §2.7, unchanged)

4 tracks (drums, bass, harmony and lead roles from the brief's preset), 4/4, 32 bars in 2-3 sections of 8 or 16 bars,
16 eight-bar window tasks, all written by the model. About one minute at 128 BPM. The form, turns, flags and the
endpoint tables of 5.2 are frozen before the pilot and never change after it. The 16 windows are the route's mechanics
only.

### 2.8 Study build (carried from v3 §2.8, unchanged)

One qualified release, named by commit and binary sha256 at freeze, copied out of any build tree (never a gate or slot
binary). Every row of 11.1 is recorded pass on it, MG-1141 included. The study never runs on the RC1 frozen bin-root or
the reserve build.

### 2.9 Blinding and operator fields (carried from v3 §2.9, result-only list edited)

- No person reads a song during the study. The oracle computes every outcome.
- The analyst sees no brief text, per-brief attribute, seed or per-arm value until the main block ends.
- **Operator fields** (complete list, copied into Annex F): cell id, arm label, attempt number, exit code, elapsed
  time, key index, running spend total of the whole block (both arms summed). Nothing else.
- **Result-only fields** (never in the operator log, driver output or trigger output): per-song or per-arm cost, token
  counts, requests, tool calls, read calls, check calls, repair turns, ceiling-stop flags and which ceiling bound,
  window outcomes, truncation counts, Q1-Q11 values, Q11 estimability, the qualified flag, failed-component counts. The
  L47 grep test covers every one.
- The pilot trigger output adds exactly two pooled fields (7.3): the feasibility band status and the pooled ceiling-stop
  count per ceiling type. Neither has an arm value or a sign.
- A driver fault or a key switch is handled from operator fields only. A ceiling stop needs no operator action.

---

## 3. Equal maximum resources and budget counting

### 3.1 The ceilings (carried from v3 §3.1, edited for M4)

One set of ceilings per song, the same for both arms, frozen before the evaluation set opens:

| Ceiling | Value | Kind |
|---|---|---|
| USD, booked uncached-equivalent (billed USD reported beside) | C = min(W, 30) | dry-run worst case, capped by the contingency |
| Provider requests per window attempt | N = 3 | structural |
| Provider requests per song | 16 windows x 3 attempts x N = **144** | structural |
| Cumulative output tokens per song (thinking included) | 144 x 3000 = **432,000**, plus 144 x the thinking budget if the provider books thinking outside the 3000 limit | structural |
| Cumulative input tokens per song (tool definitions and results included) | the structural bound from the FS-A dry run if it supplies one; otherwise **3 x the pooled pilot maximum** | structural or 3 x pilot maximum |
| Wall clock per song | **3 x the pooled pilot maximum** song wall time | 3 x pilot maximum |

The ceilings are not disclosed to the model in either arm. The route stops a song at the first ceiling reached and
records which one and its stop rule (3.2 item 2). [engineering confirms E15]

With C = W, a USD stop is impossible by definition of W (the worst case of the route at these settings), and the
request and output-token ceilings are reached only at the structural end of the route. The only ceilings that can bind
before the structural end are input tokens (if set from the pilot) and wall clock.

### 3.2 How a ceiling stop counts (carried from v3 §3.2, edited for M4, M5, m10)

- A ceiling stop is a failure (Q = 0) in both arms under the same ceiling, **except** a wall-clock stop classed
  provider-side (below), which is a provider-side halt under 6.7 (rerun once as the same cell).
- **Latency classification of wall-clock stops:** a wall-clock stop is provider-side when the song's median provider
  call time exceeds 2 x the pooled pilot median call time, or when any single call in the song exceeded bound B (6.7).
  Otherwise it is model-side (Q = 0). The rule is part of the frozen classifier and is tested on planted logs.
  [engineering confirms E22: per-request call start and end times in the wire log]
- The bias concern (stops fall on the arm with more input per request) is handled by:
  1. **Ceilings set structurally or high** (3.1, 3.4), so stops should be rare.
  2. **Ceiling-curve sensitivity (USD only).** From the per-request log, each song is re-scored at 0.5 x C and
     0.75 x C. The re-scoring uses the route's own stop rule as stated in E15:
     - if the route stops **on booked spend** (the request whose booking crosses the ceiling is the last one, and no
       request is refused for its reservation), the re-scoring is **exact**, because the ceiling is not disclosed to the
       model and a run under the lower ceiling would have run identically up to the crossing;
     - if the route **refuses a request whose reservation would exceed the remaining allowance**, or uses any other
       rule, the sensitivity is reported and labelled **"approximate, not exact: the route's stop rule is <rule>"**.
       It is still computed by applying the stated rule to the logged per-request reservations where E16 logs them.
     Only the USD ceiling is re-scored. Token, request and wall-clock ceilings are not re-scored, and this is stated.
     Higher ceilings cannot be simulated.
  3. **Unstopped-pairs sensitivity.** The primary interval on pairs where neither song had a model-side ceiling stop,
     with the number dropped per arm, labelled "conditional on no ceiling stop; selected on a post-assignment event".
- **Reporting:** ceiling stops per arm and per ceiling type, model-side and provider-side, beside the primary (results
  only; the trigger shows pooled counts only).
- **Category rule above the flag** [pending owner V3-3]: if either arm has model-side ceiling stops in more than 10% of
  analysed pairs, the results text says "the difference at this ceiling includes ceiling stops" and shows the ceiling
  curve beside the category. Two options for the owner (m10):
  - **V3-3a (recommended):** the category is still assigned, because stops are inside the estimand.
  - **V3-3b:** no category is assigned above the 10% flag; interval and counts only.
  With C = min(W, 30) and structural request and output ceilings, the recommendation expects the flag to be rare.

### 3.3 What counts (carried from v3 §3.3, unchanged apart from the P+ check time)

Every item below counts toward the song's ceiling and toward study spend:

- every provider request: first drafts, tool-use turns, the MG-1101 final no-tool turn (inside the request ceiling),
  P+ feedback turns, repairs;
- tool-definition tokens and tool-result tokens, as input, on every request that carries them;
- thinking or effort tokens, as output;
- failed attempts: invalid answers, loop-limit stops, refusals in content, a window that exhausts its repairs, an
  invalid final turn;
- provider-side failures: tokens booked for any request that reached the model; an `uncertain` request booked at its
  reservation until reconciled; zero-token spend refusals booked at 0 and counted operationally;
- reruns: attempt-1 spend counts in study spend; the ceiling applies per attempt; the outcome is the last attempt that
  reached the model (6.7);
- wall time includes T's tool execution and P+'s harness check time (m12).

The route exposes cumulative booked uncached-equivalent USD, the reservation, and token totals per request, so the
ceiling check and the 3.2 sensitivity read the same numbers. [engineering confirms E16]

### 3.4 Setting the ceilings (carried from v3 §3.4, rewritten for M4)

- **USD:** C = min(W, 30), where W is the worst case of the FS-A dry run at the frozen settings (N = 3, 144 requests,
  3000 output tokens, the frozen tool list and inlined block). If W > 30, C = 30, a USD stop becomes possible, and the
  protocol states this; 2 x C = 60 is the whole contingency, so the start rule of 4.7 still protects the money.
- **Requests and output tokens:** structural (3.1). They do not depend on the pilot.
- **Input tokens:** the structural bound from FS-A if engineering supplies one that is priced inside C; otherwise 3 x
  the largest pooled pilot song input total.
- **Wall clock:** 3 x the largest pooled pilot song wall time.
- All ceilings are computed by the trigger script, which shows no per-arm value and no sign; written in a deviation
  entry before the evaluation set opens; never changed after.
- **Pilot ceilings:** C = W (or 30), structural requests and output tokens; input tokens and wall clock at the FS-A
  bound or, if none, at 3 x the 0 USD pre-pilot maximum (7.1).

---

## 4. Sampling plan

### 4.1 Unit and pairing (carried from v3 §4.1, unchanged)

Unit: one brief, one seed, run once per arm. Pairing by brief: each pair gives (Q_T,i, Q_P+,i). Windows are not units.

### 4.2 Briefs: a generated grid, new and pre-sealed (carried from v3 §4.2, m5 edit)

Briefs are new, drawn from a published grid by a recorded RNG, and sealed before the pilot. No research author writes
free text. A brief is a record of structured values only; the route builds every request phrase from them.

| Axis | Levels | Weight |
|---|---|---|
| Preset | every preset the route accepts on the qualified release, listed at kit freeze | equal |
| Tonic | 12 pitch classes | equal |
| Mode | major, minor | equal |
| Tempo band | 70-99, 100-129, 130-160 BPM (clipped to the preset's range); integer tempo drawn uniformly inside | equal |
| Section pattern | 16+16, 8+16+8, 16+8+8, 8+8+16, labels from the release's form parser list | equal |
| Fixed | 4 tracks, 4/4 | stated |

The brief record adds two frozen tables used by the endpoint, not drawn: the per-role pitch-range table (Q8) and the
per-pattern role-by-section requirement table (Q7). **Freezing constraint (m5):** "blind to the tool list" cannot be met
(this draft names the tools). The real constraint is **no access to any pilot or arm data**. Both tables and the Q9
threshold are frozen by hash **before owner choice V3-2 is answered**, or, if that has passed, by the named independent
reviewer. An A1 or signature hit is redrawn from the next RNG value; no value is chosen by hand.

### 4.3 Custody, pool and sealing (carried from v3 §4.3, m6 and m7 edits) [pending owner 3]

- Custodian: a fresh PM-started session for this job only, owner as fallback. Salt holder: the PM.
- **Pilot briefs (m7):** 8 briefs drawn from the grid by a separate RNG stream, **not from the pool**. They never enter
  the analysis. A1 runs between the pilot and the main set; a pilot hit is redrawn from the pilot stream.
- **Pool (m7):** 215 grid briefs = 150 main (the n maximum) + 65 redraw reserve (about 43%, for A1 and signature-rule
  redraws inside the pool). The reserve is used only for redraws, never to add pairs.
- Main set: the first 150 of the sealed pool in salt order, after redraws. The study uses the first n. Unused briefs
  stay sealed and need a fresh overlap audit before any later use.
- Overlap audits (A1 against RC1, protocol O, M3, T1/T1b/T2/RR, A5 and the tuning prompts; signature rule inside the
  pool) report 0, run twice by the qualified MG-1110 tool with byte-identical reports, and **all finish before the main
  set opens**, each logged with date, EST time and report hash.
- **Salt (m6):** at freeze only a salt commitment (sha256 of the salt) is published. The salt is revealed after the
  main block's end record is committed. The custodian derives the order file and seeds from the salt and publishes
  their hashes at freeze.
- The main set opens only after the pilot trigger record and n are committed.

### 4.4 Seeds and order (carried from v3 §4.4, m2 edit)

- Seed per brief by b14 section 6 (formula as b47 §3.4); seeds 4 and 5 and every RC1 or O seed excluded.
- Pair order: sort by sha256("mg.study400t.order/1" || salt || brief_sha256).
- Arm order inside a pair: odd positions (P+, T), even positions (T, P+). **n is even**, so the rotation is exactly
  balanced (m2).
- What the seed controls: the request carries no sampling seed. The seed drives only the route's own seeded choices,
  listed at freeze from the code. If the list is empty, pairing is by brief only. [engineering confirms E17]

### 4.5 n planning from all-attempt mean cost (carried from v3 §4.5, rewritten for M6, M9, m2)

- n is set **only from cost**, never from pilot outcome differences.
- **Per-arm allowance:** u_a = max(pre-pilot priced mean song cost of arm a, **1.25 x the pilot all-attempt mean cost
  of arm a**), in booked uncached-equivalent USD. "All-attempt" means every song the pilot started, including failed,
  ceiling-stopped and halted songs, with attempt-1 spend of reruns. The **25% upper allowance** covers the uncertainty
  of an 8-song mean. The tail of single expensive songs is covered by the 60 USD contingency and the start rule of 4.7,
  not by the allowance.
- The v3 check "1.5 x the largest eligible pilot charge" is **dropped** (M6): it is a per-song ceiling rule, and as a
  mean allowance it makes almost any right-skewed pilot no-go.
- **Formula**, with E = 300 USD evaluation money: **n = 2 x floor( E / (2 x (u_P+ + u_T)) ), then n = min(n, 150).**
- **No-go floor:** n < 60. Restated honestly with what it buys (6.5): at the floor and at the planning discordance
  D = 0.5, the median 95% half-width is about **0.17**; at D = 0.3, about 0.14. Under no true difference the probability
  of any category other than "unresolved" is about 0.05; a true difference of 0.10 is shown ("above 0" or "above
  delta") with probability about 0.20 (D = 0.5) to 0.30 (D = 0.3). The owner chooses the floor [pending owner V4-4];
  recommended **60**, with this text in the decision. A floor of 100 (half-width about 0.14 at D = 0.5) would be no-go
  at the mid illustration below.
- Reruns, ceiling overruns and `uncertain` reservations draw on the 60 USD contingency, not on E.
- **Illustration** (planning only; b47's mid prices read as per-song **means**, P+ 1.325, T 2.466 USD, pair 3.791;
  to be replaced by the lead's all-attempt distributions for the complete-song route [lead]):

| Price | Pair mean | Pair allowance (x 1.25) | 300 / allowance | **n (rule used)** | n without allowance (reference) |
|---|---|---|---|---|---|
| low (0.6 x mid) | 2.275 | 2.843 | 105.5 | **104** | 130 |
| mid | 3.791 | 4.739 | 63.3 | **62** | 78 |
| high (2 x mid) | 7.582 | 9.478 | 31.7 | **no-go** (30 < 60) | no-go (38) |

  The fundable range at low to mid prices under the rule actually used is **about 62-104 pairs**, not v3's 70-130.
  Engineering's T2 aisong figure (0.6-1.0 USD per tools-on song) is a different route and a hint only.

### 4.6 Funding 40/300/60 (carried from v3 §4.6, unchanged) [pending owner 11]

| Pot | USD | Use |
|---|---|---|
| Pilot | 40 | 8 briefs x 2 arms = 16 attempts; all-attempt cost, the ceilings, bound B and the feasibility gate are its only uses |
| Evaluation | 300 | n pairs at u_P+ + u_T |
| Contingency | 60, protected | ceiling overruns, provider-side and driver-fault reruns, `uncertain` reservations; never used to add pairs |

Unused money stays unused. All amounts are booked uncached-equivalent USD. A new dated cap and new keys are an owner
decision. A second pilot after a feasibility no-go (7.3) is not paid from E or the contingency; it needs a new owner
decision.

### 4.7 Stopping rules (carried from v3 §4.7, unchanged apart from the C rule)

- No stopping on results. No interim analysis. Nobody computes any Q component during the main block.
- Per song: the first equal ceiling reached stops the song; it scores Q = 0, unless it is a provider-side wall-clock
  stop (3.2), which is rerun once.
- Per pair: the driver starts a pair only if (a) the remaining evaluation money covers u_P+ + u_T, and (b) the remaining
  evaluation money plus the unused contingency covers 2 x C. If either fails, the main block ends and the remaining
  pairs are "not run (budget)".
- Keys: a spend refusal switches to the next key and reruns the refused song as the same cell (6.7). The block ends
  only when every key refuses; incomplete pairs are "not run (keys)".
- Pilot: stops when its 40 USD cap binds (7.2).
- Driver fault: the driver stops at the first unexpected exit and resumes only after a dated deviation entry; one
  same-cell rerun.

---

## 5. Variables

### 5.1 Manipulated (carried from v3 §5.1)

Arm (P+, T). Everything in 2.3 is held equal.

### 5.2 Primary outcome: qualified complete song, eleven checks (carried from v3 §5.2, Q11 added for M8, independence column for M7)

A song is **qualified** (Q = 1) only if all **eleven** components hold; otherwise Q = 0, except the Q11 schema-gap rule
below. A definitive technical failure, a refusal in content, an invalid export or a model-side ceiling stop is 0.
**Unstarted** administrative rows are missing, not 0 (6.3). A **started** run whose `result.json` or wire log is missing
or unreadable is Q = 0 (it fails Q1; oracle fail-closed), distinct from unstarted rows (M8 item 5). Every component is
computed by an oracle that is not the product's validator, from the exported `.mid` and the wire log, at a commit
pinned before the pilot.

| Id | Component | Check | Independence (M7) |
|---|---|---|---|
| Q1 | Run completed: normal end record, no unresolved `uncertain` request, no model-side ceiling stop | Oracle reads the final wire log and end record; frozen provider-side/model-side classifier (6.7, 3.2) tested on planted logs, including **log truncation and duplicate-line fixtures** | **product-dependent (marked):** the wire log and end record are written by the product harness; residual dependence stated as a limit |
| Q2 | One export exists and matches its recorded sha256 | Oracle recomputes sha256 from the kept file; cross-checks the index and the folder listing (exactly one `.mid`) | **product-dependent (marked):** the recorded hash and index are written by the product harness; the recomputation is independent |
| Q3 | Independent SMF parse | MG-1037/1038 SMF oracle (not the product reader): format, track count, PPQ, end-of-track, no malformed events; planted corrupt files fail | independent |
| Q4 | Tempo and meter map | one tempo event equal to the brief tempo (microsecond-per-quarter rounding); 4/4 at tick 0 and no other time signature | independent |
| Q5 | Length | exactly 32 bars: last note-off at or before the end of bar 32; at least one onset in the last section; nothing after the end | independent |
| Q6 | Required parts present | each of the brief's 4 roles is a non-empty track; drums on the percussion channel | independent |
| Q7 | Section coverage | every required role has at least one onset in every section where the requirement table marks it required | independent |
| Q8 | Declared hard ranges | pitches inside the role's range table; velocity 1-127; duration > 0; no same-pitch overlap on a track | independent |
| Q9 | No reference or protected material | exact note-sequence and pitch-interval n-gram overlap with the MG-060 reference and dev fixtures below a fixed threshold; planted copied tracks fail | independent |
| Q10 | Provenance | every exported note traceable to an accepted model answer in this run's wire log; no native-filled note. **Independent cross-check:** the oracle's own reader of `mg.role.result/1` answers (not the product compiler or ingest) maps each accepted answer to notes and matches them to the `.mid`; hand-computed goldens on planted answers | **product-dependent, cross-checked:** the wire log is product-written; the answer-to-note mapping is independent |
| Q11 | All parts model-written (b81 §2.5, adapted to the window route) | see below | wire facts: product-written log, oracle-read (as Q1); product flags only as a cross-check |

**Q11 definition (M8).** Inputs: the cell's final folder only (never `-segN-copy` folders), its wire log deduplicated by
request `id`, and its `result.json`.

1. **Core (wire facts, decides Q11):** for each of the 16 windows, the wire `result` event of the accepted answer that
   Q10 identifies has `ok: true` and `stop_reason` not in {`max_tokens`, `length`, `model_context_window_exceeded`,
   `refusal`}, and no `failure_code` of `response.truncated` or `context.exhausted`. A window whose accepted answer was
   a truncated partial answer (b81 path B) fails Q11. Truncated responses that a later accepted answer of the same
   window recovered do not fail Q11; they are counted per arm as a mechanism measure.
2. **Cross-check (product flags, only where the route writes them):** if `generation.role_outcomes` exists (MG-1141),
   then `roles_fallback_material == 0` must hold, and every outcome with `fallback_effect == "offline_material"` fails
   Q11. An outcome with `fallback_effect == "commentary_omitted"` **does not fail** Q11: it changes no notes, and the
   endpoint is a file property; it is reported descriptively per arm. A disagreement between the core and the
   cross-check (for example the flags say offline material while every window's wire result is clean) fails Q11 and is
   listed in a disagreement table, never resolved by the product.
3. **Schema-gap rule (not estimable, not fail):**
   - Build level: if the frozen field map (Annex F, checked non-null on mock and Qwen runs, L40) shows that the study
     build's wire `result` events lack `id`, `ok`, `stop_reason` or the window label, Q11 is **not estimable for the
     study**. Q is then defined on Q1-Q10, the title of 5.2 says "ten checks; Q11 not estimable on this build", and
     this is a dated deviation entry before the pilot. If `role_outcomes` is absent (for example the window route runs
     no Coordinator roles, E21), only the cross-check is skipped; this is stated, and Q11 rests on the core.
   - Song level: if the wire log is readable but a needed field is absent on the accepted answer's `result` event of
     one window, Q11 is **not estimable for that song**, not 0. The song's Q is computed on the other ten checks and
     flagged. Not-estimable songs are counted per arm. If any exist, a labelled sensitivity reports the primary with
     them scored Q = 0 and with them missing.
   - An unreadable or missing wire log is not a schema gap: it fails Q1 (and Q = 0).
4. **Arm interaction, stated:** truncation exposure is plausibly higher in T (tool results and drafts as tool arguments
   add tokens under the same 3000-token limit and a growing context). It is inside the estimand. Truncated responses
   per arm (all, and on accepted answers) are mechanism measures (5.5).
5. Order: Q11 is computed after Q10 and does not replace it. Q10 traces notes; Q11 traces whether each accepted answer
   was a complete model answer.

Kept out of the primary on purpose: in-key share, density, harmony, novelty and every metric guard. No soft score is a
quality score.

### 5.3 Checks on the endpoint (carried from v3 §5.3, edited for M7, M8, m5)

- Positive and negative planted fixtures for every component (Q1-Q11), committed with their expected values. Q11 adds
  b81's T16 set adapted to the window route: a clean control passes; path-A and path-B truncated accepted answers fail;
  a recovered truncation passes; `offline_material` fails; `commentary_omitted` passes; a flag/wire disagreement fails;
  a missing field on one window gives "not estimable".
- Q1 and Q2 add planted wire-log truncation, duplicate-line and missing-end-record fixtures.
- A **second implementation** or hand-computed goldens for Q4-Q8 **and Q10** (the oracle's own answer reader).
- Agreement with the product validator reported as a table; disagreements listed, never resolved by the product.
- Thresholds (Q8 range table, Q7 requirement table, Q9 overlap threshold) frozen by hash under the 4.2 constraint (no
  access to pilot or arm data; before V3-2 is answered or by the independent reviewer).
- The oracle and its fixtures are frozen by hash before the pilot. Its output field map is Annex F.
- **Limits stated:** (a) circularity: P+ gets the same validator feedback as T, and the endpoint is a file property,
  but Q4-Q8 overlap in kind with what the validator checks; (b) Q1, Q2 and Q10's log side, and Q11's core, depend on
  logs the product harness writes; a harness defect that loses or invents a line can pass or fail these checks with the
  product. The planted fixtures bound this; they do not remove it.

### 5.4 Key secondary: qualified songs per booked USD (carried from v3 §5.4, unchanged)

Per arm: (number of qualified songs) / (total booked uncached-equivalent USD over all attempts of that arm). Two values
and their ratio, with billed USD beside. Descriptive; no interval.

### 5.5 Mechanism and descriptive measures (carried from v3 §5.5, edited)

Descriptive only; no interval:

- b47's Y = A1 / R and A1 / 16 (first-attempt window acceptance), labelled mechanism measures;
- failed components per song, counted **only among evaluable components** (Q4-Q11 need a parsed file), with "no file"
  (Q2 or Q3 failed) as its own level; distribution per arm, and which components (m1);
- final window acceptance after repairs; repair turns; requests; checked drafts per attempt; check calls (P+ feedback
  turns, T `window_check_draft` calls); read calls by tool, including calls to the two readers that duplicate the
  inlined block; T songs with no tool call; byte-equality of final answers to the last checked draft; if E20 is not
  delivered, "accepted check, different final answer" per arm (M2);
- truncated responses per arm: all, recovered, and on accepted answers; context-exhausted responses; Q11
  not-estimable songs; `commentary_omitted` and `offline_material` outcomes where the route writes them (M8);
- output and input tokens per song, cache read and write tokens; billed and booked USD per song; cost with and without
  cache credit;
- ceiling stops per arm and per ceiling type, model-side and provider-side; provider-side stops per arm and class;
  double provider-side halts per arm (m4); driver-fault cells per arm (m3);
- failures by window order and section; brief strata counts.

No text claims an arm difference from any of them; a sentence that compares arms on them is labelled post hoc.

---

## 6. Analysis plan

### 6.1 Primary (carried from v3 §6.1, goldens listed for m9)

- Table of pairs (e, f, g, h) = (both qualified, T only, P+ only, neither), reported in full.
- Estimate: (f - g) / n.
- Interval: **Newcombe (1998) method 10 at 95%** as ruled in rulings §36: Wilson score limits for each marginal
  proportion without continuity correction, combined through phi whose numerator is max(eh - fg - n/2, 0) when
  eh > fg and eh - fg otherwise (negative phi used as computed); phi = 0 only when (e+f)(g+h)(e+g)(f+h) = 0;
  z = 1.959964.
- **Goldens** (all must pass before any interval is computed; recomputed for this note with `python -I`, standard
  library, and identical to b82 §1.1):

| Row (e, f, g, h) | Method 10 | Method 8 (plain phi) |
|---|---|---|
| (20, 12, 2, 16) | 0.056156 to 0.329207 | 0.061805 to 0.324162 |
| (35, 14, 0, 1) | 0.146074 to 0.417462 | 0.157320 to 0.414872 |
| (1, 98, 0, 1) | 0.917087 to 0.991643 | 0.917406 to 0.991584 |
| (27, 0, 0, 27) | **-0.035070 to 0.035070** | **0.000000 to 0.000000** |
| (54, 0, 0, 0), margin zero | -0.066414 to 0.066414 | same |
| (0, 30, 0, 0), margin zero | 0.839468 to 1.000000 | same |
| (2, 97, 1, 0), negative phi | 0.872116 to 0.985366 | same |
| (20, 12, 2, 16) at z = 1.644854 (90% level test) | 0.079009 to 0.310462 | not used |

  The (27, 0, 0, 27) row is the one that separates method 10 from method 8 and must be in the parity test.
- **Method 8** is shown beside the primary, labelled.
- **Independent oracle:** the interval is computed by the analysis oracle at a pinned commit. The repo function labelled
  method 10 computes method 8 and is not used until MG-1129 / ST-M10 lands (blocks the analysis, not the pilot). A
  standard-library cross-check is a parity check, not the oracle of record.

### 6.2 Sensitivities (carried from v3 §6.2, edited)

1. Ceiling curve at 0.5 x C and 0.75 x C, USD only, exact or approximate per 3.2 item 2.
2. Pairs with no model-side ceiling stop in either arm (3.2 item 3).
3. Attempt-1 ITT: Q from the first attempt of each song even when a rerun exists.
4. Missingness bounds over the intended panel (6.3).
5. Ordinal: distribution of failed evaluable components per arm with "no file" as its own level (5.5); **no interval,
   no t test** (m1).
6. If an overlap flag is found after the main set opens: the primary without the flagged briefs (6.6).
7. Double provider-side halts (6.7) as missing instead of Q = 0, if any exist (m4).
8. Q11 not-estimable songs as Q = 0 and as missing, if any exist (5.2).

### 6.3 Missingness (carried from v3 §6.3, m3 edit)

- Unstarted administrative rows (budget, keys, unresolved driver faults) are missing, not 0. A started run with a
  missing or unreadable result file is Q = 0 (5.2).
- Beside the primary: a worst bound (every missing T song 0, every missing P+ song 1) and a best bound (the reverse),
  over the intended panel of n pairs. **Each bound table gets its own method 10 interval** (m3). All four paired counts
  are reported for the analysed set and for each bound.
- Budget-tail pairs are missing at random (random pair order), so the bounds are conservative for them and are
  labelled so. Driver-fault cells are not at random (T's tool loop is the likelier source): driver-fault cells are
  reported per arm beside the primary, and **when any exist the bounds are shown next to the primary**, not in an
  appendix.
- Every intended pair is listed with its status.
- If the analysed n falls below 60 (or the floor the owner sets, V4-4), the interval is reported and labelled "below
  the planned minimum"; no category. Below 10 analysed pairs: counts only.

### 6.4 Multiplicity and the abstract (carried from v3 §6.4, M1 edit)

One primary interval. Sensitivities are labelled and carry no category. The secondary has no interval. The abstract
cites only the primary, as "the difference was X (95% CI a to b)", in the same sentence as the contrast label of 1.1,
and with the sentence "the comparator received automatic check feedback after every draft; it is not the plain
plan-only workflow".

### 6.5 Result categories, floor and ceiling rule, and pre-run probabilities (carried from v3 §6.5, X1 rule added, table recomputed for M9, m13 criterion)

**Floor and ceiling rule (X1), applied first.** Let r = (2e + f + g) / (2n), the pooled analysed qualified rate over
both arms (no sign). If r < 0.10 or r > 0.90, **no category is assigned**. The results text reports the four counts
and the interval and says "floor (or ceiling) of the endpoint: neither arm (or both arms) almost always qualified; no
comparison possible at this endpoint". This prevents a table near (0, 0, 0, n) from reading as "within plus or minus
delta".

**Categories**, otherwise (results text only, primary only; L and U the method 10 limits; delta = 0.10
[pending owner V3-1]):

- "above delta": L > delta;
- "above 0": 0 < L <= delta;
- "within plus or minus delta": L <= 0 <= U, L > -delta and U < delta;
- "unresolved": otherwise (the interval includes 0 and reaches past -delta or +delta);
- "below 0": -delta <= U < 0;
- "below delta": U < -delta.

The categories are exclusive and cover every interval. When only one limit lies inside (-delta, delta), the text may
add "the interval excludes a change of delta or more in this direction" for that limit.

**Provider-side criterion (m13):** no "lower" or "higher" wording for an arm is used when provider-side stops could
explain the difference, defined as: the primary category changes on the attempt-1 ITT sensitivity (6.2 item 3) or with
double halts as missing (6.2 item 7). The text then names the change.

**Pre-run probabilities: method (stated for reproduction).** `python -I`, standard library only. Model per pair, with
pooled base rate r and discordance D: T-only = (D + diff)/2, P+-only = (D - diff)/2, both = r - D/2,
neither = 1 - r - D/2. Main rows use r = 0.5 (as v3 and part 4 §9). For each table cell a fresh
`random.Random(20261210)` stream is used; per pair one uniform draw, mapped to cells in the order both, T-only,
P+-only, neither; 10,000 replicates per cell; method 10 at z = 1.959964 as 6.1; the floor and ceiling rule, then the
categories, as above with delta = 0.10. Half-width is the median of (U - L)/2 over replicates (mean of the two middle
values). The implementation reproduces every golden of 6.1. Because b82 used one stream across cells, values agree with
b82's rows to within 0.01, not byte for byte.

**Planning D and the qualification rate.** If the brief explains little of the run-to-run variation, D is close to
2p(1 - p) for a per-arm qualification rate p: p = 0.05 gives 0.095; 0.10 gives 0.18; 0.15 gives 0.255; 0.20 gives
0.32; 0.30 gives 0.42; 0.40 gives 0.48; 0.50 gives 0.50. The table therefore runs D from 0.20 to **0.50**, and the
planning statements below use **D = 0.5** as the conservative value.

Columns: above delta / above 0 / within +/- delta / unresolved / below 0 / below delta / no category (floor or
ceiling); last column the median half-width.

| D | True diff | n | Above d | Above 0 | Within | Unres. | Below 0 | Below d | No cat. | Half-width |
|---|---|---|---|---|---|---|---|---|---|---|
| 0.20 | 0 | 60 | 0.00 | 0.02 | 0.03 | 0.92 | 0.02 | 0.00 | 0.00 | 0.113 |
| 0.20 | 0 | 70 | 0.00 | 0.02 | 0.06 | 0.90 | 0.02 | 0.00 | 0.00 | 0.105 |
| 0.20 | 0 | 100 | 0.00 | 0.02 | 0.23 | 0.72 | 0.02 | 0.00 | 0.00 | 0.088 |
| 0.20 | 0 | 130 | 0.00 | 0.02 | 0.45 | 0.50 | 0.02 | 0.00 | 0.00 | 0.077 |
| 0.20 | 0.10 | 60 | 0.02 | 0.37 | 0.01 | 0.60 | 0.00 | 0.00 | 0.00 | 0.110 |
| 0.20 | 0.10 | 70 | 0.02 | 0.44 | 0.02 | 0.52 | 0.00 | 0.00 | 0.00 | 0.102 |
| 0.20 | 0.10 | 100 | 0.02 | 0.60 | 0.03 | 0.36 | 0.00 | 0.00 | 0.00 | 0.085 |
| 0.20 | 0.10 | 130 | 0.02 | 0.72 | 0.03 | 0.23 | 0.00 | 0.00 | 0.00 | 0.075 |
| 0.20 | 0.15 | 60 | 0.10 | 0.68 | 0.00 | 0.22 | 0.00 | 0.00 | 0.00 | 0.107 |
| 0.20 | 0.15 | 70 | 0.13 | 0.72 | 0.00 | 0.15 | 0.00 | 0.00 | 0.00 | 0.099 |
| 0.20 | 0.15 | 100 | 0.17 | 0.79 | 0.00 | 0.04 | 0.00 | 0.00 | 0.00 | 0.083 |
| 0.20 | 0.15 | 130 | 0.23 | 0.76 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 | 0.073 |
| 0.30 | 0 | 60 | 0.00 | 0.03 | 0.00 | 0.95 | 0.02 | 0.00 | 0.00 | 0.137 |
| 0.30 | 0 | 70 | 0.00 | 0.03 | 0.00 | 0.95 | 0.03 | 0.00 | 0.00 | 0.127 |
| 0.30 | 0 | 100 | 0.00 | 0.02 | 0.02 | 0.93 | 0.02 | 0.00 | 0.00 | 0.106 |
| 0.30 | 0 | 130 | 0.00 | 0.03 | 0.13 | 0.82 | 0.03 | 0.00 | 0.00 | 0.094 |
| 0.30 | 0.10 | 60 | 0.02 | 0.28 | 0.00 | 0.70 | 0.00 | 0.00 | 0.00 | 0.134 |
| 0.30 | 0.10 | 70 | 0.02 | 0.32 | 0.00 | 0.65 | 0.00 | 0.00 | 0.00 | 0.125 |
| 0.30 | 0.10 | 100 | 0.02 | 0.44 | 0.01 | 0.54 | 0.00 | 0.00 | 0.00 | 0.105 |
| 0.30 | 0.10 | 130 | 0.02 | 0.54 | 0.02 | 0.42 | 0.00 | 0.00 | 0.00 | 0.092 |
| 0.30 | 0.15 | 60 | 0.10 | 0.49 | 0.00 | 0.41 | 0.00 | 0.00 | 0.00 | 0.132 |
| 0.30 | 0.15 | 70 | 0.11 | 0.56 | 0.00 | 0.33 | 0.00 | 0.00 | 0.00 | 0.122 |
| 0.30 | 0.15 | 100 | 0.14 | 0.67 | 0.00 | 0.19 | 0.00 | 0.00 | 0.00 | 0.102 |
| 0.30 | 0.15 | 130 | 0.17 | 0.72 | 0.00 | 0.10 | 0.00 | 0.00 | 0.00 | 0.090 |
| 0.40 | 0 | 60 | 0.00 | 0.02 | 0.00 | 0.95 | 0.03 | 0.00 | 0.00 | 0.157 |
| 0.40 | 0 | 70 | 0.00 | 0.03 | 0.00 | 0.95 | 0.02 | 0.00 | 0.00 | 0.146 |
| 0.40 | 0 | 100 | 0.00 | 0.02 | 0.00 | 0.95 | 0.03 | 0.00 | 0.00 | 0.123 |
| 0.40 | 0 | 130 | 0.00 | 0.03 | 0.01 | 0.94 | 0.03 | 0.00 | 0.00 | 0.108 |
| 0.40 | 0.10 | 60 | 0.02 | 0.22 | 0.00 | 0.75 | 0.00 | 0.00 | 0.00 | 0.155 |
| 0.40 | 0.10 | 70 | 0.02 | 0.25 | 0.00 | 0.73 | 0.00 | 0.00 | 0.00 | 0.144 |
| 0.40 | 0.10 | 100 | 0.02 | 0.34 | 0.00 | 0.64 | 0.00 | 0.00 | 0.00 | 0.121 |
| 0.40 | 0.10 | 130 | 0.03 | 0.42 | 0.00 | 0.55 | 0.00 | 0.00 | 0.00 | 0.106 |
| 0.40 | 0.15 | 60 | 0.09 | 0.39 | 0.00 | 0.52 | 0.00 | 0.00 | 0.00 | 0.153 |
| 0.40 | 0.15 | 70 | 0.09 | 0.44 | 0.00 | 0.46 | 0.00 | 0.00 | 0.00 | 0.141 |
| 0.40 | 0.15 | 100 | 0.12 | 0.55 | 0.00 | 0.33 | 0.00 | 0.00 | 0.00 | 0.119 |
| 0.40 | 0.15 | 130 | 0.15 | 0.64 | 0.00 | 0.22 | 0.00 | 0.00 | 0.00 | 0.105 |
| 0.50 | 0 | 60 | 0.00 | 0.03 | 0.00 | 0.95 | 0.03 | 0.00 | 0.00 | 0.173 |
| 0.50 | 0 | 70 | 0.00 | 0.03 | 0.00 | 0.95 | 0.02 | 0.00 | 0.00 | 0.161 |
| 0.50 | 0 | 100 | 0.00 | 0.02 | 0.00 | 0.95 | 0.03 | 0.00 | 0.00 | 0.136 |
| 0.50 | 0 | 130 | 0.00 | 0.03 | 0.00 | 0.95 | 0.03 | 0.00 | 0.00 | 0.120 |
| 0.50 | 0.10 | 60 | 0.02 | 0.18 | 0.00 | 0.79 | 0.00 | 0.00 | 0.00 | 0.172 |
| 0.50 | 0.10 | 70 | 0.03 | 0.21 | 0.00 | 0.77 | 0.00 | 0.00 | 0.00 | 0.160 |
| 0.50 | 0.10 | 100 | 0.03 | 0.28 | 0.00 | 0.70 | 0.00 | 0.00 | 0.00 | 0.135 |
| 0.50 | 0.10 | 130 | 0.03 | 0.34 | 0.00 | 0.63 | 0.00 | 0.00 | 0.00 | 0.119 |
| 0.50 | 0.15 | 60 | 0.08 | 0.31 | 0.00 | 0.61 | 0.00 | 0.00 | 0.00 | 0.170 |
| 0.50 | 0.15 | 70 | 0.09 | 0.36 | 0.00 | 0.55 | 0.00 | 0.00 | 0.00 | 0.158 |
| 0.50 | 0.15 | 100 | 0.11 | 0.47 | 0.00 | 0.42 | 0.00 | 0.00 | 0.00 | 0.133 |
| 0.50 | 0.15 | 130 | 0.13 | 0.56 | 0.00 | 0.31 | 0.00 | 0.00 | 0.00 | 0.117 |

**Floor rows** (same method; r below 0.5 with D near 2r(1 - r)):

| r | D | True diff | n | Above d | Above 0 | Within | Unres. | Below 0 | Below d | No cat. | Half-width |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0.05 | 0.08 | 0 | 70 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.98 | 0.081 |
| 0.05 | 0.08 | 0 | 130 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1.00 | 0.055 |
| 0.05 | 0.08 | 0.05 | 130 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1.00 | 0.055 |
| 0.10 | 0.16 | 0 | 70 | 0.00 | 0.01 | 0.02 | 0.50 | 0.01 | 0.00 | 0.46 | 0.102 |
| 0.10 | 0.16 | 0 | 130 | 0.00 | 0.01 | 0.25 | 0.25 | 0.01 | 0.00 | 0.47 | 0.072 |
| 0.10 | 0.16 | 0.10 | 130 | 0.02 | 0.45 | 0.01 | 0.06 | 0.00 | 0.00 | 0.47 | 0.071 |
| 0.15 | 0.24 | 0 | 70 | 0.00 | 0.02 | 0.00 | 0.92 | 0.02 | 0.00 | 0.04 | 0.118 |
| 0.15 | 0.24 | 0.10 | 100 | 0.02 | 0.50 | 0.01 | 0.45 | 0.00 | 0.00 | 0.02 | 0.097 |

Without the floor rule, the r = 0.05, D = 0.08, null rows would read "within plus or minus delta" with probability 0.39
(n 70) and 0.89 (n 130), the misleading reading X1 names. At r = 0.10 the rule is at its edge and fires in about half
of the replicates; this is stated.

**Reading, stated before the run:**

- With no true difference, "unresolved" is the most likely category everywhere except D = 0.20 at n = 130. At
  D >= 0.30 it has probability 0.82-0.95; at D >= 0.40 it is 0.94-0.95 at every n here. An unresolved result is the
  design's expected outcome, not a finding.
- "Within plus or minus delta" is practically unreachable at D >= 0.30 and n <= 100 (at most 0.02). Owner choice V3-1
  is made knowing this.
- A true difference of 0.10 is shown ("above 0" or "above delta") with probability 0.39-0.74 at D = 0.20, but only
  **0.20-0.37 at D = 0.50**. A difference of 0.15 is shown with 0.78-0.99 at D = 0.20 and 0.39-0.69 at D = 0.50.
- **At the planning D = 0.5**, the median half-width is **0.173 at n = 60, 0.161 at 70, 0.136 at 100, 0.120 at 130**.
  At the illustrated funded n (62 to 104, 4.5) expect a half-width of about 0.14-0.17. The study is a precision
  estimate, not a test.
- At the no-go floor n = 60 the probability of any category other than "unresolved" under no true difference is about
  0.05 at every D from 0.30 to 0.50 (0.08 at D = 0.20).
- This table is recomputed at the funded n (D kept as planning values, never from pilot discordance) and committed
  before the main set opens.

### 6.6 Exclusions (carried from v3 §6.6, unchanged)

- Briefs: excluded only for a hard overlap flag found by an audit that finished before the main set opened; logged and
  not replaced. A later flag is not an exclusion; the primary is also shown without the flagged briefs (6.2 item 6).
- Songs: none excluded for outcome. A model-side ceiling stop, model-side halt, loop-limit stop or refusal in content
  is an outcome (Q = 0).
- Pilot songs never enter the analysis.
- Operational missingness as in 6.3.

### 6.7 Provider-side stops and reruns (carried from v3 §6.7, edited for M4 and m4) [pending owner 9]

- A frozen classifier (part of the oracle, tested on planted logs) splits provider-side (transport error, overload or
  server error, spend or credit refusal, a timeout or `uncertain` request within bound B, **a latency-caused wall-clock
  stop by the rule of 3.2**) from model-side (invalid answer, loop limit, refusal in content, a timeout or `uncertain`
  request outside B, any other ceiling stop). B is fixed at freeze (proposed 20 s) and checked once against the pilot's
  median call time by the rule of b47 §5.7.
- A provider-side halt is rerun once as the same cell (row, brief, seed, settings, order) as attempt 2 in its own `-a2`
  folder, keeping the attempt-1 log. A spend refusal switches to the next key (CLAUDE.md "Paid key switching"). No
  request is resent inside a run; an uncertain request is never resent.
- A driver fault earns one same-cell rerun after a dated deviation entry; a second fault makes the cell "not run
  (driver)", reported per arm (6.3).
- The song's outcome is its last attempt that reached the model. If attempt 2 also halts provider-side, the song is
  scored Q = 0 (it fails Q1) and flagged. **Double halts are reported per arm**; if any exist, 6.2 item 7 reports the
  primary with them as missing (m4).
- Provider-side halts per arm and class are reported beside the primary; attempt-1 ITT is the named sensitivity.

### 6.8 Listening appendix (carried from v3 §6.8, unchanged) [pending owner 8]

As v3 §6.8: owner-only, optional, specified in `b70/part-5-7-8-9-11.md` section 7 (T vs P+ pairs, at most 20, seeded
draw, LP1 packet, 45 s excerpts, -23 dBFS RMS, FluidSynth with FluidR3_GM, one session of at most 60 minutes, key
outside the listening folder). Descriptive counts only; never primary, secondary, abstract or evidence of quality.
Packet tool: a new Round 8 id on MG-1045 and MG-1102 per rulings §67 (as corrected: render path MG-294/MG-284, packet
id MG-1140).

---

## 7. Pre-pilot and pilot

### 7.1 Pre-pilot, 0 USD (carried from v3 §7.1, edited)

Local Qwen and the mock, 8 development briefs (not from the sealed pool or the pilot stream), both arms on the study
route. The script prints only requests, tool calls, tokens, wall time and ceiling-type counts per arm, priced at the
pinned model's rates. It prints no Q value. Outputs: the pre-pilot u_a (4.5), the pilot ceilings for input tokens and
wall clock where FS-A gives no bound (3.4), the offered-tool census (2.5), the inlined-block hash test (2.4), and a
check that the oracle produces every Q1-Q11 field (or a stated schema gap) on mock and Qwen songs.

### 7.2 Paid pilot, 40 USD (carried from v3 §7.2, edited for X1)

- 8 pilot briefs x 2 arms = 16 attempts, in pair order by the 4.4 rotation, at the pilot ceilings of 3.4.
- If the 40 USD cap binds, the pilot stops and the rules use completed songs only. Minimum content: 4 complete pairs.
  If fewer exist, the cost inputs fall back to the pre-pilot u_a with a factor of 2, and this is stated.
- Its uses: the all-attempt mean cost per arm (4.5), the input-token and wall-clock ceilings (3.4), bound B (6.7), the
  pooled median call time for the latency rule (3.2), a check that the oracle produces every Q field on real songs, and
  **the pooled feasibility gate (7.3)**. Per-arm outcomes are never shown and never enter the analysis.
- **Exception to "no Q value" (X1):** the oracle computes Q on the pilot songs only to evaluate the feasibility band.
  The trigger output shows only the band status (inside, below, above). The pooled count itself and all per-song Q
  values stay in the sealed pilot record, opened only after the main block's end record.

### 7.3 Go and no-go (carried from v3 §7.3, feasibility gate added for X1)

The trigger script shows costs, ceiling values, pooled ceiling-stop counts and process fields, and the feasibility band
status. It shows no Q value, no per-arm qualified count, no pooled count and no sign.

- **Feasibility (X1, direction-free):** let m be the number of completed pilot songs (both arms pooled; at most 16) and
  k the pooled number with Q = 1. Pass if **k >= 2 and m - k >= 2** (2..14 of 16). Below the band (k < 2) or above it
  (m - k < 2): **no-go for this pilot**. The owner then either releases the study or, after a recorded fix to the route
  or the oracle (a dated deviation entry that names what changed and states that no per-arm value was seen), funds a
  new pilot from a new dated decision. The fix may not touch the arms, the primary or the endpoint tables except to
  repair a demonstrated defect.
  - What the band buys (pilot songs treated as 16 independent draws at pooled rate p; within-brief correlation makes
    the real pass rate somewhat lower): Pr(pass) = 0.011 at p = 0.01, 0.040 at 0.02, 0.19 at 0.05, 0.49 at 0.10, 0.72
    at 0.15, 0.86 at 0.20, 0.97 at 0.30, 0.999 at 0.50, and symmetric above 0.5. So a near-floor route is stopped with
    probability about 0.8-0.99, and a route at a 0.2-0.8 rate passes with probability 0.86 or more.
  - [pending owner V4-1]: band 2..14 of 16 (recommended); alternatives 1..15 (looser) or 3..13 (stricter).
- **Cost:** n from 4.5 is at least the floor (60 unless V4-4 says otherwise).
- **Technical:** at most 2 provider-side halts per arm after reruns; no unresolved `uncertain` request.
- **Readiness:** every row of 11.1 recorded pass; every item of 11.2 answered; pool sealed; overlap 0; L39, L40 and L47
  checks committed.
- All met: fund n. Otherwise no-go. Only n, the input-token and wall-clock ceilings (and C if W changed), B, the latency
  median and the recomputed probability table may change after the pilot, each by a dated deviation entry before the
  main set opens.

---

## 8. Outcome-blind rules (carried from v3 §8, item 2 edited for X1)

1. This protocol, the analysis code (by hash), the oracle commit, the endpoint tables and the field map are frozen
   before the first paid pilot send.
2. Pilot and trigger scripts print costs, ceiling values, pooled ceiling-stop counts, process fields and the pooled
   feasibility band status only. No Q value, no pooled or per-arm count of any outcome, no direction.
3. The analyst sees no per-arm value, brief text, attribute or seed until the main block ends and its end record is
   committed.
4. The operator log prints the operator fields of 2.9 only.
5. Nobody computes any outcome during the main block. Integrity checks read hashes, exit codes and file presence only.
6. After the end record, the analysis runs once, as frozen. Anything further is labelled post hoc.

## 9. Deviations (carried from v3 §9, unchanged)

One append-only deviation log; each entry with date and EST time, what changed, why, whether any outcome had been read,
and who approved (the owner's words quoted and timed for any material change). Material: arms, primary, endpoint
tables, form, flags, tool set, ceilings after the main set opens, n after the main set opens, budget, analysis method,
a Q11 build-level schema gap, a feasibility no-go fix. Drivers and scripts pinned by sha256. Sealed files are never
edited.

## 10. Data and song keeping (carried from v3 §10, unchanged)

Every song kept as `.mid` plus `.mgproj` in MidiGenesis-out, one study folder per block, `<arm>/<brief_id>/` with `-a2`
folders, never overwritten or deleted. Per run: `result.json`, `dry-run.json`, wire log, checkpoint, settings line,
kept `.mid` sha256. One `index.csv` per block (brief id, arm, attempt, seed, path, sha256); the repository commits only
paths and hashes. No key material or transcript in any kept file. Brief text, seeds and the salt are committed only
after the main block ends.

---

## 11. Readiness

### 11.1 Rows that block the paid pilot (carried from v3 §11.1, edited)

- MG-1101 (final no-tool turn), MG-1127, MG-1128 (plan limit and observability), MG-1133 (brief input, fixed subset),
  MG-1134, and **MG-1141** (truncated role answers, no silent fallback; b81 §4: gated before the study binary is
  pinned), recorded pass on the named study build.
- MG-1078 and MG-1079 (dry run, share cap, no resend); FS-A (worst case W at the frozen settings, real mock, strict
  options; the structural input bound if available); FS-B and FS-B+ (brief input, F16 form, `--tool-turns`, matched
  prompts, inlined block, no fixed reference literals); FS-C (settings line, kept `.mid`, result fields including
  per-request booked tokens, reservations, call times and cache tokens); FS-D (P+ feedback with full issue text and
  T's strict flag, `window_check_draft` metric part off, accept on check, the tool-subset flag of 2.5).
- NE5'' (the independent Q1-Q11 oracle with planted fixtures, including the Q10 answer reader and the Q11 T16-style
  set; the classifier with bound B and the latency rule; the ceiling-curve computation with the route's stop rule; the
  missingness bounds with method 10; the feasibility band); NE6'' (order file, pair driver, equal ceilings, the start
  rule of 4.7, rerun-once, own-PID checks, operator-field-only log); NE7'' (qualification on mock and local Qwen for
  both arms through the oracle on the exact study build).
- Blocks the analysis only: MG-1129 / ST-M10 (true method 10 with the goldens of 6.1).
- Ids for FS-A..FS-D and NE5''..NE7'' are the lead's allocation; none is written here.

### 11.2 Every [engineering confirms] item (carried from v3 §11.2, E13, E15, E16 edited; E20-E24 new)

| # | Item | Why | Where |
|---|---|---|---|
| E1 | `--rich-tools` gating: with `no`, T gets only the three `evaluate_*` tools (fsw:396); readers and `window_check_draft` only with `yes` (rv:2029, 2041-2044). A fixed-subset strict flag, or `yes` plus a strict flag removing `metrics_catalog` and `evaluate_*`. | tool set exists as frozen | 2.5 |
| E2 | Tool caps (16 per role, 20 strict per request, 24 optional and 16 union parameters); per-role, per-stage counts. | option B | 2.5 |
| E3 | Role binding per window and stage; session, workspace or harness binding. | tool list is per role | 2.5 |
| E4 | Per tool: source, handler entry, schema sha256, handler digest, side-effect class, snapshot read. | frozen tool identity | 2.5 |
| E5 | Loop settings: `--tool-turns` giving N = 3 with the MG-1101 final turn inside; maxIterations; result clipping; tool-definition token cost per request; from a recorded mock run with log hash. | equal request ceiling | 2.3 |
| E6 | One tool call per turn in T. | equal check budget | 2.2, 2.3 |
| E7 | 0 USD mock census of tools offered per request per arm, hash-matched. | L39 | 2.5 |
| E8 | MG-1135 status and the permitted label (none for harness readers). | wording rule | 1.5 |
| E9 | Fresh song: empty start from brief fields only; no MG-060 reference in system text (including `WindowContextProvider`'s fixed study description), tool text or snapshots; planted reference-loaded run fails. | complete new songs | 2.6 |
| E10 | No native fill; the wire log carries enough to trace every exported note to an accepted answer, including the accepted answer's request `id` per window. | Q10, Q11 | 2.6, 5.2 |
| E11 | Route behaviour after a window exhausts its repairs (continue or halt), the same in both arms. | equal cost behaviour | 2.6 |
| E12 | P+ feedback returns the same full issue text as `window_check_draft`, **run with the same metric-part-off strict flag**; repair turns carry full text in both arms; covered by the L39 planted test (m11). | matched resource 5 | 2.2, 2.3 |
| E13 | **The inlined song-facts block** of 2.4: exactly the `score_summary` and `score_sections` handler output for the window's base snapshot, canonical JSON, identical in both arms, its sha256 logged per window; field list re-read and frozen from the study build. No `--context none`. | matched resource 3 (M3) | 2.3, 2.4 |
| E14 | Matched-request hash test across arms, window by window, with planted one-character failures in the block and in the system text. | L39 | 2.4 |
| E15 | Equal ceilings enforced by the route as 3.1 (USD C, requests per attempt and per song, output and input tokens, wall clock); the stop records which ceiling bound; the MG-1101 final turn counts inside; ceilings not disclosed. **State the stop rule exactly**: stop on booked crossing, or refuse a request whose reservation exceeds the remaining allowance, or another rule (M5). | equal maximum resources; 3.2 exactness | 3.1, 3.2 |
| E16 | Per-request cumulative booked USD, **the reservation per request**, and tokens in the result file, including failed attempts, tool-definition and tool-result tokens, thinking tokens, cache tokens and attempt numbers. | counting rules; ceiling curve | 3.2, 3.3 |
| E17 | The list of route choices the per-brief seed drives. | pairing | 4.4 |
| E18 | MG-1037/1038 SMF oracle available at a pinned commit for Q3. | independent parse | 5.2 |
| E19 | Result-field map (Annex F) from FS-C's golden key list, every field non-null on mock and Qwen runs, including the Q11 wire fields. | L40 | 5.3 |
| **E20** | **Accept on check in T:** when `window_check_draft` accepts, the harness ends the attempt with that checked draft byte for byte as the answer, with no further request; otherwise the asymmetry is named (2.2). | equal check budget (M2) | 2.2 |
| **E21** | Which Coordinator roles, if any, run on the study route besides the window tasks, and whether the route writes `generation.role_outcomes` (MG-1141 fields). | Q11 cross-check applicability (M8) | 2.6, 5.2 |
| **E22** | Per-request call start and end times in the wire log, for the latency classification of wall-clock stops. | M4 | 3.2, 6.7 |
| **E23** | Wire `result` events on the study build carry `id`, `ok`, `stop_reason` (raw), `failure_code` and the window label for every request, including tool-loop turns and the MG-1101 final turn; the MG-1141 `role` label where applicable. | Q11 core; schema-gap rule | 5.2 |
| **E24** | FS-A supplies W at the frozen settings and, if possible, a structural input-token bound per song. | C = min(W, 30); input ceiling | 3.4 |

### 11.3 Readiness lessons (carried from v3 §11.3, edited)

L22 (driver pins), L39 (arms differ only as intended: E7, E12, E14, E20, a planted rejected draft that makes P+ send a
feedback turn, a planted accepted check that ends a T attempt with no further request), L40 (every Q1-Q11 field
non-null on mock and Qwen for both arms, or a stated build-level schema gap; a planted failing window gives Q = 0 with
the expected failed components) and L47 (operator-log grep for every result-only name of 2.9). Each counts as met only
when its check is committed on the qualified release.

---

## 12. Freeze checklist (carried from v3 §12, edited)

- [ ] 1. Owner answers to every marker of section 13, quoted with EST times.
- [ ] 2. Model id and effort pinned; prices checked against the published price; 4.5 recomputed.
- [ ] 3. Tool set frozen (option A or B) with E1-E8 answered; title wording follows V3-2.
- [ ] 4. Endpoint tables (Q7, Q8, Q9) frozen by hash under the 4.2 constraint; oracle (Q1-Q11, Q10 answer reader) and
      planted fixtures frozen by hash; validator agreement table format fixed; Q11 schema status recorded.
- [ ] 5. Grid levels, tempo bands, patterns and preset list frozen.
- [ ] 6. Annex F (field map, operator fields, bound B, latency rule, inlined-block field list) committed.
- [ ] 7. Pin table: driver, oracle, analysis tool, order and trigger scripts with sha256.
- [ ] 8. Every 11.1 row recorded pass (MG-1129 before the analysis only); every 11.2 item (E1-E24) answered in writing.
- [ ] 9. L22, L39, L40 and L47 checks committed.
- [ ] 10. Pool sealed; overlap 0; **salt commitment** published; order file, seeds and split hashed (salt revealed after
      the end record).
- [ ] 11. Pre-pilot cost table, tool census and inlined-block hash test committed; amendment with this protocol's
      sha256 sealed.
- [ ] 12. Independent reviewer named and comments committed; protocol sha256 posted publicly.
- [ ] 13. After the pilot: feasibility band status, n, the input-token and wall-clock ceilings, B, the latency median
      and the recomputed 6.5 table in dated deviation entries before the main set opens.

## 13. Pending owner choices (carried from v3 §13, updated)

| Marker | Where | Recommended | Change in v4 |
|---|---|---|---|
| [pending owner 1] | 1.1, 1.3, 2.1 | Two arms, T vs the strong comparator P+; P vs P+ only as a 0 USD Qwen side table. The owner is told plainly that P+ is not "the same plan-only workflow" and that a null result does not speak to the plain workflow | wording (M1) |
| [pending owner 2] | 1.2 | Exploratory; public hash before the pilot; reviewer before freeze | unchanged |
| [pending owner 3] | 4.3 | PM-started custodian; PM holds the salt and publishes its commitment; pool 215 = 150 + 65 reserve; pilot from a separate stream | m6, m7 |
| [pending owner 6] | 1.1, 2.3 | Newest Opus by id; effort as the owner sets it (b47 recommended low) | unchanged |
| [pending owner 7] | 2.3, 2.4 | **7a:** inline `score_summary` and `score_sections` (fixed field list); T can read notes, chords and motifs on request ("T has more information, available on request"). 7b: inline all five readers (same information; treatment = check timing) | redefined (M3) |
| [pending owner 8] | 6.8 | Optional owner-only appendix | unchanged |
| [pending owner 9] | 6.7 | Rerun once as the same cell; latency-caused wall-clock stops are provider-side | M4 |
| [pending owner 10] | 1.2 | Seal the amendment now, money later | unchanged |
| [pending owner 11] | 4.6 | New dated 400 USD cap and keys, 40/300/60; a second pilot after a feasibility no-go needs a new decision | X1 |
| [pending owner V3-1] | 1.4, 6.5 | delta = 0.10, knowing that "within plus or minus delta" is practically unreachable at D >= 0.30 and that a true 0.10 is shown with probability about 0.20-0.37 at D = 0.5 | M9 text |
| [pending owner V3-2] | 1.1, 2.5 | Option A, read-only song tools (6 tools); title follows | M1 title |
| [pending owner V3-3] | 3.2 | **V3-3a:** model-side ceiling stop = failure in both arms, 10% flag, category still assigned; V3-3b: no category above the flag. Ceilings C = min(W, 30), structural requests and output tokens, 3 x pilot maximum for input (if no structural bound) and wall clock | M4, m10 |
| **[pending owner V4-1]** | 7.3 | Pilot feasibility band 2..14 of 16 (k >= 2 and m - k >= 2); outside: no-go or fix plus a new pilot by new decision | new (X1) |
| **[pending owner V4-2]** | 2.2 | N = 3 in both arms (equal check budget; a read costs one checked draft). Alternative N = 4 | new (M1(d)) |
| **[pending owner V4-3]** | 5.2 | Q11 as check 11 on wire facts; product flags as cross-check where written; schema gap = not estimable, not fail; `commentary_omitted` does not fail | new (M8) |
| **[pending owner V4-4]** | 4.5, 6.3 | No-go floor n = 60, funded knowing the half-width at D = 0.5 is about 0.17 at 60 and 0.14-0.16 at the illustrated 62-104. Alternative 100 (about 0.14), no-go at mid prices | new (M9) |

## 14. Trace to b47 rev 2 and part 4 (carried from v3 §14, unchanged)

v3 §14 stands for the b47 trace. v4 sections keep v3's numbering, so every v3 §14 row points at the same v4 section.
Part 4 §10 amendment contents map as in v3 §14. Supersession wording is for the amendment itself, not this draft.

---

## 15. Disposition of b82 findings (new)

| b82 id | Severity | v4 disposition | Sections changed |
|---|---|---|---|
| X1 | blocker | Accepted. Direction-free pilot feasibility gate on the pooled count, k >= 2 and m - k >= 2 (2..14 of 16), band status only in the trigger output; no category when the pooled analysed rate r < 0.10 or > 0.90; floor rows added to the table; pass probabilities stated | 0, 2.9, 6.5, 7.2, 7.3, 8, 13 (V4-1) |
| M1 | major | Accepted. P+ named a strong plan-only comparator, not the owner's "same workflow"; null result does not speak to the plain workflow; contrast label in the title, question, abstract rule; title follows V3-2 ("read-only song tools"); check budget per arm stated; N = 4 offered as V4-2 (N = 3 recommended) | 1.1, 1.3, 1.4, 1.5, 2.2, 6.4, 13 |
| M2 | major | Accepted. Accept on check in T: the accepted checked draft is final, no extra turn (E20); fallback naming if engineering cannot deliver | 2.2, 2.3 row 6, 5.5, 11.2 E20, 11.3 |
| M3 | major | Accepted. Inlined block fixed: `score_summary` (8 fields plus 6 per track) and `score_sections` (6 per section) of the base snapshot, canonical JSON, hashed per window; consequence stated; option 7b listed | 2.3 row 3, 2.4, 11.2 E13, 13 (owner 7) |
| M4 | major | Accepted. C = min(W, 30); requests (144) and output tokens (432,000) structural; input structural or 3 x pilot maximum; wall clock 3 x pilot maximum; latency-caused wall-clock stops provider-side; stops per arm in results, pooled in the trigger | 3.1, 3.2, 3.4, 4.7, 6.7, 11.2 E15, E22, E24 |
| M5 | major | Accepted. Re-scoring is exact only if the route stops on booked crossing; otherwise labelled "approximate, not exact" with the stated rule applied to logged reservations; USD only, stated | 3.2, 3.3, 11.2 E15, E16 |
| M6 | major | Accepted. u_a = max(pre-pilot mean, 1.25 x pilot all-attempt mean); 1.5 x maximum check dropped; illustration recomputed with the rule used (104 / 62 / no-go) | 4.5 |
| M7 | major | Accepted. Independence column: Q1, Q2 product-dependent (marked, planted log fixtures); Q10 product-dependent with an independent answer-reader cross-check; second implementation extended to Q10; limit stated | 1.5, 5.2, 5.3, 11.1 |
| M8 | major | Accepted with the lead's adaptation. Q11 is check 11 (eleven checks; 0-11); core on file-level wire facts of each window's accepted answer; product flags a cross-check only where written; schema gap = not estimable (build level: Q on Q1-Q10 by deviation entry; song level: flagged plus sensitivity), not fail; `commentary_omitted` does not fail (differs from b81 §2.5, which fails it; reason: no notes change and the endpoint is a file property); truncations per arm as mechanism; missing result file for a started run = Q = 0 | 1.3, 2.6, 2.9, 5.2, 5.3, 5.5, 6.2, 9, 11.1, 11.2 E21, E23, 13 (V4-3) |
| M9 | major | Accepted. Table recomputed for D in {0.2, 0.3, 0.4, 0.5}, n in {60, 70, 100, 130}, diff in {0, 0.10, 0.15}, plus floor rows; seed and method stated; D tied to p; planning D = 0.5; n and the 60 floor restated with half-widths and category probabilities; floor made an owner choice | 1.4, 4.5, 6.5, 13 (V3-1, V4-4) |
| m1 | minor | Applied. Failed components counted among evaluable ones, "no file" its own level; t interval dropped | 5.5, 6.2 item 5 |
| m2 | minor | Applied. n any even number | 4.4, 4.5 |
| m3 | minor | Applied. Method 10 on each bound table; MAR label for budget tail; driver-fault cells per arm; bounds beside the primary when any | 6.3, 6.7 |
| m4 | minor | Applied. Double halts per arm; sensitivity with them missing | 5.5, 6.2 item 7, 6.7 |
| m5 | minor | Applied. Real constraint stated (no pilot or arm data); tables frozen by hash before V3-2 or by the reviewer | 4.2, 5.3, 12 item 4 |
| m6 | minor | Applied. Salt commitment at freeze; salt after the end record | 4.3, 10, 12 item 10 |
| m7 | minor | Applied. Pilot from a separate stream, not the pool; 215 = 150 + 65 redraw reserve | 4.3 |
| m8 | minor | Applied. "Increase" is the owner's wording; two-sided | 1.3 |
| m9 | minor | Applied. All golden rows with method 10 and method 8 values; (27, 0, 0, 27) flagged as the separating row | 6.1 |
| m10 | minor | Applied as an owner option: V3-3a (category assigned) and V3-3b (no category above the flag). No separate stop-rate row in the table: with C = min(W, 30) and structural ceilings the stop rate is expected near zero; listed below as open | 3.2, 13 |
| m11 | minor | Applied. P+ check uses T's strict flag; in E12 and L39 | 2.2, 11.2 E12, 11.3 |
| m12 | minor | Applied. P+ harness check time counts in wall clock | 2.3 row 12, 3.3 |
| m13 | minor | Applied. "Explain" defined: category changes on attempt-1 ITT or with double halts missing | 6.5 |

**Open (not applied, listed):**

- m10 stop-rate scenario rows in the 6.5 table: not added. They need a model of which arm stops and how often; under
  v4's ceilings a stop is expected to be rare. If the pilot shows any pooled model-side stop, the recomputed table
  before the main set (12 item 13) adds rows with that pooled stop rate assigned wholly to one arm, then the other.
- b82 M1(d) N = 4 is offered (V4-2), not adopted.
- b81 §2.5's rule that `commentary_omitted` fails Q11 is **not adopted** (lead disposition M8). b81's fail-closed rule
  for missing fields is replaced by the schema-gap rule for Q11 only; a missing or unreadable wire log or result file
  still fails (through Q1).
- The 6.5 simulation's r = 0.5 main rows assume equal marginals; b82 §1.2 showed that the base rate moves the
  half-width by at most 0.003 at the same D, so no further base-rate rows were added beyond the floor rows.

## 16. Method note (new)

All computation used `python -I`, standard library only, in the session scratchpad (not committed): the 6.1 goldens,
the 6.5 table (method in 6.5), the floor-rule comparison without the rule, the binomial feasibility pass probabilities
(7.3), and the 4.5 illustration (n = 2 x floor(300 / (2 x 1.25 x pair mean)), capped at 150). No outcome, result file
or study output was read.
