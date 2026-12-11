# B70 part 4: critical verdict on the 400 USD study design

Date: 2026-12-10 (EST). Doc-only research agent for the research lead. Nothing was built, run, sent, sealed, committed or
spent. No existing file was edited. No RC1 outcome, adherence value or study output was read or is stated here. Every
number below is a planning value, a code constant, a published golden row or a simulation on assumed parameters.

Inputs read as they stand: `b19-study400-design-v2.md`, `b15-redteam-study400-design.md`, `b47-study400-prereg-draft.md`
**revision 2** (eb3e521dd, answers all 25 b54 findings), `b54-prereg-redteam.md`, `b42-owner-decision-packet.md`
decision 1 (and 6, 7, 9, 11 where they bear on it), `b29-13r3-research-response.md`, `study400-exploratory-design.md`
and `study400-funding-triggers.md` (read-only, headings and money sections). The owner's question and the 40/300/60
split are from steer.md 13.R3 sections 3B and 4 at `origin/round8/integ`. Code is cited at `3190b5597` (the
2026-12-09 freeze-candidate merge) as `path:line`; `rv:` = `tests/tools/real_validation.cpp`, `fsw:` =
`src/orchestration/full_song_workflow.cpp`.

Short form of the verdict: b47 rev 2 is a careful, internally consistent protocol for a **different question** than
the owner's. It measures in-attempt window validity inside a reference-edit route. The owner asked about the
probability of delivering complete, independently qualified songs under equal maximum resources. Where the two
differ, the owner's question should govern, and several b47 sections must be replaced, not patched (section 11 lists
them). One code fact also breaks b19/b47 as written: with `--rich-tools no`, arm T does not get the six tools they name
(section 6.3).

Relation to b75 (revision b84, 12-10): `b75-study400-design-v3.md` (9af7b329b) is the detailed design draft that follows
this part (its section 11 list of replaced and carried b47 sections). This part states research's position; v3 is its
working protocol text and is corrected to this part where they differ, unless the lead rules otherwise after the b82
red team of v3, which is pending. Neither this part nor v3 has yet had an independent red team that has been
dispositioned (L8). The planned v4 is `b87-study400-design-v4.md`.

---

## 1. (a) The owner's question versus b19's window-acceptance share

Owner (13.R3 3B, quoted there): "On fresh original full-song briefs, does access to a fixed set of typed musical tools
increase the probability of delivering independently qualified MIDI under equal maximum resources versus the same
plan-only workflow?"

b19/b47 primary: Y = A1 / R, the share of reached eight-bar windows accepted on their first attempt, T vs P+, paired t.

| Criterion | Owner's question (binary qualified complete song) | b19/b47 Y (first-attempt window share) |
|---|---|---|
| Decision relevance | Direct: what a user gets at the end, at a stated ceiling. | Indirect: a process rate inside one attempt. A song can score Y = 0.5 and still be fully qualified after repairs, or Y = 0.9 and fail on one empty track. |
| Construct independence | Strong if the qualifier is an independent oracle on the exported MIDI (section 5). | Weak. "Accepted" is the product's own `ingestRoleResultJson` (fsw:412), the same function T's `window_check_draft` calls (rv:1859) and P+ receives as feedback. Y largely measures how well a model uses the grader's own messages. b19 handled F1 by making P+ share the grader, which removes the bias in T vs P+ but leaves Y a grader-compliance rate. |
| Resources | "Equal maximum resources" is part of the estimand: cap stops count as failures and are the honest cost of tools. | b47 rev 2 now sets **per-arm caps C_a** (6.2), which is the opposite of "equal maximum". b54 B1 was right that one cap set from T's pilot maximum is arm-differential; the owner's framing answers it differently: set one ceiling for all arms, high enough to be realistic, and score a stop as a failure. |
| Statistical power | Lower per song (binary). Needs larger n (section 9). | Higher per song (a share out of 16). That is its real advantage. |
| Floor and ceiling risk | Real (b15 F3), but far smaller at F16 (16 windows, repairs 2) than at 140 windows; testable on the pilot's pooled pass share without sign. | Lower, but first-attempt acceptance can sit at a ceiling for P+ and T too. |
| Interpretability of a null | "No detectable change in deliverable rate at this n" is a usable answer. | "No detectable change in first-attempt grader compliance" says little about songs. |

Verdict on (a): the owner's question is the **stronger** question for validity and decision value, and **weaker** only
in statistical efficiency. Efficiency is bought with n and a simpler design (two arms), not by changing the question.

Alternatives, in order of preference:
1. **Primary: binary independently qualified complete song** (section 5), paired by brief, Newcombe method 10.
2. **Key secondary: qualified songs per booked USD** per arm (yield at the equal ceiling); descriptive interval or
   none, as the label allows.
3. **Mechanism secondary (descriptive): b47's Y and A1/16**, kept because they explain a primary difference, never
   cited as the answer.
4. Ordinal "number of failed qualification components" per song (0..k), paired, as a sensitivity that recovers some
   power without a weighted quality score.
5. Rejected as primary: a weighted metric composite, an LLM judge, owner listening (no-participant rule; O4-style
   appendix only).

## 2. (b) A strong plan-only baseline: every resource to match

13.R3 asks for "no crippled baseline". Each row below must be equal across arms, stated in the command list and
hash-checked, or its inequality must be the named treatment.

| # | Resource | Rule for P (strong baseline) and T |
|---|---|---|
| 1 | Model, provider, exact model id, effort, sampling (provider default temperature), thinking budget | identical |
| 2 | System text and brief facts (key, tempo, meter, form, sections, roles, MGL/result schema, rules) | byte-identical apart from the tool list and one quoted tool sentence (b47 2.3 matched-request rule) |
| 3 | Base song facts | P gets the facts T could read at window start, inlined as text (the `score_summary` content at least). b42 decision 7 option A (`--context none`) leaves P blind to the song T can read; that is a crippled baseline under 13.R3. Recommend `chords` or a summary inline for all arms. |
| 4 | Initial state | identical empty song (section 3); no reference notes |
| 5 | Validator diagnostics | identical messages between attempts in both arms (full issue text, not codes for one arm and text for the other) |
| 6 | Revision opportunities inside an attempt | P may revise across the same request ceiling N as T (b47's P+ shape), with no forced wasted calls |
| 7 | Repairs after a failed attempt | identical count (2, the b47 F16 value; 13.R3 says at most one and the product limit is one repair turn, part 3 T05; open, part 11 D10) |
| 8 | Max output tokens per request | identical (3000) |
| 9 | Cumulative generated-token ceiling per song | identical |
| 10 | Cumulative input-token ceiling per song (tool definitions and tool results count) | identical |
| 11 | Provider request ceiling per window and per song (tool turns and the MG-1101 final turn count) | identical |
| 12 | Wall-clock ceiling per song | identical |
| 13 | USD ceiling per song (booked, uncached-equivalent) | one value for all arms |
| 14 | Critique rounds | identical (0; `--critique 0` set explicitly, the default is 1, rv:2031) |
| 15 | Native fill | none in either arm |
| 16 | Final pipeline: compile, ingest, merge, export, oracle | identical code path and commit |
| 17 | Provider-side rerun rule, key switching, no resend of uncertain requests | identical |
| 18 | Order and cache exposure | balanced rotation; cost reported with and without cache credit |
| 19 | Workers and concurrency | identical (1) |

Under these rules b47's P+ is close to the strong baseline already; plain P (one call, codes only) is the weak
baseline and is not needed for the owner's question.

## 3. (c) Complete new songs only

- The route as shipped composes the MG-060 reference with a hard-coded system text (b9 R-facts; b29 C4), and its tools
  call the reference "the song you are writing against" (rv:2022-2024). Every window is written into a base snapshot
  (fsw:381-412). That is window editing of a song frame, not a fresh song.
- Requirements for the study route (MG-1133 brief input plus a new acceptance item): start from an empty song built
  only from the brief's structured fields; every note in the exported MIDI must come from an accepted model answer in
  this run (provenance check against the wire log); no reference notes in any snapshot (a planted test with the MG-060
  reference loaded must fail); no native fill; one complete export per song.
- "Complete" means all required parts in all sections of the declared form (section 5, Q5-Q7), not "every window task
  accepted". Window acceptance is a process event; completeness is a property of the MIDI file.
- Plainly: where the owner's question governs, b47's window design is replaced, not extended. Window tasks remain the
  route's internal mechanics, and Y stays only as a mechanism secondary.

## 4. (d) MCP terminology

Three different things that the design documents and steer text sometimes call "MCP":

1. **In-process registry and harness client tools.** The fullsong T arm offers client tools through the provider's tool
   loop (`ai::runToolLoop`, fsw:401). They are `evaluate_metrics`, `evaluate_diagnose` and `evaluate_compare`
   (`src/orchestration/durable_critique.cpp:428, 450, 484`, offered at fsw:396), plus, only with `--rich-tools yes`,
   harness readers `score_*`, `window_check_draft` and `metrics_catalog` (rv:1694-1850). The code says the registry's
   `score.*`/`evaluate.*` tools "cannot read a workflow draft branch, so the score readers below are harness tools with
   the same meaning" (rv:1663-1668). Only `metrics_catalog` calls `mcp::ToolRegistry` in process (rv:1834-1842, via
   `mcp::inAppRegistry()`, rv:2028). Nothing crosses an MCP transport.
2. **The stdio MCP server.** The `midigenesis` server exposes registry tools over JSON-RPC stdio, addressed by opaque
   workspace session and project ids. Different binding (workspace), different handler entry, different limits.
3. **Claude Code over MCP.** An external agent client with its own loop, context management, retries and budget
   accounting, calling the stdio server. This is a different system under test, not a transport detail.

Rule for the study: name the arm "typed musical tool access" (or "read-only song tools" if the set stays harness-only).
No sentence may say MCP tools, MCP transport or "over MCP" unless **MG-1135** (proposed, not allocated; steer 13.R4 H2:
"in-app adapter vs stdio MCP parity, pinned allowlist/schema/handler digests, transport label") is recorded pass on the
study build. Even then parity licenses only "the same handlers and schemas as the stdio MCP server"; it does not
license any claim about Claude Code over MCP. The agreed-direction line in steer 13.R4 item 3 ("do the MCP tools improve
full MIDI songs?") must be reworded in the amendment.

## 5. (e) The binary qualification endpoint

A song is **qualified** (1) only if every component holds; otherwise 0. Definitive technical failure, refusal in
content, invalid export or a ceiling stop is 0. Unstarted administrative rows are missing, not 0 (13.R3 section 4).
All components are computed by an oracle that is not the product's validator, from the exported `.mid` and the wire
log, at a commit pinned before the pilot.

| Id | Component | How it is checked independently |
|---|---|---|
| Q1 | Run completed: normal end record, no unresolved `uncertain` request, no ceiling stop | Oracle reads the wire log and end record; frozen provider-side/model-side classifier (b47 5.7) tested on planted logs |
| Q2 | One export exists and matches its recorded sha256 | Oracle recomputes sha256 from the kept file; index cross-check |
| Q3 | Independent SMF parse | Parsed by the MG-1037/1038 SMF oracle (not the product reader); format, track count, PPQ, end-of-track, no malformed events; planted corrupt files must fail |
| Q4 | Tempo and meter map | One tempo event equal to the brief tempo (to the microsecond-per-quarter rounding); time signature 4/4 at tick 0 and no other |
| Q5 | Length | Exactly the form's bars: last note-off at or before the end of bar 32, at least one onset in the last section; nothing after the end |
| Q6 | Required parts present | Each of the brief's 4 roles is a non-empty track; drums on the percussion channel |
| Q7 | Section coverage | Every required role has at least one onset in every section the form marks it required in (rule table fixed before the pilot) |
| Q8 | Declared hard ranges | Pitches inside the role's declared range table, velocity 1-127, duration > 0, no same-pitch overlap on a track (stuck notes) |
| Q9 | No reference or protected material | Exact note-sequence and pitch-interval n-gram overlap with the MG-060 reference and dev fixtures below a fixed threshold; planted copied tracks must fail |
| Q10 | Provenance | Every exported note traceable to an accepted model answer in this run's wire log; no native-filled note; no offline fallback part (MG-1141 flag, rulings 70 item 4) |

Kept out of the primary on purpose: in-key share, density, harmony, novelty and every metric guard (13.R3: no soft score
as quality). They stay descriptive. Checks for the endpoint as a whole: positive and negative planted fixtures per
component; a second implementation or hand-computed goldens for Q4-Q8; agreement with the product validator reported
as a table (disagreements listed, never resolved by the product); thresholds frozen by someone who has not seen the
tool list. Circularity is weaker here than in b19's Y because the strong baseline gets the same validator feedback,
and the endpoint is a file property, not the grader's verdict.

## 6. (f) The 23-tool subset, the real registry and the caps

### 6.1 The 23 names are all registered (in-app registry at 3190b5597)

| Tool | Registration | In any role set (`src/orchestration/role_tools.cpp:31-94`)? |
|---|---|---|
| mgl.validate | `src/mcp/mgl_tools.cpp:320` | yes (lead_composer, form_specialist) |
| score.summary / sections / notes / harmony / motifs | `src/mcp/inspection_tools.cpp:475, 492, 501, 514, 527` | **no** (roles use core `song.*` readers instead) |
| engines.search | `src/mcp/inspection_tools.cpp:539` | yes (genre_specialist) |
| generator.describe | `src/mcp/generator_tools.cpp:278` | yes (genre_specialist) |
| generator.run | `src/mcp/generator_tools.cpp:288` | **no** |
| harmony.progression / cadence / voicing | `src/mcp/harmony_tools.cpp:360, 372, 428` | yes |
| melody.motif / phrase / constrained | `src/mcp/melody_tools.cpp:361, 370, 379` | yes (melody_specialist) |
| rhythm.drums / groove / accent | `src/mcp/rhythm_tools.cpp:511, 519, 528` | yes |
| arrangement.templates / sections | `src/mcp/arrangement_tools.cpp:445, 453` | yes |
| arrangement.density | `src/mcp/arrangement_tools.cpp:423` | **no** |
| evaluate.gate / diagnose | `src/mcp/evaluation_tools.cpp:634, 707` | **no** |

The interop catalog fixture lists 80 registry tools (`tests/fixtures/mcp/interop/tools.catalog.txt`).

### 6.2 Caps

- Per role: at most **16** tools (`include/midigenesis/orchestration/role_tools.h:26`, `kMaxRoleTools`; enforced at
  `src/orchestration/role_tools.cpp:199`).
- Per request: at most **20** strict tools (`include/midigenesis/ai/toolloop.h:20`, `kMaxStrictTools`; refused at
  `src/ai/toolloop.cpp:58`), at most 24 optional parameters and 16 union-typed parameters across strict schemas
  (`include/midigenesis/ai/structured.h:42-43`; `src/ai/toolloop.cpp:59-60`).
- Default tool loop: 8 provider calls (`toolloop.h:52`), results clipped at 16000 characters (`toolloop.h:55`).

So the 23-tool candidate breaks both caps: it cannot be one role's set (16) and cannot be offered in one request (20).
Nine of the 23 are in no role set, and the five registry `score.*` readers need an opened workspace session and cannot
read a draft branch (rv:1664-1666). It also changes the treatment from "reading and checking" to "generation
assistance" (generator, melody, rhythm and harmony generators), which is a legitimate owner choice but a different arm.

### 6.3 A factual break in b19/b47

b19 2.2/2.7 and b47 2.3/2.4 freeze `--rich-tools no` and say arm T gets the six read-only tools. At 3190b5597 (and on
`origin/chore/reserve-share-midi-quality` @ 3df1337d6, the branch head at writing, line 2088 onwards) the harness readers and `window_check_draft` are added
**only** when `--rich-tools yes` (rv:2029, 2041-2044). With `--rich-tools no`, T gets only the three `evaluate_*`
critique tools (fsw:396), which return metric values of any family (`durable_critique.cpp:428-447`) and so reopen the
guard-overlap problem (b15 F1(a)). Either MG-1133 (FS-B: fixed tool subset, turn bound, brief inputs) plus the unallocated FS-D
strict removal of `metrics_catalog` and `evaluate_*` builds a new fixed-subset flag, or the protocol must say
`--rich-tools yes` and then also remove `metrics_catalog` and the `evaluate_*` tools by a strict flag. b47's
"[engineering confirms]" list must add this.

### 6.4 What the lead must provide before the tool set is frozen

1. The role binding: which role profile(s) each window and stage runs as, and whether the binding is session,
   workspace or harness.
2. The exact per-role, per-stage tool list (intersection of the role set and the study subset), at most 16 per role and
   20 strict per request, with the optional- and union-parameter counts.
3. For each tool: source (registry, core song tool, harness), handler entry, input/output schema sha256, handler
   digest, side-effect class, and the snapshot it reads (draft branch or base).
4. The loop settings: `--tool-turns`, maxIterations, the MG-1101 final turn flag, parallel tool calls on or off,
   result clipping, tool-definition token cost per request.
5. MG-1135 status and the transport label the paper may use.
6. A census on a 0 USD mock run printing the tool list actually offered per request in each arm (hash-matched to the
   protocol).

## 7. (g) Budget counting

Every item below counts toward the song's equal ceiling and toward study spend, in booked uncached-equivalent USD,
with billed USD reported beside it:

- every provider request: first drafts, tool-use turns, the **MG-1101 final no-tool turn** (inside the request ceiling,
  not on top of it), repairs and critique;
- tool-definition tokens and tool-result tokens as input on every request that carries them;
- thinking/effort tokens as output;
- **failed attempts**: invalid answers, loop-limit stops, refusals in content, a window that exhausts its repairs, and a
  final turn that is invalid; they are the cost of trying, not waste to drop;
- provider-side failures: tokens booked for any request that reached the model; an `uncertain` request booked at its
  reservation until reconciled; zero-token spend refusals booked at 0 but counted operationally;
- reruns: attempt-1 spend counts in study spend; the equal ceiling applies per attempt; the outcome is the last attempt
  that reached the model (b47 5.7);
- wall time includes tool execution.

Cost planning must use the **all-attempt** cost distribution, including failed, capped and halted songs. The
s2-midi-lane facts quoted in 13.R3 show why: the mean charge among committed songs (0.696 USD) is about 1/67 of the
worst-case estimate (46.70 USD); a commit-only mean understates the cost of an attempted song.

## 8. (h) Funding: 40/300/60 versus b19 and b47

| | 13.R3 | b19 | b47 rev 2 |
|---|---|---|---|
| Pilot | 40 (16 attempts, 8 briefs x 2 arms) | cap 50 (24 songs) | cap 55 (24 songs) |
| Evaluation | 300 | about 310-337 incl. 10% reruns | 305-336 incl. 10% reruns |
| Contingency / reserve | 60, protected | 40 | 40 |
| n | multiples of 10, min 60, max 150, from all-attempt pilot charges | max 60, from pilot SD | max 60, from pilot SD with 80% upper limit |
| Arms | 2 | 3 | 3 (fallback 2) |

Critique:
- b19/b47 spend 12-14% of the money on a 24-song pilot whose outcomes never enter the analysis, then cap n at 60. For
  the owner's binary endpoint n = 60 is underpowered for any plausible effect (section 9).
- The three-arm design costs 3 songs per brief for a mechanism split (P vs P+) that the owner did not ask for. Under
  the owner's question the right comparison is T against the strong baseline only. The P-vs-P+ split can be a 0 USD
  local Qwen side table.
- 13.R3's split is the better frame: 40 pilot / 300 evaluation / 60 contingency, with the contingency holding ceiling
  overruns, reruns and `uncertain` reservations, and unused money unused. Two arms at b47's mid price (P+ 1.325, T
  2.466; pair 3.79 USD per brief, no rerun share) give about 300 / 3.79 = 79 pairs, rounded down to 70; at the low
  price (0.6 x) about 131 -> 130; at the high price (2 x) about 39 -> no-go under the 60 floor. Engineering's T2
  aisong figure (0.6-1.0 USD per tools-on song, steer 13.R4 Q4) is a different route and a hint only.
- b47 prices are from the reference-edit window route. The new route (empty start, base facts inline, Q10 provenance,
  one ceiling) is unpriced until the 0 USD mock census and the pilot.
- n is set from the all-attempt cost of the pilot (conservative per-arm allowance, for example the 80% upper limit of
  the mean, or 13.R3's 1.5 x largest eligible charge as a check), never from pilot outcome differences. Discordance
  from 8 pilot pairs is too noisy to size n (a 95% interval on a share from 8 pairs spans roughly 0.05-0.65).

## 9. (i) n, power and precision for the paired binary endpoint

Simulation with `python -I` (standard library only), 10,000 replicates per cell, seed 20261210. The script was not
committed with this part (no path, commit or sha256), so the table is **unverified until lane L4 (b88) recomputes it**
with an independent script whose path, commit and sha256 are stated. b74 spot-checked the normal-approximation n
values below (233, 102 and 56 pairs at D = 0.30). Model: per pair,
T-only success b = (D + diff)/2, P-only c = (D - diff)/2, both-success = both-fail = (1 - D)/2. "Power m10" = share of
replicates whose Newcombe method 10 95% lower limit is above 0. "Power McN" = exact conditional McNemar two-sided at
0.05 with b > c. "Half-width" = median of (U - L)/2 of the method 10 interval. The implementation reproduces the
published golden row (20, 12, 2, 16): method 10 0.056156 to 0.329207; method 8 0.061805 to 0.324162.

Cells are "power m10 / power McN / half-width".

| Discordance D | Difference | n = 60 | n = 90 | n = 120 | n = 150 |
|---|---|---|---|---|---|
| 0.10 | 0.05 | 0.17 / 0.10 / 0.082 | 0.29 / 0.20 / 0.067 | 0.40 / 0.30 / 0.057 | 0.49 / 0.41 / 0.051 |
| 0.10 | 0.10 | 0.73 / 0.57 / 0.080 | 0.96 / 0.90 / 0.064 | 0.99 / 0.98 / 0.055 | 1.00 / 1.00 / 0.049 |
| 0.20 | 0.05 | 0.12 / 0.08 / 0.113 | 0.18 / 0.13 / 0.092 | 0.21 / 0.16 / 0.080 | 0.27 / 0.21 / 0.071 |
| 0.20 | 0.10 | 0.39 / 0.31 / 0.110 | 0.59 / 0.50 / 0.090 | 0.70 / 0.63 / 0.078 | 0.80 / 0.74 / 0.070 |
| 0.20 | 0.15 | 0.79 / 0.71 / 0.107 | 0.93 / 0.90 / 0.088 | 0.98 / 0.97 / 0.076 | 0.99 / 0.99 / 0.067 |
| 0.20 | 0.20 | 1.00 / 0.99 / 0.103 | 1.00 / 1.00 / 0.084 | 1.00 / 1.00 / 0.072 | 1.00 / 1.00 / 0.065 |
| 0.30 | 0.05 | 0.11 / 0.07 / 0.137 | 0.14 / 0.10 / 0.112 | 0.16 / 0.13 / 0.097 | 0.20 / 0.16 / 0.087 |
| 0.30 | 0.10 | 0.30 / 0.22 / 0.134 | 0.42 / 0.33 / 0.111 | 0.52 / 0.46 / 0.096 | 0.63 / 0.57 / 0.086 |
| 0.30 | 0.15 | 0.59 / 0.49 / 0.132 | 0.78 / 0.70 / 0.108 | 0.88 / 0.84 / 0.094 | 0.93 / 0.92 / 0.084 |
| 0.30 | 0.20 | 0.86 / 0.80 / 0.128 | 0.96 / 0.94 / 0.105 | 0.99 / 0.98 / 0.091 | 1.00 / 1.00 / 0.081 |
| 0.40 | 0.05 | 0.09 / 0.06 / 0.157 | 0.11 / 0.08 / 0.129 | 0.14 / 0.11 / 0.111 | 0.16 / 0.13 / 0.100 |
| 0.40 | 0.10 | 0.23 / 0.17 / 0.155 | 0.33 / 0.27 / 0.128 | 0.41 / 0.36 / 0.111 | 0.50 / 0.45 / 0.099 |
| 0.40 | 0.15 | 0.47 / 0.37 / 0.153 | 0.63 / 0.56 / 0.126 | 0.76 / 0.71 / 0.109 | 0.85 / 0.82 / 0.098 |
| 0.40 | 0.20 | 0.72 / 0.63 / 0.150 | 0.88 / 0.84 / 0.122 | 0.95 / 0.93 / 0.106 | 0.98 / 0.98 / 0.095 |

(D = 0.10 with difference 0.10 means every discordant pair favours T; it is a bound, not a plausible case.) The normal
approximation for 80% power, n = ((1.96 sqrt(D) + 0.8416 sqrt(D - diff^2)) / diff)^2, gives for D = 0.30: 233 pairs at
0.10, 102 at 0.15, 56 at 0.20, in line with 13.R3's figures (236, 105, 59).

Reading:
- At 60-150 pairs only large effects are reliably detected: a difference of 0.15 needs D near 0.20 or lower at n 90+;
  a difference of 0.10 needs D near 0.10, or n well above 150 at D 0.30.
- Half-widths are 0.05-0.16. At a plausible D of 0.2-0.3 and n 70-130, expect 0.08-0.13. So the study is a precision
  estimate, not a test. That suits the exploratory label; it must be stated in advance with this table recomputed at
  the funded n, as b47 3.5 does for its own design.
- n comes from cost (section 8), and this table is quoted, not used to pick n after seeing pilot discordance.
- Independent oracle: the primary interval is computed by the analysis oracle at a pinned commit, with method 10 per
  rulings 36 (numerator max(eh - fg - n/2, 0) when eh > fg), the published golden rows of b47 5.3 passing first. The
  repo function labelled method 10 computes method 8 and must not be used until MG-1129 lands. A standard-library
  cross-check like the one above is a parity check, not the oracle of record. Missingness: worst and best bounds over
  the intended panel beside the primary (13.R3 section 4); all four paired counts reported.

## 10. (j) Contents of the prospective amendment

The amendment supersedes nothing silently: it quotes and leaves intact every sealed file it replaces.

1. Supersession: `study400-funding-triggers.md` and amendments 001-004 quoted with commit and sha256 and kept unedited
   as the documented alternative; the 003 draft and the unsealed 005 draft named and withdrawn; b19/b47 named as
   superseded design drafts.
2. The owner's question verbatim, with the owner's words and EST time of approval; the estimand (assigned access, not
   per-call value, not transport, not beauty).
3. Arms: strong plan-only baseline and T; the resource-matching table of section 2; the shared and T-only strings.
4. Route qualification: fresh complete song from an empty state (section 3); MG-1101, MG-1127, MG-1128, MG-1133,
   MG-1134 recorded pass on the named study build; MG-1129 before analysis; the `--rich-tools` correction (6.3).
5. Tool set: exact list, sources, schema and handler digests, role bindings, the 16/20/24/16 cap checks, the offered-
   tool census; MG-1135 status and the permitted wording.
6. Endpoint: components Q1-Q10, tolerances, edge cases, oracle commit, planted fixtures, validator agreement table.
7. Equal maximum resources: every ceiling (USD, input and output tokens, requests, tool rounds, wall time) and the
   counting rules of section 7.
8. Briefs: generated grid, custody, salt, seal, overlap audits finished before the evaluation set opens; separate pilot
   stream; strata.
9. Pilot: size, 40 USD cap, all-attempt cost is its only use, outcome-blind outputs.
10. Funding: 40/300/60, the per-arm allowance rule, n rule (multiples of 10, min 60, max 150), no-go rule, the dated cap
    and new keys.
11. Analysis: Newcombe method 10 at 95% with goldens, method 8 beside it, four counts, missingness bounds,
    sensitivities (attempt-1 ITT, pairs without ceiling stops), precision table at the funded n, exploratory wording
    with no verdict words in the abstract.
12. Secondaries: qualified songs per USD; mechanism measures (Y, A1/16, tool calls by tool, checks used) descriptive.
13. Provider-side rules: classifier, rerun once as the same cell, key switching, no resend of `uncertain` requests.
14. Registration: public hash of the frozen protocol before the first paid send; an independent methods reviewer named
    and reading before freeze.
15. Deviations, song keeping (`.mid` with sha256 index), operator fields, and the optional owner listening appendix as
    a separate descriptive table.
16. Scope in the title: one model, one route, one template, one effort, one tool set.

## 11. b47 rev 2 sections the owner's question replaces

1.1 title and 1.3 question (window validity -> complete qualified songs); 1.4 E1-E3 and delta = 1/16 (S2 becomes the
primary, Y a mechanism secondary); 2.2 three arms (two arms; P+ is the strong baseline); 2.3 per-arm caps C_a (one
equal ceiling); 2.3 `--context none` (base facts for all arms) and `--rich-tools no` (see 6.3); 3.5 t-based sizing and
the n cap of 60 (paired-binary precision, n 60-150); 3.6 budget split (40/300/60, two arms); 4.2 primary definition;
4.3 S2 conditions (replaced by Q1-Q10; guards leave the endpoint); 5.1-5.5 analysis and result categories; 6.2 pilot
size and cap; 6.3 T3''/T4'' noise triggers (cost-only funding). Sections that carry over almost unchanged: 2.7
blinding and operator fields, 3.2-3.4 grid, custody and seeds, 5.6-5.7 exclusions and provider-side rules, 7-9
outcome-blind rules, deviations and song keeping.

## 12. Verdict

b47 revision 2 is a well-built answer to the b15 and b54 red teams, but it answers a narrower question than the owner
asked: first-attempt grader compliance on window tasks inside a route that still edits a reference frame, compared
across three arms with arm-specific caps. The owner's question (the probability of delivering complete, independently
qualified MIDI songs under equal maximum resources against a strong plan-only workflow) is the better scientific and
practical target, and the design should be rebuilt around it: two arms, the strong baseline matched on the nineteen
resources of section 2, one equal ceiling with stops scored as failures, a ten-component binary endpoint computed by
an oracle independent of the product validator, budget counted over every attempt and every turn, and 40/300/60
funding with n of 60-150 set from all-attempt cost. The price is precision: at realistic discordance (0.2-0.3) and the
n the money buys (about 70-130 pairs at mid to low prices), only differences near 0.15-0.20 are likely to be resolved,
and half-widths near 0.08-0.13 must be stated in advance as the expected result, not discovered afterwards. Two
blocking facts come before any of this: the tool set as frozen in b19/b47 does not exist under `--rich-tools no`
(rv:2029, 2041-2044; fsw:396), and the 23-tool candidate breaks the 16-per-role and 20-per-request caps. No sentence
may say "MCP" until MG-1135 is recorded pass, and even then not "Claude Code over MCP". Nothing here is a reason to
start spending; the prospective amendment of section 10, with the owner's own words, comes first.
