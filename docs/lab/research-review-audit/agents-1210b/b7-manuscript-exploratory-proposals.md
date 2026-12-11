# B7: manuscript wording proposals for the exploratory framing (2026-12-10)

Doc-only research agent, research/paper. Proposals only: nothing in `docs/lab/paper/` was edited. Nothing was built,
run or committed.

Target: `docs/lab/paper/manuscript.md` on research/paper (working copy). The format follows
`rev-integration-log-1.md`. Each old text was checked to occur exactly once in the file with CRLF normalised to LF.
An old text that spans lines is shown with the file's own line breaks. Line numbers are only a guide.

This file states no RC1 outcome and no adherence value. E32 values are left as slot placeholders that are filled only
from the verified result files.

## Facts the proposals rely on

| Fact | Source |
|---|---|
| F1. RC1 is exploratory by the owner's decision of 2026-12-09. The owner on 2026-12-10 called the freeze and runs "more of a dry run and practice", "testing the machinery and midi production system", in order to "develop a strategy for the real research that is worth peer reiew" (owner's spelling). Registered entries keep their registration, but no result is confirmatory. | steer13/r2-research-answers.md (owner's new direction, ~10:45 EST); rev06-16-internal-paper-plan.md lines 7, 15-18 |
| F2. T1b, T2, RR, protocol O (with its O-min pilot) and plan16k are separate exploratory studies. They are not RC1 and are never pooled with RC1. The MIDI-lane lines (T1b, T2, plan16k) are labelled "not evidence" by their entries. | deviation items 43, 44, 45 (main 1c5fcbf2a); midi-frozen-vs-optimised-draft.md status line and O5 item 3; rulings §1, §27 |
| F3. Owner-only blind listening counts as limited evidence: one listener, one session of at most 60 minutes, counts only, own table, never pooled with metrics, never a primary outcome, no general listener claim. | midi-frozen-vs-optimised-draft.md O4; r2-research-answers.md G9 |
| F4. E32 is reported in three lines: frozen not_run; corrected-build re-analysis; planned exploratory rerun after MG-1111. None replaces another. | rulings §25 (ii), §29 and its correction; deviation item 46 |
| F5. The 400 USD study is next. The owner steers its primary toward MCP tool use on full songs. Research proposes tools against plan-only as the candidate single primary. Nothing is decided; a sealed primary changes only by a prospective amendment before any outcome or spend. | r2-research-answers.md Q7 and G8; O5 (pilot is design input only, fresh briefs and seeds) |
| F6. O-min is "tools off if ready, else 2 turns", fixed before the first O send. Labels: "exploratory tools-off pilot on development briefs" or "exploratory tool-turn pilot". | midi-frozen-vs-optimised-draft.md O6 |

The manuscript on research/paper has deviation items only up to 41. Items 42-46 are on main (1c5fcbf2a). Protocol O has
no deviation item number yet; the proposals use `<item N>` for it.

## Proposals

### M1. Status block: listening

- Where: Status paragraph (line 9).
- Old:
```
One team, one Windows host, no human participants and no listening.
```
- New:
```
One team, one Windows host and no human participants. No listening result is reported here; the only listening planned is the owner's own blind session, counted as limited evidence and reported apart (Section 6.4).
```
- Reason: F3. "No listening" becomes wrong once the owner's session runs, and the owner ruled it limited evidence.

### M2. Status block: "registered exploratory"

- Where: Status paragraph (lines 9-10).
- Old:
```
exploratory and descriptive. The registered primary question is not answered here.
```
- New:
```
exploratory and descriptive. By the owner's decision of 2026-12-09, RC1 is registered exploratory: its entries were registered and frozen before the runs, but the freeze and the runs were a dry run of the machinery and the MIDI production system, to develop a strategy for later research worth peer review. Registration fixes what ran and how it is analysed; it makes no result confirmatory. Studies started after the freeze are separate exploratory studies (Section 6.4). The registered primary question is not answered here.
```
- Reason: F1, F2. The status block says "exploratory" but not why, and does not separate the later studies.

### M3. Status block: the 400 USD study

- Where: Status paragraph (line 12).
- Old:
```
under locks and about declared context (Section 10.3). It is planned as
```
- New:
```
under locks and about declared context (Section 10.3). It is the next study. After RC1 the owner steered its primary toward MCP tool use on full songs; that change is not decided (Section 10.3). It is planned as
```
- Reason: F5. The text presents the scoped-regeneration design as settled.

### M4. Abstract: the 400 USD study

- Where: Abstract, paragraph 1 (lines 29-30).
- Old:
```
the later 400 USD study asks narrower questions about scoped regeneration
and declared context (Section 10.3).
```
- New:
```
the later 400 USD study, which comes next, asks a narrower question. Its written design concerns scoped regeneration
and declared context; its primary is being re-scoped toward MCP tool use on full songs, not yet decided (Section 10.3).
```
- Reason: F5.

### M5. Abstract: RC1 paragraph

- Where: Abstract, paragraph 3 (line 52).
- Old:
```
planned on the frozen release-candidate build) had not ended when this text was written.
```
- New:
```
planned on the frozen release-candidate build) had not ended when this text was written. By the owner's decision of 2026-12-09 they are registered exploratory: a dry run of the machinery and the MIDI production system, to develop a strategy for later research. Later studies on the same machine (T1b, T2, RR, protocol O with its O-min pilot, and plan16k) are separate exploratory studies, reported apart and never pooled with RC1.
```
- Reason: F1, F2. The abstract is where a reader would first take RC1 for a test.

### M6. Introduction: the open question bullet

- Where: Section 1, "Open (deferred)" bullet (lines 83-84).
- Old:
```
The later 400 USD study does not test it;
  it asks narrower questions about scoped regeneration under locks and about declared context (Section 10.3).
```
- New:
```
The later 400 USD study, which comes next, does not test it
  either. Its written design asks about scoped regeneration under locks and declared context; its primary is being
  re-scoped toward MCP tool use on full songs, and that is not decided (Section 10.3).
```
- Reason: F5.

### M7. Introduction: "Status of results"

- Where: Section 1, "Status of results" (line 96).
- Old:
```
held as empty slots (Section 6). Section 9 lists the claims this report does not make.
```
- New:
```
held as empty slots (Section 6). "Registered exploratory" means that the RC1 entries were fixed before the runs and are
analysed as registered, while RC1 as a whole is exploratory by the owner's decision of 2026-12-09: a dry run of the
machinery and the MIDI production system, run to develop a strategy for later research worth peer review. Studies
started after the freeze (T1b, T2, RR, protocol O with its O-min pilot, and plan16k) are separate prospective
exploratory studies. Each has its own protocol or deviation entry, its own table (Section 6.4) and its own labels; none
is pooled with RC1. Section 9 lists the claims this report does not make.
```
- Reason: F1, F2. Defines the term once, where the evidence labels are introduced.

### M8. Introduction: scope sentence

- Where: Section 1, after the evidence-label table (line 112).
- Old:
```
This report covers a system and an offline audit. It describes
```
- New:
```
This report covers a system, an offline audit and the held slots of the RC1 exploratory runs. It describes
```
- Reason: F1. The sentence omits Section 6, which holds paid runs.

### M9. Introduction: "No experiment calls a language model"

- Where: Section 1 (line 114).
- Old:
```
No experiment calls a language model: X8 replays plans
```
- New:
```
No X1-X8 experiment calls a language model (the RC1 paid lines and the later exploratory studies do; Section 6): X8 replays plans
```
- Reason: F1, F2. RP-031, the paid supplement, RR, T1b, T2 and O call Claude; the unqualified sentence reads as covering them.

### M10. Introduction: scope paragraph, listening

- Where: Section 1, "The scope is narrow by choice" (line 135).
- Old:
```
The scope is narrow by choice: no listening or user study,
```
- New:
```
The scope is narrow by choice: no listening study with participants and no user study (the owner's own blind session is limited evidence, Section 6.4),
```
- Reason: F3.

### M11. Figure 1: model call note

- Where: Section 3.1, Figure 1 text block (line 239).
- Old:
```
No experiment calls a model (Section 1).
```
- New:
```
No X1-X8 run calls a model (Section 1). 
```
- Reason: as M9. The new text has the same length (trailing space kept), so the figure's columns stay aligned.

### M12. Section 3.1 caption (optional)

- Where: Section 3.1, paragraph after Figure 1 (line 280).
- Old:
```
no experiment here calls a language model
```
- New:
```
no X1-X8 experiment calls a language model
```
- Reason: as M9; "here" is ambiguous once Section 6 is filled.

### M13. Section 4.2: network and model

- Where: Section 4.2, end of paragraph 1 (line 437).
- Old:
```
outputs. No experiment used the network or called a language model.
```
- New:
```
outputs. No X1-X8 experiment used the network or called a language model.
```
- Reason: as M9.

### M14. Section 4.5: summary heading

- Where: Section 4.5.
- Old:
```
**Summary of items 26-41.**
```
- New:
```
**Summary of items 26-46.**
```
- Reason: goes with M15. Apply only together with M15 and only once items 42-46 are on research/paper.

### M15. Section 4.5: items 42-46

- Where: Section 4.5, end of the summary (lines 536-537).
- Old:
```
has ended, while the MIDI lane still runs. Evidence and reproduction use only the frozen commit, its binaries and
the stored outputs.
```
- New:
```
has ended, while the MIDI lane still runs. Evidence and reproduction use only the frozen commit, its binaries and
the stored outputs. Item 42 runs the recorded-corpus entries as frozen, with no route to the regenerated corpus; their
recorded-corpus parts are reported with a coverage table. Items 43 (T2), 44 (T1b) and 45 (RR) register three later
exploratory studies on 2026-12-10: none is an RC1 entry, none is pooled with RC1, and the MIDI-lane studies (T2, T1b) are
"not evidence" by their own entries. Item 46 records E32's re-analysis on a corrected analysis build (Section 6.2,
Slot E). Protocol O and plan16k are described in Section 6.4.
```
- Reason: F2, F4. The summary stops at item 41 and so hides the later studies and the E32 deviation.

### M16. Section 6.1: registered exploratory

- Where: Section 6.1, first sentence (line 891).
- Old:
```
**No RC1 result is reported or predicted in this version.**
```
- New:
```
RC1 is registered exploratory: its entries were fixed before the runs, and by the owner's decision of 2026-12-09 the
whole of RC1 was a dry run of the machinery and the MIDI production system. A registered primary therefore yields an
exploratory estimate, never a confirmation. **No RC1 result is reported or predicted in this version.**
```
- Reason: F1. Section 6 is where registered names ("primary", "family") appear, so the term is restated there.

### M17. Section 6.2: E32 in three lines (Slot E)

- Where: Section 6.2, end of Slot E (lines 917-918).
- Old:
```
  agreeing check it gives no direction reading.
- **[RC1 SLOT F, empty: re-analyses of recorded X8 units.]**
```
- New:
```
  agreeing check it gives no direction reading. E32 is reported in three lines, and none replaces another (deviation
  item 46; research rulings 2026-12-10 §25 and §29 with its correction): (1) the run of record on the frozen build
  (folder E32-r2), with its status and reason from the result file; (2) the corrected-build re-analysis
  (E32-r3-analysis): the analysis step alone, re-run with no studio call and no spend on E32-r2's hash-checked records
  with a Round 8 fix that writes non-finite values as null and changes nothing else, graded under the registered rule and
  labelled a disclosed deviation, not a frozen-build result; (3) a planned exploratory rerun on a Round 8 build after
  the album-route fix (MG-1111), labelled "exploratory, not RC1, not confirmatory", with every registered constant
  unchanged. **[RC1 SLOT E, E32 rows, empty: lines 1 and 2 from the verified result files; line 3 reads "planned, no
  result" until its run exists and research has verified it.]** E32's conclusion rests on line 1, with line 2 as the
  disclosed deviation.
- **[RC1 SLOT F, empty: re-analyses of recorded X8 units.]**
```
- Reason: F4. Without this, a filler would put one E32 status in the slot. The three-line rule and its labels are fixed
  before any value is entered.

### M18. Section 6.2: Slot G scope

- Where: Section 6.2, Slot G (line 923).
- Old:
```
failures. Exploratory; RP-031 has no significance test by its protocol.
```
- New:
```
failures. Exploratory; RP-031 has no significance test by its protocol. The RR replication supplement (item 45) and
  the MIDI-lane studies are not part of this slot; they are in Section 6.4.
```
- Reason: F2. RR re-uses RC1 tuning briefs and the frozen bench, so it is the study most likely to be pooled by mistake.

### M19. Section 6.2: Slot H pointer to E32

- Where: Section 6.2, Slot H (line 926).
- Old:
```
(item 29); each status is confirmed from the run list or result file.
```
- New:
```
(item 29); each status is confirmed from the run list or result file. E32's primary, with its three lines, is in Slot E.
```
- Reason: F4. Keeps E32 part 2 (declared) apart from the run of record and its re-analysis.

### M20. Table 11: items 42-46

- Where: Section 6.3, Table 11, after row 36 (line 948).
- Old:
```
| 36 | RC1 exploratory supplement: owner-approved extra paid cells beyond the registered RP-031 and paid-supplement plans, fixed before any call; reported apart from the registered cells and never pooled into a registered estimate | SLOT G |
```
- New:
```
| 36 | RC1 exploratory supplement: owner-approved extra paid cells beyond the registered RP-031 and paid-supplement plans, fixed before any call; reported apart from the registered cells and never pooled into a registered estimate | SLOT G |
| 42 | The recorded-corpus entries ran as frozen, with no route to the regenerated corpus (item 23); their recorded-corpus parts are reported with the coverage table | E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59 |
| 43 | T2: a later MIDI-lane exploratory study on the unfrozen reserve build 8555d5e46; not evidence, not RC1, not pooled | Section 6.4 |
| 44 | T1b: a later MIDI-lane exploratory study on the frozen bench (tool iterations 6 against 12); not evidence, not RC1, not pooled | Section 6.4 |
| 45 | RR: a post-RC1 replication supplement on the frozen bench and the tuning briefs; exploratory, not RC1 entries, not pooled into any registered analysis | Section 6.4 |
| 46 | E32: the analysis step re-run on E32-r2's records with a corrected analysis build (non-finite values written as null, nothing else changed); reported beside the frozen record, not as a frozen-build result | E32; SLOT E |
```
- Reason: F2, F4. Apply only once items 42-46 are on research/paper; numbers are from main 1c5fcbf2a.

### M21. New Section 6.4: later exploratory studies and owner listening

- Where: after Table 11 (line 949, last row).
- Old:
```
| the entry or slot it touches; SLOT J |
```
- New:
```
| the entry or slot it touches; SLOT J |

### 6.4 Separate prospective exploratory studies (not RC1)

Studies started after the freeze are not RC1. Each was fixed in its own protocol or deviation entry before its first
send, runs on development briefs, has its own table and labels, and is never pooled with RC1 or used as an RC1 estimate.
None is confirmatory. Their data are never a test set for the 400 USD study, which uses fresh briefs and seeds and
cites them as design input only (Section 10.3).

- **T1b** (item 44): frozen bench, claude-tools at 6 against 12 tool iterations. MIDI lane; not evidence.
- **T2** (item 43): the unfrozen reserve build 8555d5e46, a 2 x 2 song design. MIDI lane; not evidence.
- **RR** (item 45): a replication supplement on the frozen bench and the RC1 tuning briefs. Exploratory; not RC1.
- **Protocol O** (`<item N>`): the frozen-build songs (F) against an optimised build (O), paired completion as its
  primary, with the O-min arm: "tools off if ready, else 2 turns", chosen and recorded before the first O send. O-min
  against O is labelled "exploratory tools-off pilot on development briefs" or "exploratory tool-turn pilot", and is
  not pooled with F against O. Production batches are reported as production, never as a comparison.
- **plan16k** (research rulings 2026-12-10 §1, §27): frozen-build songs at a 16000-token plan limit, labelled and never
  pooled with the 8192-token songs. MIDI lane; not evidence.

**[SLOT K, empty: one row per study: intended, attempted, completed and missing units with reasons, cost, and the
primary estimate with its interval where the protocol has one. Filled only from verified result files.]**

**Owner listening (limited evidence).** The project owner may listen blind in one session of at most 60 minutes
(protocol O amendment O4): 20 frozen-against-optimised pairs of fixed 45 s excerpts, then a 10-excerpt garbage screen.
The order is randomised with a recorded seed, and the answer key stays outside the listening folder until every rating
is recorded. It is one listener, not a participant study. It is reported as counts only, in its own table, never pooled
with metrics, never as a primary outcome and never as general listener evidence or a quality judgement. Agreement with
metrics is described only.

**[SLOT L, empty: the owner's preference and garbage-screen counts, with the session date and length. Filled only
from the recorded ratings.]**
```
- Reason: F2, F3, F6. Gives the later studies and the listening a fixed home before any result exists, so no one
  places them in Slots C-H. Slot letters K and L follow J.

### M22. Section 7.1: scope paragraph

- Where: Section 7.1, "Scope" (line 982).
- Old:
```
The later 400 USD study does not test it (Section 10.3)
```
- New:
```
The later 400 USD study, which comes next, does not test it whatever its final primary (Section 10.3)
```
- Reason: F5.

### M23. Section 7.2: Tools (C05)

- Where: Section 7.2, Tools (lines 1019-1020).
- Old:
```
the tool-grounded diagnosis arm did not
run (Section 10.1).
```
- New:
```
the tool-grounded diagnosis arm did not
run (Section 10.1). T1b, RR and the O-min pilot vary tool turns on development briefs; they are separate exploratory
studies (Section 6.4) and test no such hypothesis.
```
- Reason: F2, F6. A reader could take the tool-turn lines as the missing tool test.

### M24. Section 7.2: Metrics (C13)

- Where: Section 7.2, Metrics (line 1041).
- Old:
```
what listeners hear is untested; no listening study was run (Section 8.2, item 16).
```
- New:
```
what listeners hear is untested; no listening study was run, and the owner's one blind session would only describe
agreement with one listener, never validate a metric (Section 6.4; Section 8.2, item 16).
```
- Reason: F3.

### M25. Section 8.2, item 2

- Where: Section 8.2, item 2 (line 1144).
- Old:
```
2. **No language model was run;** X8 replays one recorded, accepted answer per cell (Section 5.8).
```
- New:
```
2. **No language model was run in X1-X8;** X8 replays one recorded, accepted answer per cell (Section 5.8). Models were
   called only in the RC1 paid lines and the later exploratory studies (Section 6).
```
- Reason: as M9.

### M26. Section 8.2, item 16: listening

- Where: Section 8.2, item 16 (line 1187).
- Old:
```
No metric has listener evidence; no listening study was run.
```
- New:
```
No metric has listener evidence. No listening study was run; the owner's one blind session (protocol O amendment O4)
   gives one listener's counts and validates no metric.
```
- Reason: F3.

### M27. Section 8.2: two new items after Slot J

- Where: Section 8.2, last item (line 1196).
- Old:
```
19. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**
```
- New:
```
19. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**
20. **RC1 was a dry run.** By the owner's decision of 2026-12-09, the freeze and the RC1 runs tested the machinery and
   the MIDI production system to develop a strategy for later research. Its registered entries give exploratory
   estimates only, and what RC1 changed in later designs is feasibility and mechanics, not expected answers.
21. **Owner listening is one listener.** The only listening is the owner's own blind session of at most 60 minutes,
   counts only (Section 6.4). It cannot show quality, generalise to other listeners or validate any metric.
```
- Reason: F1, F3. Items added after Slot J so that no existing item number changes.

### M28. Section 9, item 5

- Where: Section 9, item 5 (line 1211).
- Old:
```
5. That roles, tools, critics or several agents help.
```
- New:
```
5. That roles, tools, critics or several agents help. The tool-turn lines of T1b, RR and the O-min pilot are
   exploratory studies on development briefs (Section 6.4), not such a test.
```
- Reason: F2, F6.

### M29. Section 9: new items 21-24

- Where: Section 9, before the closing note (line 1235).
- Old:
```
The "400 USD study" is the later study named in the abstract.
```
- New:
```
21. That the later exploratory studies (T1b, T2, RR, protocol O with its O-min pilot, plan16k) confirm, replicate as a
    test, or extend any RC1 result. They are separate studies and are never pooled with RC1.
22. That the owner's blind listening is general listener evidence or a measure of musical quality. It is one listener's
    counts from one session of at most 60 minutes.
23. That E32's corrected-build re-analysis or its planned rerun is a frozen-build result. The run of record stays as
    recorded beside them.
24. That the 400 USD study's primary is decided. It is being re-scoped toward MCP tool use on full songs (Section 10.3).

The "400 USD study" is the later study named in the abstract.
```
- Reason: F2-F5. The list currently numbers to 20; the new items follow it.

### M30. Section 10: introduction

- Where: Section 10, first paragraph (line 1241).
- Old:
```
The planned 400 USD study does not run these arms or reruns
(Section 10.3).
```
- New:
```
The planned 400 USD study, as written, does not run these arms or reruns
(Section 10.3). If its primary is re-scoped to MCP tool use on full songs, it would add a tools-on against tools-off
contrast, which is not the tool-grounded diagnosis arm of Section 10.1.
```
- Reason: F5. The next sentence in the file ("It scores its own endpoints...") still refers to the study.

### M31. Section 10.2, item 1

- Where: Section 10.2, item 1 (line 1259).
- Old:
```
400 USD study does not include them.
```
- New:
```
400 USD study as written does not include them; the re-scoping under discussion (Section 10.3) would not add them either.
```
- Reason: F5.

### M32. Section 10.3: design status

- Where: Section 10.3, opening (line 1271).
- Old:
```
has run. The design is chosen but not registered.
```
- New:
```
has run. A design was chosen but not registered, and its primary is being reconsidered (below).
```
- Reason: F5.

### M33. Section 10.3: the owner's steer toward tool use

- Where: Section 10.3, opening paragraph (line 1273).
- Old:
```
a pre-specified exploratory study on development briefs (2026-12-09).
```
- New:
```
a pre-specified exploratory study on development briefs (2026-12-09). On 2026-12-10, after RC1 was declared a dry run,
the owner steered the study toward MCP tool use: whether the product's tools improve full MIDI songs. Research proposes,
as a candidate single primary, tools against plan-only on full songs with the same model, briefs, budget and seeds,
after the tool route's loop-limit failure is fixed and qualified in the next engineering round. This is not decided. A
sealed primary changes only by a prospective amendment before any outcome or spend. Until then the F1 and F2 design
below is the written design; if the change is made, F2's scoped-regeneration question becomes a secondary or a later
study. The O-min pilot and the T1b and RR bench lines are design input only (Section 6.4).
```
- Reason: F5, F6. States the steer and its limits without presenting it as decided.

### M34. Section 10.3: CS-6 row

- Where: Section 10.3, candidate table (line 1308).
- Old:
```
| CS-6 Tool grounding | Do read-only tools help the model locate planted musical faults better than no tools, or than the same facts pasted into the prompt? | Not in the 400 USD study; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set) |
```
- New:
```
| CS-6 Tool grounding | Do read-only tools help the model locate planted musical faults better than no tools, or than the same facts pasted into the prompt? | Not in the 400 USD study as written; the re-scoping under discussion (CS-12) asks a different tool question; a second paid study beside the chosen design is rejected (not affordable, needs its own engineering and brief set) |
```
- Reason: F5. Separates fault-location grounding from full-song tool use.

### M35. Section 10.3: new CS-12 row

- Where: Section 10.3, candidate table, after CS-11 (line 1313).
- Old:
```
| CS-11 Basic vs contextual regeneration | With identical locks and the same generator, does contextual regeneration do the requested edit better than basic lock-and-replace? | Family F1 (0 USD), exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules |
```
- New:
```
| CS-11 Basic vs contextual regeneration | With identical locks and the same generator, does contextual regeneration do the requested edit better than basic lock-and-replace? | Family F1 (0 USD), exploratory, endpoint chosen after A5; paid arm D held until A5 and added last, by fixed rules |
| CS-12 Tool use on full songs | With the same model, briefs, budget and seeds, do full songs made with the product's MCP tools meet more independently checked constraints than plan-only songs? | Candidate single primary proposed after the owner's steer of 2026-12-10; not decided and not yet in the register; needs the tool route's loop-limit failure fixed and qualified first; fresh briefs and seeds |
```
- Reason: F5. Research should add the same row to `candidate-studies.md` before or with this edit.

### M36. Section 10.3: rejected designs, listening

- Where: Section 10.3, "Rejected designs" (line 1318).
- Old:
```
human listening as a confirmatory primary
```
- New:
```
human listening as a confirmatory primary (the owner's own blind listening, at most 60 minutes, is limited evidence reported apart, never a primary)
```
- Reason: F3; the O4 limit applies to the 400 USD study too (r2-research-answers.md G9).

### M37. Section 10.3: what later studies may inform

- Where: Section 10.3, end of "What RC1 may inform" (line 1334).
- Old:
```
test set for the 400 USD study (Section 9, item 20).
```
- New:
```
test set for the 400 USD study (Section 9, item 20). The same holds for the later exploratory studies of Section 6.4:
they inform feasibility and mechanics only, and the study uses fresh briefs and seeds.
```
- Reason: F2, F5 (O5 item 5).

### M38. Ethical considerations: listening

- Where: Ethical considerations, last sentence (line 1384).
- Old:
```
(Section 8), so defaults and metric guards can steer revisions toward them. We ran no study with people.
```
- New:
```
(Section 8), so defaults and metric guards can steer revisions toward them. We ran no study with participants. The
project owner's own blind listening (one listener, at most 60 minutes, counts only; Section 6.4) is not a participant
study and collects no third-party data.
```
- Reason: F3; matches the no-participant-study reading in r2-research-answers.md G9.

### M39. Statement on AI assistance

- Where: last sentence (line 1393).
- Old:
```
written by Claude and Qwen; no experiment called a model.
```
- New:
```
written by Claude and Qwen; no X1-X8 experiment called a model. The RC1 paid lines and the later exploratory studies
called Claude through the product's provider path (Section 6).
```
- Reason: as M9.

## Order and dependencies

- M14, M15 and M20 need items 42-46 on research/paper first (merge main's `deviations.md`). M21 needs protocol O's item
  number.
- M21 before M15, M18, M23, M24, M27-M29, M36-M38 (they cite Section 6.4).
- M35 before or with a matching row in `candidate-studies.md`.
- Every proposal leaves the Table 1-11 and Figure 1-2 numbering unchanged. M21 adds a heading (`### 6.4`) and slots K
  and L. The new paragraphs contain no `#` at line start except that heading.

## Not proposed (checked, no change needed)

- Title and line-1 banner already say "internal exploratory".
- Section 2 table row for MidiGenesis ("Own metrics and checks only; no listening") describes the pinned build; leave.
- Section 7.3 "powered listening test" names a falsifying condition, not a claim; leave.
- Section 9, item 18 already rules out confirmatory RC1 results; M16 and M27 support it.
- Table 11 rows 27, 29 and 30 (E32 contact and part 2) stay as they are.

## claim-evidence-matrix.csv

- 501 data rows, claims C01-C20. Every row is a literature link (work keys arxiv, doi, url, ismir, openalex, hal, isbn,
  aaai, acl, thesis). No row cites an RC1 entry, an X experiment, E32, a later study or listening of MidiGenesis output.
  The file has no study-status or evidence-type column.
- **Rows that need relabelling: 0.** "verdict = supports" means a reviewer judged that a work supports a reason; it says
  nothing about RC1.
- Watch, no change: rows whose locators cite listening tests of other systems (for example Zou2022melons, Gui2024adapting,
  Shih2023theme, Makris2022conditional, Agres2023affectmachineclassical, Nelias2022downbeat) are literature about other
  systems. Manuscript Section 9, item 17 already says this is not evidence about MidiGenesis; the owner's listening does
  not change that.
- If a study-status column is ever added, C05 (tools) is the claim the re-scoped 400 USD primary would bear on, C04
  (roles) the one arm C against arm D bears on, and C18 (album) the one E32 bears on.

## assertionoutline.md (left untouched): conflicts to note

- No direct conflict. The outline states that repository experiments never appear in it, and it has no RC1, E32, 400 USD
  or listening text about MidiGenesis output.
- C18 says the album layer is "not evaluated here". Once E32's lines are filled, Section 6 holds an exploratory
  measurement of the album near-duplicate guard. The outline need not change, but the manuscript must not cite C18's
  "not evaluated" wording for RC1.
- C05's revised claim is about text and code agents. If the 400 USD primary becomes tools on full songs, C05 is its
  design rationale only; the outline must not be read as predicting that result.
- C13 says metrics are not validated against listeners. M24 and M26 keep that: the owner's listening describes agreement
  only.
