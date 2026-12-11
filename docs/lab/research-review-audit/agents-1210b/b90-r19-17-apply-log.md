# B90: R19-17 register proposals, apply log

Doc-only research agent, 2026-12-10 (EST). Input: `b76/r19-17-limitations-register.md`, section "Additions needed",
proposals 1-13. Nothing was built, run, sent or committed. No path containing "holdout" was opened, listed or searched.
**Outcome-blind**: no result field, cells.jsonl status, RC1 result file or rulings §55 was read; no RC1 value was
inserted. Line endings kept: `manuscript.md` CRLF, `technical-report.md` and `b46-limitations-draft.md` LF (checked by
counting CR bytes after the edits).

Files changed:

- `docs/lab/paper/manuscript.md` (MS)
- `docs/lab/paper/technical-report.md` (TR)
- `docs/lab/research-review-audit/agents-1210b/b46-limitations-draft.md` (B46, now revision 3, 44 items)

Line numbers below are for the working tree after these edits.

## Result

| Proposal | Target | Decision |
|---|---|---|
| 1 Route B item | B46 | Applied (new item 41) |
| 2 Corpus gap item | B46 | Applied (new item 42), with a correction |
| 3 Model drift item | B46 | Applied (new item 43), reworded to stay within the evidence |
| 4 Metric caveats | B46 item 8 | Applied |
| 5 Build not byte-reproducible | B46 item 27 | Applied |
| 6 Negative-results reporting rule | B46 | Applied (new item 44) |
| 7 Item 2 first sentence | B46 item 2 | Applied |
| 8 Item 19 "no arm B cell has a plan" | B46 item 19 | Applied |
| 9 Section 0 line map | B46 sections 0 and 1 | Applied |
| 10 Listening contradiction | MS 8.2 item 16; B46 items 11, 29 and section 1 | Applied |
| 11 "Byte for byte" on a working note | MS :761-764, :1372; TR :1299-1301 | Applied |
| 12 SLOT J vs B44 Q30 | none | Rejected (lead decision) |
| 13 New REG route-B item | none | Rejected (outside this task's target files) |

**Applied: 11. Rejected: 2.**

## Verification of each claim before applying

- **Listening (proposal 10).** What happened: rulings §66 G1 (blocking) says the packet tool (`studio listen packet`,
  `studio listen unblind`, `mg_evidence listening-check`, the BS.1770 function) does not exist on main and "The owner's
  listening session cannot start before then". Rulings §67 makes it a new Round 8 id on a hash-pinned round8 build,
  which must pass its own tests first. No later ruling (§68-§75) records the tool landing or the session running. So
  MS 8.2 item 16's "gives one listener's counts" stated a session that has not happened; MS :9 "no listening" was true.
  The fix states the session as planned and not run, and keeps "no listening" in the Status line.
- **Byte for byte (proposal 11).** MS :761-764 and :1372 both asserted the reproduction as fact and rested it on a
  working note that MS itself says is not in the repository. TR :1299-1301 says the same and lists the four checks as
  done. The fix reports them as the session's own report, not verifiable from the repository. The commit of its fixes
  (660fa39a) stays as stated: that part is checkable.
- **Item 2 (proposal 7).** B46 item 2 read "All RC1 offline entries ... ran on the frozen build", which reads as if every
  entry ran. E43 and E63 never ran. True: every run that took place used 3190b5597.
- **Item 19 (proposal 8).** The statement comes from rulings §20.7 itself, but in B46 it was stated as a fact about
  cells. It is replaced by the ruling reference; any count waits for T6 (item 41's slot).
- **Route B (proposal 1).** Rulings §20.7 (PP row not estimable); b40 §3 rows RP-031 stage 1 ("Arm B loop-limit stops
  at `--tool-iterations 2` recorded") and R-1 ("The tool bound and final turn need a new design"); steer.md at
  6fad041ef :454 ("a route defect, not evidence against tools"). The register's "A route fix is planned" is narrowed
  to b40's "needs a new design for the next study".
- **Corpus gap (proposal 2).** MS 8.2 item 17 confirmed. Correction: the register named E48 as reading the X38 corpus;
  the disclosure register says E48's stage 2 reads the regenerated MG-642 critiques. The register's K-COR key lists
  eleven entries; the text names them by that tag.
- **Model drift (proposal 3).** MS Table 11 item 35 (pinned id, per-line requested/served id check), 8.1 External
  validity (one version of each model in X8), Section 9 item 10 (hosted outputs differ at temperature 0); register row
  E13 ("possibly a later model snapshot"). The register's "A provider can change a model's behaviour behind an id" has
  no source in the record; it is reworded to what the record supports: the run checks only id strings, and whether
  the model behind an id stays unchanged cannot be checked from the records. "Not comparable" softened to "cannot be
  assumed comparable".
- **Metric caveats (proposal 4).** rc1-disclosure-register.md section 4, top caveats 1, 2, 3 and 6, confirmed,
  including the three default values named.
- **Not byte-reproducible (proposal 5).** MS "Planned reproduction order" (:1378) confirmed (7 of 8 tool binaries).
- **Negative results (proposal 6).** steer.md 6fad041ef :716 ("including nulls"; unresolved dispositions valid with
  reason and implications) and :726 ("nulls count equally"); rev-integration-log-2.md lists R12-M7 as the reporting
  rules for the post-run slots.

## Changes (old -> new, reason)

### MS (manuscript.md, CRLF)

1. **8.2 item 16, :1199-1202 (proposal 10).**
   Old: "No listening study was run; the owner's one blind session (protocol O amendment O4) / gives one listener's
   counts and validates no metric."
   New: "No listening study was run. The owner's one blind session (protocol O amendment O4) is planned and has not
   run: / it cannot start until its listening packet tool exists and passes its own tests (rulings §66, §67). If it
   runs, it / gives one listener's counts and validates no metric."
   Reason: the old text stated the session as done; it has not run (§66 G1, §67), and the Status line (:9) says "no
   listening". Now consistent and true; no listening result is claimed.
2. **5.8 X8 paragraph, :761-764 (proposal 11).**
   Old: "... reran the analysis, / reproduced both result files byte for byte, and recompiled a random sample of plans
   (its report was a working note of / that session; the research ledger records its outcome, not its runs)."
   New: "... reran the analysis / and reported that it reproduced both result files byte for byte and recompiled a
   random sample of plans (its report was a working note of / that session and is not in the repository; the research
   ledger records its outcome, not its runs, so the / byte-for-byte match cannot be verified from the repository)."
   Reason: the claim rests on a note outside the repository; stated as reported, not as verified.
3. **Reproducibility statement, :1372 (proposal 11).**
   Old: "(not an independent / reproduction; its working note is not in the repository) reproduced those results byte
   for byte."
   New: "(not an independent / reproduction) reported that it reproduced those results byte for byte; its working note
   is not in the repository, so that match cannot be verified from the repository."
   Reason: same as change 2.

### TR (technical-report.md, LF)

4. **Same-team repetition, :1299-1301 (proposal 11, extended to the TR's matching text).**
   Old: "... and its fixes are commit 660fa39a. It did four things:"
   New: "... and its fixes are commit 660fa39a. By its own report, which cannot be verified from the repository, it did
   / four things:"
   Reason: the TR lists the four checks as done on the same unavailable note; keeps it consistent with MS.

### B46 (b46-limitations-draft.md, LF)

5. **Header**: added a "Revision 3" paragraph naming this pass and the new total (44).
6. **Section 0 (proposal 9).** Old map at 05f1cd502 (`## 8. Limitations` at :1103, SLOT J as item 19 at :1196, `## 9`
   at :1200; related lines :892, :909-927, :931-949). New map for the current working tree (:1115, :1117, :1121, :1132,
   :1138, :1142, :1148, :1151; item 19 silent fallback :1211; item 20 SLOT J :1212; `## 9` :1216; related :896,
   :918-929, :936-939, :943-961). Reason: lines moved; MS now has a silent-fallback item 19, so SLOT J is item 20.
7. **Section 1 placement (proposal 9).** Old: "Keep 8.1 and 8.2 items 1-18 ... Replace 8.2 item 19 (SLOT J) ...".
   New: keep items 1-19 (19 is the silent fallback, which B46 item 40 repeats; drop one when placing); replace item 20
   (SLOT J), with B44 Q30 named as the alternative, "the lead picks one, never both". Consistency edit (b) slot lines
   updated (:918-929, :936-939), and a sentence added that MS 8.2 item 16 (:1200-1202) now says the owner session is
   planned and has not run. Reason: stale numbering; the choice itself is left to the lead (proposal 12).
8. **Item 2 (proposal 7).** Old: "All RC1 offline entries, RP-031 and the paid supplement ran on the frozen build
   3190b5597." New: "Every RC1 run (offline entries, RP-031 and the paid supplement) used the frozen build 3190b5597.
   Not every registered entry ran: E43 and E63 are not run (sealed by design), and item 15 lists the rest." Reason:
   the old sentence implied every entry ran.
9. **Item 8 (proposal 4).** Appended: "Four disclosure-register caveats apply to named entries: the key verdict passes
   C major on no evidence; known default values (energy_arc_fit 0.5, role_separation 1.0, leap_recovery 1.0) enter as
   if measured; two different composites exist (the fitness mean C_F and the weight-profile composite C_W), and each
   report names which one it uses; and E59's composite changes meaning on the SMF route." Source comment updated.
   Reason: register gap (row 5).
10. **Item 11 (proposal 10).** Old: "The only listening is one blind session ... It reports counts only, ..." New:
    "The only planned listening is one blind session ... It has not run: its packet tool does not exist yet (item 34).
    If it runs, it reports counts only, ..." Reason: same contradiction as change 1.
11. **Item 19 (proposal 8).** Old: "Arm C vs B per protocol is not estimable, because no arm B cell has a plan." New:
    "Arm C vs B per protocol is not estimable by ruling (rulings §20.7; see item 41)." Reason: keep a result-derived
    statement out until T6; cite the ruling by number.
12. **Item 27 (proposal 5).** Appended: "The build is not byte-reproducible: a rebuild of the same commit gave different
    bytes for 7 of 8 tool binaries, so the frozen bin-root bytes are the only exact identity of what ran." Reason:
    register gap (row 6).
13. **Item 29 (proposal 10).** Old: "Apart from the one owner session, ..." New: "Apart from the one planned owner
    session (item 11), ..." Reason: the session has not run.
14. **New items 41-44 (proposals 1, 2, 3, 6)** in a new group "Added in revision 3": 41 arm B's tool route as
    registered (slot: count of arm B cells that ended at the bound, after T6); 42 X8 corpus lost, RC1 corpus entries
    read a new sample; 43 the same model id may not mean the same model later; 44 null and negative results get equal
    weight (slot: the list, after T6). Reason: register gaps (rows 2, 3, 4, 7).
15. **Section 3 counts.** Added the row "Added in revision 3 | 4 (41-44) | 2 (41, 44)"; total 40 -> 44, after-T6 10 ->
    12.

## Rejected

- **Proposal 12 (SLOT J vs B44 Q30).** Not applied: the register itself reserves this for the lead ("The lead picks
  one"). B46 section 1 now names both options and warns against applying both. MS item 20 (SLOT J) is unchanged.
- **Proposal 13 (new outcome-free route-B item in rc1-disclosure-register.md).** Not applied: the register is not one
  of this task's target files (MS, TR, B46). The text is ready as B46 item 41; the lead can file it in REG Part A.

## Checks

- Each old text was matched once before replacement (grep counts 1).
- No RC1 value, result field or status was read or written. "Not run (sealed by design)" is the only wording used for
  E43 and E63.
- `manuscript.md`: 1551 lines, 1551 CR bytes (all CRLF). `technical-report.md` and `b46-limitations-draft.md`: 0 CR
  bytes (LF).
