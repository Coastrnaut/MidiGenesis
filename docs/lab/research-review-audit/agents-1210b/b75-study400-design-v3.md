# B75: design v3 of the 400 USD study (complete qualified songs under equal maximum resources)

Date: 2026-12-10 (EST). Doc-only research agent, tool-study design lane, for the research lead. This is a **DRAFT for
owner decision**. It freezes, registers, seals, draws and spends nothing. Nothing was built or run. No existing file is
edited. No RC1 outcome, adherence value or study output was read or is stated. Every number is a planning value, a
code constant cited from b70 part 4, a published golden row or a simulation on assumed parameters.

Governing inputs:

- `b70/part-4-study400-verdict.md` (the verdict). This draft follows its recommendations and its section 11 list of
  b47 sections to replace and to carry over.
- `b47-study400-prereg-draft.md` revision 2 (b47). Carried sections are reused with the edits named in each section.
- The owner's question and the 40/300/60 split, as quoted in part 4 from steer.md 13.R3 sections 3B and 4.
- `b70/part-5-7-8-9-11.md` section 7 (listening appendix) and rulings section 67 (listening packet tool).

Code citations are part 4's, at `3190b5597`: `rv:` = `tests/tools/real_validation.cpp`, `fsw:` =
`src/orchestration/full_song_workflow.cpp`. This draft did not re-read the code.

Markers:

- **[engineering confirms]**: the design needs the route or a tool to behave a stated way. The paid pilot is blocked
  until engineering answers each in writing on the study build. All are listed in section 11.2.
- **[pending owner N]**: an owner choice. N is the b42 decision number where one exists, or `V3-k` for a new one
  (section 13). The recommended option is written in the text.
- **[lead]**: a planning input that the lead's engineering lookup supplies (cost distributions, route counts).
- Each section heading says **carried from b47 §x** (with edits named) or **new**.

---

## 0. What v3 replaces (new)

b47 rev 2 measures first-attempt window acceptance inside a route that edits a reference frame, across three arms with
per-arm caps. The owner asked a different question. Part 4 §11 lists the b47 sections that the owner's question
replaces. v3 replaces them and carries the rest. Section 14 gives the full trace.

Two code facts from part 4 block b47 as written and shape v3:

1. With `--rich-tools no`, arm T gets only the three `evaluate_*` critique tools (fsw:396). The score readers and
   `window_check_draft` are added only with `--rich-tools yes` (rv:2029, 2041-2044). b47's six-tool set does not
   exist under its own flags.
2. The 23-tool candidate breaks the caps: at most 16 tools per role (`role_tools.h:26`, enforced at
   `role_tools.cpp:199`) and at most 20 strict tools per request (`toolloop.h:20`, refused at `toolloop.cpp:58`).

---

## 1. Study information

### 1.1 Title (new)

"Does access to typed musical tools change the probability of delivering an independently qualified, complete MIDI
song under equal maximum resources? An exploratory paired two-arm comparison of Claude [model id pinned at freeze] at
[effort pinned at freeze], one route, one four-track template, one tool set." [pending owner 1] [pending owner 6]

The five limits (one model, one route, one template, one effort, one tool set) stay in the title (part 4 §10 item 16;
b15 F21).

### 1.2 Label and registration (carried from b47 §1.2, unchanged apart from names)

- **Exploratory.** Estimates with 95% intervals. No p value, no alpha, no verdict words in the abstract.
  [pending owner 2]
- The frozen protocol is committed on research/paper with its sha256 and an EST time. The sha256 is posted on a
  public timestamped registry before the first paid pilot send. The text may stay embargoed until the paper.
- An independent statistics reviewer (not the research lead, not engineering, not the custodian) is named by the
  owner before freeze and reads sections 3-7 and Annexes F and G before freeze. Comments and dispositions are
  committed with the frozen protocol. [pending owner 2] [pending owner 10]

### 1.3 Research question (new)

The owner's question, verbatim as quoted in part 4 §1: "On fresh original full-song briefs, does access to a fixed set
of typed musical tools increase the probability of delivering independently qualified MIDI under equal maximum
resources versus the same plan-only workflow?"

Plain form: for a new brief, run once with tools (T) and once without (P+), under the same ceilings, what is the
difference in the probability that the run ends with one complete song that passes all ten independent checks of
section 5?

### 1.4 Estimand (new)

- **Primary estimand:** delta_Q = Pr(Q_T = 1) - Pr(Q_P+ = 1), the paired difference in the probability that a song is
  qualified (section 5.2), over briefs drawn from the grid of section 4.2, at one equal ceiling C (section 3).
- It is the effect of **assigned access** to the tool set under the equal ceiling. It is not the value per tool call,
  not a transport effect, and not musical quality.
- No direction is stated in advance. The study is an estimate with an interval, not a test.
- **Smallest difference of interest:** delta = 0.10 (one more qualified song in ten). It is used only to name the
  result category (section 6.5). [pending owner V3-1]

### 1.5 What the study does not claim; MCP wording rule (new; first paragraph carried from b47 §1.5)

- The endpoint is a file-and-log property checked by an independent oracle. It is not musical quality. Under the
  no-participant rule no listener outcome is evidence of quality.
- Results cover one model, one route, one template, one effort and one tool set. A same-design local Qwen run, if made,
  is a separate table and is never pooled.
- **MCP wording rule (part 4 §4).** The arm is called "typed musical tool access", or "read-only song tools" if the set
  stays harness-only (section 2.5). No sentence in the protocol, results, paper or abstract says "MCP tools", "MCP
  transport" or "over MCP" unless **MG-1135** (proposed, not allocated: in-app adapter vs stdio MCP parity, pinned
  allowlist, schema and handler digests, transport label) is recorded pass on the study build. Even then the paper may
  say only "the same handlers and schemas as the stdio MCP server". No sentence may say anything about Claude Code over
  MCP; that is a different system under test. The steer 13.4 item 3 line ("do the MCP tools improve full MIDI songs?")
  is reworded in the amendment.

---

## 2. Design plan

### 2.1 Study type (new)

Paired within-brief experiment. Each brief, with one seed, runs once in each of **two arms** (a "pair"). No human
participants. The plain plan-only arm P of b47 is dropped. A P vs P+ split, if wanted, is a 0 USD local Qwen side table
and is never pooled. [pending owner 1]

### 2.2 Arms (new)

| Arm | Name | What it gets inside one attempt at a window |
|---|---|---|
| P+ | strong plan-only baseline | No tools. After each draft the harness runs the same acceptance check that `window_check_draft` runs and, if rejected, returns the full issue text (code, path, message, at most 20 lines) as a plain user turn. If a draft is accepted it is final. The last turn asks for the final answer. At most N provider requests. |
| T | typed musical tool access | The tool set of 2.5 through the provider tool loop. The MG-1101 final turn without tools is on and counted inside N. At most N provider requests. |

Both arms: repairs 2 after a failed attempt, with the **same full issue text** in both arms (not codes in one arm and
text in the other). Critique 0. No native fill.

Primary contrast: **T vs P+**. P+ is the strong baseline of part 4 §2. The contrast is labelled "access to the tool
set, deciding when to read and check, and the tool loop's turn structure", because a read call in T uses a turn that
could have been a check (b47 §1.5, b54 M5). For each attempt the result file records whether the final answer is
byte-equal to the last checked draft (descriptive).

### 2.3 Matched resources (new; part 4 §2)

Every row is equal across arms, written once in the frozen command list and hash-checked, unless it is the named
treatment.

| # | Resource | Rule |
|---|---|---|
| 1 | Model, provider, exact model id, effort, sampling (provider default temperature), thinking budget | identical [pending owner 6] |
| 2 | System text and brief facts (key, tempo, meter, form, sections, roles, MGL and result schema, rules) | byte-identical apart from the tool list and one quoted T-only sentence (2.4) |
| 3 | Song facts at window start | Both arms get the facts T could read at window start, inlined as text (at least the `score_summary` content of the current draft). `--context none` is not used: it leaves P+ blind to the song T can read, a crippled baseline. [pending owner 7] |
| 4 | Initial state | identical empty song built from the brief's fields only (2.6) |
| 5 | Validator diagnostics | identical full issue text between and inside attempts |
| 6 | Revision opportunities inside an attempt | same request ceiling N; P+ may revise up to N times; no forced wasted calls |
| 7 | Repairs after a failed attempt | 2 in both |
| 8 | Max output tokens per request | 3000 in both |
| 9 | Cumulative output-token ceiling per song | one value (section 3) |
| 10 | Cumulative input-token ceiling per song (tool definitions and tool results count) | one value (section 3) |
| 11 | Provider request ceiling per window attempt (N) and per song (tool turns and the MG-1101 final turn count) | one value each |
| 12 | Wall-clock ceiling per song (tool execution counts) | one value |
| 13 | USD ceiling per song C, booked uncached-equivalent | one value for both arms |
| 14 | Critique rounds | 0 |
| 15 | Native fill | none |
| 16 | Final pipeline: compile, ingest, merge, export, oracle | identical code path and commit |
| 17 | Provider-side rerun rule, key switching, no resend of uncertain requests | identical (6.7) |
| 18 | Order and cache exposure | balanced rotation (4.4); cost reported with and without cache credit |
| 19 | Workers and concurrency | 1 |

N = 3 provider requests per attempt, the MG-1101 final turn included. The `--tool-turns` value that gives exactly N in
T, and the P+ setting that gives at most N, are fixed at freeze from a recorded 0 USD mock run of both arms with its log
hash quoted. [engineering confirms] At most one tool call per turn in T (parallel tool use off). [engineering confirms]

### 2.4 Fixed strings and the matched-request rule (carried from b47 §2.3, edited for two arms)

- Shared, both arms: "Before answering, make sure the window follows every rule above."
- T only (the only text difference besides the `tools` list): "You may use the listed tools to read the song and to
  check a draft."
- P+ feedback turn: "The draft was checked and has these issues: <issue lines>. Fix them and answer again."
- Matched-request rule: after removing the `tools` list, the T-only sentence and the P+ feedback turns, the first
  request of every attempt is byte-equal across arms, window by window, including the inlined song facts of row 3. A
  planted one-character change must fail the test. [engineering confirms]

Edits from b47: P removed; the shared song-facts block is added to both arms.

### 2.5 Tool set (new)

The tool set is an owner choice between two shapes. [pending owner V3-2]

**Option A (recommended): read-and-check set.** `score_summary`, `score_sections`, `score_notes`, `score_harmony`,
`score_motifs` (harness readers with the meaning of the registry's score readers; they read the draft branch,
rv:1663-1668) and `window_check_draft` with its metric part off by a strict flag. Called "read-only song tools".
`metrics_catalog` and the three `evaluate_*` tools are **not** offered: they return metric values of any family and
reopen the guard-overlap problem (b15 F1(a); `durable_critique.cpp:428-447`).

- This needs either a new fixed-subset strict flag (FS-D / MG-1133), or `--rich-tools yes` plus a strict flag that
  removes `metrics_catalog` and the `evaluate_*` tools. `--rich-tools no` does **not** give this set (rv:2029,
  2041-2044; fsw:396). [engineering confirms]
- Six tools: inside the 16-per-role and 20-per-request caps.

**Option B: generation-assistance set** (the 23-tool candidate, cut to fit). All 23 names are registered (part 4
§6.1), but:

- 23 > 16 per role (`kMaxRoleTools`, `role_tools.h:26`) and 23 > 20 strict tools per request (`kMaxStrictTools`,
  `toolloop.h:20`). Strict schemas across one request are also capped at 24 optional and 16 union-typed parameters
  (`structured.h:42-43`; `toolloop.cpp:59-60`).
- Nine of the 23 are in no role set (`score.*` x5, `generator.run`, `arrangement.density`, `evaluate.gate`,
  `evaluate.diagnose`; `role_tools.cpp:31-94`).
- The five registry `score.*` readers need an opened workspace session and cannot read a draft branch (rv:1664-1666).
- The treatment changes from reading and checking to generation assistance. That is a legitimate owner choice but a
  different arm and a different title.
- Option B therefore needs a cut to at most 16 per role and at most 20 strict per request, with parameter counts, a
  role binding per window and stage, and a draft-reading binding for the readers. [engineering confirms]

Before the tool set is frozen, engineering supplies (part 4 §6.4): the role binding; the exact per-role, per-stage
tool list with cap and parameter counts; per tool its source, handler entry, schema sha256, handler digest, side-effect
class and the snapshot it reads; the loop settings; MG-1135 status and the permitted label; and a 0 USD mock census of
the tools actually offered per request in each arm, hash-matched to the protocol. [engineering confirms]

### 2.6 Complete new songs only (new; part 4 §3)

- The route as shipped composes against the MG-060 reference with a hard-coded system text, its tools call the
  reference "the song you are writing against" (rv:2022-2024), and every window is written into a base snapshot
  (fsw:381-412). That is window editing of a song frame. The study does not use it.
- Study route requirements (MG-1133 brief input plus a new acceptance item): [engineering confirms]
  1. Start from an empty song built only from the brief's structured fields.
  2. No reference notes in any snapshot, request or tool text. A planted test with the MG-060 reference loaded must
     fail.
  3. Every note in the exported MIDI comes from an accepted model answer in this run (checked by Q10).
  4. No native fill.
  5. One complete export per song.
- "Complete" is a property of the MIDI file (Q5-Q7), not "every window task accepted". Window acceptance is a process
  event and stays a mechanism measure (5.5).
- After a window exhausts its repairs, the route either continues with the next window or halts the song. Either is
  acceptable for the primary (the song then fails Q7 or Q1), but it must be the **same in both arms** and named at
  freeze, because it changes cost. [engineering confirms]

### 2.7 Form (carried from b47 §2.5, edited)

4 tracks (drums, bass, harmony and lead roles from the brief's preset), 4/4, 32 bars in 2-3 sections of 8 or 16 bars,
16 eight-bar window tasks, all written by the model. About one minute at 128 BPM. The form, turns, flags and the
endpoint tables of 5.2 are frozen before the pilot and never change after it.

Edit from b47: the 16 windows are the route's mechanics only; no outcome is defined on windows except the mechanism
measures of 5.5.

### 2.8 Study build (carried from b47 §2.6)

One qualified release, named by commit and binary sha256 at freeze, copied out of any build tree (never a gate or slot
binary). Every row of 11.1 is recorded pass on it. The study never runs on the RC1 frozen bin-root or the reserve build.

### 2.9 Blinding and operator fields (carried from b47 §2.7, result-only list edited)

- No person reads a song during the study. The oracle computes every outcome.
- The analyst sees no brief text, per-brief attribute, seed or per-arm value until the main block ends.
- **Operator fields** (complete list, copied into Annex F): cell id, arm label, attempt number, exit code, elapsed
  time, key index, running spend total of the whole block (both arms summed). Nothing else.
- **Result-only fields** (never in the operator log, driver output or trigger output): per-song or per-arm cost, token
  counts, requests, tool calls, check calls, repair turns, **ceiling-stop flags and which ceiling bound**, window
  outcomes, Q1-Q10 values, the qualified flag, failed-component counts. The L47 grep test covers every one.
- A driver fault or a key switch is handled from operator fields only. A ceiling stop needs no operator action.

---

## 3. Equal maximum resources and budget counting (new)

### 3.1 The ceilings

One set of ceilings per song, the same for both arms, frozen before the evaluation set opens:

- C: booked uncached-equivalent USD (every token priced at the uncached rate; billed USD reported beside it);
- cumulative input tokens and cumulative output tokens;
- provider requests per window attempt (N = 3) and per song;
- wall-clock time per song.

The ceilings are not disclosed to the model in either arm. The route stops a song at the first ceiling reached and
records which one. [engineering confirms]

### 3.2 How a ceiling stop counts (new; answers b54 B1 the owner's way)

- b54 B1 found that one cap set from T's pilot maximum is arm-differential. b47 answered with per-arm caps C_a. That is
  the opposite of "equal maximum resources" (part 4 §1).
- v3 answers it differently. **A ceiling stop is a failure (Q = 0) in both arms under the same ceiling.** Running out
  of the equal allowance is the honest cost of tools or of plain turns, and it is part of the estimand.
- The bias concern is handled by three pre-registered measures, not by changing the ceiling per arm:
  1. **Ceiling set from both arms pooled and without sign** (3.4), high enough that stops should be rare.
  2. **Ceiling-curve sensitivity.** From the recorded cumulative booked spend, each song is re-scored at lower ceilings
     0.5 x C and 0.75 x C: a song that would have crossed the lower ceiling before its normal end is scored 0. This is
     exact because the ceiling is not disclosed to the model, so a run that stayed under the lower ceiling would have
     run the same way. The primary interval is reported at 0.5 x C, 0.75 x C and C. Higher ceilings cannot be
     simulated; this is stated as a limit.
  3. **Unstopped-pairs sensitivity.** The primary interval on pairs where neither song had a ceiling stop, with the
     number of pairs dropped per arm. It is labelled "conditional on no ceiling stop; selected on a post-assignment
     event".
- Ceiling stops are counted per arm and per ceiling type and reported beside the primary. If either arm has ceiling
  stops in more than 10% of analysed pairs, the results text says "the difference at this ceiling includes ceiling
  stops" and shows the ceiling curve beside the category. The category is still assigned, because stops are inside the
  estimand. [pending owner V3-3]

### 3.3 What counts (part 4 §7)

Every item below counts toward the song's ceiling and toward study spend:

- every provider request: first drafts, tool-use turns, the MG-1101 final no-tool turn (inside the request ceiling,
  not on top of it), P+ feedback turns, repairs;
- tool-definition tokens and tool-result tokens, as input, on every request that carries them;
- thinking or effort tokens, as output;
- **failed attempts**: invalid answers, loop-limit stops, refusals in content, a window that exhausts its repairs, an
  invalid final turn. They are the cost of trying, not waste to drop;
- provider-side failures: tokens booked for any request that reached the model; an `uncertain` request booked at its
  reservation until reconciled; zero-token spend refusals booked at 0 and counted operationally;
- reruns: attempt-1 spend counts in study spend; the ceiling applies per attempt; the outcome is the last attempt that
  reached the model (6.7);
- wall time includes tool execution.

The route must expose cumulative booked uncached-equivalent USD and token totals per request, so that the ceiling
check and the ceiling-curve sensitivity read the same numbers. [engineering confirms]

### 3.4 Setting C (new)

- **Evaluation ceiling:** C = min(W, max(F, 1.5 x M)), where:
  - M = the largest all-attempt booked charge of any pilot song, pooled over both arms (13.R3's 1.5 x largest eligible
    charge);
  - F = 2 x the 95th percentile of the 0 USD pre-pilot priced song cost, pooled over both arms (7.1);
  - W = the worst case of the FS-A dry run (a ceiling above W can never bind).
- C is computed by the trigger script, which shows no per-arm value and no sign. It is pooled on purpose.
- 2 x C must fit in the 60 USD contingency (C <= 30). If not, C = 30 and this is stated.
- The token, request and wall-clock ceilings are set by the same rule on their own pooled pilot maxima.
- All ceilings are written in a deviation entry before the evaluation set opens and never change after.
- **Pilot ceiling:** W, for both arms.

---

## 4. Sampling plan

### 4.1 Unit and pairing (carried from b47 §3.1, edited)

- Unit: one brief, one seed, run once per arm.
- Pairing: by brief. Each pair gives (Q_T,i, Q_P+,i).
- Windows are not units.

### 4.2 Briefs: a generated grid, new and pre-sealed (carried from b47 §3.2, edited)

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

Edits from b47: the brief record adds two frozen tables used by the endpoint, not drawn: the per-role pitch-range
table (Q8) and the per-pattern role-by-section requirement table (Q7). Both are fixed before the pilot by someone who
has not seen the tool list. The parts of b14 that apply and do not apply are as in b47 §3.2. An A1 or signature hit is
redrawn from the next RNG value; no value is chosen by hand.

### 4.3 Custody, pool and sealing (carried from b47 §3.3, numbers edited) [pending owner 3]

- Custodian: a fresh PM-started session for this job only, owner as fallback. Salt holder: the PM.
- Pool: seal about 215 grid briefs. The pilot draws **8** from a separate RNG stream that never enters the analysis.
  A1 is run between the pilot and main sets; a pilot hit is redrawn from the pilot stream.
- Main set: the first **150** (the n maximum) of the sealed pool in salt order. The study uses the first n. Unused
  briefs stay sealed and need a fresh overlap audit before any later use.
- Overlap audits (A1 against RC1, protocol O, M3, T1/T1b/T2/RR, A5 and the tuning prompts; signature rule inside the
  pool) report 0, run twice by the qualified MG-1110 tool with byte-identical reports, and **all finish before the main
  set opens**, each logged with date, EST time and report hash.
- Seal order and opening as b47 §3.3. The main set opens only after the pilot trigger record and n are committed.

### 4.4 Seeds and order (carried from b47 §3.4, rotation edited)

- Seed per brief by b14 section 6 (formula as b47 §3.4); seeds 4 and 5 and every RC1 or O seed excluded.
- Pair order: sort by sha256("mg.study400t.order/1" || salt || brief_sha256).
- Arm order inside a pair: odd positions (P+, T), even positions (T, P+). n is a multiple of 10, so the rotation is
  exactly balanced.
- What the seed controls: the request carries no sampling seed. The seed drives only the route's own seeded choices,
  listed at freeze from the code. If the list is empty, pairing is by brief only. [engineering confirms]

### 4.5 n planning from all-attempt cost (new; part 4 §8-§9)

- n is set **only from cost**, never from pilot outcome differences. Discordance from 8 pilot pairs is too noisy to
  size n (a 95% interval on a share from 8 pairs spans roughly 0.05-0.65).
- Per-arm allowance: u_a = max(pre-pilot priced mean song cost of arm a, 80% upper confidence limit of arm a's pilot
  **all-attempt** mean cost), in booked uncached-equivalent USD. All-attempt means every song the pilot started,
  including failed, ceiling-stopped and halted songs, with attempt-1 spend of reruns. A commit-only mean understates
  cost (part 4 §7: the s2-midi-lane committed-song mean was about 1/67 of the worst-case estimate).
- Check: n is also computed with u_a = 1.5 x the largest eligible pilot charge of arm a, and the smaller n is used.
- Formula, with E = 300 USD evaluation money:
  **n = 10 x floor( E / (10 x (u_P+ + u_T)) )**, then n = min(n, 150). If n < 60, the study is **no-go** (released, not
  run).
- Reruns, ceiling overruns and `uncertain` reservations draw on the 60 USD contingency, not on E.
- Planning inputs: the per-arm all-attempt cost distributions are **[lead]** inputs (from the lead's engineering
  lookup and the 0 USD pre-pilot). Illustration only, at b47's mid prices (P+ 1.325, T 2.466 USD; pair 3.791):

| Price | Pair cost | 300 / pair | n |
|---|---|---|---|
| low (0.6 x mid) | 2.275 | 131.9 | 130 |
| mid | 3.791 | 79.1 | 70 |
| high (2 x mid) | 7.582 | 39.6 | no-go (< 60) |

  So the fundable range at low to mid prices is **about 70-130 pairs**. These rows are b47's window-route prices; they
  will be replaced by the lead's all-attempt distributions for the complete-song route. Engineering's T2 aisong figure
  (0.6-1.0 USD per tools-on song) is a different route and a hint only.

### 4.6 Funding 40/300/60 (new; part 4 §8) [pending owner 11]

| Pot | USD | Use |
|---|---|---|
| Pilot | 40 | 8 briefs x 2 arms = 16 attempts; all-attempt cost and the ceiling rule are its only uses |
| Evaluation | 300 | n pairs at u_P+ + u_T |
| Contingency | 60, protected | ceiling overruns, provider-side and driver-fault reruns, `uncertain` reservations; never used to add pairs |

Unused money stays unused. All amounts are booked uncached-equivalent USD. A new dated cap and new keys are an owner
decision.

### 4.7 Stopping rules (carried from b47 §3.7, edited)

- No stopping on results. No interim analysis. Nobody computes any Q component during the main block.
- Per song: the first equal ceiling reached stops the song; it scores Q = 0 (3.2).
- Per pair: the driver starts a pair only if (a) the remaining evaluation money covers u_P+ + u_T, and (b) the
  remaining evaluation money plus the unused contingency covers 2 x C. If either fails, the main block ends and the
  remaining pairs are "not run (budget)".
- Keys: a spend refusal switches to the next key and reruns the refused song as the same cell (6.7). The block ends only
  when every key refuses; incomplete pairs are "not run (keys)".
- Pilot: stops when its 40 USD cap binds (7.2).
- Driver fault: the driver stops at the first unexpected exit and resumes only after a dated deviation entry; one
  same-cell rerun.

Edits from b47: pairs, not triples; one ceiling C, not C_a; no 10% rerun allowance inside E (it is in the contingency).

---

## 5. Variables

### 5.1 Manipulated (new)

Arm (P+, T). Everything in 2.3 is held equal.

### 5.2 Primary outcome: qualified complete song (new; part 4 §5)

A song is **qualified** (Q = 1) only if all ten components hold; otherwise Q = 0. A definitive technical failure, a
refusal in content, an invalid export or a ceiling stop is 0. Unstarted administrative rows are **missing, not 0**
(13.R3 section 4). Every component is computed by an oracle that is **not** the product's validator, from the exported
`.mid` and the wire log, at a commit pinned before the pilot.

| Id | Component | Independent check |
|---|---|---|
| Q1 | Run completed: normal end record, no unresolved `uncertain` request, no ceiling stop | Oracle reads the wire log and end record; frozen provider-side/model-side classifier (6.7) tested on planted logs |
| Q2 | One export exists and matches its recorded sha256 | Oracle recomputes sha256 from the kept file; index cross-check |
| Q3 | Independent SMF parse | MG-1037/1038 SMF oracle (not the product reader): format, track count, PPQ, end-of-track, no malformed events; planted corrupt files must fail |
| Q4 | Tempo and meter map | One tempo event equal to the brief tempo (to the microsecond-per-quarter rounding); 4/4 at tick 0 and no other time signature |
| Q5 | Length | Exactly the form's 32 bars: last note-off at or before the end of bar 32; at least one onset in the last section; nothing after the end |
| Q6 | Required parts present | Each of the brief's 4 roles is a non-empty track; drums on the percussion channel |
| Q7 | Section coverage | Every required role has at least one onset in every section where the pattern's requirement table marks it required (table frozen before the pilot) |
| Q8 | Declared hard ranges | Pitches inside the role's range table; velocity 1-127; duration > 0; no same-pitch overlap on a track |
| Q9 | No reference or protected material | Exact note-sequence and pitch-interval n-gram overlap with the MG-060 reference and dev fixtures below a fixed threshold; planted copied tracks must fail |
| Q10 | Provenance | Every exported note traceable to an accepted model answer in this run's wire log; no native-filled note |

Kept out of the primary on purpose: in-key share, density, harmony, novelty and every metric guard. No soft score is a
quality score. They stay descriptive. b47's guard machinery (§4.5) leaves the endpoint.

### 5.3 Checks on the endpoint (new; part 4 §5)

- Positive and negative planted fixtures for every component, committed with their expected values.
- A second implementation or hand-computed goldens for Q4-Q8.
- Agreement with the product validator reported as a table; disagreements listed, never resolved by the product.
- Thresholds (Q8 range table, Q7 requirement table, Q9 overlap threshold) frozen by someone who has not seen the tool
  list.
- The oracle and its fixtures are frozen by hash before the pilot. Its output field map is Annex F.
- Circularity: P+ gets the same validator feedback as T, and the endpoint is a file property, not the grader's verdict.
  It is weaker than in b47's Y, not zero: Q4-Q8 overlap in kind with what the validator checks. Stated as a limit.

### 5.4 Key secondary: qualified songs per booked USD (new)

Per arm: (number of qualified songs) / (total booked uncached-equivalent USD over all attempts of that arm). Reported as
two values and their ratio, with billed USD beside. **Descriptive; no interval.**

### 5.5 Mechanism and descriptive measures (carried from b47 §4.4, with b47's Y moved here)

Descriptive only; no interval except the one sensitivity named in 6.2:

- b47's Y = A1 / R and A1 / 16 (first-attempt window acceptance), labelled mechanism measures, never cited as the
  answer;
- number of failed components per song (0-10) and which ones;
- final window acceptance after repairs; repair turns; requests; check calls (P+ feedback turns, T `window_check_draft`
  calls); tool calls by tool; T songs with no tool call; byte-equality of final answers to the last checked draft;
- output and input tokens per song, cache read and write tokens; billed and booked USD per song; cost with and without
  cache credit;
- ceiling stops per arm and per ceiling type; provider-side stops per arm and class;
- failures by window order and section; brief strata counts.

No text claims an arm difference from any of them; a sentence that compares arms on them is labelled post hoc.

---

## 6. Analysis plan

### 6.1 Primary (new; method text carried from b47 §5.3)

- Table of pairs (e, f, g, h) = (both qualified, T only, P+ only, neither), reported in full.
- Estimate: (f - g) / n.
- Interval: **Newcombe (1998) method 10 at 95%** as ruled in rulings §36: Wilson score limits for each marginal
  proportion without continuity correction, combined through phi whose numerator is max(eh - fg - n/2, 0) when
  eh > fg and eh - fg otherwise (negative phi used as computed); phi = 0 only when (e+f)(g+h)(e+g)(f+h) = 0;
  z = 1.959964.
- Goldens, all passing before any interval is computed: (20, 12, 2, 16) gives 0.056156 to 0.329207; the §36 rows
  (35, 14, 0, 1), (1, 98, 0, 1), (27, 0, 0, 27), margin-zero (54, 0, 0, 0) and (0, 30, 0, 0), negative phi
  (2, 97, 1, 0), and a planted level test at 0.90 (z = 1.644854).
- **Method 8** (plain phi; 0.061805 to 0.324162 on the first golden row) is shown beside it, labelled.
- **Independent oracle:** the interval is computed by the analysis oracle at a pinned commit. The repo function
  labelled method 10 computes method 8 and is **not** used until MG-1129 / ST-M10 lands (blocks the analysis, not the
  pilot). A standard-library cross-check (as in part 4 §9, which reproduces the first golden row; this draft's
  simulation reproduces it too) is a parity check, not the oracle of record.

### 6.2 Sensitivities (new)

1. Ceiling curve at 0.5 x C and 0.75 x C (3.2 item 2).
2. Pairs with no ceiling stop in either arm (3.2 item 3).
3. Attempt-1 ITT: Q from the first attempt of each song even when a rerun exists.
4. Missingness bounds over the intended panel (6.3).
5. Ordinal sensitivity: paired difference in the number of failed components (0-10), mean with a paired t 95% interval,
   labelled sensitivity; no category.
6. If an overlap flag is found after the main set opens: the primary without the flagged briefs (6.6).

### 6.3 Missingness (new; 13.R3 section 4)

- Unstarted administrative rows (budget, keys, unresolved driver faults) are missing, not 0.
- Beside the primary: a worst bound (every missing T song 0, every missing P+ song 1) and a best bound (the reverse),
  over the intended panel of n pairs. All four paired counts are reported for the analysed set and for each bound.
- Every intended pair is listed with its status.
- If the analysed n falls below 60, the interval is reported and labelled "below the planned minimum"; no category is
  assigned. Below 10 analysed pairs: counts only.

### 6.4 Multiplicity (new)

One primary interval. Sensitivities are labelled and carry no category. The secondary (5.4) has no interval. The
abstract cites only the primary, as "the difference was X (95% CI a to b)".

### 6.5 Result categories and their pre-run probabilities (new; structure carried from b47 §5.5)

Results text only, for the primary only. L and U are the method 10 limits; delta = 0.10 [pending owner V3-1]:

- "above delta": L > delta;
- "above 0": 0 < L <= delta;
- "within plus or minus delta": L <= 0 <= U, L > -delta and U < delta;
- "unresolved": otherwise (the interval includes 0 and reaches past -delta or +delta);
- "below 0": -delta <= U < 0;
- "below delta": U < -delta.

The categories are exclusive and cover every interval. When only one limit lies inside (-delta, delta), the text may add
"the interval excludes a change of delta or more in this direction" for that limit. No "lower" wording for an arm when
provider-side stops explain the difference.

**Pre-run probabilities** (simulation, `python -I` standard library, 10,000 replicates per cell, seed 20261210). Model
as part 4 §9: per pair, T-only = (D + diff)/2, P+-only = (D - diff)/2, both = neither = (1 - D)/2. The implementation
reproduces the golden row (20, 12, 2, 16) -> 0.056156 to 0.329207. Columns: above delta / above 0 / within +/- delta /
unresolved / below 0 / below delta; last column the median half-width.

| D | True diff | n | Above d | Above 0 | Within | Unresolved | Below 0 | Below d | Half-width |
|---|---|---|---|---|---|---|---|---|---|
| 0.20 | 0 | 70 | 0.00 | 0.02 | 0.05 | 0.90 | 0.02 | 0.00 | 0.105 |
| 0.20 | 0 | 100 | 0.00 | 0.02 | 0.22 | 0.73 | 0.02 | 0.00 | 0.088 |
| 0.20 | 0 | 130 | 0.00 | 0.02 | 0.45 | 0.51 | 0.02 | 0.00 | 0.077 |
| 0.20 | 0.10 | 70 | 0.02 | 0.45 | 0.02 | 0.52 | 0.00 | 0.00 | 0.102 |
| 0.20 | 0.10 | 100 | 0.02 | 0.61 | 0.03 | 0.35 | 0.00 | 0.00 | 0.086 |
| 0.20 | 0.10 | 130 | 0.02 | 0.72 | 0.03 | 0.24 | 0.00 | 0.00 | 0.075 |
| 0.20 | 0.15 | 70 | 0.13 | 0.72 | 0.00 | 0.15 | 0.00 | 0.00 | 0.099 |
| 0.20 | 0.15 | 100 | 0.17 | 0.78 | 0.00 | 0.04 | 0.00 | 0.00 | 0.083 |
| 0.20 | 0.15 | 130 | 0.23 | 0.76 | 0.00 | 0.01 | 0.00 | 0.00 | 0.073 |
| 0.30 | 0 | 70 | 0.00 | 0.03 | 0.00 | 0.94 | 0.03 | 0.00 | 0.127 |
| 0.30 | 0 | 100 | 0.00 | 0.03 | 0.02 | 0.93 | 0.02 | 0.00 | 0.107 |
| 0.30 | 0 | 130 | 0.00 | 0.03 | 0.12 | 0.83 | 0.02 | 0.00 | 0.094 |
| 0.30 | 0.10 | 70 | 0.02 | 0.32 | 0.00 | 0.65 | 0.00 | 0.00 | 0.125 |
| 0.30 | 0.10 | 100 | 0.02 | 0.43 | 0.01 | 0.54 | 0.00 | 0.00 | 0.105 |
| 0.30 | 0.10 | 130 | 0.02 | 0.53 | 0.02 | 0.43 | 0.00 | 0.00 | 0.092 |
| 0.30 | 0.15 | 70 | 0.11 | 0.55 | 0.00 | 0.34 | 0.00 | 0.00 | 0.122 |
| 0.30 | 0.15 | 100 | 0.14 | 0.67 | 0.00 | 0.19 | 0.00 | 0.00 | 0.103 |
| 0.30 | 0.15 | 130 | 0.18 | 0.72 | 0.00 | 0.10 | 0.00 | 0.00 | 0.090 |

Reading, stated before the run:

- With no true difference, "unresolved" is the most likely category at every n here except D = 0.20, n = 130, where
  "within +/- delta" and "unresolved" are about even. An unresolved result is the design's expected outcome, not a
  finding.
- A true difference of 0.10 is shown ("above 0") with probability about 0.3-0.7. A difference of 0.15 is shown with
  about 0.65-0.99 (above 0 or above delta together).
- Half-widths are about 0.07-0.13. The study is a precision estimate, not a test. Part 4 §9's power table gives the
  same picture.
- This table is recomputed at the funded n (D kept as planning values, never from pilot discordance) and committed
  before the main set opens.

### 6.6 Exclusions (carried from b47 §5.6, edited)

- Briefs: excluded only for a hard overlap flag found by an audit that finished before the main set opened; logged and
  not replaced. A later flag is not an exclusion; the primary is also shown without the flagged briefs (6.2 item 6).
- Songs: none excluded for outcome. A ceiling stop, model-side halt, loop-limit stop or refusal in content is an outcome
  (Q = 0).
- Pilot songs never enter the analysis.
- Operational missingness as in 6.3.

### 6.7 Provider-side stops and reruns (carried from b47 §5.7, unchanged apart from Q wording) [pending owner 9]

- A frozen classifier (part of the oracle, tested on planted logs) splits provider-side (transport error, overload or
  server error, spend or credit refusal, a timeout or `uncertain` request within bound B) from model-side (invalid
  answer, loop limit, refusal in content, a timeout or `uncertain` request outside B). B is fixed at freeze (proposed
  20 s) and checked once against the pilot's median call time by the rule of b47 §5.7.
- A provider-side halt is rerun once as the same cell (row, brief, seed, settings, order) as attempt 2 in its own `-a2`
  folder, keeping the attempt-1 log. A spend refusal switches to the next key (CLAUDE.md "Paid key switching"). No
  request is resent inside a run; an uncertain request is never resent.
- A driver fault earns one same-cell rerun after a dated deviation entry; a second fault makes the cell "not run
  (driver)".
- The song's outcome is its last attempt that reached the model. If attempt 2 also halts provider-side, the song is
  scored Q = 0 (it failed Q1) and flagged.
- Provider-side halts per arm and class are reported beside the primary; attempt-1 ITT is the named sensitivity.

### 6.8 Listening appendix (new; pointer only) [pending owner 8]

The optional owner-only listening appendix is specified in `b70/part-5-7-8-9-11.md` section 7 (T vs P+ pairs, at most
20, seeded draw, LP1 packet of b5 Revision 2, 45 s excerpts, -23 dBFS RMS, FluidSynth with FluidR3_GM, one session of
at most 60 minutes, key outside the listening folder). It is descriptive counts only, never a primary or secondary,
never in the abstract, never evidence of quality. The packet tool is a new Round 8 id on MG-1045 and MG-1102 (rulings
§67); a hash-pinned round8 build is acceptable for it under §67's conditions. Its seeds are fixed in the listening
protocol before any study song exists.

---

## 7. Pre-pilot and pilot

### 7.1 Pre-pilot, 0 USD (carried from b47 §6.1, edited)

Local Qwen and the mock, 8 development briefs (not from the sealed pool), both arms on the study route. The script
prints only requests, tool calls, tokens and ceiling-type counts per arm, priced at the pinned model's rates. It prints
no Q value. Outputs: the pooled cost percentile for F (3.4), the pre-pilot u_a (4.5), and the offered-tool census
(2.5).

### 7.2 Paid pilot, 40 USD (new)

- 8 pilot briefs x 2 arms = 16 attempts, in pair order by the 4.4 rotation. Ceiling W per song.
- If the 40 USD cap binds, the pilot stops and the rules use completed songs only. Minimum content: 4 complete pairs.
  If fewer exist, the cost inputs fall back to the pre-pilot u_a with a factor of 2, and this is stated.
- Its only uses: the all-attempt cost per arm (4.5), the ceilings (3.4), the bound B (6.7), and a check that the
  oracle produces every Q field on real songs. Its outcomes are never shown and never enter the analysis.

### 7.3 Go and no-go (new; replaces b47's T1''-T5'')

The trigger script shows costs, ceiling values and process fields. It shows no Q value, no per-arm qualified count and
no sign.

- **Cost:** n from 4.5 is at least 60.
- **Technical:** at most 2 provider-side halts per arm after reruns; no unresolved `uncertain` request.
- **Readiness:** every row of 11.1 recorded pass; every item of 11.2 answered; pool sealed; overlap 0; L39, L40 and
  L47 checks committed.
- All met: fund n. Otherwise no-go. The owner accepts or releases. Only n, C and the other ceilings, B and the
  recomputed probability table may change after the pilot, each by a dated deviation entry before the main set opens.

b47's noise trigger T3'' and informative trigger T4'' are dropped: n is cost-only.

---

## 8. Outcome-blind rules (carried from b47 §7, edited for Q)

1. This protocol, the analysis code (by hash), the oracle commit, the endpoint tables and the field map are frozen
   before the first paid pilot send.
2. Pilot and trigger scripts print costs, ceiling values and process fields only. No Q value, no per-arm mean of any
   outcome, no direction.
3. The analyst sees no per-arm value, brief text, attribute or seed until the main block ends and its end record is
   committed.
4. The operator log prints the operator fields of 2.9 only.
5. Nobody computes any outcome during the main block. Integrity checks read hashes, exit codes and file presence only.
6. After the end record, the analysis runs once, as frozen. Anything further is labelled post hoc.

## 9. Deviations (carried from b47 §8, unchanged)

One append-only deviation log; each entry with date and EST time, what changed, why, whether any outcome had been read,
and who approved (the owner's words quoted and timed for any material change). Material: arms, primary, endpoint
tables, form, flags, tool set, ceilings after the main set opens, n after the main set opens, budget, analysis method.
Drivers and scripts pinned by sha256. Sealed files are never edited.

## 10. Data and song keeping (carried from b47 §9, unchanged)

Every song kept as `.mid` plus `.mgproj` in MidiGenesis-out, one study folder per block, `<arm>/<brief_id>/` with `-a2`
folders, never overwritten or deleted. Per run: `result.json`, `dry-run.json`, wire log, checkpoint, settings line, kept
`.mid` sha256. One `index.csv` per block (brief id, arm, attempt, seed, path, sha256); the repository commits only paths
and hashes. No key material or transcript in any kept file. Brief text and seeds are committed only after the main
block ends.

---

## 11. Readiness

### 11.1 Rows that block the paid pilot (carried from b47 §10.1, edited)

- MG-1101 (final no-tool turn), MG-1127, MG-1128 (plan limit and observability), MG-1133 (brief input, fixed subset),
  MG-1134, recorded pass on the named study build (part 4 §10 item 4).
- MG-1078 and MG-1079 (dry run, share cap, no resend); FS-A (worst case W, real mock, strict options); FS-B and FS-B+
  (brief input, F16 form, `--tool-turns`, matched prompts, no fixed reference literals); FS-C (settings line, kept
  `.mid`, result fields including per-request booked tokens and cache tokens); FS-D (`plan_feedback` P+ with full issue
  text, `window_check_draft` metric part off, the tool-subset flag of 2.5).
- NE5'' (the independent Q1-Q10 oracle with planted fixtures, the classifier with bound B, the ceiling-curve
  computation, the missingness bounds); NE6'' (order file, pair driver, equal ceilings, the start rule of 4.7,
  rerun-once, own-PID checks, operator-field-only log); NE7'' (qualification on mock and local Qwen for both arms
  through the oracle on the exact study build).
- Blocks the analysis only: MG-1129 / ST-M10 (true method 10 with the §36 goldens).
- Ids for FS-A..FS-D and NE5''..NE7'' are the lead's allocation; none is written here.

### 11.2 Every [engineering confirms] item (new; consolidated)

| # | Item | Why | Where |
|---|---|---|---|
| E1 | **`--rich-tools` gating.** With `--rich-tools no`, T gets only `evaluate_metrics`, `evaluate_diagnose`, `evaluate_compare` (fsw:396); the score readers and `window_check_draft` come only with `--rich-tools yes` (rv:2029, 2041-2044). Engineering builds a fixed-subset strict flag, or confirms `--rich-tools yes` plus a strict flag removing `metrics_catalog` and all `evaluate_*`. | b47's tool set does not exist as frozen | 0, 2.5 |
| E2 | **Tool caps.** Per role at most 16 (`kMaxRoleTools`, `role_tools.h:26`, enforced `role_tools.cpp:199`); per request at most 20 strict tools (`kMaxStrictTools`, `toolloop.h:20`, refused `toolloop.cpp:58`), 24 optional and 16 union-typed parameters (`structured.h:42-43`). The 23-tool candidate breaks both 16 and 20. Engineering gives the per-role, per-stage list with tool, optional-parameter and union-parameter counts. | Option B cannot run as listed | 2.5 |
| E3 | Role binding: which role profile each window and stage runs as; session, workspace or harness binding. Nine of the 23 tools are in no role set. | Tool list is per role | 2.5 |
| E4 | Per tool: source (registry, core song tool, harness), handler entry, schema sha256, handler digest, side-effect class, snapshot read (draft branch or base). Registry `score.*` cannot read a draft branch (rv:1664-1666). | Frozen tool identity | 2.5 |
| E5 | Loop settings: the `--tool-turns` value giving N = 3 with the MG-1101 final turn inside, maxIterations (default 8, `toolloop.h:52`), result clipping (16000 characters, `toolloop.h:55`), tool-definition token cost per request; from a recorded mock run with log hash. | Equal request ceiling | 2.3 |
| E6 | One tool call per turn in T (parallel tool use off). | Equal check opportunities | 2.3 |
| E7 | 0 USD mock census of the tools actually offered per request in each arm, hash-matched to the protocol. | L39 | 2.5 |
| E8 | MG-1135 status and the transport label the paper may use. Until it passes, no "MCP" wording. | Wording rule | 1.5 |
| E9 | Fresh song: empty start built from brief fields only (MG-1133); no MG-060 reference in system text, tool text (rv:2022-2024) or snapshots (fsw:381-412); a planted reference-loaded run must fail. | Complete new songs only | 2.6 |
| E10 | No native fill; the wire log carries enough to trace every exported note to an accepted answer (Q10 input). | Q10 | 2.6, 5.2 |
| E11 | Route behaviour after a window exhausts its repairs (continue or halt), the same in both arms, named at freeze. | Equal cost behaviour | 2.6 |
| E12 | P+ (`plan_feedback`) returns the same full issue text as `window_check_draft`; repair turns carry full text in both arms. | Matched resource 5 | 2.2, 2.3 |
| E13 | Song facts at window start (at least the `score_summary` content) inlined identically in both arms; no `--context none`. | Matched resource 3 | 2.3 |
| E14 | Matched-request hash test across both arms, window by window, with a planted one-character failure. | L39 | 2.4 |
| E15 | Equal ceilings enforced by the route: booked uncached-equivalent USD, cumulative input and output tokens, requests per attempt and per song, wall clock; the stop records which ceiling bound; the MG-1101 final turn counts inside the request ceiling; ceilings not disclosed to the model. | Equal maximum resources | 3.1 |
| E16 | Per-request cumulative booked USD and tokens in the result file, including failed attempts, tool-definition and tool-result tokens, thinking tokens, cache tokens and attempt numbers. | Counting rules and ceiling curve | 3.3 |
| E17 | The list of route choices the per-brief seed drives. | Pairing | 4.4 |
| E18 | The MG-1037/1038 SMF oracle is available at a pinned commit for Q3. | Independent parse | 5.2 |
| E19 | Result-field map (Annex F) from FS-C's golden key list, every field non-null on mock and Qwen runs. | L40 | 5.3 |

Part 4 §6.3 says b47's engineering-confirms list must add E1. b47's four original items map to E11 (was "route
continues"), E6, E5 and E17.

### 11.3 Readiness lessons (carried from b47 §10.2, edited)

L22 (driver pins), L39 (arms differ only as intended: E7, E14, and a planted rejected draft that makes P+ send a
feedback turn), L40 (every Q field non-null on mock and Qwen for both arms; a planted failing window gives Q = 0 with
the expected failed components) and L47 (operator-log grep for every result-only name of 2.9). Each counts as met only
when its check is committed on the qualified release.

---

## 12. Freeze checklist (new list; b47 §12 items reused where they still apply)

- [ ] 1. Owner answers to every marker of section 13, quoted with EST times.
- [ ] 2. Model id and effort pinned; prices checked against the published price; 4.5 recomputed.
- [ ] 3. Tool set frozen (option A or B) with E1-E8 answered.
- [ ] 4. Endpoint tables (Q7 requirement table, Q8 range table, Q9 threshold) frozen by a person blind to the tool
      list; oracle and planted fixtures frozen by hash; validator agreement table format fixed.
- [ ] 5. Grid levels, tempo bands, patterns and preset list frozen.
- [ ] 6. Annex F (field map, operator fields, bound B) committed.
- [ ] 7. Pin table: driver, oracle, analysis tool, order and trigger scripts with sha256.
- [ ] 8. Every 11.1 row recorded pass (MG-1129 before the analysis only); every 11.2 item answered in writing.
- [ ] 9. L22, L39, L40 and L47 checks committed.
- [ ] 10. Pool sealed; overlap 0; salt revealed; seeds, order file and split hashed.
- [ ] 11. Pre-pilot cost table and tool census committed; amendment with this protocol's sha256 sealed.
- [ ] 12. Independent reviewer named and comments committed; protocol sha256 posted publicly.
- [ ] 13. After the pilot: C and the other ceilings, n, B and the recomputed 6.5 table in dated deviation entries
      before the main set opens.

## 13. Pending owner choices (new)

| Marker | Where | Recommended |
|---|---|---|
| [pending owner 1] | 1.1, 2.1 | Two arms, T vs P+; P vs P+ only as a 0 USD Qwen side table |
| [pending owner 2] | 1.2 | Exploratory; public hash before the pilot; reviewer before freeze |
| [pending owner 3] | 4.3 | PM-started custodian; PM holds the salt; pool about 215 |
| [pending owner 6] | 1.1, 2.3 | Newest Opus by id; effort as the owner sets it (b47 recommended low) |
| [pending owner 7] | 2.3 | Song facts inlined in both arms; not `--context none` |
| [pending owner 8] | 6.8 | Optional owner-only appendix per part 5-7-8-9-11 section 7 |
| [pending owner 9] | 6.7 | Rerun once as the same cell |
| [pending owner 10] | 1.2 | Seal the amendment now, money later |
| [pending owner 11] | 4.6 | New dated 400 USD cap and keys, 40/300/60 |
| [pending owner V3-1] | 1.4, 6.5 | delta = 0.10 |
| [pending owner V3-2] | 2.5 | Option A, read-and-check set (6 tools) |
| [pending owner V3-3] | 3.2 | Ceiling stop = failure in both arms; 10% flag; ceiling curve and unstopped-pairs sensitivities |

## 14. Trace to b47 rev 2 and part 4 (new)

| b47 rev 2 section | v3 | Disposition |
|---|---|---|
| 1.1 title, 1.3 question | 1.1, 1.3 | Replaced (part 4 §11) |
| 1.2 label, registration, reviewer | 1.2 | Carried |
| 1.4 E1-E3, delta = 1/16 | 1.4, 6.5 | Replaced: binary primary, delta = 0.10 |
| 1.5 non-claims | 1.5 | Carried and extended with the MCP rule |
| 2.1-2.2 three arms | 2.1-2.2 | Replaced: two arms |
| 2.3 per-arm caps C_a, `--context none`, `--rich-tools no` | 2.3, 3 | Replaced: one equal ceiling; song facts in both arms; tool flag per E1 |
| 2.3 fixed strings, matched-request rule | 2.4 | Carried, edited for two arms |
| 2.4 tool set | 2.5 | Replaced (flag fact, caps) |
| 2.5 form F16 | 2.7 | Carried; windows are mechanics only |
| 2.6 study build | 2.8 | Carried |
| 2.7 blinding, operator fields | 2.9 | Carried; result-only list edited |
| 3.1 unit | 4.1 | Carried, pairs |
| 3.2-3.4 grid, custody, seeds | 4.2-4.4 | Carried; pilot 8, main set 150, two-arm rotation, endpoint tables added |
| 3.5 t-based sizing, n cap 60 | 4.5, 6.5 | Replaced: cost-only n, 60-150, paired-binary precision |
| 3.6 budget split | 4.6 | Replaced: 40/300/60 |
| 3.7 stopping rules | 4.7 | Carried, edited |
| 4.2 primary Y | 5.2, 5.5 | Replaced; Y kept as mechanism measure |
| 4.3 S2 | 5.2 | Replaced by Q1-Q10 |
| 4.4 descriptive | 5.5 | Carried |
| 4.5 guards | none | Removed from the endpoint |
| 5.1-5.5 analysis and categories | 6.1-6.5 | Replaced (method 10 text and goldens reused) |
| 5.6-5.7 exclusions, provider-side | 6.6-6.7 | Carried |
| 5.8 listening | 6.8 | Pointer to part 5-7-8-9-11 §7 |
| 6.1 pre-pilot | 7.1 | Carried, edited |
| 6.2 pilot and caps | 7.2, 3.4 | Replaced |
| 6.3 T1''-T5'' | 7.3 | Replaced: cost-only go/no-go |
| 7-9 outcome-blind, deviations, song keeping | 8-10 | Carried |
| 10.1-10.2 readiness, lessons | 11 | Carried, edited; confirms list consolidated |
| 11 ledger | not repeated | b47 §11 stands (plan id R19-28, ledger form per b42 decision 19) |
| 14 b54 dispositions | 3.2 | B1 re-answered the owner's way; other b54 fixes carried where their sections are carried |

Part 4 §10 amendment contents map to: supersession (0, 14), the owner's question (1.3), arms and matching (2.2-2.4),
route qualification (2.6, 11.1), tool set (2.5), endpoint (5.2-5.3), equal resources (3), briefs (4.2-4.3), pilot
(7.2), funding (4.5-4.6), analysis (6), secondaries (5.4-5.5), provider-side rules (6.7), registration (1.2), keeping
and listening (6.8, 10), scope in the title (1.1). Supersession wording (quoting `study400-funding-triggers.md` and
amendments 001-004 with commit and sha256, withdrawing the 003 and 005 drafts) is for the amendment itself, not this
draft.
