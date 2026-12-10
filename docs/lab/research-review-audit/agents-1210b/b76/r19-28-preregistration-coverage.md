# B76 / R19-28: preregistration coverage check for the 400 USD study (design v3)

Date: 2026-12-10 (EST). Doc-only research agent. This is a coverage and crosswalk note. It writes no new protocol. It
freezes, seals, registers, draws and spends nothing. Nothing was built or run. No existing file was edited. No RC1
outcome, result field, cells status, RC1 result file or rulings §55 was read, and none is stated here.

Status words used below:

- **met in draft**: b75 states a rule that meets the requirement. It is still a draft, so nothing is frozen.
- **pending owner N**: b75 waits on an owner choice. N is the b42 number or a `V3-k` marker of b75 §13.
- **[engineering confirms]**: b75 needs a route or tool behaviour that engineering has not yet confirmed in writing.
- **gap**: b75 is silent, or b75 contradicts the newer 13.R5 text.
- **partial**: part met, part gap. The gap part is named.

---

## 1. Item text

R19-28, from steer.md 13.R3 §5 (steer.md:830, copy of origin/round8/integ at `6fad041ef`):

- Title: "New preregistration draft: one primary and protocol."
- Acceptance: "All §4 requirements, exact arms, endpoints, coding, missingness, costs and blockers; not sealed or
  activated."
- Dependencies: R19-15, 16, 19-21; engineering handoffs H1-H5 (steer.md:861-865); owner.

Research disposition: "extend RP (RP-190, audit-proposed)". RP-190's acceptance ("protocol frozen in its own file, every
red-team finding dispositioned") moves to the part 4 design (two arms, Q1-Q10), drafted in b75 v3
(b70/part-5-7-8-9-11.md:76, `631eb6157`). Research decided no `r19-work/`
folder; the output sits here (steer.md:2076, 13.R5 X5).

## 2. What was done

1. Read 13.R3 §4 (steer.md:769-793) and split it into single requirements, including every "Before spend" item
   (steer.md:793).
2. Read 13.R5 §4-§6 (steer.md:1998-2042) and §9 (steer.md:2068-2090). 13.R5 is newer than b75 and qualifies it.
3. Traced each requirement to the section of `b75-study400-design-v3.md` (`9af7b329b`) that meets it, and gave a status.
4. Built a disposition table for all 25 b54 findings (`b54-prereg-redteam.md`, `9dd0556c9`), against b47 rev 2 §14
   (`b47-study400-prereg-draft.md:836-881`, `eb3e521dd`) and b75. I checked my reading against the later blind red
   team of v3, b82 §6 (`b82-v3-redteam.md:326-356`, `71b88733b`), and note where I differ.
5. Checked the R19-28 acceptance words one by one.

b75 says on line 3-4 that it "freezes, registers, seals, draws and spends nothing". This note does not change that.

---

## 3. Findings tables

### 3.1 Trace of 13.R3 §4 requirements to b75

Ids are local to this note (T-nn). "13.R3" lines are steer.md lines.

| Id | Requirement (13.R3 §4, steer.md line) | b75 section (line) | Status |
|---|---|---|---|
| T-01 | Two arms: P plan-only, T same brief-to-song route with fixed tools (771) | 2.1-2.2 (105-124): T vs P+ | met in draft; pending owner 1 |
| T-02 | One exact model, version, provider, effort; prefer official Claude API (771) | 1.1 (50-52), 2.3 row 1 (133) | pending owner 6 |
| T-03 | Same MGL/schema, compiler, validator, initial state, roles, prompt information, revision opportunities, resource ceilings (771) | 2.3 rows 2-19 (131-151), 2.6 (203-219) | met in draft; [engineering confirms] E9, E12, E13, E15 |
| T-04 | P has no tool schemas, dispatch or results; may revise plans (771) | 2.2 (115), 2.4 (157-165) | met in draft |
| T-05 | T with zero calls stays T (771) | 1.4 (81-82) "assigned access"; 5.5 (472) "T songs with no tool call" | met in draft (implied by the estimand; no explicit sentence) |
| T-06 | Identical validator diagnostics; at most one repair (771) | 2.2 (118-119): repairs 2 in both | met in draft as amended by 13.R5 X3 (steer.md:2009), which accepts two equal repairs if qualified |
| T-07 | Count all tool schemas, results, calls and failures; log tool version, stage, trace or digest, tokens, time, cost, final commit (771) | 3.3 (283-300), 5.5 (466-478), 10 (667-671), E4, E16 | met in draft; [engineering confirms] E4, E16 |
| T-08 | Local Qwen and Claude Code/MCP are separate routes, never mixed primary arms (771) | 1.5 (91-99) | met in draft |
| T-09 | Pinned role/stage intersection, registry/schema/handler digest, snapshot availability, bounded tool results (773) | 2.5 (198-201), E3, E4, E5, E7 | [engineering confirms] E2-E5, E7 |
| T-10 | Read-only suggestions, no project mutation, export, evolve.search or external capabilities (773) | 2.5 option A (173-182) | met in draft for option A; option B needs E2-E4 |
| T-11 | Typed-registry wording unless real MCP invocation or handler parity is proved (773) | 1.5 (93-99), E8 | met in draft; MG-1135 is proposed, not allocated |
| T-12 | Candidate bounds (12 tool rounds, 24 calls, 32,768 generated, 16,000 plan, 128,000 input, 16 requests, 600 s) qualified by engineering; one policy before pilot (775) | 2.3 (153-155) N = 3; 3.4 (302-313) ceilings from pooled pilot maxima | partial: the rule is chosen before the pilot, the values only after it; no candidate value is carried; [engineering confirms] E5, E15 |
| T-13 | Reserve a final no-tool response (MG-1101) (775) | 2.2 (116), 3.3 (287-288), 11.1 (679) | met in draft; [engineering confirms] E5 |
| T-14 | P gets comparable non-tool reasoning and revisions, no forced wasted requests (775) | 2.3 row 6 (138) | met in draft |
| T-15 | No-go if the route cannot support fair budget, finalisation or full songs; loop-limit failures count as failures (775) | 6.6 (582-583); 7.3 (630-640) | met in draft |
| T-16 | One brief = one pair, one attempt per arm; stratify by complexity, genre and form (777) | 4.1-4.2 (319-342) | partial: grid strata are preset, tonic, mode, tempo, section pattern; no complexity stratum |
| T-17 | Randomise within-pair order; interleave close in time; reset context and workspace; no cross-arm generated information (777) | 4.4 (356-363), 2.3 row 19 (151), 2.6 (209-213) | partial: order is salted and rotated; "close in time" and "no cross-arm information" are not stated as rules |
| T-18 | One seed label per brief, not assumed provider determinism (777) | 4.4 (358, 362-363) | met in draft; [engineering confirms] E17 |
| T-19 | Binary primary: committed complete export, independent SMF parse, actual-note hard rubric, no forbidden/protected material (777) | 5.2 Q1-Q10 (425-446) | met in draft; Q9 and Q10 wording contested by 13.R5 (see T-36, T-37) |
| T-20 | Exact tolerances and edge cases fixed before pilot; independent positive and negative fixtures (777) | 5.3 (448-457), 12 item 4 (733-734) | met in draft; NE5'' oracle not built |
| T-21 | No soft density/harmony/novelty score as quality (777) | 5.2 (445-446) | met in draft |
| T-22 | Technical failure, refusal, invalid export or cap stop = 0; unstarted administrative rows missing (777) | 5.2 (427-429), 6.3 (513) | met in draft |
| T-23 | Report every intended/attempted row, four paired counts, incomplete reasons (777) | 6.1 (486), 6.3 (514-516) | met in draft |
| T-24 | Primary T-P on pairs with both outcomes defined; worst/best bounds; no full-panel generalisation if truncated; no complete-export-only primary (777) | 6.1 (486-487), 6.3 (511-518) | met in draft |
| T-25 | Secondary: usage, calls, costs per attempt and per qualified song, time, truncation, guard/finding profiles, owner preference separate (777) | 5.4 (459-462), 5.5 (466-478), 6.8 (602-609) | partial: truncation counts per arm are not listed (see rulings §70 item 3 and T-38) |
| T-26 | delta = (b-c)/n; report both-success, both-failure, b, c, n (779) | 6.1 (486-487) | met in draft |
| T-27 | Newcombe 1998 method 10 as published; verify published examples and level independently (779) | 6.1 (488-499) goldens and 0.90 level test | met in draft; the published-row check exists in `b11-newcombe-method10-check.md` (`ae0957488`); MG-1129 blocks the analysis only |
| T-28 | Exploratory interval; no alpha success unless a confirmatory registration is approved (779) | 1.2 (59-60), 6.4 (520-523) | met in draft; pending owner 2 |
| T-29 | Edge cases n = 0, zero/all discordance, missingness predeclared (779) | 6.1 goldens (492-494), 6.3 (517-518) | met in draft |
| T-30 | Coded arms until scores and analysis are locked (779) | 2.9 (237-244), 8 (646-656) | partial: analyst is blinded to per-arm values; "coded arm labels" are not stated |
| T-31 | Planning power grid; modest effects may stay inconclusive (779) | 6.5 (540-576) | met in draft |
| T-32 | $40 pilot, $300 evaluation, $60 contingency; unused money stays unused (781) | 4.6 (391-400) | pending owner 11 |
| T-33 | 8 pilot briefs x 2 arms; allowance from all-attempt pilot charges; 1.5 x largest eligible charge; separate reservation check; n multiples of 10, 60-150; outcomes never used for funding (781) | 4.5 (365-389), 7.2 (622-628) | met in draft for the arithmetic; see T-41, T-42 for 13.R5 corrections |
| T-34 | Old $28 pilot, T1-T6 and amendment 005 unchanged unless a prospective amendment selects the new design (781) | 14 (801-803) | partial: named as the amendment's job; the amendment text does not exist |
| T-35 | Huge W may make the design infeasible; qualify tighter caps or stop; never overbook (791) | 3.4 (304-313): C = min(W, ...), pilot ceiling W | gap: no rule says what happens if W per song exceeds what the 40 USD pilot pot or the next pair can reserve (13.R5 at steer.md:2034 raises the same defect) |
| T-36 | Technical no-go: unsafe dispatch or arm fidelity violation; fewer than eight defined pilot statuses per arm; more than 2/8 route/technical failures per arm; inadequate panel/oracle; cannot reserve next pair (791) | 7.3 (630-642) | gap: b75 requires "at most 2 provider-side halts per arm" and allows a pilot with only 4 complete pairs (7.2, 625-626); 13.R3 and 13.R5 require eight accounted statuses per arm |
| T-37 | Stop at approved cap, unsafe event, pin drift, credit refusal without authorised recovery, or time limit (791) | 4.7 (402-415) | partial: cap, keys and driver fault are covered; unsafe event, pin drift and a time limit are not named as stops |
| T-38 | No uncertain resend; definitive zero-token refusal only under a new registered owner-approved rule; keep attempt and charge history (791) | 6.7 (587-600) | met in draft for no resend and attempt-1 logs; the registered refusal rule is pending owner 9 |
| T-39 | One appended amendment location; never rewrite a sealed record (791) | 9 (658-663) | met in draft |
| T-40 | New keys needed; no send before owner approval (791) | 4.6 (399-400) | pending owner 11 |

### 3.2 Trace of the 13.R3 "Before spend" list (steer.md:793)

| Id | Before-spend item | b75 section (line) | Status |
|---|---|---|---|
| BS-01 | Exact question and single primary | 1.3-1.4 (67-85) | met in draft; pending owner 1 and V3-1 |
| BS-02 | Independent rubric/oracle and negative fixtures | 5.2-5.3 (425-457); 11.1 NE5'' (685) | met in draft as text; oracle not built; [engineering confirms] |
| BS-03 | Qualified same-route on/off and finalisation | 2.6 (203-219); 11.1 (679-688) | [engineering confirms]: MG-1101, MG-1127, MG-1133, FS-A..FS-D, NE7'' |
| BS-04 | Exact model, prompt, registry, transport, budget manifest | 12 items 2, 3, 7 (731-737) | partial: listed as freeze steps; nothing pinned; pending owner 6 and V3-2 |
| BS-05 | Fresh brief, order, seed panel and overlap audit | 4.2-4.4 (325-363) | met in draft; pending owner 3; MG-1110 qualification not shown |
| BS-06 | Coded analysis and missingness rule | 6.3 (511-518); 8 item 1 (648-649) | met in draft (analysis code frozen by hash) |
| BS-07 | Primary method examples and confidence-level tests | 6.1 (492-499) | met in draft; MG-1129 blocks analysis only |
| BS-08 | Prospective new funding amendment and old-design disposition | 14 (801-803) | gap: deferred to an amendment that is not drafted |
| BS-09 | T6/X06 and applicable Round 8 recorded passes | 11.1 (677-690) names Round 8 rows | gap: T6 and X06 are not named anywhere in b75 (no match for "T6" or "X06") |
| BS-10 | Engineering certificate and evidence-build record | 2.8 (230-233) | partial: a named release by commit and sha256; no certificate or evidence-build record (EBR) is named |
| BS-11 | Independent methods review and venue/artifact rules | 1.2 (62-65) | partial: reviewer pending owner 2 and 10; venue and artifact rules absent (13.R5 X6 at steer.md:2077 accepts waiting for an owner publication decision) |
| BS-12 | Dated owner cap, registration, new keys and consent | 1.2 (61-62), 4.6 (399-400) | pending owner 2 and 11; consent not named |
| BS-13 | After pilot: frozen cost/status/fidelity arithmetic blind to arm results; final n pinned before evaluation | 7.3 (630-640); 12 item 13 (743-744) | met in draft |
| BS-14 | Research does not dispatch or build | header (3-6) | partial: true for the draft; b75 does not say who dispatches (operator is not named) |

### 3.3 Trace of 13.R5 §4-§6 qualifications to b75

| Id | 13.R5 qualification (steer.md line) | b75 section (line) | Status |
|---|---|---|---|
| R5-01 | Primary is one binary qualified complete-song endpoint for a bounded 32-bar four-role form; components and window share only descriptive (2000) | 5.2 (425-446), 5.5 (468-469), 2.7 (223-225) | met in draft |
| R5-02 | Q1-Q8 fixture checks: kept-file hash, tick-zero tempo/meter and rounding, span and last-section coverage with tail silence and end-of-track defined, role/channel mapping independent of track names, overlap separate from stuck notes (note-on/off lifecycle), empty song fails, optional rests do not fail (2000) | Q2-Q8 (436-441) | partial: hash, tempo, meter, span, last-section onset and same-pitch overlap are stated; track-name-independent role mapping, note-on/off lifecycle (stuck notes), tail silence and the optional-rest rule are not |
| R5-03 | Q9: a scoped leakage check, not proof of "no copied material"; define length, transposition, rhythm, denominator and false-positive controls; no originality claim; do not fail a song for a common progression (2002) | Q9 (442) "No reference or protected material", n-gram overlap below a fixed threshold | gap: name and wording claim more than a leakage check; no length, transposition, rhythm, denominator or false-positive control; no common-progression rule |
| R5-04 | Q10: origin classes model_direct, model_selected_tool, deterministic_compile, autonomous_fallback; model-selected tool output is eligible; unapproved native fill fails; block if lineage cannot be proved; report provenance shares (2003) | Q10 (443) "traceable to an accepted model answer"; 2.6 item 3 (212) | gap: no origin classes; as written, a note from a model-selected tool suggestion may fail; no provenance-share report; also rulings §70 item 4 (`b0fea36ea`) and b81's Q11 (MG-1141) are not integrated (b82 M8) |
| R5-05 | Arms T vs P+, not three; assignment is primary; P+ needs no artificial calls (2005) | 2.1-2.2 (107-124) | met in draft; pending owner 1 (note: b42 decision 1 recommends three arms, `b42-owner-decision-packet.md:28`; b75 re-uses the marker with a two-arm recommendation) |
| R5-06 | 19 resources; pin model id, sampling, effective max tokens, full issue text (2007) | 2.3 (126-155) | met in draft; pending owner 6 |
| R5-07 | Byte-identity only for fixed portions; define permitted state-dependent differences after different accepted notes (2007) | 2.4 (163-165): first request of every attempt byte-equal "window by window, including the inlined song facts" | gap: after window 1 the two arms hold different songs, so byte-equal song facts cannot hold; the rule needs the 13.R5 split into fixed and state-dependent parts (also b82 M3) |
| R5-08 | Cache: uncached-equivalent allowance; record actual bills and order (2007) | 3.1 (254), 2.3 row 18 (150) | met in draft |
| R5-09 | Randomise orientation within strata by a sealed seeded rule, or randomise pair order before balanced alternation (2007) | 4.4 (359-361) | met in draft (salted sort, then alternation); within-strata balance not stated |
| R5-10 | Single worker, fresh workspace, one brief one pair, windows not units (2007) | 2.3 row 19 (151), 4.1 (319-323) | met in draft |
| R5-11 | X3: two equal repairs, N = 3 including the final no-tool turn, song-level total; redesign before pilot if N = 3 cannot give a fair path on no-send fixtures; explicit quarantine/continue policy (2009) | 2.2 (118), 2.3 (153-155), 2.6 (217-219) | partial: N, repairs and the continue/halt choice are there ([engineering confirms] E5, E11); the "redesign before pilot if unfair on no-send fixtures" rule is not written |
| R5-12 | X2: one shared ceiling; cap stop = failure; excluding capped pairs only descriptive; report stop type and frequency per arm; >10% flag explanatory only (2011) | 3.2 (262-281), 6.2 items 1-2 (503-504) | met in draft; pending owner V3-3 |
| R5-13 | Lower-ceiling curve exact only if cap hidden, no dynamic budget or final-turn adaptation, reservation boundary reconstructable; prove on mocked prefix-equivalent runs or label as approximation (2011) | 3.2 item 2 (270-274) says "This is exact because the ceiling is not disclosed" | gap: the exactness claim is unconditional; no proof step and no approximation label (also b82 M5) |
| R5-14 | Attempt-1 ITT sensitivity, full missing bounds, analysed pair count; keep original provider failures (2011) | 6.2 items 3-4 (505-506), 6.3 (511-518), 6.7 (593-595) | met in draft |
| R5-15 | X1 tool set: curated per-role generation-assistance sets preferred if the lead qualifies them; six read-and-check tools only as a narrower study with its own title and owner acceptance; prefer a $0 local feasibility check before spending on a substitute (2017-2019) | 2.5 (169-201): option A (six readers) "recommended", option B (23-tool cut) | gap: b75's recommendation is the reverse of 13.R5's choice; pending owner V3-2; lead adapter estimate and census not supplied ([engineering confirms] E1-E4, E7) |
| R5-16 | No metric leakage including indirect helper outputs; actual call/decline/refusal counts (2017) | 2.5 (176-177) excludes `metrics_catalog` and `evaluate_*`; 5.5 (472) tool calls | partial: direct metric tools are excluded; indirect leakage through helper outputs and decline/refusal counts are not addressed |
| R5-17 | MCP wording only if MG-1135 proves parity for the exact set (2019) | 1.5 (93-99), E8 | met in draft |
| R5-18 | Three money quantities: billed USD, cumulative uncached-equivalent allowance C, worst-case next-request reserve W (2027-2031) | 3.1 (254), 3.4 (304-313) | partial: all three appear; the rule that W is reduced only by real hard bounds, not means, is not stated |
| R5-19 | Guaranteed n = min(150, 10 x floor(300/(20 x C))) only if C is an enforceable upper bound covering both arms; otherwise expected-cost n is a target, not a funded count; reserve the whole n at the common cap (2025, 2032) | 4.5 (374-389): n = 10 x floor(E/(10 x (u_P+ + u_T))); "fundable range ... about 70-130 pairs" | gap: b75 computes expected-cost n and calls it fundable; 13.R5 shows the same mid prices guarantee at most 60 pairs at equal C = 2.466 (steer.md:2025) |
| R5-20 | Contingency only for authorised exceptional costs and uncertain holds, never routine holes, more pairs or reruns; no ceiling overrun as normal dispatch (2032) | 4.5 (377), 4.6 (397), 4.7 (406-408) | gap: b75 sends "ceiling overruns" and "reruns" to the contingency and uses contingency in the start rule |
| R5-21 | Retries must not reset the song's resource allowance or pick the last success; one eligible retry, its cost and status class defined before registration (2032) | 3.3 (295-296) "ceiling applies per attempt; outcome is the last attempt that reached the model"; 6.7 (593-599) | gap: per-attempt ceiling and last-attempt outcome are what 13.R5 warns against; pending owner 9 |
| R5-22 | No pilot GO without an enforceable pilot ceiling and next-pair reservation; every started attempt counts; eight accounted statuses per arm; no quiet factor-2 fallback (2034) | 7.2 (624-628): "completed songs only", minimum 4 complete pairs, pre-pilot x 2 fallback | gap: direct contradiction |
| R5-23 | Per-arm 80% upper mean from n = 8 does not bound the tail; use scenario analysis; independent cost custodian; operator sees no Q (2034) | 4.5 (369-371), 7.3 (632-633) | partial: operator and trigger see no Q; the 80% upper mean is still the allowance rule; no cost custodian named |
| R5-24 | Report method 10 CI, method 8 as sensitivity, four cells, missing bounds; ±.10 a discussion threshold, not equivalence unless prespecified; prefer exact numeric language to "resolved/unresolved" (2040) | 6.1 (486-495), 6.5 (525-538) | partial: method 8 is "beside" the primary; 6.5 assigns six named categories including "unresolved" and "within plus or minus delta"; pending owner V3-1 |
| R5-25 | Owner picks a decision-relevant margin before the pilot (2040) | 1.4 (84-85) | pending owner V3-1 |
| R5-26 | Aim n >= 120; 100 acceptable; 60-90 only with explicit owner acceptance of coarse precision (2042) | 4.5 (375-376): n < 60 is no-go, else fund | gap: no owner-acceptance step for n 60-90 |
| R5-27 | If unaffordable: $0 local Qwen and mock feasibility first; no weaker primary; no shrink to bench windows (2042) | 7.1 (615-620) pre-pilot | partial: the $0 pre-pilot exists; the "return for design review, do not weaken" rule is not written |
| R5-28 | Pilot never contributes to the final primary (2034) | 6.6 (584), 7.2 (627-628) | met in draft |

### 3.4 Disposition of the 25 b54 findings

Columns: b47 rev 2 answer (b47:836-881), b75 answer, and the status now. b82 §6 (b82:326-356) made the same check
blind; I agree with it except where noted.

| Finding (b54 line) | Sev. | b47 rev 2 | b75 v3 | Status now |
|---|---|---|---|---|
| B1 shared cap biased against T (56) | blocker | Per-arm caps C_a (b47:845) | Reversed: one pooled C, stop = failure, ceiling curve, unstopped pairs, 10% flag (3.2, 262-281) | partial: answered the owner's way; b54's "no category above a stop count" not adopted; curve exactness open (R5-13); pending owner V3-3 |
| B2 first attempt not isolated (76) | blocker | Route continues; Y = A1/R (b47:846) | Moot for the primary (song-level endpoint); continue/halt equal in both arms (2.6, 217-219) | answered in text; [engineering confirms] E11 |
| M1 categories unreachable (96) | major | Six categories, pre-run probabilities (b47:847) | 6.5 table at D 0.20/0.30, n 70/100/130 (540-576) | answered; 13.R5 R5-24 asks for numeric language instead of categories |
| M2 delta applied to S2 (108) | major | Categories on primary and S1 only (b47:848) | Categories on primary only; secondary no interval (6.4, 522; 5.4, 462) | answered |
| M3 high-price pilot breaks funding (116) | major | Minimum content first; pilot cap 55 (b47:849) | 7.2 minimum 4 complete pairs, pre-pilot x 2 fallback (625-626) | open: b82 marks it answered, but 13.R5 (steer.md:2034) rejects this exact fallback |
| M4 T cost arithmetic (128) | major | Recomputed 2.466 (b47:850) | Mid prices kept as illustration only; [lead] distributions replace them (4.5, 378-389) | superseded |
| M5 unequal check opportunities (135) | major | At most 2 checks per attempt per arm; one call per turn (b47:851) | Parallel calls off (E6); byte-equality recorded (2.2, 123-124); contrast labelled (2.2, 121-123) | partial: maximum checks per arm no longer stated; accepted-draft asymmetry remains (b82 M1, M2); [engineering confirms] E6 |
| M6 post-seal exclusion (149) | major | Audits before main set (b47:852) | 4.3 (351-353), 6.6 (580-581) | answered |
| M7 model-caused timeouts (158) | major | No streamed token or end before bound B (b47:853) | Classifier with bound B tested on planted logs (6.7, 589-592) | answered (the "no streamed token" branch dropped; acceptable per b82) |
| M8 guard picker rule (169) | major | Fallback rule written (b47:854) | Guards leave the endpoint (5.2, 445-446) | moot |
| M9 private commit weak (178) | major | Public sha256; reviewer before freeze (b47:855) | 1.2 (61-65) | answered in text; pending owner 2 and 10 |
| M10 process fields leak (186) | major | Operator-field list; L47 extended (b47:856) | 2.9 (239-244), 11.3 L47 (721-724) | answered |
| m1 C not in post-pilot list (200) | minor | Added (b47:857) | 7.3 (639-640), 12 item 13 | answered |
| m2 start vs funding rule (202) | minor | One rule from u_a (b47:858) | 4.7 (406-408) | answered as b54 asked; 13.R5 X8 (steer.md:2079) reopens the reconciliation of u sums and C (R5-19, R5-20) |
| m3 cache order (205) | minor | Booked uncached-equivalent (b47:859) | 3.1 (254) | answered |
| m4 pilot SD noisy (208) | minor | 80% upper SD limit (b47:860) | Cost-only n; no SD | moot |
| m5 retest vs paired SD (211) | minor | Computation given (b47:861) | No retest | moot |
| m6 analysed n low (213) | minor | Labelled below minimum (b47:862) | 6.3 (517-518) | answered |
| m7 `--tool-turns` fork (215) | minor | Fixed at freeze from mock run (b47:863) | 2.3 (153-155) | answered in text; [engineering confirms] E5 |
| m8 seed control (217) | minor | Listed route choices (b47:864) | 4.4 (362-363) | answered in text; [engineering confirms] E17 |
| m9 pilot vs main overlap (220) | minor | A1 between sets (b47:865) | 4.3 (348) | answered |
| m10 two-arm abstract (222) | minor | Two-arm versions written (b47:866) | Two arms throughout; 6.4 (520-523) | answered |
| m11 descriptive comparisons (224) | minor | No claim; post hoc label (b47:867) | 5.5 (478) | answered |
| m12 driver-fault reruns (226) | minor | One rerun after deviation entry (b47:868) | 4.7 (412-413), 6.7 (596-597) | answered |
| m13 z in footnote (228) | minor | t-based n added (b47:869) | No confirmatory footnote | moot |

Counts: answered 13 (M1, M2, M6, M7, M10, m1, m2, m3, m6, m9, m10, m11, m12); answered in text with an open
engineering or owner dependency 4 (B2, M9, m7, m8); partial or open 3 (B1, M3, M5); moot or superseded 5 (M4, M8, m4,
m5, m13). Total 25. Open blocker-level: B1 in part.

RP-190 asks that "every red-team finding" is dispositioned. A second red team now exists for v3: b82 (1 blocker X1, 9
majors, 13 minors; b82:12). No file found on research/paper dispositions b82's findings (a `git grep` for "b82" finds
only b27/README.md, b83-t6-ready-drafts.md and rev01-link-ledger.csv). That is open.

### 3.5 Checklist against the R19-28 acceptance words

| Acceptance word | Where b75 meets it | Met now? |
|---|---|---|
| "All §4 requirements" | Tables 3.1-3.2: 40 + 14 items; table 3.3: 28 13.R5 qualifications | No. Of the 54 §4 items: 33 met in draft (many still need an owner answer or [engineering confirms]), 4 pending owner only, 2 [engineering confirms] only, 11 partial, 4 gap (T-35, T-36, BS-08, BS-09). Of the 28 13.R5 items: 10 met in draft, 1 pending owner, 7 partial, 10 gap |
| "exact arms" | 2.1-2.4 | Partial: two arms are defined; the tool set (V3-2) and model/effort (owner 6) are not fixed, and 13.R5 prefers the other tool set |
| "endpoints" | 5.2-5.5 | Partial: Q1-Q10 defined; Q9 and Q10 conflict with 13.R5; Q11 (MG-1141) not integrated; tables Q7/Q8/Q9 not frozen |
| "coding" | 5.2 (Q = 1 only if all ten hold), 6.1 cell labels e-h, 6.3 missing coding, 6.7 provider-side classifier | Partial: outcome coding is defined; Q10 origin coding (13.R5) and coded arm labels are missing |
| "missingness" | 6.3 (511-518), 6.6 (578-585) | Met in draft |
| "costs" | 3 (248-313), 4.5-4.6 (365-400) | Partial: counting rules are complete; the n rule, contingency use, retry ceiling and pilot fallback conflict with 13.R5 §6 |
| "blockers" | 11.1-11.2 (677-717), 13 (746-761) | Partial: engineering blockers and owner markers are listed; T6/X06, the evidence-build record and venue are not |
| "not sealed or activated" | Header lines 3-6: "freezes, registers, seals, draws and spends nothing" | Met. b75 is a draft for owner decision; 12 (728-744) is all unticked |

---

## 4. Sources

| Source | Lines used | Commit |
|---|---|---|
| steer.md (scratch copy of origin/round8/integ) | 769-793 (13.R3 §4), 830 and 834 (R19-28, R19-32), 861-865 (H1-H5), 1998-2042 (13.R5 §4-§6), 2068-2090 (13.R5 §9) | `6fad041ef` |
| `agents-1210b/b75-study400-design-v3.md` | whole file, 1-803 | `9af7b329b` |
| `agents-1210b/b47-study400-prereg-draft.md` | 7-14 (status), 710-735 (10.1), 836-881 (§14) | `eb3e521dd` |
| `agents-1210b/b54-prereg-redteam.md` | 10, 56-228 | `9dd0556c9` |
| `agents-1210b/b82-v3-redteam.md` | 12, 75-87 (X1), 221-246 (M8), 326-356 (§6) | `71b88733b` |
| `agents-1210b/b70/part-5-7-8-9-11.md` | 76, 80, 99 | `631eb6157` |
| `agents-1210b/b70/part-4-study400-verdict.md` | 309-349 (§10-§11) | `631eb6157` |
| `agents-1210b/b42-owner-decision-packet.md` | 24-50 (summary table) | `0bde4ae8d` |
| `agents-1210b/b11-newcombe-method10-check.md` | 1-15 (verdict on method 10 vs published rows) | `ae0957488` |
| `agents-1210b/b81-mg1141-1142-acceptance.md` | 1-30 (code facts for Q11/MG-1141) | `375d33afd` |
| `rulings-2026-12-10.md` | §70 (1276-1295) only | `b0fea36ea` |

## 5. Acceptance check

Honest verdict: **partial.**

Met now:

- "not sealed or activated": b75 is an unfrozen draft (b75:3-6).
- "missingness": b75 6.3 and 6.6 cover unstarted rows, worst and best bounds, low analysed n and exclusions.
- 33 of 54 single §4 rules on arms, matching, primary structure, analysis method and stopping are written in the
  draft (tables 3.1-3.2).

Not met now:

- Several 13.R5 corrections are not in b75: tool-set choice (R5-15), Q9 (R5-03), Q10 origin classes and Q11
  (R5-04), byte-identity scope (R5-07), ceiling-curve exactness (R5-13), guaranteed-n rule (R5-19), contingency use
  (R5-20), retry allowance (R5-21), pilot statuses (R5-22), owner acceptance for n 60-90 (R5-26).
- §4 "Before spend" items T6/X06 (BS-09), the funding amendment (BS-08), the engineering certificate (BS-10) and venue
  rules (BS-11) are absent or partial.
- Twelve owner markers are open (b75 §13, 746-761). All 19 [engineering confirms] items are open (b75 §11.2).
- RP-190 also asks for "protocol frozen in its own file" and "every red-team finding dispositioned". b54 is 20 of 25
  closed or moot; b82's 23 findings have no disposition file.

## 6. What remains

Before T6, research can do at $0 (not blocked):

1. A v4 draft of b75 that applies the 13.R5 corrections above, or states for each why not. It must still not seal.
2. A dispositions record for b82's 23 findings.
3. Rewrite Q9 as a scoped leakage check and Q10 with the four origin classes; decide Q11 vs Q10 (b82 M8).
4. Draft the prospective funding amendment text (supersession of `study400-funding-triggers.md` and amendments
   001-004, withdrawal of the 003 and 005 drafts; b70 part 4 §10 item 1, part-4:313).

Before T6, blocked on the owner: b42 decisions 1, 2, 3, 6, 7, 8, 9, 10, 11 and V3-1, V3-2, V3-3 (b75:750-761); the
n 60-90 acceptance (R5-26); a reviewer's name; a venue/publication decision. Note b42 decisions 1 and 7 recommend
three arms and no song context (b42:28, 34), while b75 recommends two arms and inlined song facts; the owner packet
should show the current recommendation.

Before T6, blocked on engineering: the 19 items E1-E19 (b75:696-714); the lead's census and adapter estimate for the
curated tool set (steer.md:2019); id allocation for FS-A..FS-D and NE5''..NE7'' (b75:690).

After T6 and X06: Round 8 merges into main through gates (CLAUDE.md freeze transition); MG-1101, MG-1127, MG-1128,
MG-1133, MG-1134, MG-1078/1079 and the FS/NE rows recorded pass on a named study build; the $0 pre-pilot; then the
freeze checklist of b75 §12 (728-744). None of these is a pass today, and this note infers none.
