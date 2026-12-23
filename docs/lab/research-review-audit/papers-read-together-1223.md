# The three papers read together (R114, 2026-12-23)

**Answer: the numbers agree almost everywhere; the wording does not.** I found one wrong description of the official MGChart count (1), a main claim that the
manuscript does not show as its main claim (2), and sentences on the holdout and on listening that the papers should not hold (3, 4). 39 text changes follow
under 18 findings, heaviest first. No paper was edited.

MS = `docs/lab/paper/manuscript.md`, TR = `technical-report.md`, MG = `mgchart-manuscript.md`; the number is the line where OLD starts. `⏎` stands for one line
break and is not part of the text. A script checked at a0cf2531e3 that each OLD occurs exactly once, before and after the other changes, and that NEW has as many line breaks.

**1. MGChart: the official count of crossings is described with the wrong reference.** The abstract and the introduction hold the velocity term "at the parent's value"; section 4.7 says "at O's value". The two differ: in 8 of the 13 steps the widening came in an earlier step, so against the direct parent those 8 would stay above 90. Source: `reframe-mgchart-study2.md` lines 1738 and 1785.
- MG:40 OLD `with the velocity term held at the parent's value, none of them reaches 90. Every`
  NEW `with the velocity term held at the value of the title's reference chart, none of them reaches 90. Every`
- MG:98 OLD `one count (section 4.7). In the official reading, with the velocity term held at the parent's value,`
  NEW `one count (section 4.7). In the official reading, with the velocity term held at the value of the title's reference chart O,`

**2. Manuscript: the main claim is not visible as the main claim.** The abstract, thesis and contributions show the replay, but never say that the second half is an audit of the metrics. The abstract gives E59 and E64 only as numbers in a list; what they found stands in the introduction. Source: manuscript lines 158-162 and Sections 5.6, 5.10, 6.2. No number is new.
- MS:40 OLD `edits. We audit it offline on one machine and one pinned build. Seven experiments`
  NEW `edits. We audit two things offline, on one machine and one pinned build: how faithfully plans become notes, and whether the system's own metrics pass basic checks. Seven experiments`
- MS:51 OLD `because the engines emit same-pitch overlapping notes (Sections 5.5 and 5.8).`
  NEW `because the engines emit same-pitch overlapping notes (Sections 5.5 and 5.8). The audit of the metrics is negative too: on the later RC1 build the composite score ranked trivial patterns above all 24 test songs (E59), and 39 metrics changed under a control that should leave them unchanged (E64; Section 6.2).`
- MS:178 OLD `and two earlier negative results are reported beside them (Section 5.10).`
  NEW `and two earlier negative results are reported beside them (Section 5.10). X6, these two and the RC1 entries E41, E59 and E64 (Section 6.2) form the audit of the metrics.`

**3. Sentences about the use of a holdout.** The papers should not say whether a holdout was used or run. The status rows "not run, holdout sealed" for E43 and E63 are right and stay. The merged historical pages (technical report 2732, 2819, 2888, 2918) say similar things; they are copies kept word for word, so the lead decides. Source: brief R114.
- MS:47 OLD `not the models. The sealed holdout was not used. We compare no`
  NEW `not the models. We compare no`
- TR:824 OLD `is satisfied by⏎construction. We did not reuse the sealed holdout set of an earlier protocol, which is reserved for a separate⏎evaluation.`
  NEW `is satisfied⏎by⏎construction.`
- TR:1355 OLD `they had no chord map. The sealed holdout evaluation of that protocol was never run. The critique`
  NEW `they had no chord map. The critique`

**4. Sentences about listening.** MGChart says that one listener heard pairs. The other two say that no session at all was held, while the project log records an informal one on 2026-12-18 (`reframe-mgchart-study2.md` lines 1777-1781). What was not held is the planned blind session of Slot L. **The first edit removes a disclosure (pairs heard unblinded), so the lead should confirm it.**
- MG:1113 OLD `**Listening.** There is one listener. Some pairs in the frozen listening plan were heard unblinded. No result in this⏎paper uses listening.`
  NEW `**Listening.** No result in this paper uses listening, and none says how a song⏎sounds.`
- MS:9 OLD `No listening result is reported here; no listening session was held, and none is planned`
  NEW `No listening result is reported here; the planned blind session was not held, and none is planned`
- TR:7 OLD `No listening session was held, so no listening⏎result is reported.`
  NEW `The planned blind session was not held, and no listening⏎result is reported.`

**5. MGChart: the lock of the corpus-graded score.** "The lock now applies to reports only" was overtaken 16 lines later, where every genre but Jazz is locked again after a failed cell. The contributions name only the first failure. Source: section 4.8, lines 843 and 1265.
- MG:827 OLD `The lock now applies to reports only.`
  NEW `From then on the lock applied to reports only, until the new lock described below.`
- MG:125 OLD `and a graded score whose first gameability check failed⏎  (section 4.8).`
  NEW `and a graded score that failed its gameability checks and was then locked, except for Jazz, as an exception made⏎  after the last result (section 4.8).`

**6. MGChart: one name for several things.** CHART 1, 2 and 3 are dialects of the language; CHART v1 and v2 are scores; and "v2" is two different scores. This is explained only at line 809, long after Section 3.6 has used the second v2 on another scale (0 to 1, not 0 to 100). Source: sections 2.1, 2.4, 3.6, 4.8.
- MG:134 OLD `under the rule stamp in force. Counts always name their unit,`
  NEW `under the rule stamp in force. CHART 1, 2 and 3 are dialects of the language; CHART v1 and v2 are scores, and two different scores are called v2 (sections 2.4 and 4.8). Counts always name their unit,`
- MG:419 OLD `funk through the R&B CHART v2 profile, industrial through⏎the metal profile.`
  NEW `funk through the R&B profile of the corpus-graded CHART v2 (section 4.8, scale 0 to 1; not the v2 of section 2.4), industrial through⏎its metal profile.`

**7. Technical report: wrong reason for one plan left out of the scale count.** The manuscript (line 906) says that the plan has no notes; the report says that its scale is unmapped. The manuscript is right. Source: ruling 238 (`rulings-2026-12-10.md`): P019, seed 2026, no notes. `paper/exp/x8-results.md` line 81 has the same wrong reason, because `x8_analyze.py` gives one label to both cases.
- TR:1302 OLD `(one plan with an unmapped scale left out)`
  NEW `(one plan without notes left out)`

**8. MGChart: a claim about other models inside the list of non-claims.** "No other model would be expected to behave the same" is a prediction, and nothing in the paper tests it. The abstract says only that no claim is made.
- MG:105 OLD `nothing here holds for any model other than claude-opus-5-5, and no other model would be expected to behave⏎  the same;`
  NEW `nothing here is claimed for any model other than claude-opus-5-5, and no other model was⏎  tested;`

**9. MGChart: joined replies called "not written by the model".** Table 2 says that a script joined two parts of a model reply; the model wrote the text. Source: section 3.3.
- MG:921 OLD `Pipeline texts that were not written by the model behave like first replies,`
  NEW `Texts that were joined or repaired after the model wrote them behave like first replies,`

**10. MGChart: the references are not all entered, and there is no reference list.** The status note says that the cited works are in `bibliography.bib`. Six are not: Raffel 2016 (the thesis), Lee et al. 2025, Bertin-Mahieux et al. 2011, Schreiber 2015, Poćwiardowski et al. 2025 and Xu 2026. "2023a" has no 2023b in this paper, and line 1160 writes 2023. Source: script check against the file.
- MG:7 OLD `Cited works were checked against the cached texts⏎in docs/lab/pdf and entered in bibliography.bib.`
  NEW `The works cited in section 8 were checked against the cached texts⏎in docs/lab/pdf. Most are entered in bibliography.bib; the four data sources of section 4.8, M6(GPT)3 and Libretto are not, and this draft has no reference list yet.`
- MG:68 OLD `(Gao, Schulman and Hilton 2023a;`
  NEW `(Gao, Schulman and Hilton 2023;`

**11. Number of metrics in the current registry: 124 and 153.** Manuscript line 1787 has the newer count. Source: `docs/metrics/metric-registry.json` at 39b9708ea and on origin/main today, count 153.
- MS:2144 OLD `on main, 2026-12-10, a count unchanged since fc78084ba of 2026-12-06; 110 at the pin`
  NEW `on main at fc78084ba, 2026-12-06; 153 at 39b9708ea, 2026-12-22; 110 at the pin`
- TR:2038 OLD `124 in the current registry on main, 2026-12-10, since fc78084ba of 2026-12-06; manuscript`
  NEW `124 on main at fc78084ba, 2026-12-06; 153 at 39b9708ea, 2026-12-22; manuscript`

**12. Technical report: the pinned build described in the present tense, although Table T2 lists the change.** Source: Table T2, rows for c6c4fc05 and 99d77469 (lines 670, 676, 678).
- TR:1361 OLD `A later documentation-only change is listed in Section 4.`
  NEW `Section 4 (Table T2) lists a later change of the documentation and a later product route.`
- TR:1830 OLD `are reachable only⏎  from test tools. An accepted LLM plan's tempo and metre replace the brief's without a comparison. In the pinned build`
  NEW `were reachable only⏎  from test tools at the pin, where an accepted LLM plan's tempo and metre also replaced the brief's without a comparison (both changed later, Table T2). In the pinned build`
- TR:1997 OLD `The app version is stored per workspace, not per revision.`
  NEW `At the pin the app version is stored per workspace, not per revision (per revision since 99d77469, Table T2).`

**13. Technical report: what the validator checks, and "typed" parameters.** The report claims more than the manuscript, which says syntax, names and ranges, not musical meaning, and real numbers with ranges rather than types. Source: manuscript lines 327 and 344-345.
- TR:393 OLD `A validator checks⏎semantics, and the compiler takes a seed.`
  NEW `A validator checks⏎syntax, names and parameter ranges, not musical meaning, and the compiler takes a seed.`
- TR:413 OLD `Strategies expose typed parameters with declared ranges.`
  NEW `Strategies expose numeric parameters with declared ranges.`

**14. Technical report 9.4: future work that has partly been run.** Items 7, 8 and 9 were updated; items 2, 4 and 6 were not. Source: Section 9.2, items 2, 5 and 6; the E07 row (line 1511).
- TR:2037 OLD `scoring sections and requested chords as well.`
  NEW `scoring sections and requested chords as well (a first paraphrase check was run on another build; Section 9.2, item 2).`
- TR:2043 OLD `order, and an AI actor.`
  NEW `order, and an AI actor. Parts were run later on other builds (Section 9.2, items 5 and 6).`
- TR:2045 OLD `and categorised⏎   decompiler messages.`
  NEW `and categorised⏎   decompiler messages. RC1 entry E07 re-imported and re-exported 50 items, but did not compare the first export with the composition.`

**15. Manuscript 7.2: X6 without the later mark.** "Five of five" stands here without the note that Section 5.6 (line 752) and the technical report (line 1066) carry.
- MS:1623 OLD `five of five testable pitch metrics moved as predicted, our plan`
  NEW `five of five testable pitch metrics moved as predicted (E64 later marked four of them as invalid until fixed), our plan`

**16. Manuscript 7.1: a sentence that can be read two ways.** "Gave more than one direct attempt" can mean "more than a single attempt". Source: Section 6.4: more plans were accepted.
- MS:1562 OLD `one attempt with the plan checker as a tool gave more than one direct attempt, at about`
  NEW `one attempt with the plan checker as a tool gave an accepted plan more often than one direct attempt did, at about`

**17. Manuscript, Slot G: the limits do not name the known doubt about the key estimate.** In 28 of 30 briefs the score is one key check, but the measured disagreement stands only in Section 7.2 (lines 1649-1654).
- MS:1319 OLD `because both come from one key estimate.`
  NEW `because both come from one key estimate. On other songs this estimate often named another key than the asked one; whether the estimate or the song was at fault was not decided (Section 7.2).`

**18. Small ones.** (a) "0 of the 13" is never explained: 8 + 3 + 2 (source as in 1). (b) "Today" needs a date: commit 3f5d0c9ee3. (c) The six-title pilot did target the locked score, so the sentence holds for the first failure only. (d) A prompt cannot carry an edit made after sending; the brief rows were edited (line 271). (e) Two reasons are on record for T2 blocks 7-24 (item 26). (f) P1a and P1-a are two different things.
- MG:741 OLD `0 of the 13 steps reach 90.`
  NEW `0 of the 13 steps (the 8, the 3 prospective ones and the 2 splits) reach 90.`
- MG:700 OLD `(308 of 1,088 today)`
  NEW `(308 of 1,088 by 2026-12-23)`
- MG:856 OLD `No edit study had targeted any of them when the failure was⏎found.`
  NEW `No edit study had targeted any of them when that first failure was⏎found.`
- MG:1231 OLD `3 of the 400 prompts carry⏎   brief edits made after sending.`
  NEW `the brief rows of 3 of the 400 songs were⏎   edited after sending.`
- MS:1079 OLD `for that reason: T2 blocks 7-24 (72 songs) and`
  NEW `for that reason: T2 blocks 7-24 (72 songs; a second reason is on record, Section 8.3, item 26) and`
- TR:46 OLD `not the P1 production lane of manuscript Section 6.4.⏎`
  NEW `not the P1 production lane of manuscript Section 6.4, whose first part is written P1-a there.⏎`

## Looks odd, but is right

- A Mac matched the 132 X1 outputs, and yet the macOS step "has not started": that was a later build and another test.
- E03 has a Holm p below 0.05 and still counts as `null`: its dead-zone part failed. E50 meets both its criterion and the rule registered against it.
- 535 contrary entries at the audit and 533 now; RR costs 87.18 in total and 87.19 as a sum of parts (rounding).
- "Five more causes" (MS 714) and "five causes" (TR 1898) agree: the `auto revise` fault is not one of the five.
- MG 386 charts scanned but 400 replies counted: the 14 early industrial charts were not scanned. 368 of 386 and 382 of 400 fit together.
- MG 21 chart-text errors, of which one is the software's fault: said in the text (line 436).

## What was read, and how

- **In full:** MS, MG, and TR lines 1-2399, 2669-2922 (the old baseline page) and 2923-3150 (the regrade worksheet, tables read for sense, not recomputed).
- **In passing:** TR lines 2400-2668 (the merged sentence-engine page). The change history since 2026-12-22: added lines skimmed for MS and MG; for TR only the commit titles.
- **Citations, by script:** every author-year citation in MS and TR has an entry, except le Cessie 1997 (cited second-hand on purpose). Every entry is cited in MS or TR.
  The script finds patterns, so an unusual form could be missed. MG was checked against `bibliography.bib` (finding 10).
- **Not checked:** the MG numbers against their source files (I checked sums and agreement inside the papers), and the "[after parity]" values.
- Scripts: `C:/GIT/MidiGenesis-tmp/research-r/runs114/` (`r114-page.py` holds all changes as data and checks them; `r114-cites.py`).

## Second reading (research lead, 2026-12-23)

- **37 of the 39 changes are made.** Checked at the source: findings 1, 2, 5, 7, 11 and 18e, and the first part of 13; the rest were read against the sections they name.
- **Finding 3, changed.** The abstract and the technical report now say "No result here comes from the sealed holdout set": true, useful to a reader, and no more than we know.
  The sentence that its evaluation was never run stays, because it is a status like the rows for E43 and E63. The merged historical pages stay as they are.
- **Finding 4, only half taken.** The MGChart sentence that there is one listener and that some pairs were heard unblinded **stays**: it is a disclosure, and a reader needs it.
  The other two papers now say that the planned blind session was not held.
- **Finding 2, one addition.** The abstract also says that the pattern result of E59 is less clear on the seven metrics that every item has.
- Still open: MGChart has no reference list, and most of its numbers were not compared with their source files in this reading.
