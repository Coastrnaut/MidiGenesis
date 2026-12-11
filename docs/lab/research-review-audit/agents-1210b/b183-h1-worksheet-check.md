# b183: non-writer check of the b178 H1 worksheet and Q9R run sheet

Doc-only, 2026-12-10 (EST), outcome-blind. Reviewer wrote none of the files checked. Subject, at git HEAD 430ab711d
(b178 added after aae322e60; `git diff aae322e60 HEAD` touches only the two b178 files, so every input is unchanged):
`b178/h1-lock-values-draft.md` (the worksheet) and `b178/q9r-calibration-prep.md` (the run sheet), against
`b105/part-1-design-v6.9.md`, `b174-h1-registration-v6.md`, `b136-h1-literals.md` and `q9-q11/` (q9 v3, q10 and q11
v2). No rulings file, cells file, run output or MidiGenesis-out content read; nothing built, run, sent, spent or
committed. Hashes were recomputed with `python -I` on `git cat-file blob HEAD:<path>` bytes.

**Verdict: FAIL** (on checks 4 and 5 only). Checks 1-3 PASS: every hash, byte count and owner-words line is
right. The failures are wording in the two b178 files. Neither the design nor any hashed file needs to change.

## Check 1: lock-block fields (PASS)

The design lock block is lines 762-784: 23 lines and 24 placeholders, with the L768 "model id" line holding two.
Worksheet rows 1-24 name each field exactly once, at the right line: L762 manifest roots ... L767 dev seed commitment
hash, L768 model id and page hash/time, L769-L771 ST id, ST file, custodian id, L772-L777 the six rule-file hashes,
L778-L782 OS-5..OS-9, L783 owner-words record, L784 H1 timestamp. Every cited source line was spot-checked
(§3.1 L55-66, §6 L111-119, §9 L163, §21 L565-578, §22 L626-636, §23 L706-725, the §23a lock block intro L758-760, the
OS paragraph L787-795, OS rows L803-805, §23b L853-856, §25 L902-903, §26 L928-929) and holds. Nit: row 4 cites
L570-577, but the RT PASS sentence runs on to L578.

## Check 2: hashes (PASS)

| File (HEAD blob) | Bytes | CR | sha256 recomputed | Worksheet |
|---|---|---|---|---|
| q9-rule-v3.md | 15,836 | 0 | 473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1 | equal |
| q9-cases-v3.md | 15,418 | 0 | c0aea65edc92352080a52e90148402dfce2847aa35ed958142d98dbe1cb3d1fe | equal |
| q10-rule-v2.md | 9,647 | 0 | 01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3 | equal |
| q10-cases-v2.md | 10,192 | 0 | fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263 | equal |
| q11-rule-v2.md | 11,651 | 0 | e11ad88baadd4e4548de24c03c923ef649cb4e0a7f51dbd7328e43658b8e15a5 | equal |
| q11-cases-v2.md | 8,435 | 0 | 3d8f29c9d6364c46ac1d249bfa8e1a868e4a54038b6f9e311cbe0a97bbd0b827 | equal |
| design v6.9, bytes [0, line "## Appendix Z (not hashed)") | 124,177 of 131,526 | 0 | 97108322ee718e44eb3443ceb31164e6355f75b85350f99075154ddc0a65a124 | equal |

The heading line occurs exactly once, at L939. The q9 hashes equal `q9-v3-changes.md` L46-47. Worksheet note N2 is also
confirmed: the v6.8 blob is 129,251 bytes, its hashed span is 122,211 bytes, and the span's hash is e90605ec...8830.
Nit: the worksheet header gives "124,177 bytes" next to the pre-lock hash without saying that this is the hashed span,
not the file size. This is the same kind of ambiguity that N2 records for v6.8.

## Check 3: OS-5..OS-9 lines (PASS)

The five backticked values in worksheet rows 18-22 are byte-equal to b136 lines 69-73 (the 18:49 code block). Each line
occurs once in b136, begins `OS-n =` for its own n, and the five lines are distinct. b136 at HEAD (blob
4dd1e9ac...9ad0) is byte-equal to b136 at 0da9bbdac93c5c72815257733042b18239bcd638 (2026-12-10 18:49:23 EST), which is
the last commit touching b136. That supports the row 23 candidate.

## Check 4: "filled at H1 by X from Y" (FAIL)

| # | Worksheet claim | Design support | Finding |
|---|---|---|---|
| 4.1 | Rows 1-2: manifest roots and T_cut "by research" | §23a G1 row L811, "Fixed by: research" | Supported |
| 4.2 | Rows 1, 23, 24: "the H1 lock committer" (row 1 equates it with research) | No line of v6.9 names who makes or fills the H1 commit. L758-759, L745-746 and §23b L853-856 are all actor-free. b174 §6 item 2 L200-204 is actor-free too | **Design gap.** The worksheet uses a role that the design never defines. Flag it as a gap instead of asserting it |
| 4.3 | Row 7: model id "by research from the provider's models-overview page" | The source is designated: L722-723 (newest Opus id in the published models overview at the H1 time, page hash logged). The reader is not: L854 says "model id read from the models overview" without naming an actor, and the L842 row says only "owner 18:19 ..." for the rule. The check L903 (b145-A1) is by RT and PM | **Unsupported owner.** "By research" has no design line. Flag the reader as a design gap |
| 4.4 | Row 6: dev seed commitment "who makes the commitment is not named" | L64-65 and L827 put the dev seed commitment hash in the dev-stream rule. L827 "Fixed by" = research for that H1 cell. The design never defines what is seeded, who generates and holds the seed, or when it is revealed. There is no §26 glossary entry: the term occurs only at L65, L767 and L827. Compare the salt, whose holder is set at L718 ("Salt holder = the PM") | **Design gap, confirmed.** The worksheet should cite L827 (cell owner research) and state the full gap: the seed's content, maker, holder and reveal time are unstated |
| 4.5 | Row 3: the manifest script, "v6.9 names no writer" | Only L567 mentions the script | Correct; a design gap |
| 4.6 | Row 4: the extraction script, "not written yet", no writer named | L552 (§20): "G1 profile extraction script (§21 item 1) by EL"; EL runs it, L570 | **Omission.** The design does designate EL. Row 4 should say so |
| 4.7 | Row 5: the grammar, "does not exist yet" | F0a-2 L55, L622; b174 §15 item 1 L365. The cell owner is research (L827), but no line names who writes the grammar text | **Unflagged design gap.** Add it to §2 item 2 |
| 4.8 | Row 9: "filled at H1 from the ST session once started" | L706-709 and L626-628 define the session. Unlike the custodian (L715-716, "PM-started"), no line says who starts the ST session; L854 is actor-free | **Unflagged design gap.** Add it to §2 item 5 |
| 4.9 | Row 10: ST comments with research dispositions | L629-633 | Supported |
| 4.10 | Row 11: "once the PM starts it" | L715-716 | Supported |

Required fixes in b178 (worksheet only, no design change):
- remove "the H1 lock committer" from rows 1, 23 and 24, or list it as a gap;
- remove "by research" from row 7;
- cite L552 (EL) in row 4;
- extend §2 to cover four design gaps: H1 committer, model-id reader, ST-session starter, and grammar writer, plus the
  full dev-seed gap (4.4).

Closing these gaps needs a new design draft. The pre-lock hash would change, or the gaps go to the ST pre-H1 review
(§22 L633-634).

## Check 5: Q9R run sheet against q9-rule-v3 (FAIL)

**Covered:**
- Q9-1 pass rule (§2 L53-54), row fields (L39-42), provenance test (a)-(c) (L44-47), row count and the RA/RC file
  (L49-51), census check (§11), MG-060 row timing (L34-37).
- Q9-2 domain table, combinations, pass rule, resolution and prohibitions (§9 L127-148).
- Q9-3 sets (a)-(d), pass rule, "0 of 100" wording, fixed starting values, upward-only moves, the move log fields and
  "every planted positive still fails" (§10 L152-165), the Q9-C21 recomputation (§13.4).
- Branch (§12 L176-181).
- The set (b) C52 note is design-mandated (§6 L117-119), not an addition.

Items:

- **5.1 Addition.** The b169 N2 watch item says "Keep long periodic trivial tracks out of R". This is an R-building
  instruction that q9-rule-v3 does not contain. §2 constrains R only by synthetic origin, independence from frozen
  tools, and the RA/RC file. The added log slot is also not a rule check. Either remove it, or mark it as an advisory
  note that is outside the run sheet and is not a constraint on R.
- **5.2 Addition.** The text "1-3, 1-4 and 1-6 are list-failure conditions under §2 and §11" goes too far:
  - §2 makes only a missing field "fail the list", and the RA/RC file condition fail Q9-1.
  - §2 L49-50 states the expected row count (1-3) with no consequence.
  - §11 says a mismatch fails "it", meaning the census check, and does not tie that to Q9-1.

  State each consequence exactly as the rule gives it, or leave the linkage to Q9R.
- **5.3 Addition.** The Order section fixes steps that the rule does not fix:
  - The Q9-2 screen runs before the Q9-3 threshold moves (steps 4-5). The rule does not set this order, and it does not
    say at which thresholds 9d and provenance test (c) are judged.
  - Mark the order as a suggested sequence, not a rule requirement.
- **5.4 Ordering defect.** Step 2 runs "Q9-1 list check (except the MG-060 row)" with [CEN]. Three checks need the
  complete list from step 3:
  - 1-3: R_inj includes the MG-060 file.
  - 1-5: the list hash is the complete `q9-reference-list.json` hash.
  - 1-6: the census set must equal every R_inj file.

  Mark these three checks as completed only after step 3.
- **5.5 Missing slots.** There is no result slot for:
  - the R hash value, or the R-hash timestamp before the first input of the evaluation writer and of DW (§2 L28-30);
  - the complete list hash (the H2 "reference-list hash", L36-37);
  - the rerun result on a restricted domain (§9 L143-144).
- **5.6 Missing fallback text.** §12 L177-182 has three points that the Branch section does not repeat:
  - in the fallback, results say "no injection of listed reference material" only;
  - there is no per-cell or per-arm scope;
  - the sensitivity row "9c failures that replay from a GEN tool call" is pre-specified in both branches.

## Summary of items

FAIL items:
- 4.2 and 4.3: owners asserted without a design line.
- 4.6 and 4.7 and 4.8: an omitted designation and two unflagged design gaps.
- 4.4: the dev-seed gap is only partly stated.
- 5.1, 5.2, 5.3: additions beyond q9-rule-v3.
- 5.4: ordering defect.
- 5.5 and 5.6: coverage gaps.

Nits: the 124,177-byte label and the row 4 line range.

All values (6 rule-file hashes, the pre-lock hash, 5 OS lines and the owner-words commit) are correct.
