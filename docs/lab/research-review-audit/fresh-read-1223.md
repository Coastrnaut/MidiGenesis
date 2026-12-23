# Fresh read of both papers (group R99, 2026-12-23)

Papers as on `origin/research/paper` at `c401a7ae1`: `manuscript.md` (2,480 lines) and `technical-report.md`
(3,150 lines). Nothing in the papers is edited here; changes are proposed as pairs.

## Plan (committed before any result)

1. Read both papers from the first to the last line. Note contradictions, claims above their result, metric comparisons
   without the E64 limit, and sentences that cannot be followed.
2. A script (`fresh-read-1223/numbers.py`) collects every number with its unit or noun and the entry id near it, in both
   papers, and lists the keys that carry more than one value. Every listed key is judged by reading, not by the script.
3. The 39 metrics marked by E64 are taken from the record. Each mention in the papers is classed: carries the limit, is
   not touched by the mark (with the reason), or lacks the limit.
4. The 20 hardest sentences get a shorter version of the same meaning.
5. Method check: three contradictions are planted in a scratch copy, two in numbers and one in words. The number script
   must list the numbers; what it cannot find is stated.
6. Pairs are ranked (false or contradictory, too strong, unclear), tried on scratch copies with equal line counts and
   `check_tables.py`.

Not done here: no run of any experiment, no build, no provider call, E43 and E63 untouched. Sentences under
"Consequences fixed before the runs" are listed only. Stop at 10:45 EST.

## Result in short

- **Reading (read).** Both papers were read from the first to the last line, the reference list included.
- **False or contradictory: 8 places, 10 pairs.** None changes a result. The clearest: the technical report says 7 links have no review, the
  register says 0; one sentence says the plan language and the engines changed between two builds and, at its end, that they did not.
- **Too strong or limit missing: 6 pairs.** No sentence was found that calls the music good, lets a metric stand for quality or says that a
  tool helps a model write better music (read).
- **Numbers (ran, then read).** The script listed 109 keys, 137 sentence pairs, 106 near misses and 110 counts with a shared total. After
  reading them, the only wrong number is the 7 above, and that one was found by reading, not by the script. Two wrong section
  numbers were found by reading and again by the script.
- **E64's 39 metrics.** One comparison that the cause can touch did not say so: E59 (pair 13).
- **38 pairs**, all tried: each old text occurs once, 2,480 and 3,150 lines before and after, `check_tables.py` 0 problems (ran).

## 1. Numbers that occur more than once

`fresh-read-1223/numbers.py` reads both papers up to the references and prints six lists. A line is a candidate, not a fault.

| List | What it compares | Lines | After reading |
|---|---|---|---|
| A | same entry id and same two words after the number | 109 of 1,259 keys | different things with the same words, or a stated correction (E44: 481 and 491) |
| B | sentences that share half of their rare words but not their numbers | 137 | no contradiction in a number |
| C | "a of b (p%)" recomputed | 12 shares | all right; 3 lines are misreadings by the script |
| D | "Section N.M" exists; an RP or MG id stands in the section named for it | 547 | 2 wrong (pairs 9 and 10); 1 misreading |
| E | numbers of three or more digits that differ by one digit or a swap, in similar words | 106 | none is a slip |
| F | different counts out of the same total | 110 | none is a slip |

Lists A to F were judged from the printed excerpts (cut at about 200 characters), together with the full reading; the source files behind the numbers were opened only
where this page says so.

## 2. Method check with planted contradictions (ran)

`fresh-read-1223/plants.py` changes one place in a scratch copy and prints what the script lists in addition.

| Plant | First version (lists A to E) | With list F |
|---|---|---|
| E08: 595 killed histories becomes 559 (digits swapped) | found (A and E) | found |
| 736 of 1,064 failed cells becomes 512 | **missed** | found (F) |
| E04: recall 670 of 670 becomes 512, chosen after list F was written | not tried | found (A, C and F) |
| "has not run" becomes "has been run", in words | not found | not found |

List F was added because of the miss. So the second plant tests the repair, and only the third is a fresh test of it.

**What the script cannot find:** a contradiction in words ("untested" against "measured"); a wrong number that occurs once; a number
that is wrong in every place; two numbers with different words around them and no shared entry id or total; numbers written as words;
a number that is right but stands beside the wrong thing. The "7 links" fault is of the first kind: the other place says "every
link". For words, a second sweep listed 87 sentences with "untested", "not run", "not started" and the like; they were read
against the results and gave no further contradiction (ran and read).

## 3. Where the 39 marked metrics are used

The mark says: a value moved when a plan was first exported to MIDI, because the file loses part roles, theme tags and some note lengths
(`lifting-the-e64-marks.md`). A comparison is not touched when both sides were scored in one form that keeps these.

| Place | Marked metrics | Class |
|---|---|---|
| MS 5.6 (line 752), TR 6.6 (line 1066), X6 | four of the five passing metrics, and interval entropy and gap fill | carries the limit; also not touched: both sides are project files (read in `exp/x567_run.py`) |
| MS 6.2 E64 row and line 1110, TR 7.1 | all 39 | is the statement itself |
| MS 7.2, "five of five testable pitch metrics" | four of the five | carried by the RC1 narrowing in the same paragraph; reworded in pair 5 |
| MS 5.7, TR 6.7, X7 | motif recurrence | not touched: all candidates are project files (read); limit was not named: pairs 15 and 16 |
| TR 9.1.1, readings of X6 | stepwise ratio, motif recurrence, leap recovery, phrase development | limit missing: pair 14 |
| MS 5.10, TR 6.9, MG-287 | leap recovery, phrase development, gap fill | not touched: both sides computed in memory (read in `rp673-mg287-x6.md`) |
| MS 6.2 and TR 7.1, E02 | `arrangement.polyphony` 0.080 | not touched: full and shortened plan go the same way (read in the entry script); E64's largest move of this metric was 0.017 |
| E09, E11 | leap recovery, gap fill in the four-metric composite | not touched: all candidates of a comparison go the same way (inferred) |
| E10, genre share of 84% | motif recurrence, stepwise ratio in the weight-profile composite | not touched, same reason (inferred) |
| **E59** | motif recurrence, stepwise ratio in the composite | **can be touched**: every item is a re-imported file, so the melody part is inferred, and a song with several parts leaves more to get wrong than a simple pattern (inferred). Pair 13. The outcome stays; no direction of the effect is claimed |
| E47 | the critic's metrics | same form before and after the fault (inferred); which metrics the critic reads was not looked up |
| MS 3.7, engine pairs and re-paired parts; MS 8.2 items 13 and 14 | not listed in the papers | not checked which of the 39 are among them |
| TR 4 and the merged older reports in the appendices | several | history of other builds, each compared in one form (inferred); not to be edited |

## 4. Listed only: sentences under a rule fixed before the runs

- MS 1185-1189, "Narrowing after E59 …, as fixed before the runs": it says "above real songs" (they are project test songs) and that the
  guard's check on one common set of weights "was not computed". The E59 row now gives that count, made on 2026-12-23. MS 1837 already
  explains this. If the lead wants to change it: "was not computed in the run; a later exploratory count stands in the E59 row".
- MS 1158-1160, "guard check computed: no": right for the run, and in the recorded form. No change proposed.

## 5. Looked at and not a fault

- TR 720, "Entries 23-75 were added from 2026-12-07 to 2026-12-12": all of 73 to 75 carry 2026-12-12 and were committed that day (ran).
- "240 cells" at E64: 24 songs by ten conditions, one of them the control. Right but unclear: pair 33.
- MS 1828 and TR 1942 name different second code lines for cut answers; both exist at the pin and fit (read).

The pairs follow in order of rank. Pairs 17 to 38 are the unclear ones: 20 hard sentences and two small slips (37 and 38).

## Pairs 1: false or contradictory

**1. Section 10, links without a review, `technical-report.md`**
```text
OLD: The register now lists 7 links without any
  review (`paper/validation-report.md:8`), all uncounted.
NEW: The register now lists no link without a
  review (`paper/validation-report.md:8`).
```
Line 2179. Read: line 8 of the validation report says 0, and manuscript limitation 15 says every proposed link has a review.

**2. Section 5.8, what changed between the builds, `manuscript.md`**
```text
OLD: sources and headers of the plan language, engines, analysis, core, MIDI, export and evolution changed in 10 files
NEW: sources and headers of core, MIDI, export and evolution changed in 10 files
```
Line 832. The same sentence says at its end that the plan language and the engines did not change. Ran `git diff --stat`; read TR 1219-1225: nothing changed under mgl, generators, theory, analysis, arrange or cli.

**3. Section 5.8, same sentence, `manuscript.md`**
```text
OLD: results identical; the plan-language sources, engines and command line did not change
NEW: results identical; the plan-language sources, engines, analysis and command line did not change
```
Line 834. Goes with pair 2.

**4. Section 8.3 item 4, quiet window, `manuscript.md`**
```text
OLD: from 2026-12-10 beside main-branch builds and gates outside the
   quiet windows (CLAUDE.md
NEW: from 2026-12-10 beside main-branch builds and gates, by rule outside the
   quiet windows, although some overlapped E15 (item 65; CLAUDE.md
```
Line 1915. MS 498-499, MS 1403 and limitation 20(g) say that builds and tests overlapped E15 inside the window, 00:46 to 02:40 EST.

**5. Section 7.2, E41 and E64, `manuscript.md`**
```text
OLD: the weight-profile composite is removed from quality wording, and the metrics named by E41 and E64 are marked as
failing until fixed
NEW: the weight-profile composite is removed from quality wording, C13-R1 is limited to metrics whose declared relations hold (E41), and the 39
metrics named by E64 are marked invalid until fixed
```
Line 1631. Only E64 marks metrics (MS 1110, TR 1554). E41 narrows a reason (MS 1109). The wording "failing until fixed" occurs in no other listed file of docs/lab (ran, on the filtered list).

**6. Section 6.1, when the caveats were written, `manuscript.md`**
```text
OLD: Each row in Slots D-H carries the measurement caveats fixed for its entry before the runs, whatever the result.
NEW: Each row in Slots D-H carries, whatever the result, the measurement caveats fixed for its entry before the runs and those found later.
```
Line 1003. Many rows name checks of 2026-12-22 and 23, and MS 1124-1126 says the caveat column rests on a review made after the results.

**7. Section 6.1, where the rulings are, `manuscript.md`**
```text
OLD: at 15ae95786 on branch `research/paper`, which holds §1-§208; §1-§99 are as at 5c8c3bcf6, plus one dated correction note. "T6"
NEW: at a7760af76 on branch `research/paper`, which holds §1-§261; §1-§99 are as at 5c8c3bcf6, plus one dated correction note. "T6"
```
Line 1008. The papers cite §212 to §258. Ran: from 15ae95786 to a7760af76 the file has 728 lines added and none removed.

**8. Section 7.1, where the rulings are, `technical-report.md`**
```text
OLD: are in `research-review-audit/rulings-2026-12-10.md` at 3d217dd64 (branch `research/paper`).
NEW: are in `research-review-audit/rulings-2026-12-10.md` at a7760af76 (branch `research/paper`).
```
Line 1579. 3d217dd64 holds 200 sections (ran); this report cites up to §258, and its line 22 points to the commit in the manuscript.

**9. Table 2, row 5, `manuscript.md`**
```text
OLD: this holds only since MG-834 (Section 3.5)
NEW: this holds only since MG-834 (Section 3.6)
```
Line 437. Script list D: MG-834 stands in Section 3.6 only.

**10. Table of candidate questions, CS-10, `manuscript.md`**
```text
OLD: built pairs of edits (RP-543, Section 3.5)
NEW: built pairs of edits (RP-543, Section 3.6)
```
Line 2212. Script list D: RP-543 stands in Section 3.6.

## Pairs 2: too strong, or a limit is missing

**11. Section 9 item 7, E59, `manuscript.md`**
```text
OLD: in E59 it placed trivial patterns above real songs (Section 6.2, Slot E)
NEW: in E59 it placed trivial patterns above all 24 test songs, and scored later on the 7 metrics that every item has they still win more often than they lose (Section 6.2, Slot E)
```
Line 2082. The songs are project test songs made from fixture plans. The introduction and the E59 row carry the later count; this place did not.

**12. Section 7.1, what the later studies show about tools, `manuscript.md`**
```text
OLD: About tools, the later exploratory studies show one thing only: one attempt with the plan checker as a tool gave more accepted plans than one direct attempt, at about three times the cost per attempt.
NEW: About tools, the later exploratory studies say only how many plans were accepted: one attempt with the plan checker as a tool gave more than one direct attempt, at about three times the cost per attempt.
```
Line 1562. T1b also has a result (limit 12 against 6: +0.133), so "one thing only" is not right.

**13. E59, the mark of E64, `manuscript.md`**
```text
OLD: 4 metrics not estimable after import, so items can be scored on different weights.
NEW: 4 metrics not estimable after import, so items can be scored on different weights. Motif recurrence and stepwise ratio, two metrics of the composite, are among the 39 marked by E64: in an imported file the program infers which part is the melody.
```
Line 1155. The only comparison I found that the cause behind E64 can touch and that does not say so (see the E64 table).

**14. Section 9.1.1, readings of X6, `technical-report.md`**
```text
OLD: Leap recovery and phrase development failed the same test in MG-287, and on its pieces stepwise ratio and motif recurrence fail too (later rerun).
NEW: Leap recovery and phrase development failed the same test in MG-287, and on its pieces stepwise ratio and motif recurrence fail too (later rerun). E64 later marked these four as invalid until fixed (Section 7.1).
```
Line 1826. The list gives a reading for each metric and does not name the mark.

**15. Section 5.7, X7, `manuscript.md`**
```text
OLD: each a ratio from 0 to 1). A mean 0.68
NEW: each a ratio from 0 to 1; E64 later marked motif recurrence, but all candidates here were scored in one form, as projects). A mean 0.68
```
Line 762. Read: `exp/x567_run.py` scores project files only.

**16. Section 6.7, X7, `technical-report.md`**
```text
OLD: ratio, motif recurrence, groove consistency, role separation, and the negative of register collisions. Register
NEW: ratio, motif recurrence (later marked by E64, Section 7.1; all candidates here were scored in one form, as projects), groove consistency, role separation, and the negative of register collisions. Register
```
Line 1089. As pair 15.

## Pairs 3: unclear

**17. header, whose rationale, `manuscript.md`**
```text
OLD: It cites this report only as design rationale, never as evidence.
NEW: The 400 USD study cites this report only as design rationale, never as evidence.
```
Line 15. "It" now points at the owner decision in the sentence before.

**18. Section 1, the Linux step, `manuscript.md`**
```text
OLD: The Linux step is complete and reviewed; the Windows and macOS steps are planned. All are in the reproducibility statement.
NEW: Of the planned reproduction of the RC1 runs, the Linux step is complete and reviewed; the Windows and macOS steps have not started (reproducibility statement).
```
Line 148. The reader is not told what the steps belong to.

**19. Contributions, item 2, `manuscript.md`**
```text
OLD: roundtrip loss, declared
   stated attributes, the constructs the models wrote
NEW: roundtrip loss, whether plans declare
   the stated attributes, the constructs the models wrote
```
Line 174. Two participles in a row.

**20. Abstract, the roundtrip, `manuscript.md`**
```text
OLD: and a decompile-recompile roundtrip (the notes serialised into an engine-free plan, not the plan recovered) lost 8
overlapping notes
NEW: and a roundtrip from the notes to an engine-free plan and back (it does not recover the model's plan) lost 8
overlapping notes
```
Line 46. The bracket reads as if a plan had been lost.

**21. Abstract, the three null results, `manuscript.md`**
```text
OLD: (registered outcome `null`: E03 because of dead zones in swing, E10 and E17 because almost no song differed, so these two say little either way)
NEW: (outcome `null`: E03 has dead zones in swing; in E10 and E17 almost no song differed, so they say little either way)
```
Line 60. Shorter bracket.

**22. Section 1, literature links, `manuscript.md`**
```text
OLD: (REV-09, an internal review audit, `research-review-audit/rev09-evidence-separation.md` at 026197f34; paths in this report are relative to docs/lab unless they start with docs/, src/, scripts/ or tools/;
limitation 15).
NEW: (internal audit REV-09, `research-review-audit/rev09-evidence-separation.md` at 026197f34;
limitation 15). Paths in this report are relative to docs/lab unless they start with docs/, src/, scripts/ or tools/.
```
Line 104. A rule for the whole paper was hidden in a bracket about links.

**23. Section 1, E41, `manuscript.md`**
```text
OLD: 8 of 898 declared metric relations were violated (6 of the 8 under velocity scaling, which the program adds to the registered list) and
73 were not checked (E41); only generated cases were used, because the planned part on 24 songs was not run.
NEW: Of 898 declared metric relations, 8 were violated and
73 were not checked (E41). Six of the 8 concern velocity scaling, which the program adds to the registered list. The planned part on 24 songs was not run, so only generated cases were used.
```
Line 160. One thought per sentence.

**24. Section 3.4, the exception for a second request, `manuscript.md`**
```text
OLD: of an uncertain request by the application (with one exception, at the pin and in the RC1 build: Generate > Compose asks a local model a second time after any failed call, fixed later by MG-2570; at the pin the HTTP library below it could resend on HTTP/1.1, untested; the RC1 build sends the body only once) and no silent
switch between remote providers.
NEW: of an uncertain request by the application and no silent
switch between remote providers. There is one exception, at the pin and in the RC1 build: Generate > Compose asks a local model a second time after any failed call (fixed later by MG-2570). At the pin the HTTP library below the application could also resend on HTTP/1.1, untested; the RC1 build sends the body only once.
```
Line 361. The bracket was longer than its sentence.

**25. Section 5.1, what is recorded, `manuscript.md`**
```text
OLD: so LLM results are recorded (in the AI song flow the song keeps the brief, request and reply hashes, usage, the accepted plan and, in full, role answers from tool use; the full request
is not kept; other role requests leave a model label at most; transcripts hold only the connection check) but not shown to be reproducible: on
NEW: so LLM results are recorded but not shown to be reproducible. In the AI song flow the song keeps the brief, request and reply hashes, usage, the accepted plan and, in full, role answers from tool use; the full request
is not kept. Other role requests leave a model label at most, and transcripts hold only the connection check. On
```
Line 658. The main clause was split by a bracket of three lines.

**26. Slot D, how many met their criterion, `manuscript.md`**
```text
OLD: Eleven met it or, where the registration sets no pass
rule, completed as registered (E11, E39, E60).
NEW: Eleven completed as registered: eight met their criterion, and three have no pass
rule (E11, E39, E60).
```
Line 1082. The table gives eight times "met" (E01, E07, E09, E34, E36, E42, E48, E65; ran).

**27. Section 7.3, the velocity failure, `manuscript.md`**
```text
OLD: the metric's formula predicts it
(see Section 5.6 for why the formula predicts it).
NEW: the metric's formula predicts it
(Section 5.6).
```
Line 1689. Said twice.

**28. limitation 16, the blind session, `manuscript.md`**
```text
OLD: none is planned before the 400 USD study (owner, 2026-12-12):
   it cannot start until
NEW: none is planned before the 400 USD study (owner, 2026-12-12).
   The session cannot start until
```
Line 1795. After the colon, "it" reads as the study.

**29. E07, what changes in a file, `manuscript.md`**
```text
OLD: Known losses of notes are same-key overlaps and velocity clamping; for one made-up song with 37 kinds of content, 17 changed on the way out and back on a later build (5a4c65af3e), and the export report named one of them (`research-review-audit/rp398-400-once-and-losses.md`); the reader is project code.
NEW: Known changes are same-key overlaps and clamped velocities. The reader is project code. On a later build (5a4c65af3e), 17 of the 37 kinds of content in one made-up song changed on the way out and back, and the export report named one of them (`research-review-audit/rp398-400-once-and-losses.md`).
```
Line 1089. A clamped velocity is not a lost note.

**30. E48, the critic's own sentences, `manuscript.md`**
```text
OLD: On the rule-based critic's own sentences it called 377 of 709 contradicted (two of the 24 critic reports stop at the limit of 64 findings), all wrongly: each of the 377 equals a recorded finding of the critic in metric, value and bars (checked after the run).
NEW: It wrongly called 377 of 709 sentences of the rule-based critic contradicted: each of the 377 equals a recorded finding of that critic in metric, value and bars (checked after the run; two of the 24 critic reports stop at the limit of 64 findings).
```
Line 1097. "all wrongly" stood three lines from its verb.

**31. E49, how many cases, `manuscript.md`**
```text
OLD: 40,010 cases counted, against 80,000 registered over four arms; of the 20,000 wrong texts planned the tool made 2,110, because it fixes its own mix, so wrong texts were tested much less than planned; the third arm (20,010 texts) ran but is not in the 40,010, and the four rejected sentences come from it; the tool does not shrink failing inputs and did not save the four texts.
NEW: Of 80,000 cases registered over four arms, 40,010 are counted. Wrong texts were tested much less than planned: 2,110 of 20,000, because the tool fixes its own mix. The four rejected sentences come from the third arm (20,010 texts), which ran but is not in the 40,010. The tool does not shrink failing inputs and did not save the four texts.
```
Line 1098. Four sentences in one.

**32. E06, what is counted, `manuscript.md`**
```text
OLD: Share of allowed edits next to a lock that were refused. One-note edits beside a region lock only. Scores the decision, not the notes. The check for musical clashes, registered as on, never ran: this build runs it when two branches are merged, not on a direct edit or a promotion, the two ways used here.
NEW: Share refused among allowed edits next to a lock. One-note edits beside a region lock only. Scores the decision, not the notes. The check for musical clashes was registered as on but never ran: this build runs it only when two branches are merged, and the run used direct edits and promotions.
```
Line 1144. "a lock that were refused" has to be read twice.

**33. E64, what the 240 cells are, `manuscript.md`**
```text
OLD: on at least one of 24 songs (240 cells; these are not the 39 metrics
NEW: on at least one of 24 songs (240 cells: each song under the control and nine other conditions; these are not the 39 metrics
```
Line 1100. Read: `experiments.md:569`. As it stood, 240 seems to be the size of the control.

**34. reproducibility statement, E49, `manuscript.md`**
```text
OLD: the differences lie in 4 of the 336 calls, exactly those that start from the four files that Git stores with Unix line ends and writes with Windows line ends on Windows. That this is the cause was not tried in a run, so these three values stay **not reproduced**.
NEW: the differences lie in 4 of the 336 calls, exactly those that start from four files whose line ends differ between a Windows and a Linux checkout. No run tested whether this is the cause, so these three values stay **not reproduced**.
```
Line 2280. Shorter.

**35. Section 1.2, the repeat of failed cells, `technical-report.md`**
```text
OLD: All 304 cells with saved answers failed again when repeated offline, as they had to, because the saved answers fill the limit or hold the error; the test of the repeat is that 606 of 609 other endings came out as recorded.
NEW: Repeated offline, all 304 cells with saved answers failed again. They had to, because the saved answers fill the limit or hold the error. What tests the repeat is the other endings: 606 of 609 came out as recorded.
```
Line 188. Result and its non-value in one breath.

**36. Section 2.7, an example cut off from its sentence, `technical-report.md`**
```text
OLD: For example, a common polyphony metric based on sounding notes
NEW: Agreement with musicians can also differ between repertoires: a common polyphony metric based on sounding notes
```
Line 523. A later sentence on genre now stands before it, so "For example" illustrates the wrong thing.

**37. Section 2.7, same paragraph, `technical-report.md`**
```text
OLD: Each needs a matched reference and can be
exploited
NEW: Each metric needs a matched reference and can be
exploited
```
Line 523. "Each" now points at the three repertoires.

**38. Table T2, a missing full stop, `technical-report.md`**
```text
OLD: replaces the planned value (RP-220) The near-duplicate
NEW: replaces the planned value (RP-220). The near-duplicate
```
Line 674. Typing slip.
## Not checked

- Whether a cited work says what the text says. Only the match was tried (ran, one-off script, then read): all 136 references are cited in
  one of the two papers, and every author-year citation it found has a reference, except Sherman and le Cessie 1997, which the text
  marks as reported by Cameron et al. 2008.
- Numbers against the run records: only the places named above were compared with a source file.
- Technical report appendices with merged older reports were read, but no change is proposed there.
- E43 and E63: not touched.

## Second reading by the research lead (2026-12-23, 08:50 EST)

- **All 38 pairs are applied.** Table check 0 problems, number check 0 failures, citation keys in order.
- **Checked by hand:** the 0 links without a review (validation report, line 8); the changed files between the builds (technical report 6.8, which lists none under the plan language, engines or analysis);
  Section 3.6 as the place of MG-834 and RP-543; the four metrics of pair 14 and the two of pair 13 are among the 39; both metrics of pair 13 have a weight in the composite (`src/analysis/analysis.cpp:711`).
- **Not changed:** the narrowing after E59 "as fixed before the runs". It records what was fixed then. The later count stands in the row of E59 and in the introduction.
- **What this reading does not show:** 109 number keys were compared, but a number that is wrong in every place, or stands only once, stays unseen.
