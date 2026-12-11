# b147: /speckit-specify input text for the P0 and P1 research rows of alloc-research.md

Doc-only research draft, 2026-12-10 (EST). Input: `C:/GIT/MidiGenesis-tmp/alloc-research.md` table A (P0 9 rows, P1 12
rows = **21 blocks**). Nothing is bound: no specs/ folder exists for these ids and no Spec Kit skill was run. Once a row
is bound (`mg_ledger bind` / research ledger), paste its "Description" block as the `/speckit-specify` argument and use
the slug for `specs/rp-NNN-<slug>/` (RP-031 has no spec folder today; it gets `specs/rp-031-<slug>/`). Outcome-blind:
no run output, cells file, MidiGenesis-out folder or rulings-2026-12-10.md read; no holdout path touched; no money.
Shas are the last commit touching the file on research/paper at f8ed5578f. "steer" = `docs/lab/engineering/steer.md`
at 844e3741f (§11.x at 3294afcef); "CR" = closure register at 93335f23b; folder `A/` = `docs/lab/research-review-audit/agents-1210b/`.

**Constraints common to every block (append to each description):** outcome-blind until T6 (no RC1/lane result, cells
file, MidiGenesis-out folder or rulings outcome sections read before the row's predecessor allows it); any find/grep
under out/ or the repo root prunes the holdout folder first and never opens it; research never implements product
changes (no src/, CMake, presets, tests, MG ids; engineering needs go to the lead as briefs); no money is spent and no
provider is called; frozen and registration-listed paths (tools/ledger/repath.cpp) are read only; no AI attribution.

## P0 rows (9)

### RP-190 study-design-v65-lock: 400 USD study design v6.5 to an H1-lockable text
Description: Bring the 400 USD study design (GEN vs P+, F16) to a text that can be hashed at H1. It starts from
`A/b105/part-1-design-v6.5.md` and `A/b105/part-1-v6.5-dispositions.md` (both f8ed5578f; b140 F1-F20, b141 gaps 1-5 and
the owner literals of `A/b136-h1-literals.md` 84f69cd64 placed), red team `A/b140-v6.4-redteam.md` (bc83d8034), the ST
check `A/b113/` (0be704f28) and d* code `A/b103/dstar_r12.py` (6470ba5b5). In scope: recompute rho, W, U, n_G and the
fixture domain at N = 3 (144 dispatches), state N = 4 (192) in Appendix Z, write pilot rules G2 and estimand rules G3 to
match steer §8, and carry the three owner literals still owed (legacy L2, L3, L6, b143 §13) as blank owner cells.
Out of scope: the H1 hash itself, registration, pricing and any send. Success criteria: the dispositions file lists every
b140 F-id and b141 gap with a section; an independent `python -I` re-run reproduces n_G >= 100 at the stated U edge and
g_max; G2/G3 text matches steer §8 in meaning (reviewer table); the §23a byte-range rule passes a dry hash; ST PASS.
Predecessors: RP-191 (literals record); RP-196 (50-line PASS) before the lock only.

### RP-191 floor-funding-trigger-record: Floor and funding-trigger record
Description: One dated record that fixes the owner's funding floor and the H1 literals against the sealed trigger rule.
Sources: owner floor 2026-12-10 14:58 EST (n_G >= 100, 120 preferred, no waiver after pricing), owner answers to packet
`A/b132-owner-packet-v6.4.md` (b199e6f17) recorded verbatim in `A/b136-h1-literals.md` (84f69cd64; 17:50 EST, X exposure
restated 18:03 EST, 17:50 line kept as superseded), the sealed trigger rule T1-T6 and amendments 001-004. In scope: cite
each literal verbatim with its EST time, mark trigger amendment 003 as owner-approved, rejected or superseded by decision
1, and confirm the sealed files' blob hashes are unchanged. Out of scope: any new owner literal (L2/L3/L6 stay owed),
pricing, and the F0b-4 receipt itself. Success criteria: the record quotes every literal with time; amendment 003 has
one disposition with source; `git hash-object` of each sealed file equals its recorded hash; the record's commit time
is before any F0b-4 price receipt. Predecessors: none (owner words exist).

### RP-196 redteam-50-lines-pass: 50 red-team lines with v6 text and a non-writer PASS (CR-17)
Description: Close CR-17: each of the 50 red-team lines on the study design needs v6.x text and a PASS from a reviewer
who wrote none of v6-v6.5. Lines: 48 scored rows (32 from `A/b101-v5-redteam.md` 09cc69fc5 and 16 inherited from b82/b89)
plus 2 notes, listed in `A/b103/part-1-b1-b2-rows.md` §3; later reviews `A/b110-v6-redteam.md` (6fab982dd),
`A/b114-v6.1-redteam.md` (378f51e82) and `A/b140-v6.4-redteam.md` (bc83d8034, 13 majors) are included. Dispositions
already exist in `A/b105/part-1-v6*-dispositions.md`. In scope: a table of 50 lines with v6.5 section cite, the
disposition and a PASS column filled only by a non-writer with a citation. Out of scope: changing design text (that goes
back to RP-190). Success criteria: 50/50 lines have a section cite and a PASS with citation by a named non-writer; 0 open
blocker or major; counts committed with the table. Predecessors: RP-190 (v6.5 text final).

### RP-200 f0-receipt-reviews: Research review of the 12 F0 sub-check receipts
Description: Review the 12 F0 sub-check receipts that gate the 400 USD study (state in `A/b103/part-2-endpoint-coverage-
residuals.md` §4.3, 6470ba5b5: 9 FAIL, 3 BLOCKED/UNKNOWN). Research owns each rule text and expected value; the lead
owns the receipts. In scope: for each of the 12 rows, the rule text, expected value, receipt path and sha256, and a
non-writer review verdict; MG-1096 tracked as a 13th row outside the 12. Out of scope: producing receipts, running
binaries, closing any row by prose. Success criteria: 12/12 rows have a committed receipt sha256 and a non-writer PASS
(or stay open with the missing piece named); 0 rows closed by prose; MG-1096 row present and separate.
Predecessors (engineering): GEN adapter (rows 1, 2), MG-1133 (3), MG-1101/1133 (4), MG-1101 + probe (5), MG-1127 (6),
NE6' (7), MG-1079 (8), tokenizer bound B6 (9), NE5' + MG-1134 (10), MG-1134 (11), halt tests B7 (12).

### RP-201 b1-study-method-closure: B1 study-method closure (CR-15)
Description: Close CR-15 / B1 on all five items of steer §8: (1) the lead's both-arm F0b-4 synthetic ceiling receipt
with G1 <= 4/40 per arm, RT-reviewed; (2) ST's independent re-run of d*; (3) the same-ceiling mock (GEN G6); (4) the
decision-table hash; (5) the owner floor record. Starting material: d* code and output `A/b103/dstar_r12.py`,
`dstar_r12_output.txt` (6470ba5b5), the d* lemma in `A/b113/st-check-v6.1.md` (0be704f28), design v6.5 §1, §12, §16.
In scope: one closure table, one receipt hash per item, the ST re-run report. Out of scope: producing the engineering
receipts or mock. Success criteria: 5/5 items each carry a receipt hash; ST's independent re-run gives d* - d <= the
larger cap-stop share (<= 0.046 where G1 holds) and abs(dstar_ST - dstar_r12) <= 0.005 on the 120 b103 scenarios;
denominator and domain committed before pricing (timestamps compared). Predecessors: RP-191; RP-190; eng: B1 receipt,
GEN G6 mock, GEN adapter (B2) per CR-15.

### RP-202 b2-money-safety-proof: B2 money-safety independent ST/RT proof
Description: Independent proof that the money rules cannot overspend: kappa(S + H) + R <= Cap per pot and the sum over
pots <= 400,000,000 micro-USD, plus research review of the lead's exact-binary zero-send fixtures (steer §9 list).
Starting material: `A/b98/part-3-money.md` (673d6cf73), design v6.5 §11, §13, §13.1-13.2 and dispositions b140-F1/F2.
In scope: ST proof text checked by RT; a fixture review table covering every §9 class (contention, cap edges, crashes,
partial write, disk full, corrupt journal, killed child, price change, overflow, refusal vs 429). Out of scope: writing
fixtures or driver code (engineering). Success criteria: proof text has an RT PASS with line cites; every §9 class has a
named passing log reviewed by research; 0 sends in any reviewed log; all amounts in integer micro-USD.
Predecessors: eng: MG-1079 FR-002 journal, MG-1127 AC, NE6' pair driver (B4).

### RP-204 p5-probe-protocol: P5 and MG-1101 probe protocol (CR-24)
Description: Write and commit the P5 lane protocol for cost and process only, with the MG-1101 probe's funding stated
inside P5's 5 USD. State now: package verified against main (order, briefs, protocol, item 56) and GO conditioned on the
driver sha plus a passing no-send test, per commit 4ad6ce480 ("rulings 112"); lane templates in
`A/b134-closeout-templates.md` (f9c846471); option notes `docs/lab/research-review-audit/surplus-options/`. In scope:
protocol text, funding line, named no-send test log, the GO checklist. Out of scope: any send, outcome use, pooling with
RC1, choosing the funding source for the owner. Success criteria: protocol sha committed before the first P5 send; the
funding line names the probe's source; the no-send test log is named with its sha256; the protocol states "no outcome
use" and "not evidence". Predecessors: lane O ends; eng: MG-1101.

### RP-205 p2-protocol-key5-release: P2 protocol and key-5 release facts (CR-25)
Description: Write the P2 lane protocol (about 50 new-brief pairs, cap 60, exploratory; starting text
`surplus-options/p2-o-extension.md`) and the record of research's four facts that release key 5 to the frozen ring once
O, P5 and P2 have ended and reconciled (CLAUDE.md per-lane key rule of 2026-12-10 14:58 EST). In scope: protocol text,
the four facts with sources, the release record template. Out of scope: any send, key handling, spend. Success criteria:
P2 protocol sha committed before its first send; the release record states the four facts with sources and is dated
after O, P5 and P2 reconcile; 0 key-5 frozen-ring sends before the record (checked from the lead's process log).
Predecessors: RP-204; lanes O, P5, P2 end.

### RP-206 quiet-window-readiness: Quiet-window readiness check (CR-23)
Description: Research's readiness check for the quiet window in which E06, E29, E41, E46 and E49 run with nothing else on
the machine. In scope: a checklist with one "paused" log line per lane and per driver (paid and offline), the PAUSE
marker check per driver (today only P1's driver checks it), the recorded window start time after the last "paused"
line, and a note that no build, gate or token is taken in the window. Out of scope: implementing the marker (eng B8)
and running the entries. Success criteria: every lane and driver has a cited "paused" line; window start time recorded
after the last one; 0 builds or gates in the window (from the lead's process log). Predecessors: eng: B8 PAUSE marker.

## P1 rows (12)

### RP-031 rc1-stage2-report: Provider experiments, RC1 stage 2 registered analysis and report (rescope)
Description: Rescope existing RP-031 to its remaining 0 USD work after T6: the registered offline analysis steps and
filling the stage 2 report. Sources: `docs/lab/paper/v2/rp031-protocol.md`, `rp031-report.md` (skeleton),
`rp031-stage1-commands.md`; method 8 stays the RC1 method (bytes and text unchanged). In scope: fill every report slot
from released files, trace each number to a file and sha256. Out of scope: pooling with any lane or supplement, method
10, any new send. Success criteria: rp031-report.md has no empty slot; every number cites a released file and sha256;
the method-8 bytes hash is unchanged; non-writer PASS. Note: no RP-031 spec folder exists yet (needs specs/rp-031-...).
Predecessors: T6.

### RP-188 rc1-internal-draft-review: RC1 internal first draft and review (manuscript + technical report)
Description: Finish the internal first draft of `docs/lab/paper/manuscript.md` and `technical-report.md` (steer §5
item 5) with no RC1 outcome text before T6. Starting state: REV-16 split; line reviews `A/b115-tr-line-review.md`
(7d54fe917), `A/b118-ms-line-review.md` (bd7e7220c), `A/b139-tr-review.md` (682ffa208; 0 blocker, 5 major, 12 minor);
fix logs `A/b123-ms-fixes-log.md` (6a83a9586) and `A/b142-tr-fixes-log.md` (ca2cbeb8c, 17 findings applied);
consistency `A/b133-ms-tr-consistency.md` (455967288) and open items `A/b138-open-items-log.md` (75b5553dc). Folds RP-C.
In scope: disposition every b139 and b133 item with a commit, a re-check pass. Out of scope: RC1 numbers (placeholders
stay). Success criteria: every b139 finding and b133 item has a disposition and commit; re-check finds 0 unsupported and
0 contradicted claims; 0 outcome sentences; every RC1 slot is a placeholder. Predecessors: none.

### RP-189 docs-lab-inventory-merge-plan: docs/lab inventory and merge plan (toward < 40 docs)
Description: Inventory every git-tracked docs/lab file outside docs/lab/engineering (687 .md today, holdout pruned) with
owner, readers and class (frozen/registered or living), and map each living doc to one of the 19 research targets
(total < 40). The plan moves and deletes nothing. Starting points: `docs/lab/research-review-audit/ledger-audit-2026-12-09.md`
(010fd163d) §4, steer §11.10 Q7 (3294afcef). In scope: inventory TSV, map (keep / merge target / retire-after-X06),
honest counts (pages, files, protected). Parked docs-system records (steer 11.10, documentation-modernization.md, DV/DM
lists) are marked keep. Close or carry reviews.md open items 21-22. Out of scope: any move or delete. Success criteria:
every file listed with class and readers; every living doc mapped; research target = 19 and total < 40 stated; 0 frozen
or repath.cpp registration paths in any merge list; parked records marked keep. Predecessors: none.

### RP-192 rc1-internal-closeout: RC1 internal closeout (CR-28)
Description: The RC1 internal closeout record, separate from any study, registration or publication: receipts 1-4,
M-28/M-29, the 20 placeholders, REV-17/A-D, the per-entry disclosure register (REV-11), and E44-r2 as class D final in
its own row with no rerun. Starting material: `A/b134-closeout-templates.md` (f9c846471), `A/b109-receipt1-refresh.md`
(8f4e81db2), `A/b96-receipt1-process-inventory.md` (623483ccc), `A/b76/r19-36-rev-closeout.md` and
`r19-17-limitations-register.md` (8f4e81db2). Folds RP-A (R19-01, 02, 09, 17, 36). In scope: one row per registered
entry, supplement and lane with status, build id and intended/attempted/evaluable counts or "unknown". Success criteria:
every row present; 0 invented values; every listed disclosure sentence present; reviewer PASS with citations.
Predecessors: T6; RP-031.

### RP-193 rc1-supplement-report: RC1 supplement R-1..R-6 descriptive report
Description: Report the six paid supplement blocks R-1..R-6 apart from RC1 (XC-13), descriptive only, from the frozen
protocol (commits 943095e2f and fe52db931). Starting material: `docs/lab/research-review-audit/rc1-supplement-block-
checks.md`, `rc1-supplement-spend-plan.md`, `docs/lab/paper/v2/paid-supplement-draft.md`. In scope: each block's 15-21
checks with source, spend shown billed vs booked. Out of scope: pooling with RC1, inference, new runs. Success criteria:
every check of every block reported with source; frozen protocol sha256 unchanged; 0 pooled or inferential statements;
billed and booked spend both shown. Predecessors: T6; RP-031.

### RP-197 q9-reference-provenance: Q9 reference provenance and bounded domain
Description: Fix the Q9 endpoint rule before freeze: independent reference provenance, a bounded domain and one uniform
descriptive fallback (plan `A/b108-q9-q11-receipt-plans.md` §Q9, 5ab4c8bfd; cases `A/b76/r19-07-primary-rubric-cases.md`,
8f4e81db2; endpoint `A/b98/part-4-endpoint.md`). Calibration uses synthetic cases only, by a blind Q9 reviewer. In scope:
rule text, planted pass and fail cases with expected values, fallback text, the census receipt check. Out of scope:
the census tool (eng GEN adapter G1). Success criteria: rule text frozen by hash; planted cases give the expected values;
fallback text fixed before H1; Q9 reviewer PASS; the census receipt names every reference source.
Predecessors: eng: GEN adapter G1 census (B2).

### RP-198 q10-lineage-multiset: Q10 lineage and independent multiset
Description: Close Q10 on the five-origin lineage sidecar and the independent SMF note multiset from NE5' (plan
`A/b108-q9-q11-receipt-plans.md` §Q10, 5ab4c8bfd; endpoint `A/b98/part-4-endpoint.md`). In scope: origin classes listed
in the design, the checker's expected class for 13 + 7 planted cases, review. Out of scope: the sidecar and NE5' code.
Success criteria: the checker report on the 13 + 7 planted cases gives the expected class each time; the five origin
classes are listed in design v6.5; RT PASS. Predecessors: eng: MG-1134 sidecar AC; NE5' (B3).

### RP-199 q11-window-outcome: Q11 window outcome rule, uniform or prospective
Description: Fix the Q11 window-outcome rule uniformly or prospectively so offline accepted material fails a window (plan
`A/b108-q9-q11-receipt-plans.md` §Q11, 5ab4c8bfd). In scope: rule text, planted negatives (missing result, truncated
accepted answer, offline material) and positives, the rule hash placed in the design. Out of scope: MG-1134 code.
Success criteria: in planted fixtures the result.json negatives fail and the positives pass; the rule hash is in design
v6.5 before H1; RT PASS. Predecessors: eng: MG-1134 window-outcome AC.

### RP-203 h1-registration-package: H1 registration package (draft only)
Description: Turn the registration draft into the final package text on the locked v6.5. Starting state:
`A/b143-h1-registration-v2.md` (f8ed5578f; replaces `A/b141-h1-registration-draft.md` 57c7d1783), design v6.5,
literals b136. Registration itself, the dated 400 cap, keys and publication wait for separate owner authority (CR-31).
In scope: close every b141 §14 gap, cite the H1 sha256, show predecessors B1, B2, F0 exit, MG-1096 and design review as
PASS, keep owner cells L2, L3, L6 and the authority line blank until given. Out of scope: hashing H1, sealing, spending.
Success criteria: package cites the H1 sha256; 0 open b141 §14 gaps; each predecessor shown with its PASS record; owner
authority line blank. Predecessors: RP-190, 196, 197, 198, 199, 200, 201, 202; eng: MG-1096; owner literals.

### RP-207 exploratory-lane-reports: Exploratory lane closeout reports
Description: Closeout reports for the exploratory lanes T1b, RR, P3, O, P5 and P2 from the templates in
`A/b134-closeout-templates.md` (f9c846471), with P1 only as a cost/process scale reference from a field list fixed in
advance. Protocols: `t1b-protocol.md`, `rr-replication-protocol.md`, `surplus-options/p1..p4`. In scope: fill every
placeholder from the lead's process facts, label each report "exploratory, not evidence", show billed vs booked. Out of
scope: pooling, evidence claims, reading outputs before a lane ends. Success criteria: 0 unfilled placeholders; label on
every report; billed and booked shown; 0 pooled numbers. Predecessors: each lane ends; lead's process facts.

### RP-209 coverage-index-research-rows: Coverage index research rows (CR-11)
Description: Supply the research and red-team rows for the lead's coverage-index.tsv: 281 primary entries and 50
red-team lines (steer §7). Starting material: `A/b104-coverage-rows.tsv` and `b104-make-tsv.py` (922ac9de4). In scope:
one row per research-owned source id with disposition, acceptance, role and evidence status; count summary. Out of
scope: the lead's TSV and its count check (eng B9). Success criteria: a row for every research-owned source id; counts
equal 281 + 50; the lead's count check passes on the merged file. Predecessors: eng: B9 count check.

### RP-233 remove-rounds-inventory: Remove rounds 1, inventory and frozen allow-list
Description: Find every live use of round/Round/R5-R8/round6/r6/r7/r8 in docs/lab paths and text (outside
docs/lab/engineering) and in research Python, and classify each as live or frozen with a reason. Baseline (git-tracked,
holdout never walked): 285 paths, 925 files / 32,822 lines of text, 129 Python files / 2,915 lines; prior wording plan
`A/b103/part-3-rounds-to-backlog.md` (6470ba5b5). Reasons: registration path per tools/ledger/repath.cpp, path named in a
*frozen.json, hash pin, dated record, deviations, gated spec, paper pin, or literature "review round" (other meaning).
In scope: inventory TSV (path, line, term, class, reason), allow-list file, one documented recount command. Out of
scope: any rename or rewording. Success criteria: every match classified; allow-list lists every kept path with reason;
recount reproducible; repath.cpp and frozen.json only read. Predecessors: none.
