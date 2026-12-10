# B76 / R19-32: readiness register and engineering acceptance crosswalk for the 400 USD study

Date: 2026-12-10 (EST). Doc-only research agent. This is a register of prerequisites. It records no pass. It freezes,
seals, registers and spends nothing. Nothing was built or run. No existing file was edited. No RC1 outcome, result
field, cells status, RC1 result file or rulings §55 was read, and none is stated here.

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
| O-05 | Song facts given to both arms (inlined) vs none | owner | Owner's words | No freeze (F) | open; b42 recommends "none", b75 recommends inlined facts | b42:34; b75:754 |
| O-06 | Optional owner-only listening appendix | owner | Owner's words | Appendix dropped if absent (opt) | open | b42:35; b75:755 |
| O-07 | Provider-side rerun once as the same cell; registered rule for definite zero-token refusals | owner | Owner's words; rule text in protocol 6.7 | No freeze (F) | open | b42:36; b75:756; steer.md:791, 2032 |
| O-08 | Seal the two amendments now, money later | owner | Owner's words; sealed amendment files with sha256 | No pilot send (P) | open | b42:37; b75:757; b22 PB-58, path step 8 |
| O-09 | New dated 400 USD cap, split 40/300/60 | owner | Owner's words with date, amount and split | No pilot send (P) | open | b42:38; b75:758; steer.md:781 |
| O-10 | New API keys activated (current keys expire Dec 13) | owner | Owner action recorded with EST time | No pilot send (P) | open | b22 PB-61, path step 10; b75:399-400 |
| O-11 | Smallest difference of interest / decision-relevant margin (V3-1, delta = 0.10 proposed) | owner | Owner's words before the pilot | No freeze (F) | open | b75:759; steer.md:2040 |
| O-12 | Tool set: curated generation-assistance set (13.R5 choice) or six read-and-check tools (b75 option A) with its own title | owner | Owner's words naming the set and title | No freeze (F) | open; b75 and 13.R5 recommend opposite options | b75:760; steer.md:2017-2019 |
| O-13 | Ceiling stop = failure in both arms; 10% flag; sensitivities (V3-3) | owner | Owner's words | No freeze (F) | open | b75:761; steer.md:2011 |
| O-14 | Explicit acceptance of coarse precision if the funded n is 60-90 | owner | Owner's words before the main set opens | Main set does not open at n 60-90 (M) | open; not in b75 | steer.md:2042 |
| O-15 | Name the independent statistics reviewer | owner | Name and date in the protocol | No freeze (F) | open | b75:62-65, 742 |
| O-16 | Publication and venue decision | owner | Owner's words | No venue or artifact plan; freeze may proceed with "venue pending" only if the owner says so (F) | open | b42:39; steer.md:793, 2077 |
| O-17 | Authorise MG-1135 parity qualification | owner | Owner's words | No "MCP" wording in any study text (opt) | open | steer.md:2088; b75:93-99 |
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
| L-11 | Pool sealed; salt revealed; seeds, order file and split hashed | lead (custodian session) | Seal record with hashes | No pilot (P) | blocked on O-03, R-01 | b75:347-354, 740 |
| L-12 | Every song kept as `.mid` and `.mgproj` in MidiGenesis-out with a sha256 index (L46) | lead | `index.csv` per block; repo commits paths and hashes only | Run not counted as kept; driver halts (P) | drafted | b75:667-671; b40:203 |
| E-01 | MG-1078 / MG-1079: real no-send dry run, share cap, durable reserve, no resend | engineering | Recorded pass on the study build | No pilot (P) | blocked on L-02; implemented on integ-next per steer.md:1683, not recorded on main | b75:681; b22 PB-30; b19:217 |
| E-02 | MG-1101: final no-tool turn, counted inside N | engineering | Recorded pass on the study build; setting pinned on | No pilot (P) | blocked on L-02; "implemented, off" per steer.md:1683 | b75:679; b22 PB-31 |
| E-03 | MG-1127 / FS-A: safe spend path (W cells, real mock, `--song-cap-usd`, strict options, no-send refusals) | engineering | Recorded pass; dry-run W per song committed | No pilot; nothing paid on fullsong (P) | blocked on L-02, L-03 | b75:681-682; b22 PB-29, PB-32 |
| E-04 | MG-1128: plan limit and observability | engineering | Recorded pass on the study build | No pilot (P) | blocked on L-02 | b75:679; b22 PB-26 |
| E-05 | MG-1133 / FS-B: brief input, F16 form, `--tool-turns`, matched prompts, fixed subset; fresh empty start, no MG-060 reference (E9) | engineering | Recorded pass; planted reference-loaded run fails | No pilot (P) | blocked on L-02, L-03 | b75:679, 682-683, 704 |
| E-06 | FS-B+: no fixed reference literals in system or tool text; brief values in every request | engineering | Recorded pass with a literal scan | No pilot (P) | open (no id) | b75:682-683; b19:219 |
| E-07 | MG-1134 / FS-C: settings line, kept `.mid`, per-request booked tokens, cache tokens, attempt numbers, resume (E16) | engineering | Recorded pass; golden key list | No pilot (P) | blocked on L-02, L-03 | b75:683-684, 711 |
| E-08 | FS-D: `plan_feedback` P+ with full issue text; `window_check_draft` metric part off; tool-subset strict flag (E1, E12) | engineering | Recorded pass; flag refuses unknown values | No pilot (P) | open (no id) | b75:684, 696, 707 |
| E-09 | NE5'': independent Q1-Q10 oracle with planted fixtures, provider-side classifier with bound B, ceiling curve, missingness bounds | engineering | Recorded pass; fixtures frozen by hash; no product code linked | No freeze of the endpoint; no pilot (F, P) | open (no id) | b75:685; steer.md:863 (H3) |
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
| E-23 | Route behaviour after a window exhausts its repairs, same in both arms, named (E11) | engineering | Written answer on the study build | No freeze (F) | open | b75:217-219, 706 |
| E-24 | Song facts at window start inlined identically in both arms; no `--context none` (E13) | engineering | Mock run shows the block in both arms | No freeze (F) | open; depends on O-05 | b75:135, 708 |
| E-25 | Matched-request hash test across arms with a planted one-character failure; planted rejected draft makes P+ send a feedback turn (E14, L39) | engineering | Test outputs committed with the build sha256 | No pilot (P) | open | b75:163-165, 709, 721-722; b40:191 |
| E-26 | Equal ceilings enforced by the route (USD booked uncached-equivalent, input and output tokens, requests, wall clock); stop records which ceiling; ceilings hidden from the model (E15) | engineering | Recorded pass with planted ceiling stops | No pilot (P) | open | b75:259-260, 710 |
| E-27 | List of route choices the per-brief seed drives (E17) | engineering | Written list from the code | No freeze (F) | open | b75:362-363, 712 |
| E-28 | Result-field map (Annex F) from FS-C's golden keys, every field non-null on mock and Qwen (E19) | engineering | Field-presence report | No pilot (P) | blocked on E-07 | b75:714 |
| E-29 | Preflight refuses a wrong build or a dirty tree before the first send (L49) | engineering | Planted wrong-build and dirty-tree runs refused, nothing sent | No pilot (P) | open; no written check in b75 | b40:206 |
| R-01 | NR1': brief grid, RNG draws and seal rules | research | Grid table and draw rule frozen | No seal (F) | drafted (b75 4.2-4.3) | b19:225; b75:325-354; b14 |
| R-02 | NR2': guard source and zero-overlap check | research | none needed if v3 holds | none | moot (guards leave the endpoint, b75:445-446) | b19:225 |
| R-03 | NR3': F16 form frozen | research | Form section frozen | No freeze (F) | drafted (b75 2.7) | b19:226; b75:221-228 |
| R-04 | NR5': amendment drafts A (release of the old design parts) and B (this protocol) with supersession wording of `study400-funding-triggers.md` and amendments 001-004, withdrawal of 003 and 005 drafts | research | Amendment drafts committed for owner sealing | No sealing (O-08), no pilot (P) | open | b19:226-227; b75:801-803; b70/part-4-study400-verdict.md:313-315; steer.md:781, 793 |
| R-05 | Q7 requirement table, Q8 range table, Q9 threshold frozen by a person blind to the tool list | research | Tables committed by hash with the freezer named | No freeze (F) | open | b75:339-342, 453-454, 733-734 |
| R-06 | Q9 restated as a scoped leakage check with length, transposition, rhythm, denominator and false-positive controls | research | Revised Q9 text and planted cases | No freeze (F) | open | steer.md:2002; b75:442 |
| R-07 | Q10 origin classes (model_direct, model_selected_tool, deterministic_compile, autonomous_fallback); Q11 vs Q10 decided | research | Revised Q10 text; synthetic origin-map fixtures | No freeze; study blocked if lineage cannot be proved (F) | open | steer.md:2003; b82:221-246; b75:443 |
| R-08 | Q1-Q8 interpretations: tail silence and end-of-track, role mapping independent of track names, note-on/off lifecycle, empty song fails, optional rests pass | research | Revised Q texts and fixtures | No freeze (F) | open | steer.md:2000; b75:434-441 |
| R-09 | Planted positive and negative fixtures for every component; second implementation or hand goldens for Q4-Q8; validator agreement table format | research | Fixture set frozen by hash | No freeze (F) | drafted (rule in b75 5.3) | b75:448-457 |
| R-10 | Annex F: field map, operator fields, bound B | research | Annex F committed | No pilot (P) | blocked on E-28 | b75:239-243, 736 |
| R-11 | Pin table: driver, oracle, analysis tool, order and trigger scripts with sha256 (L22) | research | Pin table; hashes recomputed equal at first send | No pilot (P) | blocked on E-09, E-10 | b75:737; b40:164 |
| R-12 | L29: each method's validated minimum checked against the planned n | research | Line in the protocol per method | No freeze (F) | drafted (b75 6.3 below-60 and below-10 rules) | b40:176; b75:517-518 |
| R-13 | L43: outcome-blind analysis (no census or per-arm value seen before the analysis) | research | Blinding rules and operator-field list | No freeze (F) | drafted (b75 2.9, 8) | b40:195; b75:237-244, 646-656 |
| R-14 | Model id pinned; prices checked against the published price; 4.5 recomputed | research | Price check note with date | No freeze (F) | blocked on O-04 | b75:731 |
| R-15 | Tool set frozen with E1-E8 answered | research | Frozen tool list with hashes | No freeze (F) | blocked on O-12, E-18..E-21 | b75:732 |
| R-16 | Grid levels, tempo bands, patterns and preset list frozen | research | Frozen grid table | No seal (F) | blocked on E-05 (preset list from the qualified release) | b75:332, 735 |
| R-17 | Pilot rule aligned to 13.R5: every started attempt counts; eight accounted statuses per arm; enforceable pilot ceiling and next-pair reservation; no factor-2 fallback | research | Revised 7.2-7.3 text | No pilot GO (P) | open; b75 7.2 contradicts it | steer.md:791, 2034; b75:624-628 |
| R-18 | Money rule aligned to 13.R5: billed USD, equal C, worst-case W kept apart; guaranteed n only if C is enforceable; contingency never for routine overruns or added pairs; W vs pot feasibility | research | Revised 3.4, 4.5-4.7 text | No freeze (F) | open | steer.md:791, 2025-2032; b75:302-313, 365-415 |
| R-19 | Retry rule: one eligible retry defined; retries never reset the song's allowance or pick the last success | research | Revised 3.3 and 6.7 text | No freeze (F) | open | steer.md:2032; b75:295-296, 598 |
| R-20 | Ceiling-curve sensitivity proved on mocked prefix-equivalent runs, or labelled an approximation | research | Proof run log or label in 3.2 | No freeze (F) | open | steer.md:2011; b75:270-274; b82:176 |
| R-21 | Matched-request rule split into fixed parts (byte-equal) and permitted state-dependent parts | research | Revised 2.4 text | No freeze (F) | open | steer.md:2007; b75:163-165; b82:141 |
| R-22 | Result wording: numeric interval language; margin as a discussion threshold; a rule for a floor or ceiling in Q | research | Revised 6.5 text | No freeze (F) | open | steer.md:2040; b82:75-87 |
| R-23 | Disposition of b82's 23 findings (1 blocker, 9 major, 13 minor) | research | Dispositions record committed | No freeze; RP-190 acceptance unmet (F) | open | b82:12 |
| R-24 | Pre-run probability table recomputed at the funded n | research | Committed table | Main set does not open (M) | blocked on the pilot | b75:575-576 |
| R-25 | Post-pilot dated deviation entries for C and other ceilings, n, B and the table | research | Deviation entries with EST times | Main set does not open (M) | blocked on the pilot | b75:639-640, 743-744 |
| R-26 | Protocol frozen in its own file; sha256 posted publicly; reviewer comments and dispositions committed | research | Frozen file, public post URL and time, comment record | No pilot (P) | blocked on O-02, O-15 and every F row | b75:61-65, 742; b70/part-5-7-8-9-11.md:76 |
| R-27 | Newcombe method 10 checked against the published rows and level | research | Check note | Analysis wording (A) | drafted (b11 check exists; repo function is method 8 until E-12) | b11:7-15; steer.md:779 |
| R-28 | Outcome-blind trigger script; independent cost custodian computes pooled numbers; operator sees no Q | research | Trigger script pinned; custodian named | No pilot GO (P) | drafted (b75 7.3, 8.2); custodian not named | b75:630-633, 650-651; steer.md:2034 |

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

### 3.3 Counts

Rows: 86.

| Side | Rows |
|---|---:|
| owner | 17 (O-01..O-17) |
| lead | 12 (L-01..L-12) |
| engineering | 29 (E-01..E-29) |
| research | 28 (R-01..R-28) |
| **Total** | **86** |

| State | Rows | Ids |
|---|---:|---|
| open | 54 | O-01..O-17; L-03, L-04, L-05, L-07, L-08; E-06, E-08..E-14, E-16, E-18..E-27, E-29; R-04..R-08, R-17..R-23 |
| drafted | 9 | L-12; E-15; R-01, R-03, R-09, R-12, R-13, R-27, R-28 |
| blocked | 22 | L-01, L-02, L-06, L-09, L-10, L-11; E-01..E-05, E-07, E-17, E-28; R-10, R-11, R-14, R-15, R-16, R-24, R-25, R-26 |
| moot | 1 | R-02 |
| pass | 0 | none proved by a recorded source |

Gate split (each row counted once under its earliest gate; E-09 carries F and P and is counted under F): F (freeze)
38, P (pilot) 34, M (main set) 5, A (analysis) 2, opt 3, no gate 4 (L-04, L-05, L-07, R-02).

---

## 4. Sources

| Source | Lines used | Commit |
|---|---|---|
| steer.md (scratch copy of origin/round8/integ) | 771-793, 834, 850, 861-869, 1179, 1683, 1998-2042, 2068-2090 | `6fad041ef` |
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

- "Every owner/engineering/research prerequisite assigned": each of the 86 rows has one side, and the sources'
  prerequisites (b75 §11.1, §11.2 E1-E19, §12 items 1-13, §13 markers; b40's 9 flagged lessons; b22's critical path
  steps 1-10; b19 2.10) all map to a row. L41 is assigned to the lead, but no requirement can be written until its
  facts arrive (L-05).
- "exact evidence and stop condition": every row names both.
- "no pass inferred": no row is pass. MG-1078 and MG-1101 are shown as implemented on integ-next only, as steer.md:1683
  says, and are still blocked for this study.

Not met now:

- RP-190 asks for a "readiness tracker with no open prerequisite". 54 rows are open and 22 blocked, so the study is not
  ready. That is the true state, not a defect of the register.
- Several rows depend on choices the owner has not made (O-05, O-12 contradict between b42/b75 and b75/13.R5), so the
  exact evidence for E-18..E-24 may change after those answers.
- The MG-1047..1050, MG-1054..1058, MG-1081 and MG-1109 folds are "as applicable" in the steering text; what each must
  show for this study is [engineering confirms].

## 6. What remains

Before T6, research at $0 (not blocked): R-04..R-08, R-17..R-23 (12 rows). These are the 13.R5 corrections, the b82
dispositions and the amendment drafts. R19-28's note (`b76/r19-28-preregistration-coverage.md`) lists the same gaps.

Before T6, blocked on the owner: O-01..O-17. Blocked on the lead: L-03, L-04, L-05, L-07, L-08 (no build needed).
Blocked on engineering answers that need no paid call: E-18..E-27 can be answered on mock runs once a study route
exists; E-06, E-08..E-11 need ids (L-03).

After T6 and X06: L-01, L-02, then E-01..E-05, E-07, E-17 recorded pass on a named study build; L-06, L-09..L-11;
R-10, R-11, R-14..R-16; then the freeze (R-26). After the pilot: R-24, R-25, O-14. MG-1129 (E-12) only before the
analysis. Each row becomes pass only when its named evidence is committed; this register infers none.
