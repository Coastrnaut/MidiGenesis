# B76 / R19-28: preregistration coverage check for the 400 USD study (design v4)

**Refresh 2026-12-10 against b87 v4.** This note was first written against v3 (`b75-study400-design-v3.md`,
`9af7b329b`; first version in `bfca31c9d`). It is now re-traced against v4 (`b87-study400-design-v4.md`, `96bdb808e`)
and the research lead's 13.R6 positions (`b85-r6-research-input.md`, `a86fccf20`; parts 5-6-9 at b85:574-929 and 7-8 at
b85:932-1240). Every status below is the v4 status. A new column says where R6 already holds text that v4 lacks, or
where R6 disagrees. A new table 3.5 dispositions b82's 23 findings against v4 §15 and R6. Status changes since the v3
version:

- 13.R3 items: T-12 and T-25 partial -> met in draft; T-33 met in draft -> partial (v4 drops 13.R3's 1.5 x maximum
  check and the multiple-of-10 rule on purpose, b82 M6 and m2). Counts move from 33 met / 4 pending owner /
  2 [engineering confirms] / 11 partial / 4 gap to **34 / 4 / 2 / 10 / 4** (54 items).
- 13.R5 items: R5-04 and R5-07 gap -> partial; R5-13 gap -> met in draft; R5-26 gap -> partial; R5-21 gap -> countered
  (research's R6 position sides with v4 against 13.R5). Counts move from 10 met / 1 pending / 7 partial / 10 gap to
  **11 met / 1 pending / 10 partial / 5 gap / 1 countered** (28 items).
- b54: M5 open -> answered in text with an engineering dependency (v4 equal check budget, E20). Counts **13 answered,
  5 answered with a dependency, 2 partial or open, 5 moot** (25).
- b82 (new table 3.5): **18 answered in v4, 4 answered but contested by R6 or 13.R5, 1 partial** (23).

The remaining v4-vs-R5/R6 conflicts, with proposed v5 text, are in `agents-1210b/b89-v4-vs-r5-conflicts.md`.

Date: 2026-12-10 (EST). Doc-only research agent. This is a coverage and crosswalk note. It writes no new protocol. It
freezes, seals, registers, draws and spends nothing. Nothing was built or run. Only this file was edited in the refresh.
No RC1 outcome, result field, cells status, RC1 result file or rulings §55 was read, and none is stated here.

Status words used below:

- **met in draft**: v4 states a rule that meets the requirement. It is still a draft, so nothing is frozen.
- **pending owner N**: v4 waits on an owner choice. N is the b42 number or a `V3-k` / `V4-k` marker of v4 §13.
- **[engineering confirms]**: v4 needs a route or tool behaviour that engineering has not yet confirmed in writing
  (v4 §11.2, E1-E24).
- **gap**: v4 is silent, or v4 contradicts the newer 13.R5 text.
- **partial**: part met, part gap. The gap part is named.
- **countered** (new): v4 departs from 13.R5, and research's R6 position agrees with v4; needs a ruling in R7.

R6 column: **v5 text in R6 x** = b85 already holds research text that v4 does not carry; **R6 agrees** = R6 confirms
the v4 rule; **R6 differs** = R6 proposes a different rule (see b89); **-** = R6 says nothing new.

---

## 1. Item text

R19-28, from steer.md 13.R3 §5 (steer.md:830, copy of origin/round8/integ at `6fad041ef`):

- Title: "New preregistration draft: one primary and protocol."
- Acceptance: "All §4 requirements, exact arms, endpoints, coding, missingness, costs and blockers; not sealed or
  activated."
- Dependencies: R19-15, 16, 19-21; engineering handoffs H1-H5 (steer.md:861-865); owner.

Research disposition: "extend RP (RP-190, audit-proposed)". RP-190's acceptance ("protocol frozen in its own file, every
red-team finding dispositioned") moves to the part 4 design (two arms, Q1-Q10, now Q1-Q11), drafted in b75 v3 and now
b87 v4 (b70/part-5-7-8-9-11.md:76, `631eb6157`). Research decided no `r19-work/` folder; the output sits here
(steer.md:2076, 13.R5 X5).

## 2. What was done

1. Read 13.R3 §4 (steer.md:769-793) and split it into single requirements, including every "Before spend" item
   (steer.md:793).
2. Read 13.R5 §4-§6 and §9 (steer.md:1998-2042, 2068-2090; same text in `MidiGenesis-tmp/r6/r5.md` §4-§6, §9).
3. Traced each requirement to the section of v4 (`96bdb808e`) that meets it, and gave a status. Line numbers below are
   v4 lines unless marked.
4. Read the R6 research positions (b85 parts 5-6-9 and 7-8) and marked, per row, whether R6 holds text v4 lacks or
   differs from v4.
5. Re-checked the 25 b54 findings against v4, and dispositioned b82's 23 findings against v4 §15 (v4:1040-1078) and R6.
6. Checked the R19-28 acceptance words one by one.

v4 says on lines 3-4 that it "freezes, registers, seals, draws and spends nothing". This note does not change that.

---

## 3. Findings tables

### 3.1 Trace of 13.R3 §4 requirements to v4

Ids are local to this note (T-nn). "13.R3" lines are steer.md lines.

| Id | Requirement (13.R3 §4, steer.md line) | v4 section (line) | Status | R6 |
|---|---|---|---|---|
| T-01 | Two arms: P plan-only, T same brief-to-song route with fixed tools (771) | 2.1-2.2 (144-179): T vs strong comparator P+ | met in draft; pending owner 1 | - |
| T-02 | One exact model, version, provider, effort; prefer official Claude API (771) | 1.1 (66-69), 2.3 row 1 (185) | pending owner 6 | - |
| T-03 | Same MGL/schema, compiler, validator, initial state, roles, prompt information, revision opportunities, resource ceilings (771) | 2.3 rows 2-19 (185-203), 2.4 (209-243), 2.6 (273-291) | met in draft; [engineering confirms] E5, E9, E12-E15 | R6 differs on state-dependent byte equality (b89 C-12) |
| T-04 | P has no tool schemas, dispatch or results; may revise plans (771) | 2.2 (153) | met in draft | - |
| T-05 | T with zero calls stays T (771) | 1.4 (117) "assigned access"; 5.5 (614) "T songs with no tool call" | met in draft (implied by the estimand; no explicit sentence) | - |
| T-06 | Identical validator diagnostics; at most one repair (771) | 2.2 (170): repairs 2 in both, same full issue text; E12 | met in draft as amended by 13.R5 X3 (steer.md:2009); [engineering confirms] E12 | R6 9.1 fact 6: at `3190b5597` repairs carry issue codes only and a tool-loop failure skips repairs; v5 text in R6 9.3 points 9-10 (b89 C-11) |
| T-07 | Count all tool schemas, results, calls and failures; log tool version, stage, trace or digest, tokens, time, cost, final commit (771) | 3.3 (375-392), 5.5 (605-624), 10 (923-929); E4, E16, E22, E23 | met in draft; [engineering confirms] E4, E16, E22, E23 | R6 5.0 F5: answer bodies are not in the wire log; v5 text in R6 5.2 (raw answer and tool-result logs) |
| T-08 | Local Qwen and Claude Code/MCP are separate routes, never mixed primary arms (771) | 1.5 (130-131) | met in draft | - |
| T-09 | Pinned role/stage intersection, registry/schema/handler digest, snapshot availability, bounded tool results (773) | 2.5 (268-271); E3, E4, E5, E7 | [engineering confirms] E2-E5, E7 | R6 6.3 adds GEN qualification conditions 1-9 |
| T-10 | Read-only suggestions, no project mutation, export, evolve.search or external capabilities (773) | 2.5 option A (249-260) | met in draft for the reader set; the generation set needs E2-E4 | v5 text in R6 6.3 (conditions 2-4 for GEN) |
| T-11 | Typed-registry wording unless real MCP invocation or handler parity is proved (773) | 1.5 (132-138), E8 | met in draft; MG-1135 is proposed, not allocated | R6 agrees (6.4) |
| T-12 | Candidate bounds (12 tool rounds, 24 calls, 32,768 generated, 16,000 plan, 128,000 input, 16 requests, 600 s) qualified by engineering; one policy before pilot (775) | 2.3 (205-207) N = 3; 3.1 (328-335) requests 144 and output 432,000 structural, input and wall clock structural or 3 x pilot maximum; 3.4 (394-406) | met in draft (was partial in v3: the request and output values are now fixed before the pilot); [engineering confirms] E5, E15, E24 | R6 9.1 fact 1: no per-song ceiling layer exists at `3190b5597`; v5 text in R6 9.3 points 1-2 |
| T-13 | Reserve a final no-tool turn (MG-1101) (775) | 2.2 (154), 3.3 (379-380), 11.1 (937) | met in draft; [engineering confirms] E5, E20 | R6 9.1 fact 6: no MG-1101 turn at `3190b5597` |
| T-14 | P gets comparable non-tool reasoning and revisions, no forced wasted requests (775) | 2.2 (156-168), 2.3 row 6 (190) | met in draft | - |
| T-15 | No-go if the route cannot support fair budget, finalisation or full songs; loop-limit failures count as failures (775) | 6.6 (822-824); 7.3 (877-899) | met in draft | - |
| T-16 | One brief = one pair, one attempt per arm; stratify by complexity, genre and form (777) | 4.1-4.2 (412-434) | partial: grid strata are preset, tonic, mode, tempo, section pattern; no complexity stratum | - |
| T-17 | Randomise within-pair order; interleave close in time; reset context and workspace; no cross-arm generated information (777) | 4.4 (453-460), 2.3 row 19 (203), 2.6 (273-291) | partial: order is salted and rotated; "close in time" and "no cross-arm information" are not stated as rules | - |
| T-18 | One seed label per brief, not assumed provider determinism (777) | 4.4 (455, 459-460) | met in draft; [engineering confirms] E17 | - |
| T-19 | Binary primary: committed complete export, independent SMF parse, actual-note hard rubric, no forbidden/protected material (777) | 5.2 Q1-Q11 (526-581) | met in draft; Q9 and Q10 wording contested by 13.R5 (R5-03, R5-04) | R6 differs: v5 text in R6 5.1-5.2 (b89 C-02, C-03) |
| T-20 | Exact tolerances and edge cases fixed before pilot; independent positive and negative fixtures (777) | 5.3 (583-598), 12 item 4 (997-998) | met in draft as a rule; the edge-case table itself is not in v4; NE5'' oracle not built | v5 text in R6 5.3 (Q1-Q8 edge rules) |
| T-21 | No soft density/harmony/novelty score as quality (777) | 5.2 (580-581) | met in draft | - |
| T-22 | Technical failure, refusal, invalid export or cap stop = 0; unstarted administrative rows missing (777) | 5.2 (528-532), 6.3 (672-673) | met in draft | R6 agrees (5.3 "Invalid export") |
| T-23 | Report every intended/attempted row, four paired counts, incomplete reasons (777) | 6.1 (632), 6.3 (674-681) | met in draft | - |
| T-24 | Primary T-P on pairs with both outcomes defined; worst/best bounds; no full-panel generalisation if truncated; no complete-export-only primary (777) | 6.1 (632-633), 6.3 (670-683) | met in draft | - |
| T-25 | Secondary: usage, calls, costs per attempt and per qualified song, time, truncation, guard/finding profiles, owner preference separate (777) | 5.4 (600-603), 5.5 (605-624), 6.8 (845-851) | met in draft (was partial in v3: truncated responses per arm are now listed, 5.5 line 616) | - |
| T-26 | delta = (b-c)/n; report both-success, both-failure, b, c, n (779) | 6.1 (632-633) | met in draft | - |
| T-27 | Newcombe 1998 method 10 as published; verify published examples and level independently (779) | 6.1 (634-656): all goldens with method 10 and method 8 | met in draft; MG-1129 blocks the analysis only | R6 agrees (8.1, same six-decimal values) |
| T-28 | Exploratory interval; no alpha success unless a confirmatory registration is approved (779) | 1.2 (81-82), 6.4 (685-690) | met in draft; pending owner 2 | - |
| T-29 | Edge cases n = 0, zero/all discordance, missingness predeclared (779) | 6.1 goldens (641-650), 6.3 (670-683) | met in draft | - |
| T-30 | Coded arms until scores and analysis are locked (779) | 2.9 (306-318), 8 (903-913) | partial: analyst is blinded to per-arm values; "coded arm labels" are not stated | - |
| T-31 | Planning power grid; modest effects may stay inconclusive (779) | 6.5 (692-817): 4 x 3 x 4 grid plus floor rows | met in draft | R6 agrees (8.2; same reading) |
| T-32 | $40 pilot, $300 evaluation, $60 contingency; unused money stays unused (781) | 4.6 (492-502) | pending owner 11 | - |
| T-33 | 8 pilot briefs x 2 arms; allowance from all-attempt pilot charges; 1.5 x largest eligible charge; separate reservation check; n multiples of 10, 60-150; outcomes never used for funding (781) | 4.5 (462-490), 4.7 (509-511), 7.2 (865-875) | partial (was met in draft in v3): all-attempt mean is used, but v4 drops the 1.5 x maximum check (b82 M6) and uses any even n (b82 m2), on purpose and with reasons; the pilot still uses completed songs only | R6 differs: n_G core plus cost-only extension in blocks of 10 (R6 7.2; b89 C-05) |
| T-34 | Old $28 pilot, T1-T6 and amendment 005 unchanged unless a prospective amendment selects the new design (781) | 14 (1033-1036) | partial: named as the amendment's job; the amendment text does not exist | - |
| T-35 | Huge W may make the design infeasible; qualify tighter caps or stop; never overbook (791) | 3.4 (396-406): C = min(W, 30); pilot C = W or 30 | gap: the pilot pot of 40 cannot reserve one pair at C up to 30, and no rule handles it | R6 differs: pilot C_p <= 2.00-2.50 from (16 + r) x C_p <= 40 (R6 7.3; b89 C-07) |
| T-36 | Technical no-go: unsafe dispatch or arm fidelity violation; fewer than eight defined pilot statuses per arm; more than 2/8 route/technical failures per arm; inadequate panel/oracle; cannot reserve next pair (791) | 7.2 (868-869), 7.3 (894) | gap: v4 keeps "completed songs only", a minimum of 4 complete pairs and a factor-2 fallback; 13.R3 and 13.R5 require eight accounted statuses per arm | v5 text in R6 7.3 (b89 C-07) |
| T-37 | Stop at approved cap, unsafe event, pin drift, credit refusal without authorised recovery, or time limit (791) | 4.7 (504-516) | partial: cap, keys and driver fault are covered; unsafe event, pin drift and a time limit are not named as stops | - |
| T-38 | No uncertain resend; definitive zero-token refusal only under a new registered owner-approved rule; keep attempt and charge history (791) | 6.7 (828-843) | met in draft; the registered refusal rule is pending owner 9 | R6 agrees (7.1, held reservations never resent) |
| T-39 | One appended amendment location; never rewrite a sealed record (791) | 9 (915-921) | met in draft | - |
| T-40 | New keys needed; no send before owner approval (791) | 4.6 (500-502) | pending owner 11 | - |

### 3.2 Trace of the 13.R3 "Before spend" list (steer.md:793)

| Id | Before-spend item | v4 section (line) | Status | R6 |
|---|---|---|---|---|
| BS-01 | Exact question and single primary | 1.3-1.4 (89-123) | met in draft; pending owner 1 and V3-1 | - |
| BS-02 | Independent rubric/oracle and negative fixtures | 5.2-5.3 (526-598); 11.1 NE5'' (945-947) | met in draft as text; oracle not built; [engineering confirms] | v5 text in R6 5.1-5.3 (Q9, Q10, edge rules, planted cases) |
| BS-03 | Qualified same-route on/off and finalisation | 2.6 (273-291); 11.1 (935-951) | [engineering confirms]: MG-1101, MG-1127, MG-1133, FS-A..FS-D, NE7'', E20 | - |
| BS-04 | Exact model, prompt, registry, transport, budget manifest | 12 items 2, 3, 7 (995-1001) | partial: listed as freeze steps; nothing pinned; pending owner 6 and V3-2 | - |
| BS-05 | Fresh brief, order, seed panel and overlap audit | 4.2-4.4 (416-460) | met in draft; pending owner 3; pilot briefs now from a separate stream; MG-1110 qualification not shown | - |
| BS-06 | Coded analysis and missingness rule | 6.3 (670-683); 8 item 1 (905-906) | met in draft (analysis code frozen by hash) | - |
| BS-07 | Primary method examples and confidence-level tests | 6.1 (638-656) | met in draft; MG-1129 blocks analysis only | R6 agrees (8.1) |
| BS-08 | Prospective new funding amendment and old-design disposition | 14 (1033-1036) | gap: deferred to an amendment that is not drafted | - |
| BS-09 | T6/X06 and applicable Round 8 recorded passes | 11.1 (935-951) names Round 8 rows | gap: T6 and X06 are still not named anywhere in v4 (no match for "T6" or "X06") | - |
| BS-10 | Engineering certificate and evidence-build record | 2.8 (300-304) | partial: a named release by commit and sha256; no certificate or evidence-build record (EBR) is named | - |
| BS-11 | Independent methods review and venue/artifact rules | 1.2 (84-87) | partial: reviewer pending owner 2 and 10; venue and artifact rules absent (13.R5 X6 at steer.md:2077 accepts waiting for an owner publication decision) | - |
| BS-12 | Dated owner cap, registration, new keys and consent | 1.2 (81-87), 4.6 (500-502) | pending owner 2 and 11; consent not named | - |
| BS-13 | After pilot: frozen cost/status/fidelity arithmetic blind to arm results; final n pinned before evaluation | 7.3 (877-899); 12 item 13 (1009-1010) | met in draft | - |
| BS-14 | Research does not dispatch or build | header (3-7) | partial: true for the draft; v4 does not say who dispatches (operator is not named) | - |

### 3.3 Trace of 13.R5 §4-§6 qualifications to v4

| Id | 13.R5 qualification (steer.md line) | v4 section (line) | Status | R6 |
|---|---|---|---|---|
| R5-01 | Primary is one binary qualified complete-song endpoint for a bounded 32-bar four-role form; components and window share only descriptive (2000) | 5.2 (526-581), 5.5 (609-611), 2.7 (293-298) | met in draft | - |
| R5-02 | Q1-Q8 fixture checks: kept-file hash, tick-zero tempo/meter and rounding, span and last-section coverage with tail silence and end-of-track defined, role/channel mapping independent of track names, overlap separate from stuck notes (note-on/off lifecycle), empty song fails, optional rests do not fail (2000) | Q1-Q8 (537-544), 5.3 (589) | partial: hash, tempo, meter, span (last note-off by end of bar 32, nothing after the end), last-section onset, same-pitch overlap and Q1/Q2 log fixtures are stated; track-name-independent role mapping, note-on/off lifecycle, tail silence and the optional-rest rule are not | v5 text in R6 5.3 (every listed item) |
| R5-03 | Q9: a scoped leakage check, not proof of "no copied material"; define length, transposition, rhythm, denominator and false-positive controls; no originality claim; do not fail a song for a common progression (2002) | Q9 (545) unchanged from v3 | gap: name and wording still claim "no reference or protected material"; no length, transposition, rhythm, denominator or false-positive control; no common-progression rule | v5 text in R6 5.1 (9a-9d, k_e 16, k_n 24, filter, calibration; b89 C-02) |
| R5-04 | Q10: origin classes model_direct, model_selected_tool, deterministic_compile, autonomous_fallback; model-selected tool output is eligible; unapproved native fill fails; block if lineage cannot be proved; report provenance shares (2003) | Q10 (546), Q11 (547-579), 2.6 item 3 (283) | partial (was gap): Q10 now has an independent answer-reader cross-check and Q11 is integrated (b82 M8); still no origin classes, no provenance-share report, and a note from a model-selected tool output still fails as written | v5 text in R6 5.2 (six classes, 13 planted cases; b89 C-03); R6 differs on Q11's role (b89 C-04) |
| R5-05 | Arms T vs P+, not three; assignment is primary; P+ needs no artificial calls (2005) | 2.1-2.2 (144-179) | met in draft; pending owner 1 (b42 decision 1 still recommends three arms, `b42-owner-decision-packet.md:28`) | - |
| R5-06 | 19 resources; pin model id, sampling, effective max tokens, full issue text (2007) | 2.3 (181-207) | met in draft; pending owner 6 | - |
| R5-07 | Byte-identity only for fixed portions; define permitted state-dependent differences after different accepted notes (2007) | 2.3 row 3 (187), 2.4 (216-243) | partial (was gap): the inlined block now has a fixed field list (b82 M3); but the matched-request rule still claims the first request of every attempt is byte-equal across arms "including the inlined block", which cannot hold once the arms hold different songs | - (b89 C-12) |
| R5-08 | Cache: uncached-equivalent allowance; record actual bills and order (2007) | 2.3 rows 13, 18 (197, 202), 3.3 (391-392), 5.4 (600-603) | met in draft; [engineering confirms] E16 | R6 7.1: the uncached-equivalent counter does not exist in code (b89 C-08) |
| R5-09 | Randomise orientation within strata by a sealed seeded rule, or randomise pair order before balanced alternation (2007) | 4.4 (456-458) | met in draft (salted sort, then alternation, n even); within-strata balance not stated | - |
| R5-10 | Single worker, fresh workspace, one brief one pair, windows not units (2007) | 2.3 row 19 (203), 4.1 (412-414) | met in draft | R6 agrees (9.3 point 7, one process per song) |
| R5-11 | X3: two equal repairs, N = 3 including the final no-tool turn, song-level total; redesign before pilot if N = 3 cannot give a fair path on no-send fixtures; explicit quarantine/continue policy (2009) | 2.2 (151-179), 2.3 (205-207), 2.6 (290-291) | partial: N, repairs, accept on check, the N = 4 option (V4-2) and the continue/halt choice are there ([engineering confirms] E5, E11, E20); the "redesign before pilot if unfair on no-send fixtures" rule is not written | v5 text in R6 9.3 points 11, 12, 14 |
| R5-12 | X2: one shared ceiling; cap stop = failure; excluding capped pairs only descriptive; report stop type and frequency per arm; >10% flag explanatory only (2011) | 3.2 (344-373), 6.2 items 1-2 (660-661) | met in draft; pending owner V3-3 (now with V3-3a and V3-3b) | - |
| R5-13 | Lower-ceiling curve exact only if cap hidden, no dynamic budget or final-turn adaptation, reservation boundary reconstructable; prove on mocked prefix-equivalent runs or label as approximation (2011) | 3.2 item 2 (354-363) | met in draft (was gap): exact only if the route stops on booked spend, otherwise labelled "approximate, not exact"; USD only | R6 differs: every current layer stops on reservation, and the replay is exact under that rule if five conditions are proven on mocks (R6 9.1-9.2; b89 C-09) |
| R5-14 | Attempt-1 ITT sensitivity, full missing bounds, analysed pair count; keep original provider failures (2011) | 6.2 items 3-4 (662-663), 6.3 (670-683), 6.7 (835-843) | met in draft | - |
| R5-15 | X1 tool set: curated per-role generation-assistance sets preferred if the lead qualifies them; six read-and-check tools only as a narrower study with its own title and owner acceptance; prefer a $0 local feasibility check before spending on a substitute (2017-2019) | 2.5 (245-271): option A (six readers) "recommended", option B (23-tool cut) | gap: v4 still recommends the reverse of 13.R5's choice, and its letters are the reverse of 13.R5's; pending owner V3-2; lead adapter estimate and census not supplied ([engineering confirms] E1-E4, E7) | R6 differs from v4 and agrees with 13.R5: GEN stronger, RDR only under its own title (R6 6.1-6.4; b89 C-01) |
| R5-16 | No metric leakage including indirect helper outputs; actual call/decline/refusal counts (2017) | 2.5 (252-253) excludes `metrics_catalog` and `evaluate_*`; 5.5 (612-614) calls | partial: direct metric tools are excluded; indirect leakage through helper outputs and decline/refusal counts are not addressed | v5 text in R6 6.3 condition 4 |
| R5-17 | MCP wording only if MG-1135 proves parity for the exact set (2019) | 1.5 (132-138), E8 | met in draft | R6 agrees (6.4) |
| R5-18 | Three money quantities: billed USD, cumulative uncached-equivalent allowance C, worst-case next-request reserve W (2027-2031) | 3.1 (328-330), 3.4 (396-398) | partial: billed is reported beside booked; but v4 defines W as the route's whole-song worst case and sets C = min(W, 30), so C is tied to the worst case instead of being an allowance chosen from a feasibility envelope, and the next-request reserve is not a named quantity | R6 differs: four quantities defined against the code (R6 7.1; b89 C-08) |
| R5-19 | Guaranteed n = min(150, 10 x floor(300/(20 x C))) only if C is an enforceable upper bound covering both arms; otherwise expected-cost n is a target, not a funded count; reserve the whole n at the common cap (2025, 2032) | 4.5 (472-489): n = 2 x floor(E/(2 x (u_P+ + u_T))), "fundable range ... about 62-104 pairs" | gap: v4 still computes expected-cost n and calls it fundable; at v4's C up to 30 the guaranteed n is 0 | R6 differs from v4 and agrees with 13.R5: n_G core plus cost-only extension (R6 7.2; b89 C-05) |
| R5-20 | Contingency only for authorised exceptional costs and uncertain holds, never routine holes, more pairs or reruns; no ceiling overrun as normal dispatch (2032) | 4.5 (479), 4.6 (498), 4.7 (509-511) | gap: v4 still sends "ceiling overruns" and reruns to the contingency and uses the unused contingency in the start rule | v5 text in R6 7.2 point 3 and 7.4 (b89 C-06) |
| R5-21 | Retries must not reset the song's resource allowance or pick the last success; one eligible retry, its cost and status class defined before registration (2032) | 3.3 (387-388) "the ceiling applies per attempt; the outcome is the last attempt that reached the model"; 6.7 (835-843) | countered (was gap): v4 keeps the per-attempt ceiling and last-attempt outcome; R6 9.3 point 8 keeps the same rule (with attempt-1 ITT and all attempt costs in study spend), so research disagrees with 13.R5 here; pending owner 9 | R6 agrees with v4 (b89 C-10) |
| R5-22 | No pilot GO without an enforceable pilot ceiling and next-pair reservation; every started attempt counts; eight accounted statuses per arm; no quiet factor-2 fallback (2034) | 7.2 (865-875): "completed songs only", minimum 4 complete pairs, pre-pilot x 2 fallback | gap: direct contradiction, unchanged from v3 | v5 text in R6 7.3 (b89 C-07) |
| R5-23 | Per-arm 80% upper mean from n = 8 does not bound the tail; use scenario analysis; independent cost custodian; operator sees no Q (2034) | 4.5 (465-469), 7.3 (879-880) | partial: the 80% upper mean is replaced by 1.25 x the all-attempt mean and the tail is left to the contingency and start rule; operator and trigger see no Q; no scenario analysis; no cost custodian named | v5 text in R6 7.2 (scenario table, stop-short risk) |
| R5-24 | Report method 10 CI, method 8 as sensitivity, four cells, missing bounds; ±.10 a discussion threshold, not equivalence unless prespecified; prefer exact numeric language to "resolved/unresolved" (2040) | 6.1 (632-656), 6.5 (692-817) | partial: method 8 is "beside" the primary; 6.5 still assigns named categories including "unresolved", now with a floor/ceiling "no category" rule; pending owner V3-1 | - (b89 C-15) |
| R5-25 | Owner picks a decision-relevant margin before the pilot (2040) | 1.4 (121-123) | pending owner V3-1 | - |
| R5-26 | Aim n >= 120; 100 acceptable; 60-90 only with explicit owner acceptance of coarse precision (2042) | 4.5 (473-478), 6.3 (682-683), 13 V4-4 (1031) | partial (was gap): the floor is now an owner choice (V4-4) stated with its half-widths, which is an explicit acceptance step; but v4 recommends a floor of 60, not the 100 that 13.R5 calls acceptable | R6 differs from v4: 100 is the floor, 60-90 only by explicit owner choice, research would then hold the money (R6 8.3-8.4; b89 C-13) |
| R5-27 | If unaffordable: $0 local Qwen and mock feasibility first; no weaker primary; no shrink to bench windows (2042) | 7.1 (857-863) pre-pilot; 7.3 (882-887) fix may not touch arms, primary or endpoint | partial: a 0 USD pre-pilot exists after the freeze; the "return for design review, do not weaken" rule for a cost no-go is not written | v5 text in R6 8.4 (0 USD feasibility phase before registration, with go conditions; b89 C-14) |
| R5-28 | Pilot never contributes to the final primary (2034) | 6.6 (825), 7.2 (872) | met in draft | - |

### 3.4 Disposition of the 25 b54 findings

Columns: b47 rev 2 answer (b47:836-881), v4 answer, and the status now. b82 §6 (b82:326-356) made the same check
blind against v3; v4 changes only B1, M3, M5 and m2 among these.

| Finding (b54 line) | Sev. | b47 rev 2 | v4 | Status now |
|---|---|---|---|---|
| B1 shared cap biased against T (56) | blocker | Per-arm caps C_a (b47:845) | One pooled C = min(W, 30), stop = failure, conditional ceiling curve, unstopped pairs, 10% flag with V3-3a/V3-3b (3.1-3.2, 324-373) | partial: answered the owner's way; b54's "no category above a stop count" is now owner option V3-3b; curve exactness now conditional (R5-13); pending owner V3-3 |
| B2 first attempt not isolated (76) | blocker | Route continues; Y = A1/R (b47:846) | Moot for the primary (song-level endpoint); continue/halt equal in both arms (2.6, 290-291) | answered in text; [engineering confirms] E11 |
| M1 categories unreachable (96) | major | Six categories, pre-run probabilities (b47:847) | 6.5 table at D 0.20-0.50, n 60-130, plus floor rows (692-817) | answered; 13.R5 R5-24 asks for numeric language instead of categories |
| M2 delta applied to S2 (108) | major | Categories on primary and S1 only (b47:848) | Categories on primary only; secondary no interval (6.4, 687; 5.4, 603) | answered |
| M3 high-price pilot breaks funding (116) | major | Minimum content first; pilot cap 55 (b47:849) | 7.2 minimum 4 complete pairs, pre-pilot x 2 fallback (868-869), unchanged | open: 13.R5 (steer.md:2034) rejects this exact fallback; R6 7.3 supplies the replacement |
| M4 T cost arithmetic (128) | major | Recomputed 2.466 (b47:850) | Mid prices kept as illustration only; [lead] distributions replace them (4.5, 480-490) | superseded |
| M5 unequal check opportunities (135) | major | At most 2 checks per attempt per arm; one call per turn (b47:851) | Equal check budget, at most 3 checked drafts per attempt in both arms, accept on check (2.2, 156-168); one call per turn (E6) | answered in text (was partial); [engineering confirms] E6, E20 |
| M6 post-seal exclusion (149) | major | Audits before main set (b47:852) | 4.3 (445-447), 6.6 (821-822) | answered |
| M7 model-caused timeouts (158) | major | No streamed token or end before bound B (b47:853) | Classifier with bound B and a latency rule tested on planted logs (6.7, 830-834; 3.2, 348-351) | answered |
| M8 guard picker rule (169) | major | Fallback rule written (b47:854) | Guards leave the endpoint (5.2, 580-581) | moot |
| M9 private commit weak (178) | major | Public sha256; reviewer before freeze (b47:855) | 1.2 (83-87) | answered in text; pending owner 2 and 10 |
| M10 process fields leak (186) | major | Operator-field list; L47 extended (b47:856) | 2.9 (310-317), 11.3 L47 (987) | answered |
| m1 C not in post-pilot list (200) | minor | Added (b47:857) | 7.3 (897-899), 12 item 13 | answered |
| m2 start vs funding rule (202) | minor | One rule from u_a (b47:858) | 4.7 (509-511) | answered as b54 asked; 13.R5 X8 (steer.md:2079) reopens the reconciliation of u sums and C (R5-19, R5-20) |
| m3 cache order (205) | minor | Booked uncached-equivalent (b47:859) | 3.1 (330), 3.3 (391) | answered (the counter is not in code: R6 7.1, b89 C-08) |
| m4 pilot SD noisy (208) | minor | 80% upper SD limit (b47:860) | Cost-only n; no SD | moot |
| m5 retest vs paired SD (211) | minor | Computation given (b47:861) | No retest | moot |
| m6 analysed n low (213) | minor | Labelled below minimum (b47:862) | 6.3 (682-683) | answered |
| m7 `--tool-turns` fork (215) | minor | Fixed at freeze from mock run (b47:863) | 2.3 (205-207) | answered in text; [engineering confirms] E5 |
| m8 seed control (217) | minor | Listed route choices (b47:864) | 4.4 (459-460) | answered in text; [engineering confirms] E17 |
| m9 pilot vs main overlap (220) | minor | A1 between sets (b47:865) | 4.3 (439-440) | answered |
| m10 two-arm abstract (222) | minor | Two-arm versions written (b47:866) | Two arms throughout; 6.4 (685-690) | answered |
| m11 descriptive comparisons (224) | minor | No claim; post hoc label (b47:867) | 5.5 (624) | answered |
| m12 driver-fault reruns (226) | minor | One rerun after deviation entry (b47:868) | 4.7 (515-516), 6.7 (838-839) | answered |
| m13 z in footnote (228) | minor | t-based n added (b47:869) | No confirmatory footnote | moot |

Counts: answered 13 (M1, M2, M6, M7, M10, m1, m2, m3, m6, m9, m10, m11, m12); answered in text with an open
engineering or owner dependency 5 (B2, M5, M9, m7, m8); partial or open 2 (B1, M3); moot or superseded 5 (M4, M8, m4,
m5, m13). Total 25. Open blocker-level: B1 in part.

### 3.5 Disposition of the 23 b82 findings (new in this refresh)

Sources: b82 (`b82-v3-redteam.md`, `71b88733b`), v4 §15 (v4:1040-1078) and R6. "Answered" means v4's text answers the
finding and R6 does not contest it. "Contested" means v4 answers it, but R6 or 13.R5 proposes a different rule (b89).

| b82 id (line) | Sev. | v4 disposition (section) | Status now |
|---|---|---|---|
| X1 floor/ceiling of Q (75) | blocker | Pilot feasibility band k >= 2 and m - k >= 2 of 16; no category when pooled r < 0.10 or > 0.90 (6.5, 694-698; 7.3, 882-892) | answered; pending owner V4-1; R6 8.4 agrees and adds a 0 USD phase before it |
| M1 contrast not the owner's question (102) | major | P+ named a strong plan-only comparator; contrast label in title, question, abstract (1.1, 1.3, 6.4); N = 4 as V4-2 | answered; pending owner 1 and V4-2; under GEN the title and label change (b89 C-01) |
| M2 accepted draft final in P+ only (127) | major | Accept on check in T (2.2, 154); fallback naming if not delivered | answered in text; [engineering confirms] E20 |
| M3 song facts undefined (141) | major | Fixed field list from `score_summary` and `score_sections` (2.4, 216-238); option 7b | answered; pending owner 7; the cross-arm byte-equality residue is R5-07 (b89 C-12) |
| M4 ceilings from 8-song maxima (154) | major | C = min(W, 30); structural requests and output tokens; 3 x pilot maximum for input and wall clock; latency rule (3.1-3.4) | contested: C = min(W, 30) cannot be reserved by the 40 USD pilot and gives a guaranteed n of 0 (R6 7.2-7.3; b89 C-07, C-08) |
| M5 curve exact only on booked crossing (176) | major | Exact only if the route stops on booked spend; otherwise labelled approximate; USD only (3.2, 354-363) | answered; R6 9.1-9.2 refines the exactness condition to the reservation rule (b89 C-09) |
| M6 1.5 x maximum check (191) | major | Dropped; u_a = max(pre-pilot mean, 1.25 x pilot all-attempt mean) (4.5, 465-471) | contested: 13.R5 and R6 prefer a guaranteed n_G at an enforceable C (R6 7.2; b89 C-05) |
| M7 Q1, Q2, Q10 product-dependent (206) | major | Independence column; planted log fixtures; Q10 answer-reader cross-check (5.2, 5.3) | answered in text; [engineering confirms] E10, E23; R6 5.0 F5 adds that answer bodies are missing from the wire log (raw answer log needed) |
| M8 Q11 not integrated (221) | major | Q11 as check 11 on wire facts; product flags as a cross-check; schema gap = not estimable; `commentary_omitted` passes (5.2, 547-579) | contested: R6 5.2 (b85:727-731) keeps Q11 descriptive for this route; pending owner V4-3 (b89 C-04) |
| M9 planning D too low (247) | major | Grid D 0.20-0.50; planning D = 0.5; floor as V4-4 (4.5, 6.5) | contested on the floor only: v4 recommends 60, R6 8.3 calls 100 the right floor (b89 C-13); the table itself agrees with R6 8.2 |
| m1 cascade in ordinal count (268) | minor | Evaluable components only; "no file" level; no t interval (5.5, 6.2 item 5) | answered |
| m2 n multiple of 10 (272) | minor | n any even number (4.4, 4.5) | answered (R6's n_G and blocks of 10 would bring back multiples of 10; b89 C-05) |
| m3 bound intervals (275) | minor | Method 10 on each bound table; MAR label; driver faults per arm (6.3) | answered |
| m4 double halts (280) | minor | Per arm; sensitivity as missing (6.2 item 7, 6.7) | answered |
| m5 blind to tool list (282) | minor | Constraint restated: no pilot or arm data; frozen before V3-2 or by the reviewer (4.2, 5.3) | answered |
| m6 salt reveal (285) | minor | Salt commitment at freeze, salt after the end record (4.3) | answered |
| m7 pilot brief source (288) | minor | Separate stream; 215 = 150 + 65 (4.3) | answered |
| m8 directional verb (291) | minor | Two-sided; "increase" is the owner's wording (1.3) | answered |
| m9 goldens not written (294) | minor | All rows with method 10 and method 8 (6.1) | answered; R6 8.1 reproduces them |
| m10 category above 10% stops (297) | minor | V3-3a/V3-3b; stop-rate scenario rows not added (3.2; §15 open list) | partial: the stop-rate rows are deferred to the post-pilot table |
| m11 P+ check flag (300) | minor | Same strict flag (2.2, E12, L39) | answered |
| m12 P+ wall clock (303) | minor | Harness check time counts (2.3 row 12, 3.3) | answered |
| m13 "explain" undefined (305) | minor | Category change on attempt-1 ITT or double halts missing (6.5) | answered |

Counts: answered 18 (X1, M1, M2, M3, M5, M7, m1-m9, m11-m13); contested 4 (M4, M6, M8, M9); partial 1 (m10). Total 23.
b82's blocker X1 is answered in text.

### 3.6 Checklist against the R19-28 acceptance words

| Acceptance word | Where v4 meets it | Met now? |
|---|---|---|
| "All §4 requirements" | Tables 3.1-3.2: 40 + 14 items; table 3.3: 28 13.R5 qualifications | No. Of the 54 §4 items: 34 met in draft (many still need an owner answer or [engineering confirms]), 4 pending owner only, 2 [engineering confirms] only, 10 partial, 4 gap (T-35, T-36, BS-08, BS-09). Of the 28 13.R5 items: 11 met in draft, 1 pending owner, 10 partial, 5 gap (R5-03, R5-15, R5-19, R5-20, R5-22), 1 countered (R5-21) |
| "exact arms" | 2.1-2.5 | Partial: two arms are defined with an equal check budget; the tool set (V3-2), N (V4-2), model/effort (owner 6) and song facts (owner 7) are not fixed, and 13.R5 and R6 prefer the other tool set |
| "endpoints" | 5.2-5.5 | Partial: Q1-Q11 defined; Q9 and Q10 conflict with 13.R5 and R6's text; Q11's role is contested (V4-3); tables Q7/Q8/Q9 not frozen |
| "coding" | 5.2 (Q = 1 only if all eleven hold, schema-gap rule), 6.1 cell labels e-h, 6.3 missing coding, 6.7 classifier with latency rule | Partial: outcome coding is defined; Q10 origin coding (13.R5, R6 5.2) and coded arm labels are missing |
| "missingness" | 6.3 (670-683), 6.6 (819-826) | Met in draft |
| "costs" | 3 (322-406), 4.5-4.7 (462-516) | Partial: counting rules are complete; the n rule, contingency use, C definition and pilot rule conflict with 13.R5 §6 and R6 part 7; the uncached-equivalent counter does not exist in code |
| "blockers" | 11.1-11.3 (935-988), 13 (1012-1031) | Partial: engineering blockers E1-E24 and owner markers are listed; T6/X06, the evidence-build record, venue and R6's 0 USD feasibility phase are not |
| "not sealed or activated" | Header lines 3-7 | Met. v4 is a draft for owner decision; §12 (992-1010) is all unticked |

---

## 4. Sources

| Source | Lines used | Commit |
|---|---|---|
| steer.md (scratch copy of origin/round8/integ) | 769-793 (13.R3 §4), 830 and 834 (R19-28, R19-32), 861-865 (H1-H5), 1998-2042 (13.R5 §4-§6), 2068-2090 (13.R5 §9) | `6fad041ef` |
| `MidiGenesis-tmp/r6/r5.md` (13.R5 text) | §4-§6, §9, §10 | scratch copy, not committed |
| `agents-1210b/b87-study400-design-v4.md` | whole file, 1-1085 | `96bdb808e` |
| `agents-1210b/b85-r6-research-input.md` | 18-66 (summary, R7 requests), 574-929 (parts 5, 6, 9), 932-1240 (parts 7, 8) | `a86fccf20` |
| `agents-1210b/b75-study400-design-v3.md` | first version of this note only | `9af7b329b` |
| `agents-1210b/b47-study400-prereg-draft.md` | 836-881 (§14) | `eb3e521dd` |
| `agents-1210b/b54-prereg-redteam.md` | 10, 56-228 | `9dd0556c9` |
| `agents-1210b/b82-v3-redteam.md` | 12, 75-308 (X1, M1-M9, m1-m13), 326-356 (§6) | `71b88733b` |
| `agents-1210b/b70/part-5-7-8-9-11.md` | 76, 80, 99 | `631eb6157` |
| `agents-1210b/b42-owner-decision-packet.md` | 24-50 (summary table) | `0bde4ae8d` |
| `agents-1210b/b11-newcombe-method10-check.md` | 1-15 | `ae0957488` |
| `agents-1210b/b81-mg1141-1142-acceptance.md` | 1-30 | `375d33afd` |
| `rulings-2026-12-10.md` | §70 (1276-1295) only | `b0fea36ea` |

## 5. Acceptance check

Honest verdict: **partial.**

Met now:

- "not sealed or activated": v4 is an unfrozen draft (v4:3-7).
- "missingness": v4 6.3 and 6.6 cover unstarted rows, worst and best bounds with method 10 each, low analysed n,
  driver-fault cells and exclusions.
- 34 of 54 single §4 rules on arms, matching, primary structure, analysis method and stopping are written in the
  draft (tables 3.1-3.2).
- b82's 23 findings now have a disposition record (v4 §15), re-checked here (table 3.5).

Not met now:

- 13.R5 corrections still missing from v4: tool-set choice (R5-15), Q9 (R5-03), guaranteed-n rule (R5-19), contingency
  use (R5-20), pilot statuses (R5-22); and partly: Q10 origin classes (R5-04), state-dependent byte equality (R5-07),
  money quantities (R5-18), floor of 100 (R5-26). R6 already holds research text for most of them (b89).
- §4 "Before spend" items T6/X06 (BS-09), the funding amendment (BS-08), the engineering certificate (BS-10) and venue
  rules (BS-11) are absent or partial.
- Owner markers open: 1, 2, 3, 6-11, V3-1..V3-3, V4-1..V4-4 (v4 §13, 1012-1031). All 24 [engineering confirms] items
  are open (v4 §11.2).
- RP-190 also asks for "protocol frozen in its own file". b54 is 18 of 25 answered (13 plus 5 with a dependency) and
  5 moot; b82 is 18 of 23 answered, 4 contested, 1 partial.

## 6. What remains

Before T6, research can do at $0 (not blocked):

1. A v5 draft of the design that applies R6's text (Q9 9a-9d, Q10 classes, Q1-Q8 edge rules, n_G sizing, pilot rule,
   contingency rules, C definition, exactness conditions) or states for each why not; it settles the conflicts listed
   in b89. It must still not seal.
2. Rewrite the tool-set section with names GEN and RDR instead of letters (b89 C-01).
3. Draft the prospective funding amendment text (supersession of `study400-funding-triggers.md` and amendments
   001-004, withdrawal of the 003 and 005 drafts; b70 part 4 §10 item 1, part-4:313).
4. Name T6/X06 and the evidence-build record in v5 §11.1 (BS-09, BS-10).

Before T6, blocked on the owner: b42 decisions 1, 2, 3, 6, 7, 8, 9, 10, 11 and V3-1..V3-3, V4-1..V4-4 (v4:1012-1031);
a reviewer's name; a venue/publication decision. b42 decision 1 still recommends three arms (b42:28); the owner packet
should show the current two-arm recommendation and R6's GEN/RDR naming.

Before T6, blocked on engineering: E1-E24 (v4:953-980); R6's added items (per-song ceiling layer with a stated stop
rule, an uncached-equivalent booked counter, raw answer and tool-result logs, the GEN census against R6 6.3, the Q9 9d
tool screen); the lead's census and adapter estimate for GEN (steer.md:2019); id allocation for FS-A..FS-D and
NE5''..NE7'' (v4:951). The readiness register (`b76/r19-32-readiness-register.md`) carries each as a row.

After T6 and X06: Round 8 merges into main through gates (CLAUDE.md freeze transition); MG-1101, MG-1127, MG-1128,
MG-1133, MG-1134, MG-1141, MG-1078/1079 and the FS/NE rows recorded pass on a named study build; R6's 0 USD feasibility
phase; then the freeze checklist of v4 §12 (992-1010). None of these is a pass today, and this note infers none.
