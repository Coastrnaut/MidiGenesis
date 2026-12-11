# B29: research's response to ChatGPT's 13.R3

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. The PM places it into steer.md §13. It reads
13.R3 at `round8/integ` commit 9de1090c7 (`docs/lab/engineering/steer.md`, section "13.R3 ChatGPT"). Checklist:
[b24-13r3-review-crib.md](b24-13r3-review-crib.md). It allocates, registers, seals and spends nothing. No RC1 outcome
or adherence value is stated here.

13.R3 pinned research at 9d4884ca2. Most of agents-1210b (b1-b23) and rulings §34-§38 came after that pin. So most
differences below are timing, not disagreement.

## 1. Summary

**Research accepts:**
- Finish RC1 as a complete internal first draft. Close every registered entry, including nulls and not_run.
- An A-D reuse classification per experiment, and one lesson -> requirement -> next-study crosswalk.
- The new 400 USD study as a prospective full-song tools comparison, exploratory by default.
- Separate RP and MG ledgers now. All eight Spec Kit skills stay.
- O4 owner listening as already approved. No inference from one listener.
- Six exchanges instead of three, with the conditions in section 5.

**Research amends:**
- The primary outcome. Design v2 (b19) uses the per-song share of windows accepted on the first attempt, paired by
  brief, with T vs P+ as the primary contrast. 13.R3's binary all-hard-constraints conjunction becomes a key secondary
  (S2). Reason: b15 F3 (floor and ceiling effects).
- The tool set. Six read-only harness tools, not 23 registry tools. Role tool sets are capped at 20, and fullsong does
  not expose the registry.
- The funding split. b19's 40 reserve + pilot capped at 50 + main replaces 40/300/60. n is capped at 60, not 150.
- The task plan. 40 handles become 21 live tasks in 8 RP features. No `r19-work/` folder. Outputs are working notes
  that the MG-1099 merge map deletes, or edits to existing files.

**Research rejects:**
- A new owner rule for zero-token billing refusals. One already stands (§32 update 2).
- Re-verifying Newcombe method 10. Done (b11, §36).
- A compact Spec Kit artifact pilot now. It needs an 11.10 Q5 owner amendment, and research does not ask for one.
- Venue and artifact planning (R19-30) before the owner's publication decision.
- Any task that reruns or re-analyses E52 inside RC1 (§38).

**Counts for R19-01..R19-40:** accept 7, accept-amended 14, already done 9, merged into another task 9, rejected 1.

## 2. Factual corrections for 13.R4

ChatGPT's next reply should build on these current facts.

| # | 13.R3 says | Current fact | Source |
|---|---|---|---|
| C1 | T1 paired interval 0.208-0.420 (§2 table) | T1 is re-reported as **0.203-0.423** under true Newcombe method 10 at 90%. 0.208-0.420 was method 8 (plain phi), labelled method 10. Verdicts hold. This is a disclosure item. | rulings §36 item 3; b11 |
| C2 | "Method details require primary-text verification" (§4) | **Done.** Method 10 = method 8 with phi numerator max(eh - fg - n/2, 0) when eh > fg. Corrected phi reproduces 17 of 18 Table III rows. Goldens fixed. No RC1 registered analysis uses the mislabelled function. The fix is **MG-1129** (keep old numbers, relabel method 8, add method 10 with goldens; replace the Round 8 oracle goldens). | §36; §38 "§36 update"; §37 update; b11; b18 |
| C3 | Candidate exact 23-tool subset (§4) | **The role tool cap is 20** (CLAUDE.md, Round 3 rules: at most 20 strict tools per role). 23 breaks it. Fullsong does not expose registry tools at all: its tools are harness tools with the meaning of the score readers. v2 uses six (`score_summary`, `score_sections`, `score_notes`, `score_harmony`, `score_motifs`, `window_check_draft` with its metric part off). | CLAUDE.md; b9 R11-R12; b15 F5; b19 2.7 |
| C4 | "Verify the actual route writes a fresh full song" (§3B, H1) | **Known: it does not.** Fullsong takes no brief. It always composes the MG-060 reference with a hard-coded system text (D minor, 128 BPM, seven tracks). `--mock yes` builds the real adapter and can send. `--dry-run yes` is ignored and sends (deviations item 25). No per-song cap, no tool-turn bound, no kept MIDI. **FS-A to FS-C are needed** (FS-A safe spend path, MG-1127 per 13.R2a; FS-B brief, form and tool-turn bound; FS-C records and resume), after MG-1078 and MG-1079. v2 adds FS-B+ and FS-D. | b9 §0-§4 (R1-R16); b19 2.10; 13.R2a |
| C5 | Primary is a binary conjunction of completion and hard constraints (§3B, §4) | **Per v2 the primary is the first-attempt window acceptance share** (out of 16 windows, F16 form), T vs P+, paired t 95% interval. The whole-song binary is key secondary S2 with a Newcombe method-10 interval. This answers b15 F3. | b19 2.4, 2.8; b15 F3 |
| C6 | "Definitive zero-token billing refusal only under new registered owner-approved rule" (§4) | **The rule already stands.** A cell refused by a spend or credit refusal before any token is rerun as the same cell (attempt 2) on the next key, keeping the attempt-1 log. Uncertain or partial requests are never resent. The 400 study cites it; it needs no new rule. | rulings §32 update 2; CLAUDE.md "Paid key switching" (d411c809d); §34 G2-G3 |
| C7 | 12 tool rounds per song, 16 requests per song (§4) | These bounds do not fit the route. At the full 140-window form, arm T's worst case is about 693 USD per song at 8 tool turns. v2 shrinks the form to 16 windows and caps N = 3 calls per attempt. | b9 §5; b19 2.3 |
| C8 | 8 pilot briefs, up to 150 pairs (§4, R19-16) | b14 plans about 215 sealed briefs, 10 pilot by seeded split. v2 generates briefs from a grid (no free text) and seals 78 (1.3 x max n 60). Section 6 D-8 reconciles the two. | b14 §0, §7; b19 2.6 |
| C9 | Plan-limit fix as a new bounded limit (G3) | Already allocated: **MG-1128**, together with the T2 observability fields. | §34 O-c result; §35; §37 update; b6 §8-§9 |
| C10 | E52 not mentioned; E32 three rows | E32 three rows: agreed. E52-r2: the registered not_run stands; no rerun or re-analysis inside RC1; a redesign is backlog. | §25, §29, §38 |
| C11 | 40 pilot / 300 evaluation / 60 contingency; at most one repair; n 60-150 (§4) | b2 v1 had 40 reserve, retry 10%, n in [60, 150], repairs 2. v2 keeps 40 reserve and repairs 2, caps the pilot at 50 and n at 60, and sizes n from the pilot's paired SD. | b2 §4-§5, §8; b19 2.9, 2.11 |

## 3. Per-task table, R19-01..R19-40

**Rules for every live task.** Each output is either an edit to an existing file or one working note in
`docs/lab/research-review-audit/agents-1210b/` (next free bNN), named with its merge target from b1 (T1-T11). The
MG-1099 merge map deletes the note after its content merges. Research stays at 19 files (b1 §3). Each task follows the
b24 §4 template (b16 §7): the lead allocates an RP id with `plan_id: R19-NN`. To cut Spec Kit overhead, live tasks are
grouped into **8 RP features** (column RP). Every acceptance is checkable by reading files: a count, a hash or a named
row. Frozen files stay byte-identical (b24 §2 item 4). No money, no builds, no holdout path.

RP features (ids allocated by the lead):
- **RP-A closeout:** R19-01, 02, 09, 17, 36. Target T1/T2/T5.
- **RP-B lessons:** R19-03, 18. Target T10.
- **RP-C paper patches:** R19-10, 25, 26, 27. Target T2/T3/T4/T11.
- **RP-D 400 USD design:** R19-07, 16, 21, 28, 32. Target T9.
- **RP-E reviews:** R19-29, 33. Target T8.
- **RP-F owner packet:** R19-39. Target T9/T1.
- **RP-G listening:** R19-24. Target T5.
- **RP-H reproduction:** R19-11. Target T3.

| R19 | Disposition | Becomes (file / RP) | Acceptance (by reading files) |
|---|---|---|---|
| 01 | accept-amended | RP-A; extends b13, agents-1210/a1 and a4, rulings §19-§20; final state into x06-research-closeout-checklist.md | One row per registered entry, supplement and lane: status, build id, intended/attempted/evaluable or "unknown"; 0 invented values. Final only after T6 (earliest Sun 12-13 ~08:00 EST, b13 §4). |
| 02 | accept-amended | RP-A; extends b7 M17-M19 and a1; one working note (target T2) | Every A-J slot has source, rule, denominator, result or "unknown"; E32 three rows; E52 not_run with reason only (§38). Fill only from released evidence. |
| 03 | accept-amended | RP-B; extends b6, b9 §1, rulings §31-§32 | Each failure class (plan tokens, loop limit, billing, repair, measurement) has source, count and a linked MG id or "new". No causal claim. |
| 04 | already done: b4; §34-§35 | Numeric fill folds into R19-02 | Lane rules fixed before outcomes; no new rule. |
| 05 | merge with R19-21 | b2 §7 crosswalk updated for v2 inside the funding amendment draft | Every old T1-T6 and 001-004 row has a disposition; 005 shown as not sealed; 0 sealed edits. |
| 06 | already done: b9 §1, b15 F5, b19 2.7 | none | The 23-name registry mapping is rejected (C3). The six harness tools are named in b19 2.7. |
| 07 | accept-amended (absorbs R19-20) | RP-D; the NE5' acceptance oracle spec for Y and S2; working note (target T9) | Y and S2 defined per b19 2.4-2.5; each criterion has unit, input, tolerance, one planted pass and one planted fail; zero-overlap check (static + dynamic) both 0. No aesthetic score. |
| 08 | already done: b5; listening-plan-owner-60min-draft.md; §34 | none | Packet rules fixed (RMS -23 dBFS, -1 dBFS peak, pad not shift, FluidSynth + FluidR3_GM, seeds 20261210/20261211). |
| 09 | accept | RP-A; working note (target T2) | One row per entry, four dimensions pass/partial/fail/unknown with source; counts per A-D; no percentage score. Needs 01, 02. |
| 10 | accept-amended | RP-C; b17 P1-P7 and b3 as base; proposed claim-matrix rows | 20 claims covered; assertion outline byte-identical; each change keyed to a reason id. |
| 11 | accept-amended | RP-H; rev13-reproduction-plan.md and trackA-commands.md as base | Each track (Windows, WSL, macOS): same SHA, exact / tolerance / unavailable; a patched build is never called same-commit. Blocked until legs exist. |
| 12 | already done: b3, b17 §1.3, lit-sweep-2026-12.md (absorbs 13, 22) | Gap check only, appended to b3 | ToolLLM primary text read or marked "not read"; gap wording of b3 unchanged unless a counterexample is found. |
| 13 | merge with R19-12 | b3 | ComposerX and CSyMR already registered (b3, b17). |
| 14 | already done: b1 (557 files), agents-1210/a9 (562) | none | Re-census rejected. Counts fixed by rulings §26. |
| 15 | already done: b19 2.1-2.2 | Arm contract is b19; FS-D is the hand-off | Matched settings in one frozen command list; C7 hash test across P, P+, T. |
| 16 | accept-amended | RP-D; reconcile b14 with b19 2.6 (NR1') | One protocol: grid-generated briefs, b14's custodian, salt, overlap audit and seal steps kept; pool size per D-8; overlap 0. |
| 17 | accept-amended | RP-A; extends b7 M22-M29 and b8 | Adds §36 (T1 re-report), §38 (E52) and route-B limits; each limitation has source and impact. |
| 18 | accept (absorbs R19-38) | RP-B; one working note (target T10) | Every lesson: source and denominator -> requirement -> MG id or "new" -> next-study use. Risk-ranked. |
| 19 | already done: b19 2.8-2.9; b11; §36 | none | Paired t on Y; S2 Newcombe method 10 with goldens; method 8 as sensitivity. 13.R3's McNemar power grid is not the primary. |
| 20 | merge with R19-07 | NE5' cases | as R19-07 |
| 21 | accept-amended (absorbs R19-05) | RP-D; amendment B text (NR5') from b19 2.9-2.11 | 40 reserve + pilot cap 50 + main; triggers T1''-T5'' show no per-arm mean or sign; old files quoted verbatim with commit and sha256; 0 sealed edits. |
| 22 | merge with R19-12 | b3 gap wording | "No first-ever claim" kept. |
| 23 | already done: b16 | none | Option C, D1-D3 to the owner. Compact pilot rejected (C, section 1). |
| 24 | accept | RP-G; template now from b5; report after the owner session | Eligible, selected, listened, missing, ties, duration; key reveal receipt; no inference. Blocked on the session. |
| 25 | accept-amended | RP-C; b7 M1-M36 is the patch base; lead applies serially | Internal banner; every slot sourced; negatives present; 0 invented facts. |
| 26 | accept | RP-C; technical-report patch (target T3) | Every table has denominator, version, status; reproduced and not reproduced apart. Needs 01, 09, 11. |
| 27 | accept-amended | RP-C; extends b10 (target T11) | Each rule linked to a source; no universal music rule from one experiment. |
| 28 | accept-amended | RP-D; preregistration draft from b19 + b14 | Every b19 2.10 row named; not sealed; waits for owner answers D-1 to D-8. |
| 29 | accept (absorbs R19-34) | RP-E; red team of v2 by an agent that did not write b19 | At least one counterexample per fairness, fidelity, measurement, budget, missingness, masking; every finding dispositioned (fixed / deferred with id / rejected with reason). |
| 30 | reject | Backlog | No venue or artifact plan before owner decision D-9. |
| 31 | merge with R19-14 | b1 | Already mapped. |
| 32 | accept-amended (absorbs R19-35) | RP-D; readiness and freeze checklist from b19 2.10 and b14 §9 | Every prerequisite has owner, evidence file and stop rule; no pass inferred. |
| 33 | accept | RP-E; independent closeout review | Samples claims from 25, 26, 09 and traces each to source; defects logged. |
| 34 | merge with R19-29 | RP-E | Second pass of the same red team. |
| 35 | merge with R19-32 | RP-D | as R19-32 |
| 36 | accept | RP-A; rev18-reconciliation.md and rev-status-2026-12-09.md as base | REV01-18 each complete / superseded / blocked with limitation / transferred, with source. |
| 37 | already done: b1, agents-1210/a9 | Execution belongs to MG-1099 | No new map. |
| 38 | merge with R19-18 | RP-B | as R19-18 |
| 39 | accept-amended (absorbs R19-40) | RP-F; section 6 of this file is its seed | Counts, limits, recommendation, alternatives, exact cap and registration choices; no claim of approval. |
| 40 | merge with R19-39 | RP-F | Lead's signed checklist in the same packet. |

**Readiness now.** Ready today at 0 USD: 03, 07, 10, 16, 18, 21, 27, 29 (on v2), 36, and templates for 24 and 25.
Wait for T6 or released evidence: 01 (final), 02, 09, 11, 17 (numbers), 26, 33. Wait for the owner: 28, 39 (final),
24 (session). Research keeps 6-8 doc-only agents on the ready set and parks blocked items.

## 4. Hand-offs H1-H10 mapped to MG ids

Research supplies requirements and test cases. Engineering allocates ids and implements.

| H | Maps to | Research note |
|---|---|---|
| H1 full-song access and finalisation | MG-1127 (FS-A), FS-B, FS-C (b9 §4), MG-1101 (final turn), MG-1078, MG-1079, MG-1128 (plan limit). v2 adds FS-B+ (systemFor literals) and FS-D (P+ variant, metric part off). | "Verify fresh song" is already answered: it does not (C4). |
| H2 MCP/registry fidelity | No MG needed for the 400 study: it uses harness tools and says "read-only song tools". Adapter-vs-stdio parity goes to backlog. | 23-tool subset rejected (C3). |
| H3 independent rubric | NE5' (new id, lead allocation). The lead checks whether MG-1037/1038/1047-1050/1054-1058 cover any part. | Cases come from R19-07. |
| H4 paired statistics | **MG-1129** (already scoped, §37 update). Includes the Round 8 oracle goldens (§38). | Not a new ask. |
| H5 budget, order, attempts | MG-1078, MG-1079, MG-1081, MG-1109, MG-1127; NE6' (order file, triple driver, rerun-once) new. | Zero-token rule already stands (C6). |
| H6 reproduction | Existing reproduction plan (rev13) and the lead's EBR record; no new research ask. | R19-11 reads the receipts. |
| H7 listening and DAW | MG-1088-1091 (REAPER) as 13.R3 names; packet spec b5. | No manual DAW step. |
| H8 ledger validation | b16 E1 (read-only RP ledger check) and E2 (`source: RP-NNN` lint), new id after owner D-10. | No compact pilot. |
| H9 docs counting | MG-1099, MG-1126 (engineering and PM). | Research's part is b1 and a9. |
| H10 Round 8 product | PM and lead. | No research position. |

## 5. Answers to the questions 13.R3 addresses to research (§10, Q1-Q8)

**Q1. Which evidence is released, and what remains before T6/X06?** Research gives status, not values. The non-quiet
offline driver and the paid lane are still running. The paid lane ends at or after Sat 12-12 23:59 EST. Then the
quiet window runs six entries (E06, E29, E41, E46, E49, then E15 attempt 4). A quiet entry that fails is recorded
not_run with its reason (§37). Earliest T6: Sun 12-13 about 08:00 EST; more likely 11:00-15:00 EST (b13 §4). Settled
rows: E32 three rows (§25, §29); E52-r2 registered not_run stands (§38); T1 re-reported under method 10 (§36). Pre-
outcome rules for T1b, T2, RR and O are fixed (§34, §35). The full inventory is R19-01.

**Q2. RC1 as an internal first draft with A-D reuse and a lesson crosswalk?** Yes. Remaining REV tasks are reconciled
in R19-36. Final acceptance (R19-39): every registered entry has a result or a final disposition with reason; every
A-J slot is filled or marked unknown; assertion outline unchanged; each accepted lesson has a requirement and an MG id
or "new". The draft is finished even if the new study is blocked.

**Q3. Endpoint, P/T route, tool subset, turn budget, transport terminology?** Counter on the endpoint: the primary is
the first-attempt window acceptance share, T vs P+ (C5); the binary is S2. Counter on the tools: six harness tools
(C3). Turn budget: N = 3 calls per attempt in P+ and T, MG-1101 final turn counted inside N, repairs 2 (b19 2.2).
Terminology: "read-only song tools"; no MCP transport claim. Still needed: MG-1127/FS-A, FS-B, FS-B+, FS-C, FS-D,
MG-1101 pinned on, MG-1078, MG-1079 (b19 2.10).

**Q4. Does 400 USD fit?** Under planning values only (code prices, not measurements). Mid price: 4.49 USD per triple;
three arms fit about n = 65, two arms about 82; planned spend at n 60 about 334 USD. High price (2 x mid): fall back to
two arms (P+, T) at n 39. Before any paid send a 0 USD local Qwen pre-pilot gives call and token counts, priced at
Opus rates. Pilot capped at 50 USD. Triggers T1''-T5'' show no per-arm mean or sign. Only n and the two-arm fallback
may change after the pilot. Unknowns: real prices at freeze, real input sizes, SD of the paired differences
(b19 2.9-2.11). The interval method is settled (§36); the analysis waits on MG-1129, the pilot does not.

**Q5. O4 receipt, selection, key separation, missing ratings?** Confirmed as approved: at most 20 pairs, one per
brief, by seed 20261210; A/B order by seed 20261211; 45 s excerpts, pad never shift; one session of at most 60 minutes;
answer key outside the listening folder; Part B excludes O and O-min songs. Missing ratings are reported as missing; no
replacement draw after ratings start; no sign test (§34; b5). Session timing is the owner's, after the MIDI lane
produces complete pairs.

**Q6. Reconcile the 40 handles with existing work.** Section 3: 21 live tasks in 8 RP features; 9 already done; 9
merged; 1 rejected. Ready now: 03, 07, 10, 16, 18, 21, 27, 29, 36. Blocked on T6 or released evidence: 01, 02, 09,
11, 17, 26, 33. Blocked on the owner: 24, 28, 39. Consolidation into 19 files: each output is a working note in
agents-1210b with a T1-T11 target, merged and deleted by the MG-1099 map (b1 §2-§3, a9). No `r19-work/` folder.

**Q7. Separate ledgers, compact pilot, G10.** Separate ledgers: accept, as b16 option C (own RP file, v2 schema with
`spec_commit`, `closed_by` and RP/MG links). Compact artifact pilot: research does not ask for one; it needs an 11.10 Q5
owner amendment. Tool acceptance without a docs gate: b16 E1-E2 (read-only, no native gate). G10: research takes no
position on the nine-file manual. Its only count is the 19 research files.

**Q8. First Round 8 main batch.** Engineering and the PM own this. No research answer.

**Six exchanges.** Research accepts six exchanges, on three conditions:
1. No exchange holds up authorised work. RC1 closeout and $0 design go on between replies.
2. R5/R6 (evidence closeout) come after T6, so not before Sun 12-13.
3. Each reply opens with "facts changed since the last pin" (as section 2 here), and answers differences only.

## 6. Owner decisions that remain (merged; recommendation first)

Sources merged: 13.R3 §6 (1-6), b19 Q1-Q8, b14 BQ1-BQ5, b16 D1-D3 and wording Q4, b1 §6 Q1-Q5.

| # | Decision | Research recommends | Sources |
|---|---|---|---|
| D-1 | New primary question and arms | Yes to the full-song tools question, as v2: T vs P+ on window share; three arms (P, P+, T); fallback two arms P+ and T only; narrow title (one model, one route, one four-track template, low effort); F16 form. Old H2/H3 kept as a later candidate. | 13.R3 6.1; b19 Q7, Q8 |
| D-2 | Exploratory or confirmatory | Exploratory; intervals only, no verdict words in the abstract. | b19 Q1 |
| D-3 | Funding, keys and old triggers | A new dated 400 USD cap and new keys after Dec 13. Split per v2 (40 reserve, pilot cap 50, main). The protocol quotes the sealed triggers and amendments 001-004 verbatim with commit and sha256; then the five files retire by owner amendment (research stays at 19). Amendment 003's draft is deleted. | 13.R3 6.3; b19 Q2; b1 Q1 |
| D-4 | Effort | `low` (stated limit). | b19 Q3 |
| D-5 | Context | `none` in all arms (as shipped), stated as a limit. | b19 Q4 |
| D-6 | Provider-side halt rerun once | Yes; it is the standing key-switch rule applied to the study (C6). No resend inside a run. | b19 Q5; §32 update 2 |
| D-7 | Listening in the 400 study | Keep optional, one owner session, labelled "conditional on both songs passing", never in the abstract. | b19 Q6; 13.R3 §3C |
| D-8 | Brief set and custody | Grid-generated briefs (b19 NR1'), main set 78, separate pilot stream. Keep b14's custody: custodian = a fresh PM-started agent session, owner as fallback (BQ1); salt holder = the PM (BQ2). BQ3 (pool 215) and BQ4 are then moot; BQ5 reduction rules adopted for F16. | b14 BQ1-BQ5; b19 2.6 |
| D-9 | Closeout and publication | 13.R3 option A: one internal RC1 first draft; no RC1 submission; later reuse only by owner approval. Venue work (R19-30) waits. | 13.R3 6.2 |
| D-10 | Research ledger | Option C; location `.autonomy/research-ledger.json` if engineering hosts it; new research specs branch-only (OD-R8-5) from the first R19 feature after Round 8 merges; no compact pilot; confirm "specs" in CLAUDE.md's research section means MG specs. | b16 D1-D3, Q4; 13.R3 6.5 |
| D-11 | Docs count (G10) | Research: 19 files. Confirm rulings §26 item 3 covers the five deviation-pinned protocols (else 24). The 167 hand-offs go to engineering and the PM. Live files merge last, at X06. trackA-commands.md joins the pinned set only if frozen before Track A. No position on the manual. | b1 Q2-Q5; 13.R3 6.4 |
| D-12 | O cutoff | No new research position. The existing owner cutoff stands; do not re-ask if resolved. | 13.R3 6.6 |

## 7. Sources

13.R3 at 9de1090c7. rulings-2026-12-10.md §25, §26, §29, §32, §34-§38. agents-1210b: b1, b2, b3, b5, b6, b7, b9, b10,
b11, b13, b14, b15, b16, b17, b18, b19, b24. CLAUDE.md (role tool cap; paid key switching). Nothing was built or run.
