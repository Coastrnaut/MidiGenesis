# Do the numbers in the MGChart paper still match their sources?

Group R58. Checked on 2026-12-23, finished at 02:10 EST, by reading files. No product program was run, nothing was built, and the paper was not
edited: every change below is a proposal. All times are EST unless a "Z" says UTC.

## The question

`docs/lab/paper/mgchart-manuscript.md` (state of commit 27057d4ef7) prints several hundred numbers. For the abstract and Sections 3, 4, 5 and 7: is
each number still in its source, has a later source replaced it, does the paper contradict itself, and are the marks
"[after parity]" and "[pending the gated run]" still right?

## Method (fixed before the results)

1. **Start from the existing table.** `rp289-number-lineage.tsv` (553 rows, 414 of them in the sections above) names a source and a rule for each
   number. Its checker `docs/lab/paper/tools/number_lineage.py` was run again on today's files.
2. **Recompute the main tables a second way.** Short scripts in `runs-58/` read the source tables directly, without the rules of that table.
3. **Read the lines the table does not cover,** and the sentence around each number: what is counted, out of how many, at what time.
4. **Marks.** Compared with the execution ledger of `origin/main` and the records in the working folder as they stood on 2026-12-23.
5. **Verdicts.** Equal, rounding, different, source not found, or replaced by a later source.

**Planted check.** Two made-up sentences with made-up numbers went through the checker: "joined texts placed 95 lines" (right) and "repairs placed 9
lines" (the source says 8). It passed the first and failed only the second. This shows that the checker compares values. It cannot see a sentence
that describes a right number wrongly; those were looked for by reading.

## Result in short

- The checker found **no failure**: of 553 rows, 493 match, 7 are the "17 of 50" that was already ruled right (16 without any definition plus the
  empty take), 49 rest on closed files, 2 were typed by hand and 2 have no source. In the sections checked here: 377 match, 5 ruled right, 30
  closed, 1 typed by hand, 1 without a source.
- The second computation agrees everywhere it was made: the legacy loss, Table 3 (9,000 rows), the step ledger, the revocations, the 13 crossings,
  the v2 bound, Factory-200 and the corpus score. `runs-58/checked.tsv` lists 37 groups of numbers.
- **No printed count is wrong. Two descriptions are wrong (D1, D2)**, two statements were overtaken by later records (D3, D4), four places leave out
  something the reader needs (O1 to O4), and several statements about what is still waiting are out of date.

## Different from the source

| No. | Lines | What the paper says | What the source shows | Proposed text |
|---|---|---|---|---|
| D1 | 192, 380 | Funk 073 differs "in its credit text only" | `f-programme/parity400b/parity-400.json`: 073 differs because today's judge holds it (rule `factory.judge.range`). The note "credit text only" stands on all 200 funk songs, not on 073 alone | L192: "199 agree and 1 differs (073, which today's judge holds). MIDI is equal on 200 of 200, apart from the credit text." L380: delete the sentence on the credit text |
| D2 | 190 | "prototype d94d66ce6 ... its report carries the build identity" | The report gives source commit 79f420d9c. The log names both | "prototype d94d66ce6; its report names source commit 79f420d9c" |

## Replaced by a later source

| No. | Lines | What the paper says | What is known now | Proposed text |
|---|---|---|---|---|
| D3 | 664 | Of the 70 steps, "none ever received a verdict" | True up to 2026-12-17T20:11:08Z. Since then 50 of the 70 have a verdict, all NOT-STRICT, the first at 22:54:52Z that day (`verdicts.tsv`) | "none had a verdict by 2026-12-17T20:11:08Z; 50 have been judged since, all not strict" |
| D4 | 950-966, 989-993, 1063, 1187 | The oracle is "derived only from the format documents" and waits for MG-3682, which "is allocated" | MG-3682 passed on 2026-12-18 (08098016eb). The oracle was derived again from it that day: 46 of the 50 ids now rest on a reference that describes the program as it is, and only 4 keep a reading from the format documents (`nollm-oracle/RESUME.md`). It is still not frozen (decision 220) | Say so, and add: "for these 46, agreement shows consistency with the documented behaviour, not independent verification" |

D4 matters most, because independence is the point of the companion. The same record names four places where the guides the model was sent
contradict the reference (`pattern.grid`, `pattern.melody`, `over`, `min=`). The paper does not mention them.

## Right number, something missing

| No. | Lines | What is missing | Proposed text |
|---|---|---|---|
| O1 | 812-813, 819 | The paper gives only the sensitivity run over 936 files. In the main run over 1,013 files, attempt 1 passed pooled: C7, C8 and C10 rose by more than the noise limit on 0% (by any amount on 10.6%, 5.9% and 1.4%), while C7 failed in 4 of 8 genres. In attempt 2, Rock's C10 is 0% in the main run and 2.2% in the sensitivity run, where C10 also fails pooled (0.35% against 0) | "The main run over 1,013 files passed pooled but failed C7 in 4 of 8 genres; on the sensitivity run ..." and "Rock stayed unlocked because C10 still raised it on 2.2% of files in the sensitivity run" |
| O2 | 34, 883 | The loss is measured on 386 charts, the acceptance on 400. Of the 386, the checker accepted 368. These 368 hold 1,679 lines outside scope, in 222 charts | "Of the 386, the legacy checker accepted 368, and 222 of these had lines outside scope (1,679 lines)" |
| O3 | 34-35, 913-915, 1253 | 55 lines of the scripted edits (27 by tools, 28 by Codex) could not be simulated. The paper says this for the 46 industrial lines (L893) but not here | "2,184 simulated lines, none outside scope; 55 more were not simulated" |
| O4 | 739-741 | Since decision 242 and MG-3702 (passed 2026-12-19, c9f855da5f) the reading with velocity held at O is the **official** crossing count: 0 of 13. The paper gives the number but does not call it official, and the abstract leads with 8 and 2 | Abstract and L717: add "with the velocity term held at O's value, the official reading, none of the 13 reaches 90" |

## The paper against itself

- **Prospective crossings.** 2 in the abstract, Table 5 and L717; a third (025-s009) at L737. The comment at L742 explains it, the text does not.
- **Funk 073.** "Credit text only" (L192) against "held by the judge" (L379); see D1.
- **Industrial briefs.** "Hand-written" for the originals (L441) against L256-257: 01-08 by Claude Code agents, 09-14 unknown, 015-200 by one agent.
- **Per-occurrence trace.** L1061 lists MG-3649 as the trace that is still needed; L181 says rightly that MG-3649 covers chart edits only.
- **"First replies".** The texts of industrial 112 and 129 in the 386 come from repeated calls. The paper separates P-382 from P-373 but calls all
  386 first replies.
- **44 of 991 (L700)** has no date. It holds at 2026-12-17T20:11:08Z; today 308 of 1,088 steps have a verdict.

## The marks

- **"[pending the gated run]" (4 places, its definition included): still right.** MG-3666 passed its gate on 2026-12-18, but no rerun of the 400 on a gated build was found.
  The newest report is parity400b, from a prototype.
- **"[after parity]" (31 places, its definition included): still right, but the stated reason is old.** L5-7 and L1061 wait for "the first gated E1 build". E1 (MG-3640)
  passed on 2026-12-18. What is missing is the proof itself: `research-r/parity` holds the rules and the program for it, and no run.
- **The mark is used in two ways:** after a printed value (for example L549, L553) and in place of a value (L554, L582-585, L679, L699). Proposal: use
  "[value after parity]" for the second.
- **Values without the mark** that come from the same scorer: 90.096 (L737), 0 of 13 (L741), 34 and 179 of 193 (L749), 48 of 80 (L756).
- **The corpus score (L834-847) needs no mark for its base values.** The lock was moved to a gated build on 2026-12-20 (d68d11025a): 0 of 165 titles
  differ in any number, and the median is 0.870. The paper could say so. L1096 ("all scorer values except R7's are from prototype builds") is then too wide.
- **Work called open that has passed:** MG-3620 (L174, "in progress"; passed 2026-12-18, b236fb7b93), MG-3652 (L1093, "is allocated"; 08098016eb). The
  per-title record of L1075 exists for new parents (MG-3686, b236fb7b93); for the historical 400 it reports "unknown".

## Without a source, or not confirmed

- 41.14% (L752) rests on a closed file. The paper withdraws it.
- Four of the 13 hash prefixes in Table 2a are on no file found: 68140447, c1c4fd74, 2f8b42ab and ef42ac07. The paper itself says that the last one
  was not kept. The template on disk has the prefix that the table gives to songs 01-14 (4fe1581d).
- The 30 rows on closed files were compared with the tracked log `reframe-mgchart-study2.md` where it repeats them. The values of P-373, P-350 and P-349
  were not seen there; P-373 was recomputed as 373.

## Not checked

- Sections 1, 2, 6, 8 and 9 only through the checker's run, apart from L174-196. One note on Section 6: the owner raised R2's cap to about 1,700 and
  its floor to 155 on 2026-12-18; L1008, L1041-1043 and L1278 still say 1,550 and 120.
- The model name on all 400 replies, and the run times, because the reply records are closed to this task.
- Whether a count that matches its file was produced correctly in the first place. Files that a program wrote were read, not made again.
- 0 of 97 kept hook occurrences was compared with the hook map's own result; derived again from the MIDI later (`checks-that-cannot-fail-2.md`, G3).

## Second reading and corrections (research lead, 2026-12-23, 02:10 EST)

I computed again, with a script of my own: the loss in accepted charts (368, 222, 1,679), the 55 lines, the verdicts of the 70 (50, all not strict), 0 of 13, and
the two runs of attempts 1 and 2. All agree. D1 to D4 and O1 to O4 are applied, without adding or removing a line.

- D2: the commit in a report is the one of the configure step (MG-4111). 79f420d9c is 39 commits before d94d66ce6, so the paper names both.
- O1: the noise limit of the main run came from the 77 files with zero-length notes. The paper now says so.
- The design figures of R2 were the old ones. The owner's answers of 2026-12-18 (cap about 1,700, floor 155) are in. The error rates and the cost are calculated again for the floor of 155 (`runs-58/r2_floor.py`, which also gives the earlier values for 120): type I 0.0188, family-wise 0.037, power 0.801, 179.6 pairs on average, about 1,261 USD-equivalent.
- Not changed: the two uses of the mark "[after parity]", and the four hash prefixes without a file.
- Still missing: the four places where the guide that the model was sent differs from the reference. Group R60 is reading both texts.

**Note, 2026-12-23 (R138).** The paper was cleared of internal ids for an outside reader. Its old Table 2a is now Table D2, its old Table 4a is Table D3, and section 3.6 is Appendix C. The number table has 867 rows (898 before): 31 rows were repeats that the paper no longer prints. Older pages keep the old names.
