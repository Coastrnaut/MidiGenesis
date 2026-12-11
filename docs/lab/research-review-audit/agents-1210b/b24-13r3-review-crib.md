# B24: review crib for ChatGPT's 13.R3 (research direction and R19 task plan)

Doc-only research agent, 2026-12-10 (EST). Reads only. No outcome or adherence value of RC1 is stated here.

**Note first.** ChatGPT's 13.R3 is already on `round8/integ`, commit 9de1090c7 (11:24 EST), in
`docs/lab/engineering/steer.md` §13. Its research pin is 9d4884ca2. That pin is older than almost all of
agents-1210b (b1-b17) and rulings §34-§38. So most clashes below come from timing, not from a wrong view. Section 3
pre-maps its real R19-01..R19-40 list.

## 1. Facts and decisions from today that 13.R3 may contradict or duplicate

| # | Fact or decision | Source | What to check in 13.R3 |
|---|---|---|---|
| F1 | Newcombe "method 10" = Wilson limits with the **continuity-corrected phi**. Goldens are fixed. Repo code computes method 8 under a method-10 label. | rulings §36; b11 | 13.R3 §4 says method details "require primary-text verification". That is done. Cite §36, do not re-verify. |
| F2 | T1's interval is re-reported under method 10. The 0.208-0.420 figure is method 8. It is a disclosure item. | §36 item 3; b11 | 13.R3 §2 table quotes 0.208-0.420. Mark it stale. |
| F3 | Method fix = MG-1129 (post-run sweep): keep old numbers, relabel method 8, add method 10 with goldens. | §37 update; §36 item 4 | Hand-off H4 duplicates MG-1129. Fold, do not re-ask. |
| F4 | E52-r2: registered not_run stands. No rerun, no re-analysis. A redesign is backlog only. | §38 | Any R19 task that "completes" E52 contradicts §38. |
| F5 | E32 is reported in three lines (frozen not_run; corrected-build re-analysis; planned rerun after MG-1111). | §25 (ii), §29 + correction | 13.R3 agrees. Check R19-02 keeps three rows. |
| F6 | `fullsong --mock yes` reaches the **real** adapter. `--dry-run` is ignored and sends. Route takes no brief (fixed reference and a hard-coded system text). | b9 §1 (R1-R3), C2; b15 F4 | 13.R3 H1 says "verify the route writes a fresh song". Already known: it does not. |
| F7 | MG-1127 = fullsong variants on the key ring (13.R2a); lead treats it as FS-A. FS-B (brief, form, tool-turn bound) and FS-C (records, resume) follow MG-1078/1079. | 13.R2a (91af73e51); b9 §4 | H1/H5 should name MG-1127, FS-B, FS-C, MG-1078/1079/1101, not new work. |
| F8 | Plan-token fix = MG-1128 (also the T2 observability fields). | §34 O-c result; §35; b6 §8-9 | 13.R3 G3 "bounded plan limit" duplicates MG-1128. |
| F9 | b9 W arithmetic: at the full 140-window form, arm T's worst case is hundreds of USD per song (8 tool turns). A smaller form and a tool-turn bound are needed together. | b9 §5; b14 §5.3 (form ladder) | 13.R3 §4 bounds ("16 total requests", "12 tool rounds per song") do not fit a 140-window route. Flag. |
| F10 | Red team of the 400 USD v1 (b2): 4 blockers. F1 T arm holds the judge (window_check_draft). F2 "tools" is a bundle. F3 all-windows conjunction is a floor/ceiling. F4 no brief input. | b15 §1, §7 | 13.R3's primary is again a "binary conjunction". It gives both arms validator diagnostics (partly answers F1/F2). It does not answer F3. Ask for window-share primary or form shrink. |
| F11 | "MCP tools" in fullsong are harness tools, not the MCP registry. | b15 F5; b9 | 13.R3 lists 23 registry tools. Fullsong does not expose them. Also: role tools are capped at **20** (CLAUDE.md Round 3 rule). 23 breaks that cap. |
| F12 | Literature gap wording: "no study gives the same LLM a typed musical tool set and compares full multi-track MIDI songs with and without it at a matched budget". CSyMR narrows C05; ScoreSpeak abstract only. | b3 Synthesis; b17 §1.3, P1-P7 | R19-12/13/22 repeat this. ReAct, ComposerX already registered. |
| F13 | Ledger: research recommends **hybrid C** (own RP file, v2 schema, `spec_commit`, `closed_by`, RP/MG links, possibly `.autonomy/research-ledger.json`). Keep all eight skills; no lighter template pilot unless the owner asks. | b16 §4-5 (D1-D3) | 13.R3 D/R19-23/H8 asks for a "compact artifact pilot". That needs an 11.10 Q5 owner amendment. |
| F14 | Listening packet defaults: RMS -23 dBFS, -1 dBFS peak (not LUFS); pad short excerpts, never shift start; FluidSynth + FluidR3_GM; Part B excludes O and O-min songs; no MG-632 ranking. | §34 (b5); b5 §3-4, §15 | 13.R3 §3C matches the excerpt rule. Check R19-08/H7 do not reopen these. |
| F15 | O seeds and numbering: pairs 1-40 in brief order, seed 4 before 5, odd pairs O first. Listening draw seed 20261210, A/B order seed 20261211. | §34 O-f, O-h | Any new seed or order proposal for O is a clash. |
| F16 | Form guard: report only; ranges kept for 5 ambiguous briefs; length = `--duration 180` +-20%, last note end; sections by count only. | §34 O-g; b12 | R19-07 rubric must not re-rule O's guard. |
| F17 | Billing refusals before any token are rerun as the same cell (attempt 2). Uncertain sends never resent. | §32 update 2; CLAUDE.md d411c809d; §34 G2-G3 | 13.R3 §4 asks for a "new registered owner-approved rule". A standing owner rule exists; the 400 study only cites it. |
| F18 | Brief set protocol for the 400 study: about 215 sealed, 10 pilot by seeded split, blind custodian, salted seeds, overlap audit. | b14 §0, BQ1-BQ5 | 13.R3 uses 8 pilot briefs and "up to 150". Reconcile, do not redo. |
| F19 | b2 funding: 40 USD reserve, retry 10%, n in [60,150]; triggers T1'-T5'. Repairs 2. Primary over all intended pairs. | b2 §4-5, §8 | 13.R3: 40/300/60 split, one repair, primary on pairs with both outcomes defined. Three real differences. |
| F20 | Merge map outside paper: 557 files mapped; research ends at 19 (24 while the funding files stay). | b1 §2-3, §6 | R19-14/31 duplicate b1 + a9. |
| F21 | T6: earliest Sun 12-13 ~08:00 EST; quiet window holds 6 entries; a failed quiet entry is recorded not_run. | b13 §4; §37 | R19-01 closeout inventory overlaps b13. |

## 2. Review criteria for each R19 task

Tick all seven. A task that fails one is countered, merged or parked.

1. **Doc-only or hand-off.** No build, binary, token, test edit, product code, CMake or MG spec. Engineering parts are
   written as a hand-off (problem, evidence, proposed MG change, acceptance test).
2. **Acceptance is checkable by reading files.** A count, a hash or a named row, not "complete" or "honest".
3. **Files named.** Exact inputs with a commit; one exclusive output path.
4. **Frozen files untouched.** deviations.md, preregistration.json, frozen.json, multiplicity_registry.json,
   experiments-r6.md, claim-table-rules.md, v2/decision-rules.md, RC1 protocols cited by deviation items,
   study400-funding-triggers.md and amendments 001-004, and the 23 repath.cpp paths. New text only as new files or
   appended amendments.
5. **Docs cap.** Research ends at 19 files (b1 §3). 13.R3 proposes 40 files in a new `r19-work/` folder. Prefer
   appending to an existing agents-1210b file or a topic target; each new file must name its merge target and
   delete date.
6. **No duplicate.** Not already covered by b1-b17, a1-a9 or a ruling (section 3).
7. **No money without a cap.** Any send needs a new dated owner cap and new keys (RC1 keys expire Dec 13). Also:
   no holdout path, no RC1 outcome read before the rules are hashed, one listener reported as one listener.

## 3. 13.R3 tasks already done or in flight

"Done" = a file exists that the task can cite and extend. "Partial" = the task adds something new.

| R19 | Topic | Status | Existing file(s) |
|---|---|---|---|
| 01 | Closeout inventory | Partial | b13; agents-1210/a1, a4; rulings §19-§20 |
| 02 | Result slots A-J | Partial | b7 (M17-M19 slots E/G/H); a1 |
| 03 | Failure lessons | Partial | b6 (plan tokens, A1-A4, L1-L2); b9; §31-§32 (key switch) |
| 04 | Lane synthesis (O, RR, T1, T2) | Done (plans) | b4; §34-§35 |
| 05 | Old H2/H3 crosswalk | Done | b2 §7 (transfers / obsolete / new rows) |
| 06 | Route fidelity | Done (fullsong) | b9 §1; b15 F2, F5 |
| 07 | Primary rubric | Partial | b2 §3; b15 F1, F3, F7, §8; b12 (O guard only) |
| 08 | Listening receipt | Done | b5; listening-plan-owner-60min-draft.md; §34 |
| 09 | Reuse matrix A-D | New | (s1, a1 as inputs) |
| 10 | Claim patch | Partial | b17 P1-P7 (C05); b3 |
| 11 | Reproduction receipts | New | rev13-reproduction-plan.md; trackA-commands.md |
| 12, 13 | Literature | Done (tool use) | b3; b17; lit-sweep-2026-12.md |
| 14, 31 | Doc census, outside-paper map | Done | b1; agents-1210/a9 |
| 15 | Arm protocol | Partial | b2 §2; b9 C5, C7, §6; b15 F2, F8 |
| 16 | Brief sampling | Done | b14 |
| 17 | Limitations | Partial | b7 (M22-M29); b8 |
| 19 | Analysis and power | Partial | b2 §4-5; b11; §36; b15 F14-F17 |
| 20 | Oracle cases | Partial | b2 NE5; b15 §8 |
| 21 | Funding amendment | Partial | b2 §8 (T1'-T5') |
| 22 | Novelty | Done | b3 gap wording; b17 §1.3 |
| 23 | Ledger and profile | Done | b16 |
| 25 | Manuscript patch | Partial | b7 (M1-M36) |
| 27 | Guide patch | Partial | b10 |
| 29 | Design red team | Prior round done | b15 (on b2; R19-28 still needs its own) |
| 24, 26, 28, 30, 32-40 | Synthesis, review, packets | New | depend on the above |

Engineering hand-offs: H1 = MG-1127/FS-A-C + MG-1101 (b9); H3 = b2 NE5; H4 = MG-1129; H5 = MG-1078/1079 (b9 §3);
H7 = b5 (packet spec); H8 = b16 E1-E2; G3 limit = MG-1128.

## 4. Template: accepted R19 task -> research Spec Kit feature (from b16 §7)

1. **Allocate** the next free RP id with `"plan_id": "R19-NN"` (v2 entry: id, plan_id, title, kind, priority,
   status `planned`, acceptance, spec `specs/rp-NNN-slug`, spec_commit null, predecessors, links [], closed_by null).
   History event `allocated`. One commit.
2. **specify:** question, inputs with commit, output paths, FR (checkable by reading files) and SC (a count or hash).
   Standard FRs: frozen files byte-identical; rules hashed before any outcome is read; no holdout path; every number
   labelled exploratory or confirmatory.
3. **clarify:** defaults recorded as reversible research-lead decisions.
4. **plan:** method, frozen-file list with sha256, outcome-blind note; data-model and quickstart only if needed.
5. **checklist:** generate, then tick 100% before analyze. Add the nine research items (b16 §3.3): frozen list,
   outcome-blind, holdout prune, primary sources with claim and limitation, no fabricated listening, paid cap named,
   exploratory label, evidence files per FR, hand-offs with MG change and test.
6. **tasks:** one task per output file or section; the last records SC counts and hashes in status.md.
7. **analyze:** fix every finding in spec or plan before implement.
8. **implement:** one commit per task.
9. **converge:** every FR has evidence; gaps become tasks.
10. **Hand-off** if product work is needed; add `{"mg": "MG-NNNN", "relation": "handed-off"}` once engineering allocates.
11. **Governed docs touched:** `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` only through the
    build token, below normal, `-DMODE=try` (rc 2 on every try = not run).
12. **Close:** status `done`, spec_commit, closed_by {commit, files with sha256, checks}; history event `done`.
    Under D3, remove the spec folder before merging to main.

Owner decisions this template waits on: b16 D1 (option C), D2 (ledger location), D3 (branch-only specs).
