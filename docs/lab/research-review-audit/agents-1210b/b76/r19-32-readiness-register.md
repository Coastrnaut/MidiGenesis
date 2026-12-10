# B76 / R19-32: readiness register and engineering acceptance crosswalk for the 400 USD study

**Refresh 2026-12-10 against b87 v4.** First written against v3 (`b75-study400-design-v3.md`, `9af7b329b`; first
version in `bfca31c9d`). This refresh adds 16 rows: v4's owner markers V4-1..V4-4 (O-18..O-21), v4's new engineering
items E20-E24 (E-30..E-34; note that register ids E-nn are not v4's E numbers), the five new requirements of the
research lead's 13.R6 answer (`b85-r6-research-input.md`, `a86fccf20`): a per-song ceiling layer (E-35), a booked
uncached-equivalent USD counter (E-36), the 0 USD feasibility phase (L-13), the GEN census (E-37) and the Q9
generator-tool screen (E-38), plus the raw answer and tool-result log R6 5.0 needs for Q10 (E-39) and a v5 draft row
(R-29). Rows whose rule text now exists in v4 (`b87-study400-design-v4.md`, `96bdb808e`) or in R6 moved from open to
drafted: R-06, R-07, R-08, R-17, R-18, R-19, R-20, R-22, R-23. Row text that v4 changed is updated in place, with v4
line numbers. New totals: **102 rows: owner 21, lead 13, engineering 39, research 29; open 59, drafted 18, blocked 25,
moot 0, pass 0** (section 3.3). The v4-vs-13.R5/R6 conflicts are in `agents-1210b/b89-v4-vs-r5-conflicts.md`.

Date: 2026-12-10 (EST). Doc-only research agent. This is a register of prerequisites. It records no pass. It freezes,
seals, registers and spends nothing. Nothing was built or run. Only this file was edited in the refresh. No RC1
outcome, result field, cells status, RC1 result file or rulings §55 was read, and none is stated here.

---

## 1. Item text

R19-32, from steer.md 13.R3 §5 (steer.md:834, copy of origin/round8/integ at `6fad041ef`):

- Title: "Readiness register and engineering acceptance crosswalk."
- Acceptance: "Every owner/engineering/research prerequisite assigned, exact evidence and stop condition; no pass
  inferred."
- Dependencies: R19-05, 18, 20, 21; handoffs H1-H9 (steer.md:861-869).

Research disposition: "extend RP (RP-190, audit-proposed)". Sources named there: b22's critical path, b40's 9 flagged
lessons and b19 2.10. RP-190's acceptance asks for a "readiness tracker with no open prerequisite"
(b70/part-5-7-8-9-11.md:80, `631eb6157`). R19-35 (freeze checklist) is folded in as a duplicate (same file, line 83).

## 2. What was done

1. Merged the prerequisite lists of b75 §11.1 (rows that block the pilot), §11.2 (E1-E19), §12 (freeze checklist) and
   §13 (owner markers); b40 §6.6 (9 flagged lessons) and §7; b22 (E) and its critical path; b19 2.10. Added the
   13.R3 "Before spend" items (steer.md:793) and the 13.R5 corrections (steer.md:1998-2042) that create new
   prerequisites.
2. Removed duplicates. Where one row closes several source items, the source column names all of them. b75 E1, E8,
   E9, E12, E16 and E18 fold into MG or FS rows; b40 L40 folds into NE7'', L47 into NE6'', L39 into the hash-test row.
3. Gave each row one owner side, the evidence that closes it, the stop condition, and the current state.

State words: **open** (nothing that closes it exists), **drafted** (a rule is written in a draft but not checked or
recorded), **blocked on X** (cannot close until X), **moot** (not needed if v3 is adopted). No row is "pass": I found no
recorded source that proves any of them on a study build.

Gate column: **F** = blocks the protocol freeze; **P** = blocks the first paid pilot send; **M** = blocks opening the
main set; **A** = blocks the analysis only; **opt** = only needed for an optional part.

---

## 3. Findings tables

### 3.1 Register

Owner side "lead" means the engineering lead session acting as coordinator (ids, merges, runs, custodian sessions).
"Engineering" means product or tooling work with an MG or FS/NE row.

| Id | Prerequisite | Side | Exact evidence that closes it | Stop condition (gate) | Current state | Source |
|---|---|---|---|---|---|---|
| O-01 | Main question and arms: two arms T vs P+ (P only as a 0 USD Qwen side table) | owner | Owner's words with EST time, quoted in the amendment and protocol | No freeze (F) | open; b42 recommends three arms, b75 two | b42:28; b75:750; b22 PB-53, path step 2; steer.md:850 |
| O-02 | Label (exploratory), registration form (public sha256 before pilot), reviewer before freeze | owner | Owner's words with EST time | No freeze (F) | open | b42:29; b75:751; steer.md:793 |
| O-03 | Custodian session, salt holder, pool size (about 215) | owner | Owner's words with EST time | No brief writing or seal (F) | open | b42:30; b75:752; b22 PB-55, PB-F07 |
| O-04 | Model id and effort | owner | Owner's words; id written in the protocol | No freeze (F) | open | b42:33; b75:753; steer.md:771 |
| O-05 | Song facts given to both arms (inlined) vs none; v4 redefines it as 7a (inline `score_summary` and `score_sections`, fixed field list) or 7b (inline all five readers) | owner | Owner's words | No freeze (F) | open; b42 recommends "none", v4 recommends 7a | b42:34; b75:754; v4:216-238, 1020 |
| O-06 | Optional owner-only listening appendix | owner | Owner's words | Appendix dropped if absent (opt) | open | b42:35; b75:755 |
| O-07 | Definitive zero-token no-send refusal: at most one same-cell retry, only by a registered rule; attempt 1 kept and reported; no cap reset; uncertain or charged attempts never retried. The RC1 lane key-switch rule (CLAUDE.md 2026-12-10, rulings §87) does not settle this | owner | Owner's words with EST time; rule text in v5 §11 (b98 part 1) | No freeze (F) | open | b42:36; b75:756; b98 part 1 §11; R7 point 8 |
| O-08 | Seal amendments A and B only after F0 exit receipts and the owner's design choices (v5 §23), with C, U, kappa, N, tools, thresholds, deadline and contingency fixed in them; cap and keys are a separate owner decision after F0b-4 | owner | Owner's words; sealed amendment files with sha256 | No registration, no pilot send (P) | open | b42:37; b75:757; R11 §4-§5 |
| O-09 | New dated 400 USD cap, split 40/300/60 | owner | Owner's words with date, amount and split | No pilot send (P) | open | b42:38; b75:758; steer.md:781 |
| O-10 | New API keys activated (current keys expire Dec 13) | owner | Owner action recorded with EST time | No pilot send (P) | open | b22 PB-61, path step 10; b75:399-400 |
| O-11 | Smallest difference of interest / decision-relevant margin (V3-1, delta = 0.10 proposed) | owner | Owner's words before the pilot | No freeze (F) | open | b75:759; steer.md:2040 |
| O-12 | Tool set: curated generation-assistance set GEN (13.R5 choice, R6 6.2) or six read-and-check tools RDR (v4 option A) with its own title | owner | Owner's words naming the set and title | No freeze (F) | open; v4 recommends RDR, 13.R5 and R6 recommend GEN; v4 and 13.R5 use swapped letters (b89 C-01) | b75:760; v4:245-271, 1026; steer.md:2017-2019; b85:584-588, 773-817 |
| O-13 | Ceiling stop = failure in both arms; 10% flag; sensitivities (V3-3) | owner | Owner's words | No freeze (F) | open | b75:761; steer.md:2011 |
| O-14 | Explicit acceptance of coarse precision if the funded n is 60-90 | owner | Owner's words before the main set opens | Main set does not open at n 60-90 (M) | open; v4 frames it through the floor choice V4-4 (O-21); R6 8.4 would hold the money at 60-90 | steer.md:2042; v4:473-478; b85:1222-1226 |
| O-15 | Name the independent statistics reviewer | owner | Name and date in the protocol | No freeze (F) | open | b75:62-65, 742 |
| O-16 | Publication and venue decision | owner | Owner's words | No venue or artifact plan; freeze may proceed with "venue pending" only if the owner says so (F) | open | b42:39; steer.md:793, 2077 |
| O-17 | Authorise MG-1135 parity qualification | owner | Owner's words | No "MCP" wording in any study text (opt) | open | steer.md:2088; b75:93-99 |
| O-18 | V4-1: pilot feasibility band on the pooled qualified count, 2..14 of 16 (alternatives 1..15, 3..13) | owner | Owner's words with EST time | No freeze (F) | open (new in v4) | v4:882-892, 1028 |
| O-19 | V4-2: N = 3 requests per window attempt in both arms (a read costs one checked draft) or N = 4 | owner | Owner's words | No freeze (F) | open (new in v4) | v4:176-179, 1029 |
| O-20 | V4-3: Q11 as check 11 on wire facts, product flags as cross-check, schema gap = not estimable, `commentary_omitted` passes | owner | Owner's words | No freeze (F) | open (new in v4); R6 5.2 proposes Q11 descriptive (b89 C-04) | v4:547-579, 1030; b85:727-731 |
| O-21 | V4-4: no-go floor n = 60 (v4) or 100 | owner | Owner's words, quoting the half-widths at D = 0.5 | No freeze (F) | open (new in v4); R6 8.3 calls 100 the right floor (b89 C-13) | v4:473-478, 1031; b85:1191-1204 |
| L-01 | T6 verdict and X06 closeout recorded | lead | T6 verdict line and X06 record committed | No Round 8 merge, so no study build (P) | blocked on the end of the evidence runs; T6 not earlier than Sun 12-13 about 08:00 EST | b22:164-165; steer.md:793; b70/part-5-7-8-9-11.md:41 |
| L-02 | Round 8 merged into main through batch gates; pending ledger moved | lead | Merge commits and recorded gate passes on main | No study build (P) | blocked on L-01 | CLAUDE.md freeze transition; b22 path steps 1, 4 |
| L-03 | Allocate ids for FS-A, FS-B, FS-B+, FS-C, FS-D, NE5'', NE6'', NE7'' | lead | Ledger entries with ids | Rows E-03..E-11 cannot be recorded (P) | open | b40:242; b75:690; b19:217 |
| L-04 | Decide whether L22, L39, L40, L47 become one Round 8 id or rows here | lead | Lead decision in the roster or ledger notes | None by itself; this register carries them as rows meanwhile | open | b40:243 |
| L-05 | Facts for L41 (`auto log` cannot find the `auto album` run id) | lead | Lead's facts in a rulings entry | Only blocks a requirement for L41; not used by v3 | open | b40:193, 244 |
| L-06 | Per-arm all-attempt cost distributions for the complete-song route ([lead] input) | lead | Committed cost table from the lead's lookup | n cannot be planned (P) | blocked on E-03, E-11 | b75:378-389 |
| L-07 | Allocate RP-190 in the research ledger (audit-proposed) | lead | ledger.json entry | Research feature cannot be recorded; does not block the study | open | b70/part-5-7-8-9-11.md:76, 80 |
| L-08 | Adapter work estimate, route feasibility and no-send worst case for the curated tool set | lead | Written estimate and mock census | Owner cannot choose O-12 on facts (F) | open | steer.md:2019 |
| L-09 | 0 USD pre-pilot on local Qwen and mock, 8 development briefs, both arms; prints no Q | lead | Committed cost table and offered-tool census with log hashes | No pilot (P) | blocked on E-05, E-11 | b75:615-620, 741 |
| L-10 | Overlap audits (A1 vs RC1, O, M3, T1/T1b/T2/RR, A5, tuning prompts; signature rule) report 0, run twice byte-identical, all before the main set | lead (custodian session) | Two audit reports with date, EST time and hash | Main set does not open (M) | blocked on O-03, E-14 | b75:351-353; b22 PB-55 |
| L-11 | Pool written by the isolated writer (v5 §3.1) as 150 core + 8 pilot + 20 reserve briefs from disjoint streams (R11 M11 figures, confirmed at F0a-2), replacements only before the seal; each brief hashed; salted order, seeds, order file and split hashed and sealed; the salt held by the custodian and revealed only after the main set ends | lead (custodian session) | Seal record with hashes and the writer's access log | No pilot (P) | blocked on O-03, R-01, F0a-2 | b75:347-354, 740; b98 part 1 §3.1; R11 §4 M11 |
| L-12 | Every song kept as `.mid` and `.mgproj` in MidiGenesis-out with a sha256 index (L46) | lead | `index.csv` per block; repo commits paths and hashes only | Run not counted as kept; driver halts (P) | drafted | b75:667-671; b40:203 |
| L-13 | R6 0 USD feasibility phase before any registration: mock and local Qwen, both arms, development briefs, through the independent oracle; go only if priced costs give n_G >= 100 at a C the songs rarely reach, both arms reach Q = 1 on development briefs, and the reservation stop, uncached counter and held-reservation accounting pass on planted logs | lead (research writes the go conditions) | Committed feasibility report with log hashes; go/no-go line against the three conditions | No registration, no freeze (F) | blocked on E-05, E-09, E-35, E-36 (and E-37 if GEN) | b85:56-60, 1206-1226 |
| E-01 | MG-1078 / MG-1079: real no-send dry run, share cap, durable reserve, no resend | engineering | Recorded pass on the study build | No pilot (P) | blocked on L-02; implemented on integ-next per steer.md:1683, not recorded on main | b75:681; b22 PB-30; b19:217 |
| E-02 | MG-1101: final no-tool turn, counted inside N | engineering | Recorded pass on the study build; setting pinned on | No pilot (P) | blocked on L-02; "implemented, off" per steer.md:1683 | b75:679; b22 PB-31 |
| E-03 | MG-1127 / FS-A: safe spend path (W cells, real mock, `--song-cap-usd`, strict options, no-send refusals) | engineering | Recorded pass; dry-run W per song committed | No pilot; nothing paid on fullsong (P) | blocked on L-02, L-03 | b75:681-682; b22 PB-29, PB-32 |
| E-04 | MG-1128: plan limit and observability | engineering | Recorded pass on the study build | No pilot (P) | blocked on L-02 | b75:679; b22 PB-26 |
| E-05 | MG-1133 / FS-B: brief input, F16 form, `--tool-turns`, matched prompts, fixed subset; fresh empty start, no MG-060 reference (E9) | engineering | Recorded pass; planted reference-loaded run fails | No pilot (P) | blocked on L-02, L-03 | b75:679, 682-683, 704 |
| E-06 | FS-B+: no fixed reference literals in system or tool text; brief values in every request | engineering | Recorded pass with a literal scan | No pilot (P) | open (no id) | b75:682-683; b19:219 |
| E-07 | MG-1134 / FS-C: settings line, kept `.mid`, per-request booked tokens, cache tokens, attempt numbers, resume (E16) | engineering | Recorded pass; golden key list | No pilot (P) | blocked on L-02, L-03 | b75:683-684, 711 |
| E-08 | FS-D: `plan_feedback` P+ with full issue text; `window_check_draft` metric part off; tool-subset strict flag (E1, E12) | engineering | Recorded pass; flag refuses unknown values | No pilot (P) | open (no id) | b75:684, 696, 707 |
| E-09 | NE5'': independent Q1-Q11 oracle with planted fixtures (Q10 answer reader, Q11 T16-style set), provider-side classifier with bound B and the latency rule, ceiling curve with the route's stop rule, missingness bounds with method 10, the feasibility band | engineering | Recorded pass; fixtures frozen by hash; no product code linked | No freeze of the endpoint; no pilot (F, P) | open (no id) | b75:685; v4:945-947; steer.md:863 (H3) |
| E-10 | NE6'': order file, pair driver, equal ceilings, start rule, rerun-once, own-PID checks, operator-field-only log with L47 grep test | engineering | Recorded pass; L47 grep output committed (0 hits) | No pilot (P) | open (no id) | b75:686-687, 723-724; b40:204 |
| E-11 | NE7'': qualification on mock and local Qwen, both arms, exact build; every Q field non-null; planted failing window gives Q = 0 (L40) | engineering | Qualification log, field-presence report, planted-window report committed | No pilot (P) | open (no id) | b75:687-688, 722-723; b40:192 |
| E-12 | MG-1129 / ST-M10: true Newcombe method 10 with the §36 goldens | engineering | Recorded pass | Analysis does not run (A) | open | b75:497-499, 689; b22 PB-28 |
| E-13 | MG-1037/1038 SMF oracle at a pinned commit for Q3 (E18) | engineering | Pinned commit; planted corrupt files fail | No freeze of Q3 (F) | open [engineering confirms] | b75:436, 713; steer.md:863 |
| E-14 | MG-1110 overlap tool qualified | engineering | Recorded pass; two byte-identical audit reports on a fixture | L-10 cannot run (M) | open [engineering confirms] | b75:352; b22 PB-55 |
| E-15 | MG-1141: per-role truncated-fallback count and an "all roles model-written" flag in result.json | engineering | Recorded pass; research acceptance of b81 met | Q10/Q11 cannot be checked; no pilot (P) | drafted (research acceptance in b81); allocation and status [engineering confirms] | rulings §70 item 4; b81:1-6 |
| E-16 | MG-1135 (proposed, not allocated): adapter vs stdio MCP parity for the exact set | engineering | Recorded pass | No "MCP" wording (opt) | open | b75:95-96, 703 |
| E-17 | Study build: one release by commit and binary sha256, copied out; engineering certificate and evidence-build record | engineering | Certificate and EBR naming the sha256 | No pilot (P) | blocked on L-02 | b75:230-233; steer.md:793, 868 |
| E-18 | Tool identity package: per-role, per-stage list with cap and parameter counts (16/20/24/16), role binding, per-tool source, handler entry, schema sha256, handler digest, side-effect class, snapshot read (E2, E3, E4) | engineering | Written package hash-matched to the protocol | No tool-set freeze (F) | open | b75:198-201, 697-699 |
| E-19 | `--tool-turns` value giving N = 3 with the final turn inside, maxIterations, result clipping, tool-definition tokens, from a recorded mock run (E5) | engineering | Mock run log hash quoted in the protocol | No freeze (F) | open | b75:153-155, 700 |
| E-20 | One tool call per turn in T (parallel tool use off) (E6) | engineering | Setting pinned; mock run shows it | No freeze (F) | open | b75:155, 701 |
| E-21 | 0 USD mock census of tools offered per request in each arm (E7) | engineering | Census committed, hash-matched | No pilot (P) | open | b75:201, 702 |
| E-22 | No native fill; wire log carries enough to trace every exported note (E10) | engineering | Mock run with lineage report; planted native-fill case fails | No pilot (P) | open | b75:213, 705; steer.md:2003 |
| E-23 | Route behaviour after a window exhausts its repairs, same in both arms, named (E11); R6 adds one failed-attempt definition for both arms (a tool-loop failure consumes a repair as an invalid answer does; at `3190b5597` it skips the repairs) | engineering | Written answer on the study build; mock run with a planted loop-limit stop | No freeze (F) | open | b75:217-219, 706; v4:290-291; b85:852-859, 910-914 |
| E-24 | Inlined song-facts block (E13): exactly the `score_summary` and `score_sections` handler output of the window's base snapshot, canonical JSON, sha256 logged per window; field list re-read from the study build; no `--context none` | engineering | Mock run shows the block in both arms with hashes | No freeze (F) | open; depends on O-05 | b75:135, 708; v4:216-238, 969 |
| E-25 | Matched-request hash test across arms with a planted one-character failure; planted rejected draft makes P+ send a feedback turn (E14, L39) | engineering | Test outputs committed with the build sha256 | No pilot (P) | open | b75:163-165, 709, 721-722; b40:191 |
| E-26 | Equal ceilings enforced by the route (USD booked uncached-equivalent, input and output tokens, requests, wall clock); stop records which ceiling; ceilings hidden from the model; v4 adds: state the stop rule exactly (E15) | engineering | Recorded pass with planted ceiling stops; written stop rule | No pilot (P) | open; the layer itself is E-35 | b75:259-260, 710; v4:337-338, 971 |
| E-27 | List of route choices the per-brief seed drives (E17) | engineering | Written list from the code | No freeze (F) | open | b75:362-363, 712 |
| E-28 | Result-field map (Annex F) from FS-C's golden keys, every field non-null on mock and Qwen (E19) | engineering | Field-presence report | No pilot (P) | blocked on E-07 | b75:714 |
| E-29 | Preflight refuses a wrong build or a dirty tree before the first send (L49) | engineering | Planted wrong-build and dirty-tree runs refused, nothing sent | No pilot (P) | open; no written check in b75 or v4 | b40:206 |
| E-30 | v4 E20: accept on check in T: when `window_check_draft` accepts, the attempt ends with that checked draft byte for byte as the answer, no further request; otherwise the asymmetry is named in the contrast label | engineering | Mock run with a planted accepted check that ends a T attempt with no further request (L39) | No freeze of the contrast label (F) | open (new in v4; FS-D work) | v4:154, 165-168, 976, 984-985 |
| E-31 | v4 E21: which Coordinator roles, if any, run on the study route besides the window tasks; whether the route writes `generation.role_outcomes` (MG-1141) | engineering | Written answer on the study build | No freeze of Q11's cross-check (F) | open (new in v4); R6 5.0 F7 reads "no Coordinator roles" on the window route at `3190b5597`, to be confirmed on the study build | v4:286-287, 977; b85:604 |
| E-32 | v4 E22: per-request call start and end times in the wire log, for the latency rule of wall-clock stops | engineering | Field present on mock and Qwen runs; resolution stated | No pilot (P) | open (new in v4); R6 9.1 fact 5: `utc` and `wall_ms` exist per result, resolution unknown | v4:348-351, 978; b85:848-851 |
| E-33 | v4 E23: wire `result` events carry `id`, `ok`, raw `stop_reason`, `failure_code` and the window label for every request, including tool-loop turns and the MG-1101 final turn | engineering | Field map (Annex F) non-null on mock and Qwen | No freeze of Q11 (build-level schema gap decided before the pilot) (F) | open (new in v4) | v4:549-573, 979 |
| E-34 | v4 E24: FS-A supplies W at the frozen settings and, if possible, a structural input-token bound per song | engineering | Dry-run W and input bound committed | No pilot ceilings (P) | blocked on E-03 (new in v4); R6 7.3 shows a pilot C = W cannot be reserved (b89 C-07, C-08) | v4:396-406, 980; b85:1094-1099 |
| E-35 | R6: one authoritative per-song ceiling layer for the study (uncached-equivalent USD C, input and output tokens, requests per attempt and per song, wall time), stop rule "refuse before dispatch if committed + worst case of this request would exceed the ceiling", used by both route and replay; run, share and key-ring caps cannot bind first; no budget-dependent adaptation; one process per song | engineering | Recorded pass; hidden-ceiling sentinel test; prefix-equivalence mock runs at C, 0.75 C, 0.5 C stopping at the replay-predicted request | No pilot (P) | open (new in R6; no per-song ceiling exists at `3190b5597`) | b85:825-828, 863-905 |
| E-36 | R6: booked uncached-equivalent USD counter per request and per song (every token, cache reads and writes included, at the uncached input rate, plus output), logged beside booked (cache-priced) and billed | engineering | Counter in the per-request log and result file; planted cache-token case | No pilot (P) | open (new in R6; `git grep -i "uncached\|booked"` finds nothing at `3190b5597`) | b85:957, 840-842, 894-895 |
| E-37 | R6: GEN census on the study build at 0 USD: caps 16/20/24/16 per role and request, draft-safe or stateless reads, read/propose side effects only, no direct or indirect metric leakage, logged tool outputs with ids and handler digests, deterministic replay, a mock path inside N = 3 with the final turn, worst-case input with tool definitions inside the input ceiling (R6 6.3 conditions 1-8; condition 9 cost is L-08) | engineering | Census report hash-matched to the protocol, per condition pass or fail | No tool-set freeze if GEN is chosen (F) | open (new in R6) | b85:787-806; steer.md:2017-2019 |
| E-38 | R6 Q9 9d: arm-neutral generator-tool screen: every offered tool that returns notes run over its parameter grid (or a seeded sample plus defaults) and through the 9c overlap test against the reference set; a tool that reproduces a failing run is re-parameterised, seeded apart or removed before freeze | engineering (research owns thresholds, R-06) | Screen report per tool with the 9c output | No tool-set freeze under GEN (F) | blocked on E-37, E-09 (new in R6) | b85:658-663 |
| E-39 | R6 5.0 F5: raw answer log (every response body linked to its request hash) and tool-result log (name, arguments, handler digest, output) on every request, not only with a checkpoint | engineering | Logs present on mock and Qwen runs; planted truncated-log and duplicate-line fixtures | No pilot; Q10 cannot be checked independently (P) | open (new in R6) | b85:602, 606-608, 699-705 |
| R-01 | NR1': brief grid, RNG draws and seal rules | research | Grid table and draw rule frozen | No seal (F) | drafted (b75 4.2-4.3) | b19:225; b75:325-354; b14 |
| R-02 | NR2': guard source and zero-overlap check | research | none needed if v3 holds | none | reopened, merged into Q9 (b103) (was moot: guards leave the endpoint, b75:445-446; v5 puts a scoped zero-overlap check back into Q9 9a/9b/9c) | b19:225; b103 part 2 §5.2 |
| R-03 | NR3': F16 form frozen | research | Form section frozen | No freeze (F) | drafted (b75 2.7) | b19:226; b75:221-228 |
| R-04 | NR5': amendment drafts A (release of the old design parts) and B (this protocol) with supersession wording of `study400-funding-triggers.md` and amendments 001-004, withdrawal of 003 and 005 drafts | research | Amendment drafts committed for owner sealing | No sealing (O-08), no pilot (P) | open | b19:226-227; b75:801-803; b70/part-4-study400-verdict.md:313-315; steer.md:781, 793 |
| R-05 | Q7 requirement table, Q8 range table, Q9 threshold frozen with no access to pilot or arm data: by hash before V3-2 is answered, or by the named independent reviewer (v4 restates b75's "blind to the tool list") | research | Tables committed by hash with the freezer named | No freeze (F) | open | b75:339-342, 453-454, 733-734; v4:430-434, 592-593 |
| R-06 | Q9 restated as a scoped leakage check with length, transposition, rhythm, denominator and false-positive controls; R6 adds a 0 USD threshold calibration (common-pattern negatives, 100+ independent synthetic songs with 0 false fails, planted positives) | research | Revised Q9 text, calibration report and planted cases | No freeze (F) | drafted: R6 5.1 (9a-9d, k_e 16, k_n 24, filter); not in v4 (b89 C-02) | steer.md:2002; b75:442; v4:545; b85:610-677 |
| R-07 | Q10 origin classes (model_direct, model_selected_tool, deterministic_compile, autonomous_fallback); Q11 vs Q10 decided | research | Revised Q10 text; synthetic origin-map fixtures | No freeze; study blocked if lineage cannot be proved (F) | drafted: R6 5.2 (six classes, 13 planted cases); v4 makes Q11 check 11 (V4-3), R6 keeps it descriptive (b89 C-03, C-04) | steer.md:2003; b82:221-246; b75:443; v4:546-579; b85:679-731 |
| R-08 | Q1-Q8 interpretations: tail silence and end-of-track, role mapping independent of track names, note-on/off lifecycle, empty song fails, optional rests pass | research | Revised Q texts and fixtures | No freeze (F) | drafted: R6 5.3 edge-rule table; v4 has only part (Q5 end of bar 32, Q1/Q2 log fixtures) | steer.md:2000; b75:434-441; v4:537-544, 589; b85:733-756 |
| R-09 | Planted positive and negative fixtures for every component; second implementation or hand goldens for Q4-Q8; validator agreement table format | research | Fixture set frozen by hash | No freeze (F) | drafted (rule in b75 5.3) | b75:448-457 |
| R-10 | Annex F: field map, operator fields, bound B; v4 adds the latency rule and the inlined-block field list | research | Annex F committed | No pilot (P) | blocked on E-28 | b75:239-243, 736; v4:1000 |
| R-11 | Pin table: driver, oracle, analysis tool, order and trigger scripts with sha256 (L22) | research | Pin table; hashes recomputed equal at first send | No pilot (P) | blocked on E-09, E-10 | b75:737; b40:164 |
| R-12 | L29: each method's validated minimum checked against the planned n | research | Line in the protocol per method | No freeze (F) | drafted (b75 6.3 below-60 and below-10 rules) | b40:176; b75:517-518 |
| R-13 | L43: outcome-blind analysis (no census or per-arm value seen before the analysis) | research | Blinding rules and operator-field list | No freeze (F) | drafted (b75 2.9, 8) | b40:195; b75:237-244, 646-656 |
| R-14 | Model id pinned; prices checked against the published price; 4.5 recomputed | research | Price check note with date | No freeze (F) | blocked on O-04 | b75:731 |
| R-15 | Tool set frozen with E1-E8 answered | research | Frozen tool list with hashes | No freeze (F) | blocked on O-12, E-18..E-21 | b75:732 |
| R-16 | Grid levels, tempo bands, patterns and preset list frozen | research | Frozen grid table | No seal (F) | blocked on E-05 (preset list from the qualified release) | b75:332, 735 |
| R-17 | Pilot rule aligned to 13.R5: every started attempt counts; eight accounted statuses per arm; enforceable pilot ceiling and next-pair reservation; no factor-2 fallback | research | Revised 7.2-7.3 text | No pilot GO (P) | drafted: R6 7.3 (initiated attempts, censoring no-go, (16 + r) x C_p <= 40); v4 7.2 still contradicts it (b89 C-07) | steer.md:791, 2034; b75:624-628; v4:865-875; b85:1068-1102 |
| R-18 | Money rule aligned to 13.R5: billed USD, equal C, worst-case W kept apart; guaranteed n only if C is enforceable; contingency never for routine overruns or added pairs; W vs pot feasibility | research | Revised 3.4, 4.5-4.7 text | No freeze (F) | drafted: R6 7.1-7.4 (four money quantities, n_G core plus blocks of 10, contingency rules); v4 keeps C = min(W, 30) and expected n (b89 C-05, C-06, C-08) | steer.md:791, 2025-2032; b75:302-313, 365-415; v4:394-406, 462-516; b85:951-1119 |
| R-19 | Retry rule: one eligible retry defined; retries never reset the song's allowance or pick the last success | research | Revised 3.3 and 6.7 text | No freeze (F) | drafted: R6 9.3 point 8 keeps v4's per-attempt ceiling and last-attempt outcome, with attempt-1 ITT and all costs counted; this counters 13.R5 and needs an R7 ruling (b89 C-10) | steer.md:2032; b75:295-296, 598; v4:387-388; b85:904-905 |
| R-20 | Ceiling-curve sensitivity proved on mocked prefix-equivalent runs, or labelled an approximation | research | Proof run log or label in 3.2 | No freeze (F) | drafted: v4 3.2 labels it approximate unless the route stops on booked spend; R6 9.2 gives exactness under the reservation rule with five mock-proven conditions (b89 C-09) | steer.md:2011; b75:270-274; b82:176; v4:354-363; b85:863-883 |
| R-21 | Matched-request rule split into fixed parts (byte-equal) and permitted state-dependent parts | research | Revised 2.4 text | No freeze (F) | open: v4 fixes the block's field list but still claims cross-arm byte equality including the block (b89 C-12) | steer.md:2007; b75:163-165; b82:141; v4:240-243 |
| R-22 | Result wording: numeric interval language; margin as a discussion threshold; a rule for a floor or ceiling in Q | research | Revised 6.5 text | No freeze (F) | drafted: v4 6.5 floor/ceiling rule (no category when r < 0.10 or > 0.90); numeric-language preference not applied (b89 C-15) | steer.md:2040; b82:75-87; v4:694-711 |
| R-23 | Disposition of b82's 23 findings (1 blocker, 9 major, 13 minor) | research | Dispositions record committed | No freeze; RP-190 acceptance unmet (F) | drafted: v4 §15 dispositions all 23; re-checked in r19-28 table 3.5 (18 answered, 4 contested, 1 partial) | b82:12; v4:1040-1078 |
| R-24 | Pre-run probability table recomputed at the funded n | research | Committed table | Main set does not open (M) | blocked on the pilot | b75:575-576 |
| R-25 | Post-pilot dated deviation entries for C and other ceilings, n, B and the table | research | Deviation entries with EST times | Main set does not open (M) | blocked on the pilot | b75:639-640, 743-744 |
| R-26 | Protocol frozen in its own file; sha256 posted publicly; reviewer comments and dispositions committed | research | Frozen file, public post URL and time, comment record | No pilot (P) | blocked on O-02, O-15 and every F row | b75:61-65, 742; b70/part-5-7-8-9-11.md:76 |
| R-27 | Newcombe method 10 checked against the published rows and level | research | Check note | Analysis wording (A) | drafted (b11 check exists; repo function is method 8 until E-12) | b11:7-15; steer.md:779 |
| R-28 | Outcome-blind trigger script; independent cost custodian computes pooled numbers; operator sees no Q | research | Trigger script pinned; custodian named | No pilot GO (P) | drafted (b75 7.3, 8.2; v4 adds the band status and pooled stop counts); custodian not named | b75:630-633, 650-651; v4:879-880, 907-908; steer.md:2034 |
| R-29 | v5 design draft that settles the v4 vs 13.R5/R6 conflicts (GEN/RDR names, Q9, Q10, Q11, n_G vs n_E, contingency, pilot rule, C definition, exactness, retry, byte equality, floor, 0 USD phase, result language) or states why not | research | v5 file committed, unsealed, with a disposition per b89 row | No freeze (F) | open (new) | b89 C-01..C-15; b85:56-66 |

### 3.2 Engineering acceptance crosswalk

"Proposed" means no MG id is allocated in the sources read. "As applicable" means the steering text folds the id in
only if it applies; which parts apply is [engineering confirms].

| Id | Allocated? | What it must show for this study | Register row | Source |
|---|---|---|---|---|
| MG-1037 / MG-1038 | allocated | Independent SMF parse (format, tracks, PPQ, end-of-track, malformed events); planted corrupt files fail | E-13 | b75:436, 713; steer.md:863 |
| MG-1047..1050, MG-1054..1058 | allocated; fold as applicable | Independent hard-brief oracle parts; planted role, section, range, meter and bar defects with exact verdicts | E-09 | steer.md:863 |
| MG-1048 | allocated; fold as applicable | Paired statistics base under H4 | E-12 | steer.md:864 |
| MG-1078 / MG-1079 | allocated | Real no-send dry run; share cap; durable reserve; no resend of uncertain requests | E-01 | b75:681; steer.md:865, 1683 |
| MG-1080 | allocated | No key material or transcript in kept files (scanner) | L-12 | b47:705 |
| MG-1081, MG-1109 | allocated; fold as applicable | Budget, order and attempt fidelity under H5 | E-10, E-26 | steer.md:865 |
| MG-1101 | allocated | Final no-tool turn at the loop limit, inside N | E-02 | b75:679; steer.md:1683 |
| MG-1110 | allocated | Overlap audit tool: byte-identical repeat reports | E-14 | b75:352 |
| MG-1127 (FS-A) | allocated per steer.md:1179 | Fullsong `plan_only`/`tool_use` on the key ring; W cells; real mock; per-song cap; strict options | E-03 | b75:681; b22 PB-29, PB-32 |
| MG-1128 | allocated | Separate plan limit; deterministic repair; observability | E-04 | b75:679; b22 PB-26 |
| MG-1129 (ST-M10) | allocated | True method 10 with the §36 goldens; old function relabelled method 8 | E-12 | b75:689; b22 PB-28 |
| MG-1133 (FS-B) | allocated per steer.md:1179 | Brief input, F16 form, tool-turn bound, fixed subset, fresh empty start | E-05 | b75:679, 682 |
| MG-1134 (FS-C) | allocated per steer.md:1179 | Settings line, kept `.mid`, per-request booked and cache tokens, resume | E-07 | b75:679, 683 |
| MG-1135 | proposed | Adapter vs stdio parity for the exact set; transport label | E-16 | b75:95-96; steer.md:2019, 2088 |
| MG-1141 | named in b81; allocation [engineering confirms] | Per-role truncated-fallback count; "all roles model-written" flag | E-15 | b81:1-6; rulings §70 item 4 |
| MG-1045 / MG-1102 area (listening packet tool) | new Round 8 id per rulings §67; number not in the sources read | LP1 packet export for the optional appendix | O-06 (opt) | b75:606-608 |
| FS-B+ | proposed, no id | No fixed reference literals | E-06 | b75:682; b19:219 |
| FS-D | proposed, no id | `plan_feedback` P+; metric part off; tool-subset flag | E-08 | b75:684; b19:220-221 |
| NE5'' (NE5' in b19/b40) | proposed, no id | Independent Q1-Q10 oracle, classifier, ceiling curve, missingness bounds | E-09 | b75:685 |
| NE6'' | proposed, no id | Pair driver, equal ceilings, start rule, operator-only log | E-10 | b75:686 |
| NE7'' | proposed, no id | Mock and Qwen qualification of both arms | E-11 | b75:687 |
| FS-D (v4 scope) | proposed, no id | Adds accept on check in T and P+ feedback with T's strict flag | E-08, E-30 | v4:944 |
| MG-1141 (v4 use) | named in b81; allocation [engineering confirms] | Wire `result` fields for Q11; `role_outcomes` only if the route runs Coordinator roles | E-15, E-31, E-33 | v4:937-938, 977, 979 |
| R6 per-song ceiling layer and uncached counter | proposed, no id; could fold into MG-1127 / MG-1081 as applicable | One stop rule for route and replay; uncached-equivalent booking per request | E-35, E-36 | b85:885-905, 957 |
| R6 raw answer and tool-result logs | proposed, no id; could fold into MG-1134 (FS-C) as applicable | Response bodies and tool outputs on every request | E-39 | b85:602, 699-705 |
| R6 GEN census and Q9 tool screen | proposed, no id | 0 USD census against R6 6.3; 9d screen through the 9c oracle | E-37, E-38 | b85:658-663, 787-806 |

### 3.3 Counts

Rows: 102 (86 before the v4 refresh; 16 added: O-18..O-21, L-13, E-30..E-39, R-29).

| Side | Rows | open | drafted | blocked | moot |
|---|---:|---:|---:|---:|---:|
| owner | 21 (O-01..O-21) | 21 | 0 | 0 | 0 |
| lead | 13 (L-01..L-13) | 5 | 1 | 7 | 0 |
| engineering | 39 (E-01..E-39) | 28 | 1 | 10 | 0 |
| research | 29 (R-01..R-29) | 5 | 16 | 8 | 0 |
| **Total** | **102** | **59** | **18** | **25** | **0** |

| State | Rows | Ids |
|---|---:|---|
| open | 59 | O-01..O-21; L-03, L-04, L-05, L-07, L-08; E-06, E-08..E-14, E-16, E-18..E-27, E-29..E-33, E-35..E-37, E-39; R-02 (reopened, merged into Q9), R-04, R-05, R-21, R-29 |
| drafted | 18 | L-12; E-15; R-01, R-03, R-06..R-09, R-12, R-13, R-17..R-20, R-22, R-23, R-27, R-28 |
| blocked | 25 | L-01, L-02, L-06, L-09, L-10, L-11, L-13; E-01..E-05, E-07, E-17, E-28, E-34, E-38; R-10, R-11, R-14, R-15, R-16, R-24, R-25, R-26 |
| moot | 0 | none (R-02 reopened, b108) |
| pass | 0 | none proved by a recorded source |

Before the refresh: 86 rows (owner 17, lead 12, engineering 29, research 28); open 54, drafted 9, blocked 22, moot 1.

Gate split (each row counted once under its earliest gate; E-09 carries F and P and is counted under F): F (freeze)
49, P (pilot) 39, M (main set) 5, A (analysis) 2, opt 3, no gate 4 (L-04, L-05, L-07, R-02). The 16 new rows add
11 F rows (O-18..O-21, L-13, E-30, E-31, E-33, E-37, E-38, R-29) and 5 P rows (E-32, E-34, E-35, E-36, E-39).

---

## 4. Sources

| Source | Lines used | Commit |
|---|---|---|
| steer.md (scratch copy of origin/round8/integ) | 771-793, 834, 850, 861-869, 1179, 1683, 1998-2042, 2068-2090 | `6fad041ef` |
| `agents-1210b/b87-study400-design-v4.md` | 154-179, 216-243, 245-271, 286-291, 337-363, 387-406, 430-434, 462-516, 537-579, 589-593, 694-711, 865-899, 935-1031, 1040-1078 | `96bdb808e` |
| `agents-1210b/b85-r6-research-input.md` | 56-66, 584-929 (parts 5, 6, 9), 951-1119 (part 7), 1191-1226 (8.3-8.4) | `a86fccf20` |
| `agents-1210b/b75-study400-design-v3.md` | 3-6, 61-65, 93-99, 126-219, 230-260, 295-415, 425-457, 497-499, 575-576, 606-608, 615-640, 646-656, 667-671, 677-761, 801-803 | `9af7b329b` |
| `agents-1210b/b40-reuse-and-crosswalk.md` | 164, 176, 191-195, 203-206, 212-244 | `812556feb` |
| `agents-1210b/b22-post-run-backlog.md` | 72-101 (C1, C2), 114-126 (E), 162-180 (critical path) | `7be479b29` |
| `agents-1210b/b19-study400-design-v2.md` | 215-227 (2.10) | `f26e7dc61` |
| `agents-1210b/b42-owner-decision-packet.md` | 24-50, 346-361 | `0bde4ae8d` |
| `agents-1210b/b47-study400-prereg-draft.md` | 705 | `eb3e521dd` |
| `agents-1210b/b70/part-5-7-8-9-11.md` | 41, 76, 80, 83 | `631eb6157` |
| `agents-1210b/b70/part-4-study400-verdict.md` | 309-340 | `631eb6157` |
| `agents-1210b/b81-mg1141-1142-acceptance.md` | 1-6 | `375d33afd` |
| `agents-1210b/b82-v3-redteam.md` | 12, 75-87, 141, 176, 221-246 | `71b88733b` |
| `agents-1210b/b11-newcombe-method10-check.md` | 7-15 | `ae0957488` |
| `rulings-2026-12-10.md` | §67 (1222), §70 (1276-1295) only | `b0fea36ea` |
| `CLAUDE.md` (worktree) | freeze transition and paid key switching paragraphs | as checked out |

## 5. Acceptance check

Honest verdict: **partial.**

Met now:

- "Every owner/engineering/research prerequisite assigned": each of the 102 rows has one side, and the sources'
  prerequisites (v4 §11.1, §11.2 E1-E24, §12 items 1-13, §13 markers including V4-1..V4-4; R6's new engineering
  requirements; b40's 9 flagged lessons; b22's critical path steps 1-10; b19 2.10) all map to a row. L41 is assigned
  to the lead, but no requirement can be written until its facts arrive (L-05).
- "exact evidence and stop condition": every row names both.
- "no pass inferred": no row is pass. MG-1078 and MG-1101 are shown as implemented on integ-next only, as steer.md:1683
  says, and are still blocked for this study. R6's code facts at `3190b5597` (no per-song ceiling, no uncached
  counter, no MG-1101 turn, answer bodies only in checkpoints) are recorded as open rows, not as findings about the
  study build.

Not met now:

- RP-190 asks for a "readiness tracker with no open prerequisite". 58 rows are open and 25 blocked, so the study is not
  ready. That is the true state, not a defect of the register.
- Several rows depend on choices the owner has not made (O-05 7a/7b; O-12 GEN or RDR, where v4 and 13.R5/R6 recommend
  opposite sets; O-19 N; O-20 Q11; O-21 floor), so the exact evidence for E-18..E-24, E-30, E-37 and E-38 may change
  after those answers. E-37 and E-38 apply only if GEN is chosen.
- The MG-1047..1050, MG-1054..1058, MG-1081 and MG-1109 folds are "as applicable" in the steering text; what each must
  show for this study is [engineering confirms]. The R6 rows E-35, E-36 and E-39 have no id.

## 6. What remains

Before T6, research at $0 (not blocked): R-04, R-05, R-21, R-29 (open) and moving the drafted R6 text into v5 for
R-06, R-07, R-08, R-17..R-20, R-22 (b89 lists each conflict with proposed v5 text). R19-28's note
(`b76/r19-28-preregistration-coverage.md`) lists the same gaps.

Before T6, blocked on the owner: O-01..O-21. Blocked on the lead: L-03, L-04, L-05, L-07, L-08 (no build needed).
Blocked on engineering answers that need no paid call: E-18..E-27, E-30..E-33 and E-37 can be answered on mock runs
once a study route exists; E-35, E-36 and E-39 are code work with no id yet; E-06, E-08..E-11 need ids (L-03).

After T6 and X06: L-01, L-02, then E-01..E-05, E-07, E-17, E-34, E-35, E-36, E-39 recorded pass on a named study
build; then R6's 0 USD feasibility phase (L-13), with E-37 and E-38 first if GEN is chosen; only if L-13 says go: L-06,
L-09..L-11; R-10, R-11, R-14..R-16; then the freeze (R-26). After the pilot: R-24, R-25, O-14. MG-1129 (E-12) only
before the analysis. Each row becomes pass only when its named evidence is committed; this register infers none.

Change 2026-12-10 15:30 EST (b108): O-07, O-08 and L-11 replaced with the corrected text of b103 part 2 §5.3; R-02 reopened, merged into Q9 (b103 part 2 §5.2); section 3.3 totals not yet refreshed (moot 1 -> 0 pending the next refresh).
- 2026-12-10 ~15:40 EST (b109): totals refreshed from a recount of all 102 rows: open 59, drafted 18, blocked 25, moot 0, pass 0 (R-02 counted open).
