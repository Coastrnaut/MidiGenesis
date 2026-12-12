# R19-36: REV-01..REV-18 closeout dispositions

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Nothing was built, run, sent, committed or
edited apart from this new file. No path containing "holdout" was opened, listed or searched. **Outcome-blind**: no
RC1 result file, `result_outcome` field, cells.jsonl status or rulings §55 was read. No RC1 outcome appears here.

Keys used below:

- **RVW** = `docs/lab/research-review.md` at 0ec50cbd9, section 8 action register (RVW:432-449).
- **R18** = `docs/lab/research-review-audit/rev18-reconciliation.md` at 6ebfbb92d, section 3 (R18:49-66).
- **RSB** = `research/paper:docs/lab/research-review-audit/rev-status-2026-12-09.md` at 7748d0451: rev b table (RSB:73-90) and the
  2026-12-10 status note (RSB:353-377).
- **B73** = `docs/lab/research-review-audit/agents-1210b/b73-rev-status.md` at ee18fa352 (newest REV status, written
  at research/paper 997eb98e4): REV table B73:43-60, residuals B73:70-86, RP table B73:96-114.
- **B40** = `agents-1210b/b40-reuse-and-crosswalk.md` at 812556feb, section 6 (transition crosswalk, B40:128-211).
- **X06** = `docs/lab/research-review-audit/x06-research-closeout-checklist.md` at 26a7b404f.
- **STEER** = steering file copy (origin/round8/integ 6fad041ef), read-only.

## Item text

R19-36 (STEER:838): "Close earlier REV tasks: disposition rather than endless review." Inputs: R18; RSB; the
transition crosswalk (B40 section 6 stands in for `r19-work/18-transition-crosswalk.md`); the closeout review R19-33
(blocked on T6). Acceptance: "All REV01-18 rows reconciled complete/superseded/blocked limitation/transferred, source
and next task; no invented done." Research's answer (STEER:1070; `agents-1210b/b70/part-5-7-8-9-11.md:82`): accept;
extend RP-189 (audit-proposed); R18 and RSB are the base. Planned home: b77, then T8 `reviews.md`
(`agents-1210b/b70/part-1-6-10.md:114`).

## What was done

- Took the REV ids and titles from RVW:432-449 and checked them against R18:49-66, RSB:73-90 and B73:43-60. All 18
  ids match in all four files.
- Gave each row exactly one disposition from the four allowed words. "Complete" is used only where a recorded commit
  or file shows the work. Where a part cannot be done or waits on T6, the row is "blocked with limitation" and says
  why. Where the work moved to another owner or study, the row is "transferred" and names where.
- Checked that every commit cited in the table exists on research/paper (`git cat-file -e`, all present).
- Noted where this table differs from B73's state labels and why (section "Changes from B73").

## Disposition table

| REV | Title (RVW) | Disposition | Evidence source (file:line, commit) | Next task and owner | What remains after T6 |
|---|---|---|---|---|---|
| REV-01 | Pin repositories, restore and hash-verify archive, read ledger (RVW:432) | complete | R18:49; RSB:73; B73:43. Commits f9df35020, 54927f996; SOURCES.md badcabdb4; `rev01-archive-reconciliation.md` | Residual only: the empty `neto2026.pdf` in MG-doc, owner (B73:72, R1) | None for research. Owner file fix is outside T6. |
| REV-02 | Source-level audit of counted links and contrary findings (RVW:433) | complete | R18:50; RSB:74; B73:44. Commits 352245e48, a6f090f39; `rev02-source-audit.md`; unreviewed links traced under REV-09 (627cbad30) | None | None. Limitation kept: AI-assisted audit, not external review (R18:50). |
| REV-03 | Freeze and migration check (RVW:434) | superseded | R18:51 (G2: certificates replaced by the lighter check); RSB:75; B73:45. Baseline-readiness note a1ceb76f6, aa7c44336; MG-769 recorded 244efc807 | PM holds conditions C1-C3 before each window (XC-06), PM | None for research. |
| REV-04 | X8 denominators, repair difference, accepted-only selection (RVW:435) | blocked with limitation | Work done: 6b2069231, 687eda93a, f68336317; MS Table 7 and limitation 17 in 0ff3208ee (RSB:76; B73:46). Blocked part: the repair-turn split 48/77/58 and tool-call counts cannot be verified, because the raw MG-286 record is lost (R18:52; `docs/lab/paper/manuscript.md:1196-1200` at 5c60d73b0). | None. The limitation is permanent and disclosed (MS 8.2 item 17). Re-verify only if a hash-verified restore appears (research). | None. The X38 corpus is a new sample, not a restore (R18:52). |
| REV-05 | Claims mapped to evidence type; no overclaim (RVW:436) | complete | R18:53; RSB:77; B73:47. Commits f01559fe7, ceb58382d; `rev05-manuscript-edits.json` | None | Filled RC1 text is rechecked under REV-17 (XC-25), not here. |
| REV-06 | Primary question vs contribution; core narrative (RVW:437) | complete | RSB:78; B73:48. Commits bc2552cc3, f4d39b61f, d6f21f425, c11dd3f4f, 9c7fb731c, 084b19890. MS:1-18 now titles the paper an internal exploratory report (5c60d73b0). R18:54 marked it a closeout blocker before this reframe. | Slot fill SLOT A-J, TR 7, 7.1, 7.2 transferred to REV-11 (B73:75, R4; X06 XC-20, XC-21), research | Slot fills after T6 under REV-11. |
| REV-07 | Novelty matrix with editions (RVW:438) | complete | R18:55; RSB:79; B73:49. Commit 2cb5b5766; Okuda and Jo DOI 1cb810f3d, confirmed a769c746b | None | None. Limits disclosed: SeraEdit code and ComposerX camera-ready not archived (RSB:79). |
| REV-08 | Toulmin audit of all 80 reasons (RVW:439) | complete | R18:56; RSB:80; B73:50. Commits 325fa8624, 1ce8b13c5; contrary fixes a620862bd | None | None. |
| REV-09 | Evidence separation, counting rule, bounds, unreviewed links (RVW:440) | complete | RSB:81 and RSB:322 (open in rev a, done in rev b); B73:51. Commits 026197f34, ce69d9197, 627cbad30; MS limitation 15 in 0ff3208ee. R18:57 (older) said open. | None | None. |
| REV-10 | Treatment fidelity, independent evaluators, negative controls (RVW:441) | transferred | R18:58 (superseded for RC1, open for the new study); RSB:82; B73:52. RC1 gaps bc2552cc3; hand-off 55b47fcd7, 1ca16744c; new-study map e9ef97f94 | Round 8 oracles MG-1102, MG-1103 and placements MG-1037/1044/1045/1047/1049/1050, engineering (lead); interval function and level named before the 400 USD study, research (B73:52) | None for RC1 (registrations unchanged, R18:58). Limitation stays in MS 8.1 (MS:1122-1124). |
| REV-11 | Report E02/E29/E31/E39/E43 and all prespecified limitations with outcome and n (RVW:442) | blocked with limitation | R18:59 (closeout blocker); RSB:83, RSB:362-365 (work committed); B73:53. Register 2eb716696; fill sheets a5ea7a526, d0ab9a35c, 455aed9b3, 80cbdef5a; closeout update bbaccd5ef; MS integration 9a18dc237. Blocked: needs released RC1 outputs. | Fill all 42 entries from verified results; apply R12-M7 (XC-09, XC-14, XC-20, XC-21), research; through RP-192 / RP-A (B73:103, :107) | Everything in the fill: 42 entries with outcome and n; E43, E63 as not_run / holdout_sealed (R18:59); the 17 entry-threat rows (B73:79, R8). |
| REV-12 | Metric validity register (RVW:443) | complete | RSB:84, RSB:358-360; B73:54. Commits 3a90162ba, dd710290c, 781f6bced; R12-M1..M6 in MS 1fa3c8e6e | R12-M7 (reporting rules for RC1 slots) transferred to the REV-11 fills (B73:76, R5), research | R12-M7 applied with the REV-11 fills. |
| REV-13 | Reproduction Tracks A/B/C (RVW:444) | transferred | R18:61 (Track C done; A/B move on); RSB:85; B73:55. Track C1 32c168faf; plan 378503f66, 3234aed39; trackA-commands b54996b80; O5/O7/O8 closed 4b1009bb1 | Step W (XC-19), Linux A-L1..3 (XC-17), macOS M-L1..3 (XC-32), lead builds and runs; O1-O4, O6 dev-fixture runs, lead; independent group NS-13-1..7, new study (B73:85, R14) | Run the legs in the owner's order (Windows, Linux, macOS) and report receipts. Limitation: same-host repeatability only (MS:1370-1374). |
| REV-14 | Matched-budget study protocols; candidate register (RVW:445) | blocked with limitation | R18:62 (register is a closeout blocker); RSB:86, RSB:366-367; B73:56. Commits aa06b19fc, 85b29e809, 7feede747; fold 38e72d300; prereg draft rev 2 eb3e521dd. Register partial: 254e1ea0c, cabef1cf8 (B73:78). | Register cost per cell from RPT T7 (XC-13, XC-24), research; protocol half transferred to RP-D, the 400 USD design (B73:77, R6; B73:110), research and owner | Cost-per-cell register after RPT T7. Owner choices for the 400 USD design. |
| REV-15 | Legal artifact manifest (RVW:446) | transferred | R18:63 (nothing from RC1 is published); RSB:87; B73:57. Commits ee0addc63, c2ad026f7, c758d0b28; new-study manifest e9ef97f94; KIT A15 attestation 38e72d300 | W3C line in `tests/fixtures/musicxml/xsd-4.0/SOURCE.md`, engineering; licence items 1-4, 7, 8 and packaging fixes before any package, new study | None for RC1. |
| REV-16 | Paper split, architecture figure, acceptance flow, claims not made (RVW:447) | complete | RSB:88; B73:58. Split febaab8dd, 354e86c4b, b2b39e3dc; Figure 2 f852632a8, 0ff3208ee; doc-cut decision recorded 523bef346 (XC-26); placement plan fbc7afa15. P019 cell confirmed from `archive/review-wave2/pl.md:62-64` (RSB:372-377, 7748d0451). | The doc cut itself transferred to XC-31 / RP-194, lead and research after X06 (B73:81, R10) | The cut after X06 (XC-31). |
| REV-17 | Re-run citation, locator and number check after final text (RVW:448) | blocked with limitation | R18:65; RSB:89, RSB:361-362; B73:59. First pass and fixes a620862bd, 1cb810f3d, 7e01158d3, 687eda93a, 6ebfbb92d, 738e97a45, 8b0f62aa0, e1a3f60dc; DOI a769c746b; count 113 4b1009bb1; RV note c6a7fb436, 0ec50cbd9. Blocked: the final text is not yet filled. | Rerun on the filled MS and TR, including 2.1-e (XC-25; B73:74, R3), research | The full rerun on the filled text (XC-25), keeping each original objection and its actual disposition (RVW:448). |
| REV-18 | Reconcile the review with owner decisions (RVW:449) | complete | R18 (whole file, c43505749, 6ebfbb92d); RSB rev a cf7ef13e3, rev b a9fe7a9c6; 2026-12-10 note RSB:353-377 (7748d0451); B73:60 | This file is the R19-36 closeout; next home b77, then T8 `reviews.md`, research (L7) | One refresh at T6, since R18 itself is stale (B73:132, S9). |

## Counts per disposition

| Disposition | Count | REV ids |
|---|---:|---|
| complete | 10 | 01, 02, 05, 06, 07, 08, 09, 12, 16, 18 |
| superseded | 1 | 03 |
| blocked with limitation | 4 | 04, 11, 14, 17 |
| transferred | 3 | 10, 13, 15 |
| **Total** | **18** | |

Of the four blocked rows, three wait on T6 (REV-11, REV-14 register, REV-17) and one is permanent (REV-04). The X06
blockers among them stay as in B73:65-66: REV-11, REV-14 (register), REV-13 (run or disposed) and REV-17.

## Changes from B73 (and why)

| REV | B73 state (B73 line) | This file | Reason |
|---|---|---|---|
| REV-03 | done, superseded form (:45) | superseded | The work as written was replaced by the G2 lighter check (R18:51). Nothing more is owed. |
| REV-04 | done (:46) | blocked with limitation | RVW:435 asks to verify all reported numbers. One split cannot be verified, permanently. The rule here says a row that cannot be finished is not "complete". |
| REV-10 | waiting on engineering (:52) | transferred | Nothing is owed for RC1 (R18:58); the remaining work belongs to Round 8 and the new study. |
| REV-13 | waiting on engineering (:55) | transferred | The legs are lead runs; Tracks A/B are not needed for the internal record (R18:61). |
| REV-15 | waiting on engineering (:57) | transferred | Nothing from RC1 is published; the manifest is owed for the new study only (R18:63). |
| REV-16 | ready now (:58) | complete | The P019 item was confirmed after B73 was written (RSB:372-377, 7748d0451). The cut is a separate decided task. |

No other row changed. R18's older "open" marks for REV-04, 06, 09, 12, 16 and 17 (R18:52-65) are overtaken by RSB and
B73 as cited per row.

## Residual sub-items (B73:70-86), where each goes

R1 owner (neto2026.pdf); R2 owner (XC-28 literature scope, at X06); R3 with REV-17 (XC-25); R4 and R8 with REV-11; R5
with REV-11 (R12-M7); R6 owner (400 USD prereg choices); R7 with REV-14 (XC-24); R9 closed (RSB:372-377); R10 XC-31;
R11 superseded (registered file, not editable); R12, R13 done; R14 new study and Round 8; R15 owner (folded into the 400
USD study or left open in MS section 9). None is marked done here that B73 did not already record, except R9.

## Sources (file:line, commit)

- STEER:838, :1070 (6fad041ef, scratch copy). `agents-1210b/b70/part-5-7-8-9-11.md:82` (74fb36f0c);
  `agents-1210b/b70/part-1-6-10.md:114` (26a72d88f).
- RVW:432-449 (0ec50cbd9).
- R18:21-33 (G codes), :49-66 (6ebfbb92d).
- RSB:73-90, :319-331, :353-377 (7748d0451).
- B73:43-66, :70-88, :96-118, :122-133 (ee18fa352).
- B40:128-211 (812556feb). X06 rows XC-13, XC-17, XC-19, XC-20, XC-21, XC-24, XC-25, XC-31, XC-32 (26a7b404f).
- `docs/lab/paper/manuscript.md:1-18`, :1122-1124, :1196-1200, :1370-1374 (5c60d73b0).
- `docs/lab/research-review-audit/ledger-audit-2026-12-09.md:58` (RP-189), :61 (RP-192) (010fd163d).
- Every commit in the table: checked present with `git cat-file -e` on research/paper.

## Acceptance check

| Acceptance words | Met now? | Note |
|---|---|---|
| All REV01-18 rows reconciled | Yes | 18 rows, one disposition each, counts add to 18. |
| Disposition is complete / superseded / blocked limitation / transferred | Yes | Only the four words are used. |
| Source per row | Yes | Each row cites RVW, R18 or RSB, B73 and commits. |
| Next task per row | Yes | Each row names a task and owner, or "None". |
| No invented done | Yes, with one judgement call | REV-04 is not marked complete because one split cannot be verified. REV-16 is complete on the P019 check recorded after B73. |
| Input "closeout review R19-33" | No | Blocked on T6; not used. |
| Output `r19-work/36-rev-closeout.md` and T8 `reviews.md` | No | This draft feeds b77 and T8; the lead places it. |

**Overall: partial.** The row-level acceptance is met for today's record. Four rows stay blocked (three on T6, one
permanent), and the R19-33 closeout review has not happened.

## What remains after T6

- REV-11: fill the 42 entries, the 17 entry-threat rows and R12-M7 (XC-09, XC-14, XC-20, XC-21); then move REV-11 to
  complete only on the fill commits.
- REV-14: the cost-per-cell register from RPT T7 (XC-13, XC-24).
- REV-17: the full rerun on the filled MS and TR, including 2.1-e (XC-25).
- REV-13 (transferred): the lead's step W, Linux and macOS legs, with receipts.
- REV-18: one refresh of this table at T6, then the R19-33 closeout review, then T8 `reviews.md`.
