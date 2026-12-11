# Non-writer check of the report-shell fix notes 002 and 003 (check 002)

Date: 2026-12-10 (EST), about 22:45, before the 2026-12-11 05:00 EST deadline. Reviewer: a research review agent that
wrote none of the files checked (not the shells, the review, the 001 notes, check 001 or the 002/003 notes). Doc-only.
Nothing built, run or sent; no token; 0 USD. Not committed by the reviewer.

Exposure statement: the reviewer did not open rulings-2026-12-10.md, any cells file, result.json, MidiGenesis-out, any
lane log, room.log, `t1-report.md`, any run folder or output, or any held-out path, and asked git for no log subject.
Git was used only for blob hashes (`git show HEAD:<path> | sha256sum`), the last-change commit hash of each file and the
file list of the HEAD commit (`--format=`, no subject). Files read: check 001, the five subject notes, the 001 notes they
amend (closeouts L-1, L-4, §1.2; fill record T2b and R-3/R-4; shell T-1; deviation 002 002-1, 002-3), plan rows T1-R7,
T1-R11 and §5, and the empty RP-031 skeleton (steps 3, 5, 9 and section headings). None holds an outcome. The session's
opening context showed the five latest research/paper commit subjects; none holds a T1, T2, RP-031, P1 or closeout value.

## Files checked (research/paper HEAD 876b904e3)

| File | sha256 (git blob, prefix) |
|---|---|
| `lanes/exploratory-closeouts-deviation-002.md` (shared rules §1.5-§1.8) | new in 876b904e3 |
| `rp-031/fill-record-deviation-002.md` | new in 876b904e3 |
| `lanes/p1-scale-reference-fields-deviation-002.md` | new in 876b904e3 |
| `lanes/t1-t2-analysis-plan-deviation-003.md` | new in 876b904e3 |
| `lanes/t1-t2-reports-deviation-002.md` | new in 876b904e3 |
| `lanes/check-shell-fixes-001.md` (findings) | bde6c25d6cd11254 |

## Result

**Verdict: PASS, 0 blockers, 0 major, 4 minor (n-1..n-4).** M-1 and all eight minors of check 001 are closed. No
choice made after seeing data is opened. The four minors are wording or edge cases; each has a one-line fix that can go in
a dated note before the first fill, and none blocks it.

## Check 1: M-1 and m-1..m-8 closed

| Finding | Closing text (quoted) | Closed? |
|---|---|---|
| M-1 | "The settings a line's segments must share are exactly these five" (binary sha256, model id, effort, protocol or driver version, key); "The key **is** a setting"; "If the segments differ on any of the five settings, or any value is unknown, L-4's mean and max are given per segment only"; replaces the L-1 sentence and adds to L-4; L-2 tightened (closeouts 002 §1.5) | yes (see n-1) |
| m-1 | "A cell ... **reached the model** when ... input plus output tokens above 0, summed over every request of every attempt of the cell" and "This one meaning applies in every shell and note" (§1.6) | yes (see n-4) |
| m-2 | "Class 7 cells ... and class 6 cells that are not uncertain ... are counted in **no** T2 outcome column"; caption sentence with the per-arm balance (fill record 002) | yes |
| m-3 | "'or after the stated fix' means: after a fix described in a dated note ... whose commit is earlier than the start of the rerun attempt" (§1.7) | yes (see n-3) |
| m-4 | "The T1 sensitivity is limited to those cells": class 3 and class 7 refused before any answer; provenance mismatch on its own T1.5 line (deviation 003, 003-1; shell note 002 §2) | yes |
| m-5 | tokens, cache tokens and calls "summed over every request of every attempt of the cell"; record attempt shown apart in the trace row (fill record 002) | yes |
| m-6 | "'other finished rows': class 1 rows ending rc 0 with no written .mid. Each such row is listed by row id" (P1 002) | yes |
| m-7 | "Rejected; there is no conflict." (fill record 002) | yes |
| m-8 | "Every waiting step is due by **Fri 2026-12-11 06:00 EST or the T6 event, whichever comes first**", one table of five steps with owners and fallbacks (§1.8) | yes (see n-2) |

The disposition tables add up: 4 fixed in the shared note, 3 in the fill record note, 1 in the P1 note, 1 in deviation
003; the rest applied by reference. 9 of 9 closed, 0 deferred, 0 rejected.

## Check 2: no new choice after data

- **Per-segment rule.** Fixed list of five settings, stated before any value; any difference or unknown value forces
  per-segment reporting; segments are cut where a listed setting changes; a cell goes with its record attempt and all its
  billed USD. L-1 and L-4 no longer disagree. P1's stricter rule is kept. Pass. Leaving max_tokens and turn limits off
  the list lets a line mean span segments that differ in them; that is a validity limit of an exploratory figure fixed in
  advance, not a choice after data.
- **Unknown setting.** Counting unknown as differing is the safe default: it can only withhold a pooled mean, and every
  per-segment value is still shown. But when a value counts as "known" is not fixed (n-1).
- **Class 2/3/4 reassignment.** Class 2 needs a dated fix note committed before the rerun starts, and class 2 only covers
  attempts that sent nothing or got a zero-token refusal, so no model outcome is seen before the choice. Otherwise the
  rule is mechanical: first attempt is the record, later attempt never used. Pass (see n-3 for one unstated clash with
  plan §5 row 1).
- **T1 sensitivity class list.** Limited to exactly the cells T1-R11 names (no model output). Provenance-mismatch cells
  are excluded from both the primary and the sensitivity analysis, on their own line, set before data. Classes 4-6 stay
  out, as plan §5 rows 5-6 say. Pass.
- **Rule (a) denominator.** N is now cells that reached the model under §1.6, fixed before data. Pass (see n-4 for an
  overstated sentence).

## Check 3: the two items the writer settled

- **Step 5 fallback (T1/T2 header): change.** "Not pinned before the deadline" is fine, but "RT-3 then checks against
  the texts and commits listed in `lanes/t1-t2-reports-deviation-002.md` §1" points to lines whose commit and sha are
  blank (`____`). Without a pin, RT-3 could be run against a later edit of deviation 003 or the 002 notes. Fix (n-2):
  in that case RT-3 uses, for each unpinned text, the last commit of that file at or before Fri 2026-12-11 06:00 EST
  (or T6, if earlier), found with git by hash and time only, and the header records that hash.
- **Class 4 reason "rerun without a dated fix note": keep.** Class 4 already includes "a written ruling", §1.7 is that
  ruling, it is set before data, and the reason text tells readers it is not a cap. No better class exists: class 3 is
  funds and is used where it fits, class 5 is time. Suggest only that the T2b and closeout class-4 counts list such cells
  by id with this reason, so "not run (cap)" is not read as a cap.

## Check 4: the 324 recount

Holds. The only skeleton change added by these notes is one caption sentence inside the T2b block (fill record 002,
m-2). It holds no table cell, so the 288 + 30 (T2b) + 6 (T4b) = 324 count is unchanged, as the note says. The skeleton
`docs/lab/paper/v2/rp031-report.md` still hashes to 3f1b638f50cbd42c (last changed 80cbdef5a), unedited.

## Check 5: no registered or frozen text changed; 001 notes consistent

- HEAD 876b904e3 adds exactly the five notes and changes no other file. Every pinned input still hashes to its stated
  value: closeouts 001 009227f4e1b5e9f4, fill record 001 ef97b6cd81d92e6b, P1 001 4bdb548e41bbab3d, shell 001
  af7754e8364f5d9f, deviation 002 840974e1eaa7c91d, check 001 bde6c25d6cd11254, closeouts 20a18cc9cb68267c, fill record
  93d51c12a0db5626, P1 list b1293e2edef4d507, shells 301b1c86879b88b1, plan 75715233d34f50b0, deviation 001
  a0b3514750753e49.
- The registered RP-031 ITT rule (step 9: failed, uncertain or not-started cell is 0) and step 3 (provenance mismatch
  "failed under ITT") keep their ITT value of 0. m-2 only moves those cells out of T2's descriptive count columns (T2 is
  in §6, not a registered section) and adds the balance line. Pass.
- Contradictions with the 001 notes are all resolved by stated precedence: L-1's sentence is replaced word for word;
  R-4's "dispatched at least one request" is withdrawn; 002-5 is replaced; "deviation 003 onward" in 002-1 becomes 004
  onward, said in both deviation 003 and §1.8; "before T6" becomes the earlier of 06:00 EST or T6 (only tighter).
  One unstated clash with the plan remains (n-3).

## Minor findings

- **n-1 When a setting counts as "unknown" is not fixed.** §1.5: "A value that is not known for a segment counts as
  differing." A filler who has seen the segment values could leave a lead fact uncited and so withhold a line mean.
  The effect is small (only a pooled exploratory figure; every segment value is still shown), but this is the M-1 path
  in a narrow form. Fix: the five values of every segment are cited in the fill before any USD or count of that line is
  opened; "unknown" means no lead fact for that value exists at the §1.8 deadline, which the checker can verify.
- **n-2 Step 5 fallback points to blank pins.** See check 3. Fix: RT-3 uses the last commit of each unpinned text at or
  before the §1.8 deadline, recorded by hash.
- **n-3 §1.7 versus plan §5 row 1 for same-key reruns.** Plan §5 row 1 reads "0-token billing refusal (credit or spend
  400), rerun as attempt 2 | operational; the last attempt that reached the model is the cell", with no key condition.
  Under §1.7 (via 002-3), a same-key rerun with no dated fix note makes the first attempt the record (class 3). The rule
  is mechanical and set before data, so it opens no choice, but deviation 003 does not say it replaces row 1. Fix: one
  line in the next dated note saying either that §1.7 replaces plan §5 row 1 for same-key reruns, or that row 1 governs
  T1 and T2 and §1.7's fallback applies only to the other shells.
- **n-4 "Never larger" is not always true.** §1.6 ("It is the smaller of the two sets") and 003-2 ("This set is never
  larger than the 002-5 set, so the scaled limit can only be lower or equal") fail in one edge: a cell whose earlier
  attempt billed tokens (for example a provider refusal with input tokens) and whose record attempt is the last one, in
  class 4 or 5. It is in the §1.6 set but not the old one, so N and rule (a)'s limit could rise. The rule is still fixed
  before data. Fix: delete the two sentences, or define N as §1.6 cells whose class is 1, 6 or 7.

## Counts

| Check | Result |
|---|---|
| 1 M-1 and m-1..m-8 closed | pass (9 of 9) |
| 2 no new choice after data | pass, with n-1, n-4 |
| 3 writer-settled items | step 5 fallback: change (n-2); class 4 reason: keep |
| 4 324 recount | pass |
| 5 no registered/frozen text changed; 001 notes consistent | pass, with n-3 |

0 blockers, 0 major, 4 minor (n-1..n-4). Verdict PASS. The minors can go in one dated note before the first fill (by the
§1.8 deadline); none needs a registered or frozen text change.
