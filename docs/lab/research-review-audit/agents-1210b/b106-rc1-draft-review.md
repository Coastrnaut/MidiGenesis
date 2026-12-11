# B106: RC1 internal draft review (owner 5A)

Doc-only research agent, 2026-12-10 (EST). Internal review, not peer review. Nothing was built, run, sent or
committed, and no existing file was edited.

**Outcome-blind.** Inputs: `docs/lab/paper/manuscript.md` (1,844 lines, CRLF) and `docs/lab/paper/technical-report.md`
(2,053 lines) as in the research/paper working tree at about 15:35 EST (base `62a363c89` plus uncommitted edits made
during this review, which already removed most "Round 8" wording), `agents-1210b/b97-receipt2-review-packet.md`, and
`rulings-2026-12-10.md` sections 79, 87 and 94-98 only (read by line range; other sections seen only as `## ` headings).
`agents-1210b/b98/part-2-stats.md` was grepped for the Newcombe method definitions only. No run output, cells.jsonl,
result table or MidiGenesis-out file was opened, and no sealed-set path was opened, listed or searched. No result value
is added or inferred; every proposed sentence states a process fact fixed by ruling, a rule or a placeholder.

"M" is manuscript.md, "TR" is technical-report.md; line numbers move with the next edit. b97 findings already fixed in
the text (D-01, D-02, D-07, D-09) are not repeated.

## Summary

| Class | Count | Ids |
|---|---:|---|
| Blocker | 2 | F-01, F-03 |
| Major | 10 | F-02, F-04 to F-10, F-12, F-18 |
| Minor | 10 | F-11, F-13 to F-17, F-19 to F-22 |
| **Total** | **22** | |

## Findings

### F-01 (blocker) Section 6.4 states paired intervals as method 10; the RC1 code computes method 8

- **Location:** M:1039-1041.
- **Problem:** "Paired intervals use Newcombe's method 10 (continuity-corrected phi), with method 8 (plain phi) beside it
  as a sensitivity row." The RC1 code (stats library and C++ port) computes method 8 under the label "method 10"
  (M:1412-1413 says so). Every later line that uses that code prints a method-8 interval, so the sentence misstates the
  reports. Receipt-2 acceptance (b97 A1 item 2) keeps the method-8 label with the method-10 correction beside it.
- **Replace with:** "Paired intervals printed by the RC1 code are Newcombe's method 8 (plain phi), whatever label the
  output carries, and are reported as method 8. Where a method-10 interval (corrected phi numerator) is given, it is
  recomputed from the same counts outside the RC1 code, labelled as that recomputation and placed beside the method-8
  row; it does not replace it."

### F-02 (major) T1 bullet and Section 8.3 item 14 repeat the inversion

- **Location:** M:1046-1048 (T1 bullet); M:1412-1416 (8.3 item 14).
- **Problem:** "it is re-reported with method 10, method 8 beside it", "re-reported under true method 10" and "later
  lines report method 10 with method 8 beside it" claim more than the code delivers: later lines on the frozen bench
  (T1b, RR, O, the P lanes) use the same mislabelled function.
- **T1 bullet, replace the last sentence with:** "Its first report printed a method-8 interval under the method-10
  label; it is re-reported under its true label, method 8, with a method-10 interval recomputed from the same counts
  beside it, as a disclosed correction."
- **Item 14, replace the last sentence with:** "The one affected interval, the post-RC1 T1 study, is re-labelled method
  8, with a method-10 recomputation beside it (Section 6.4). Every later line that uses the RC1 code reports method 8
  under that name; a method-10 value appears only as a labelled recomputation beside it."

### F-03 (blocker) Reproducibility statement says E26 "is recomputed" on Linux and macOS; E26 was not run

- **Location:** M:1683-1684.
- **Problem:** "E26 is not re-executed on Linux or macOS, because its arms need the registered Windows pipeline; it is
  recomputed there." Under rulings §97-§98, E26 is not_run at `3190b5597`: its steps run three live arms over every
  entry, including the sealed E43 and E63. There is no E26 record to recompute, so the sentence implies a reproduction
  step that cannot exist. §98 requires the draft to state that E26 was not run, why, and to make no reproducibility
  claim from it.
- **Replace with:** "E26, the registered reproduction check, was not run: the frozen runner needs live sub-runs over a
  set that includes sealed entries (rulings §97, §98). This report makes no reproducibility claim from E26, and no
  reproduction leg recomputes or re-executes it. E26 is in the backlog as a post-release reproduction run (Section
  10.2)."

### F-04 (major) Slot D lists E26 as a product test; Slot H omits it

- **Location:** M:937 (Slot D list); M:986-989 (Slot H, "Declared before the runs not to run").
- **Problem:** E26 sits among entries filled as product tests; its status is fixed by ruling as not_run.
- **Fix:** delete "E26, " from M:937. In Slot H, after "confirmed from the run list or result file.", add: "Not run of
  record by later ruling: E26, the registered reproduction check (reason: 'frozen runner needs live sub-runs over a set
  that includes sealed entries'; rulings §97, §98; status fixed by ruling before T6), reported as not run, never as a
  pass, zero or 'reproduced'; and E44 (Slot D, class D, final)."

### F-05 (major) Section 9 and Slot I carry no "no reproducibility claim from E26" statement

- **Location:** M:1512-1514 (Section 9 item 11); M:1183-1185 (Slot I).
- **Add to Section 9 as item 25:** "25. That the registered reproduction check (E26) ran or supports any
  reproducibility claim. It was not run, for the reason given in Slot H."
- **Slot I, after "states no result for a step that has not":** add "It also states that E26 was not run (Slot H) and
  draws nothing from it."

### F-06 (major) TR 7.2 grade inputs assume E39 and E26 values that may not exist

- **Location:** TR:1482-1483 (modifiers M-2, M-3); TR:1506 (row fields "E39 label; E26 identity").
- **Problem:** E26 is not_run, so M-3 has no input for any primary. E39's label exists only for primaries whose own run
  of record exists (rulings §94-§97); E43 and E63 read "not run (holdout sealed)". No rule covers a missing modifier
  input, so a fill could leave a blank read as a pass.
- **Replace TR:1483 with:** "- E26 file-level identity (modifier M-3): not available for any entry, because E26 was not
  run (rulings §98). The row reads 'M-3 input: not available (E26 not run)'. How a missing M-3 input enters the grade is
  taken from `v2/decision-rules.md` as written; if the rules do not cover it, the handling is a `v2/deviation-log.md`
  row (rule D-1) written before any grade is computed."
- **Append to TR:1482:** "; from E39's single-entry run over the staged records of record (rulings §97). Where E39 has
  no curve for a primary, the row reads 'M-2 input: pending <entry> record', or 'not run (holdout sealed)' for E43 and
  E63; if E39 is not run, 'M-2 input: not available (E39 not run)', handled as for M-3."

### F-07 (major) E39 is not mentioned in the manuscript; E39-r2 has no firewall sentence

- **Location:** Slot D (M:937-946); Slot H (M:986-995). No line of M names E39 or E39-r2.
- **Problem:** E39 has a ruled run plan, and a stopped attempt whose sub-runs must never be reported as entries
  (rulings §94-§97). Without text, a fill could cite E39-r2's E06 or E29 sub-run outputs.
- **Add to Slot D, after the E15 sentence:** "E39 is descriptive and moves no claim. Its run of record is a single-entry
  run over the closure entries' staged records of record (`mg_evidence run --entry E39` on a fresh export of the frozen
  commit 3190b5597, after the quiet window; rulings §97). Its curves cover only primaries whose own run of record
  exists, show E43 and E63 as 'not run (holdout sealed)' and any other missing primary as 'pending <entry> record'. If
  it does not run, it is reported in Slot H as not run with its reason. An earlier attempt, E39-r2, ran the entry's
  dependency closure as sub-runs and was stopped before any sealed entry started (rulings §96). It is reported only as
  a stopped attempt; none of its sub-runs is cited, pooled or reported as any entry, and none replaces an entry's run
  of record (rulings §94, §95)."

### F-08 (major) Planned Linux leg would re-execute "the RC1 offline entries" with no closure or holdout guard

- **Location:** TR:1956-1957 (A-L3); M:1676-1677 (same leg).
- **Problem:** At `3190b5597`, `run-all` and closure invocations sub-run every depends_on entry; for E39 and E26 the
  closure reaches E43 and E63 (rulings §95-§98). "Offline re-execution of the RC1 offline entries" promises a step that,
  run as written, would reach sealed entries, and it includes E26, which has no record to compare.
- **Append to both sentences:** "Re-execution uses single-entry invocations only, never `run-all` or another closure
  run. It covers only entries that have a run of record; E43 and E63 (holdout sealed), E26 (not run) and any other
  not-run entry are listed as not re-executed, and E39 is re-run only over staged records, as in its run of record."

### F-09 (major) Section 8.3 item 27 says E44 hit the bound "under load"; rulings §79 rules load out

- **Location:** M:1468-1471.
- **Problem:** "hit the runner's 900 s bound under load" states a cause. Rulings §79: the analysis-only rerun hit the
  same bound with no build or test load, and "the load explanation is ruled out as the cause".
- **Replace item 27 with:** "27. **E44 is not run of record.** Its recorded calls and gate finished, but the analysis
  step reached the runner's 900 s bound. The not-run status stands, class D, final (rulings §69, §72). The
  owner-approved analysis-only rerun (item 49) ran once at the same bound: it timed out (rc=124) with no build load and
  wrote no output (rulings §79), so build load is ruled out as the cause; the cause is not known. There is no longer
  bound and no second rerun. E44 is a census entry, so no Holm term changes." §79 places the rerun sentence at T6; if the
  lead holds that timing, keep "[post-run: the rerun's status.]" and remove only "under load" now.

### F-10 (major) Slot D still says E44-r2-analysis is "classed only when it ends"

- **Location:** M:942-943.
- **Problem:** The line has ended; rulings §87 classes E44-r2 D, final, in its own row, never pooled.
- **Replace the E44-r2-analysis sentence with:** "E44-r2-analysis, an analysis-only line beside it, is reported in its
  own row as 'analysis-only rerun at the same 900 s bound timed out (rc=124) with no build load; no output' (rulings
  §79), class D, final (rulings §87); it enters no Holm computation, is never pooled, and is not rerun." (Timing as in
  F-09.)

### F-11 (minor) Table 11 row 49 and Section 4.5 do not record the one-run limit

- **Location:** M:1030 (row 49); M:558-560. **Fix:** append to both: "one run only; a longer bound would be a new
  deviation, and no second rerun is made (rulings §79)".

### F-12 (major) The P1, P2, P3 and P5 lanes are absent from Section 6.4, Slot K and every later-study list

- **Location:** M:1034-1071 (no P-lane bullet); M:54 and M:103 (later-study lists); M:1353-1356 (8.3 item 1, builds);
  M:1484-1486 (8.3 item 31); M:1526-1527 (Section 9 item 21); TR has no section on later lines.
- **Problem:** The surplus and cost lanes of rulings §80-§87 (headings: P5 cost pilot on key 5; P1, P2, P3 approved;
  P1 on key 4) are exploratory production and cost lanes. The text never names them, so nothing states they are not
  evidence and never pooled, and Slot K has no rule for them.
- **Add a Section 6.4 bullet after plan16k:** "- **P1, P2, P3 and P5** (owner-approved surplus and cost lanes, research
  rulings 2026-12-10 §80-§87; not the earlier pilot P1 of Section 5): production and cost lanes on the builds and keys
  their rulings name. They are exploratory production and cost records, not evidence and not RC1; they test no
  hypothesis and are never pooled with RC1, with each other or with any study above. Slot K reports per lane only
  intended, attempted, completed and missing songs with reasons, and cost; songs not sent after a lane's key refusal
  are 'not run (funds)'."
- **M:54, M:103, M:1484, M:1526:** after "plan16k" add "and the production and cost lanes P1, P2, P3 and P5".
  **M:1353-1356:** add "The P lanes ran on the builds their rulings name, each labelled by build."
- **TR, end of Section 7's slot text:** "Later exploratory studies and the production and cost lanes (P1, P2, P3, P5)
  are described in manuscript Section 6.4; none is an RC1 entry."

### F-13 (minor) "P1" names two different things

- **Location:** M:729, M:750-752 (Table 7, `docs/lab/p1/RESULTS.md`); TR:1149 ("pilot P1"). **Fix:** at M:729 and TR:1149 write "the earlier pilot P1 (`docs/lab/p1`, before RC1)".

### F-14 (minor) Section 8.3 item 22 describes key switching under the old ring only

- **Location:** M:1447-1451.
- **Fix:** after "attempt 1 stays in the log." add: "Later lines follow the per-lane key map (rulings §86, §87): the
  frozen ring on key 3 switches only to key 5, and only after O, P5 and P2 have ended; P1 (key 4) and P2 (key 5) never
  switch, and a refusal on a lane's last key ends that lane, its unsent songs reported 'not run (funds)'. Refused cells
  are rerun only as the same cells on the next allowed key."

### F-15 (minor) Section 8.3 item 4 omits the E39-r2 sub-runs beside the paid lanes

- **Location:** M:1363-1366.
- **Fix:** add: "The stopped E39-r2 attempt sub-ran E06 and E29, both quiet-window entries, beside the paid lanes; those
  sub-runs are not records of either entry (rulings §94-§96)."

### F-16 (minor) E39's design text ("no new CLI run") contradicts its runner; no Table 11 row yet

- **Location:** M:1032 (Table 11 "new" row).
- **Fix:** no text before the lead's append (rulings §95 needs the owner's words). When appended, list it as: "E39: the
  frozen runner sub-runs the registered closure, against the entry text 'no new CLI run'; sub-runs are never records;
  holdout and paid stop; record-equivalence by hash only | E39; Slot D".

### F-17 (minor) Remaining "Round N" wording, and one existing fix called a backlog item

- **Location:** M:53 ("the 42 Round 6 entries", see F-18); M:1365 ("Round 8 agents"); M:969 ("with an engineering
  backlog fix that writes non-finite values as null").
- **Problem:** The concurrent edit replaced most "Round 8" wording with backlog wording (M:970-971, M:1386-1388,
  M:1413, M:1587 now read correctly). Two round names remain. M:969 now calls the E32 writer fix, which exists and was
  used (c268946b9, M:1355), a "backlog fix", which reads as future work.
- **Fix:** M:1365 "beside paid lines and development agents working on other branches"; M:969 "with a later writer fix
  (c268946b9) that writes non-finite values as null"; M:53 per F-18. TR:1912 ("Round 2") names a past review wave and
  may stay.

### F-18 (major) Count of not-run entries is stale (M:53)

- **Problem:** "the 42 Round 6 entries, two of them declared not run" counts only E43 and E63. By ruling before T6,
  E26 is not run (§98) and E44 is not run of record (§69, §72, §79); E39 is held for a later single-entry run (§97).
- **Replace with:** "the 42 registered entries (E43 and E63 declared not run before the runs, holdout sealed; E26 and
  E44 not run of record by later ruling; Slot H)". Slot A keeps the verified counts.

### F-19 (minor) TR Newcombe intervals name no method

- **Location:** TR:679-680, TR:726, TR:857, TR:892.
- **Problem:** The post hoc Newcombe intervals give no method or code, so a reader cannot tell whether the mislabelled
  function produced them.
- **Fix:** after each "Newcombe 95%" add "(method N, computed by <file or library at commit>)"; if the stats library
  computed it, write "method 8 (printed as method 10 by the library; manuscript Section 8.3, item 14)". No value
  changes.

### F-20 (minor) Method descriptions do not match the project's definitions

- **Location:** M:1039-1040.
- **Problem:** "continuity-corrected phi" for method 10 differs from b98 part 2 (method 10: phi numerator
  max(eh - fg - n/2, 0); method 8: plain phi).
- **Fix:** "method 8 (plain phi)" and "method 10 (corrected phi numerator; Newcombe 1998)", as in F-01. M:1642 (the
  400 USD study grid, true method 10 checked against b98's goldens) needs no change.

### F-21 (minor) Section 10.2 lacks the ruled backlog items

- **Location:** M:1556-1567.
- **Add as item 6:** "6. Backlog, under separate approval: run E26 as a post-release reproduction run (rulings §98);
  profile E44's analysis step offline on a copy to tell a slow step from a hang, a diagnostic that never feeds the RC1
  record (rulings §79); and the exploratory E32 rerun of Slot E line 3."

### F-22 (minor) Three forms of the E43/E63 status

- **Location:** M:959-960, M:987-988; TR:1492-1493.
- **Problem:** "registered not_run because the holdout stays sealed" (M), "was not run (`holdout_sealed`)" (TR) and
  "not run (holdout sealed)" (rulings §96-§97, E39 curves) name one status three ways.
- **Fix:** use "not run (holdout sealed)" in prose; keep `holdout_sealed` only as the quoted registered code.

## Checks made with no finding

- Section 6.4's RR clause, Slot G's cost and residue rule, Table 11 rows 45 and 47-50 and Section 8.2 item 23 (lane O,
  key 5) agree with b97's fixes and with rulings §87.
- M:1642's method-10 reference is the research grid's own computation (b98 part 2 goldens), not the RC1 code.
- "All 40 RC1 offline entries" (M:549-550, Table 11 row 41) is consistent with 42 registered entries less E43 and E63,
  and with rulings §97 (35 non-quiet plus 5 quiet-window entries); a not-run record (E26) still counts as recorded for
  item 41's condition.
- No sentence in either file states an RC1 outcome value; the statuses proposed above are ruled process facts.

**Limits.** Rulings §80-§86 were read as headings only (F-12 names nothing beyond §87). The technical report was searched for the
brief's six topics, not read line by line. Whether a §79 sentence enters before T6 is for the research lead.
