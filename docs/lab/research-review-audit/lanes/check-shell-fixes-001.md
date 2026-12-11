# Non-writer check of the five fix notes for the report shells (check 001)

Date: 2026-12-11 (EST), before the 03:45 EST deadline. Reviewer: a research review agent that wrote none of the files
checked, neither the shells, the review nor the fix notes. Doc-only. Nothing built, run or sent; no token; 0 USD.

Exposure statement: the reviewer did not open rulings-2026-12-10.md, any cells file, result.json, MidiGenesis-out, any
lane log, room.log, `t1-report.md`, any run folder or output, or any held-out path, and read no git log subject. Git was
used only for blob hashes (`git show <commit>:<path> | sha256sum`), the file list of the fix commit (`git show --stat
--format=`, no subject shown) and the last-change commit of each file (`git log -1 --format=%h -- <path>`, hash only).
One committed input file was read to re-check R-6: `scripts/experiments/prompt_attributes.json`.

## Files checked (research/paper HEAD 13aa29726)

| File | Role | sha256 (git blob, prefix) |
|---|---|---|
| `rp-031/fill-record-deviation-001.md` | RP-031 note | (new in 13aa29726) |
| `lanes/exploratory-closeouts-deviation-001.md` | closeouts note and shared rules §1 | 009227f4e1b5e9f4 |
| `lanes/p1-scale-reference-fields-deviation-001.md` | P1 note | (new in 13aa29726) |
| `lanes/t1-t2-reports-deviation-001.md` | T1/T2 shell note | (new in 13aa29726) |
| `lanes/t1-t2-analysis-plan-deviation-002.md` | RP-210 deviation 002 | 840974e1eaa7c91d |
| `lanes/review-closeout-shells.md` (bc4958751) | the 35 findings | 7c4ce6e1a1e060b5 |

The two prefixes above equal the LF hashes printed in the T1/T2 shell note (T-1), so its header values will match.

## Result

**Verdict: FAIL, 0 blockers, 1 major, 8 minor.** The one major is a single undefined phrase that lets a line-level
mean be formed or not after the data are seen (check 3). Everything else passes. One dated sentence in a new note before
the first closeout fill closes it; no registered or frozen text needs to change.

## Check 1: every finding disposed, each fix really closes it

All 35 findings are disposed: 13 in the closeouts note (X-1..X-5, L-1..L-8), 10 R plus the RP-031 part of X-3 in the
RP-031 note, 4 P in the P1 note, T-1 and T-8 in the shell note, T-2..T-7 in deviation 002. 34 fixed, 1 rejected (R-8),
0 deferred. Each fix closes its finding; the closing line for each:

| Finding | Closing text (quoted) | Closed? |
|---|---|---|
| X-1 | "Every decision rule and threshold ... is judged on the full value the tool prints" (§1.1 item 1), plus the table and "half away from zero" | yes |
| X-2 | "Every attempt falls in exactly one class. Every planned cell ... falls in exactly one class, the class of its record attempt" (§1.2) | yes (see m-3, m-4) |
| X-3 | "Append \" (exploratory, owner 2026-12-09; not confirmatory evidence)\" to each of these headings" (RP-031 §1); "Each allowed sentence, when filled, starts with \"Exploratory, not evidence: \"" (closeouts §2) | yes |
| X-4 | "\"message time EST\" alone is not a citation" (§1.3) | yes |
| X-5 | "Each count is described in plain words first" (§1.4); recounts reproduce (below) | yes |
| R-1 | "No mean of `share` over fewer than 5 seeds is reported anywhere" | yes |
| R-2 | T2b and T4b tables; "No imputation, replacement or other analysis is added" | yes (see m-2) |
| R-3 | "the first attempt that produced model output is the cell"; class map; "key" column | yes |
| R-4 | field table, plus "A column whose field cannot be named reads \"unknown (field not named before the fill)\"" | yes (see m-5) |
| R-5 | "The optional interval of step 10 is **not reported** for any arm" | yes |
| R-6 | "**0 briefs** have no stated attribute" | yes, re-checked: each of P001-P030 has 1 to 3 of the four e63 attributes with source `text` |
| R-7 | "\"n/a (offline arm, sends no request)\"" | yes |
| R-8 | rejected | justified (below) |
| R-9 | "The method-8 pins ... guard the frozen code only" | yes |
| R-10 | "T7 notes mark \"s1\" for P001-P006" | yes |
| L-1 | one-row table of allowed pooled figures; removed sentences listed | yes, but see **M-1** |
| L-2 | "The row is computed only when both lanes' binary sha256 values are equal and both used the same key" | yes |
| L-3 | "The closeouts carry none of the following"; pointer line with path, commit and sha | yes |
| L-4 | "Mean billed USD per cell = billed USD total of the line (all attempts) / number of cells that reached the model" | yes (see M-1, m-1) |
| L-5 | "A cell rerun as attempt 2 is counted once, in its final class" | yes |
| L-6 | "Balance: planned n = finished + ... + provider-side"; gap "unreconciled, under review" | yes |
| L-7 | "Reported as one line. The attempts row (L-5) gives the key of each cell" | yes |
| L-8 | "3. P1 is not a closeout; see ..." | yes |
| P-1 | fields 10a, 10b, 10c; "never in the denominator of fields 8 and 9" | yes (see m-6) |
| P-2 | "Field 8 ... over rows that reached the model"; "Field 9 ... over rc 0 songs only" | yes |
| P-3 | "No percentage or rate is written, per segment or across segments" | yes |
| P-4 | "binary sha256 <first 16 hex characters of field 1 for the segment cited>" | yes |
| T-1 | six header lines for plan, deviations 001/002, later deviations, shell note, shared rules | yes |
| T-2 | "the rule still decides the verdict sentence"; "No confirm or withdraw is made after T6" | yes |
| T-3 | "use the complete pairs of T1.2 only" | yes |
| T-4 | class table 002-3 | yes, modified (check 5) |
| T-5 | 002-4 list (songs, mean f set, per-song means, wall time mean plus median and range, completed songs) | yes |
| T-6 | "every tools-arm cell whose record attempt reached the model ... whether or not the cell is in a complete pair" | yes |
| T-7 | "A class 6 first attempt stays the record; a later complete attempt is listed and never used." | yes |
| T-8 | "cell or row id; attempt n; key k; class (shared §1.2); time EST; folder" | yes |

**R-8 rejection is justified.** The spec clarification reads "it re-traces at least every number in T3, T4 and §7 and a
sample of 10 other cells" (`specs/rp-031-rc1-stage2-report/spec.md` line 42-43). "At least" sets a floor; the fill
record's fixed rule (every third filled T7 cell from P001) is above it and was fixed before any value. No choice after
data is opened. (Wording only: the note's text says "Rejected as a conflict" while its table says "rejected (no
conflict)"; see m-7.)

Recounts reproduced: the closeouts file at blob 20a18cc9... holds 48, 25, 10, 9 and 16 `{` in sections 1, 2, 4, 5 and
6, 0 in the other sections, and 4 before the first `##` heading, as §1.4 says. The RP-031 skeleton blob is
3f1b638f50cbd42c... as pinned. The expected recount after the X-3 edit, 324, is right: T2b 6 rows x 5 empty cells = 30,
T4b 3 rows x 2 = 6.

## Check 2: shared rules unambiguous, cited, consistent

- All four other notes cite `lanes/exploratory-closeouts-deviation-001.md` §1 and do not restate it in other words. Each
  applied rule points to the right item (RP-031 "X-1 ... X-5 applied"; P1 "X-1, X-2, X-4 applied"; 002-3, 002-7).
- Rounding, unrounded decisions, the median rule and the 7-class list are each stated once and read one way. Item 4
  (show up to 6 decimals when a value rounds onto a threshold; verdict stays unrounded) closes the edge case.
- The USD per-cell precision (4 decimals) is a refinement of the review's 2 and is used the same way in all notes.
- Lead facts: both allowed citation forms are checkable later by hashing; "message time" alone is refused.
- No contradiction between notes on rounding, classes or lead facts. Two small vocabulary gaps: m-1 ("reached the
  model" has two definitions) and M-1 (line-level means over segments).

## Check 3: no choice after seeing data

Passed for: optional intervals (none for any median, in any shell; RP-031 step 10 interval "not reported"); rule
withdrawal (002-1: only before T6, each its own dated deviation with a first-line exposure statement; an exposed or
silent withdrawer never changes the verdict; unconfirmed rules stay as written); median definition (§1.1 item 5);
partial seeds (R-1: fewer than 5 realised seeds is a failed cell, no partial mean); record attempt (first attempt with
model output; a class 6 first attempt stays the record); cost sets (rule (c) on complete pairs, all-cell figure labelled
beside it); L-3 results only from an analysis file whose path and sha are named before T6.

**M-1 (major) "share every setting" decides whether a segment mean exists, and it is not defined.** Closeouts note L-1:
"A line-level mean or maximum over its segments is allowed only when the segments share every setting." No list of
settings is given. It is not said whether the key counts as a setting, so for a frozen-ring line that ran on key 3 then
key 5 (L-7, "Reported as one line") the filler decides at fill time whether a line mean is formed. The same note's L-4
defines the mean billed USD per cell as "billed USD total of the line (all attempts)" over the line's cells, with no
exception for segments that differ, so L-1 and L-4 also disagree for a segmented line whose settings differ (the P1
note shows segments can differ in max_tokens). A filler could form or withhold a line mean after seeing the segment
values.
Fix (dated note before the first closeout fill, no registered text changed): list the settings that must be equal
(for example: binary sha256, model id, key, max_tokens, tool-iteration and role-turn limits, brief set, seed range)
and say whether the key is one of them; state that when any listed setting differs, L-4's mean and max are given per
segment only, and the line row reads "per segment (settings differ: <setting>)".

## Check 4: no registered or frozen text changed; ITT rule intact

- Fix commit 13aa29726 adds the five notes and changes no other file. The amended files still hash to the values the
  notes pin: closeouts 20a18cc9..., fill record 93d51c12..., P1 list b1293e2e..., T1/T2 shells 301b1c86..., plan
  75715233..., deviation 001 a0b35147..., review 7c4ce6e1...; the skeleton at 3f1b638f....
- The only planned edit to the skeleton (X-3 headings plus T2b and T4b) touches §6 and §7, not the registered sections
  §1, §2, §5, §8-§10, and goes through the spec's own edge case with a re-pin and recount.
- RP-031 ITT: T2b and T4b are counts and captions. The registered rule (skeleton step 9, "ITT: a failed, uncertain or
  not-started cell is 0. Per-protocol: those cells are dropped, pairwise"; step 3, provenance-mismatch cells "failed
  under ITT") is untouched; the note says "No imputation, replacement or other analysis is added" and the R-3 map gives
  ITT 0 and PP dropped for every class 3-7, as registered. R-1 is a reading of the registered T2 caption ("A cell
  realises when all 5 engine seeds give a song"), not a new rule.

## Check 5: the T-4 change matches the plan

Plan `lanes/t1-t2-analysis-plan.md` §5 row 2 reads: "All keys refused, no attempt reached the model | missing (T1: pair
excluded, sensitivity failed; T2: block incomplete)". Deviation 002, 002-3, class 3: T1 primary "pair excluded, listed";
sensitivity "refused cell counted as not accepted (plan §5 row 2 \"sensitivity failed\")"; T2 "row missing; block
incomplete". This matches the plan word for word in effect. Classes 4-6 out of the sensitivity match §5 rows 5 and 6
("missing"); class 7 in the sensitivity matches T1-R11. Keeping the registered row over the review's proposal is the
right call, and the disposition says so ("fixed (modified ...)"). See m-4 for the class 7 edge.

## Check 6: the waiting steps

| # | Step | Owner | Due | Concrete? | Fallback if missed |
|---|---|---|---|---|---|
| 1 | RP-031 skeleton edit (exact heading text, T2b, T4b), re-pin, recount to 324 | research lead | before T6 | yes, exact text given | T2b/T4b go into a new fill-record section; copied tables carry the label; gap recorded |
| 2 | R-4 field-name line: exact field and frozen source file and line at 3190b5597 per column | filler | before any wire log or result.json is opened | yes | column reads "unknown (field not named before the fill)" |
| 3 | L-3 analysis file per closeout lane: path, commit, git-blob sha256 | research lead | before T6 | yes | "no analysis file named before T6"; no result for that lane |
| 4 | RP-210 confirms or withdraws, each a dated deviation 003+ with first-line exposure | research lead | before T6 | yes | rule stays as written, "b4 default, no ruling (not confirmed before T6)" |

Also the T1/T2 header lines (T-1) are filled before any released file is opened. All four are concrete, all fall before
the first fill (fills start only at or after T6), and each has a default that removes any later choice. They are dated by
the T6 event, not by a clock time; T6 itself has no time in these notes (m-8).

## Minor findings

- **m-1 "Reached the model" has two definitions.** Closeouts L-4 and P1 P-2: "input plus output tokens above 0".
  Deviation 002, 002-5, and RP-031 R-4: record attempt with "at least one dispatched request" (classes 1, 6, 7). A class
  7 cell refused before any answer is in one set and maybe not the other. Each report's own text fixes its set, so no
  choice is open, but the shared phrase should name which one applies where (one line in the M-1 note).
- **m-2 T2 column for class 7 and non-uncertain class 6 cells.** T2b says T2's "uncertain" column equals class 6
  uncertain cells and "not started" equals classes 3-5. It does not say in which T2 column a provenance-mismatch cell
  (class 7) or a class 6 cell stopped by a spend refusal is counted. Fix: state that they go in no T2 outcome column and
  appear in T2b only, or name the column.
- **m-3 Class 2 "or after the stated fix".** The phrase is not defined. The class is still limited to attempts that sent
  nothing or got only a zero-token refusal, so no outcome is seen; name the fixes meant (for example a lead-logged
  operational fix) for clarity.
- **m-4 Class 7 widened to provenance mismatch carries into T1.** §1.2 adds "the answer came from a model other than
  the pinned one" to class 7 for RP-031's C2 rule; 002-3 then counts every class 7 T1 cell as not accepted in the
  sensitivity, but T1-R11 names only provider-refused cells. If T1 has no wrong-model case this is moot; say so, or
  limit the T1 sensitivity to provider refusals.
- **m-5 Cell sums over attempts versus record attempt.** R-4: charged USD and calls are over "every attempt of the cell";
  repairs and wall time are the record attempt; input and output tokens are "summed over the cell's requests", which
  does not say whether earlier attempts count. Say "all attempts" or "record attempt" for tokens and cache tokens.
- **m-6 P1 balance line "other finished rows".** Not defined; class 1 is rc 0 or rc 3. Say what it holds or drop it.
- **m-7 R-8 wording.** Text "Rejected as a conflict" against table "rejected (no conflict)". Read as "rejected; no
  conflict".
- **m-8 Waiting steps dated by an event.** Steps 1, 3 and 4 are due "before T6" with no clock time and no single list of
  the steps; one line in the fill record or handoff listing the four steps with their owners and T6's planned time EST
  would let a later reader check them.

## Counts

| Check | Result |
|---|---|
| 1 dispositions | pass (35 of 35; R-8 rejection justified) |
| 2 shared rules | pass, with m-1 |
| 3 no choice after data | **fail: M-1** |
| 4 no registered or frozen text changed; ITT intact | pass |
| 5 T-4 matches plan §5 row 2 | pass |
| 6 waiting steps | pass, with m-8 |

0 blockers, 1 major (M-1), 8 minor (m-1..m-8). Verdict FAIL until M-1 is fixed by a dated note before the first
closeout fill; the minors can go in the same note.
