# B100: fix log for the b97 Part B minors (M-01 to M-29) and b46's stale parts

Date: 2026-12-10 (EST). Doc-only research agent for the research lead. Nothing was built, run, sent or committed.
Outcome-blind: no result file, cells.jsonl status or RC1 result file was read; of the rulings file only the heading
list and Section 72 (a process ruling on E32 and E44 classes) were read; no RC1 value was inserted. Frozen and
registered files (deviations.md, v2/*, frozen.json, cited protocols) were read where needed and not edited. Line
endings kept (manuscript.md CRLF; technical-report.md and b46 LF). Each old text below occurred exactly once in its
file when its edit was applied (the edit scripts write nothing if any count differs from 1).

Files changed: `docs/lab/paper/manuscript.md` (39 replacements), `docs/lab/paper/technical-report.md` (5),
`docs/lab/research-review-audit/agents-1210b/b46-limitations-draft.md` (4).

## Counts

| Outcome | Count | Ids |
|---|---:|---|
| Fixed | 25 | M-01, M-02, M-03, M-04, M-06, M-07, M-08, M-09, M-10, M-11, M-12, M-13, M-14, M-15, M-16, M-17, M-18, M-19, M-20, M-21, M-22, M-23, M-24, M-25, M-27 |
| Already satisfied, no edit | 1 | M-05 |
| Skipped | 3 | M-26, M-28, M-29 |
| **Total** | **29** | |

b46 stale parts named in b97 B6: all four fixed (Section 0 line map, consistency edit (a), Section 4's "ends at item
41" note, item 20's citations). b46 item 38 against Section 10.3 was already handled by b99 (D-11).

## Dispositions

- M-01: ranking rule stated (reasons with at least two direct works, then distinct direct works; REV-09 Section 3);
  C10 and C11 added; REV-09 commits 026197f34 and ce69d9197 (reviews.md) added to item 15.
- M-02: REV-09 file and commit cited for 118 / 78 (checked: "118 analogous and 78 background" in the file at both commits).
- M-03: the 2 default-key coincidences named, pointing to technical report Section 6.8 (technical-report.md:1264).
- M-04: Contribution 1 now says "23 items (20 distinct issues)"; Section 5.12 names item 17 as the exception (technical
  report Section 6.10).
- M-05: no edit. Both files already say which system was not read in full: SeraEdit, from the author's R1 manuscript
  and code (manuscript Section 2; technical report Section 1).
- M-06: cites `v2/reproduction-rules.md:76` (the T017 rebuild; checked).
- M-07: REV-12 cited with file, line and commit (`rev12-metric-validity.md:437` at 3a90162ba, "about 116 of 124",
  which is the complement of 8); REV-07 (2cb5b5766), REV-09 and REV-04 (5a561c6e2, 6b2069231) commits added, from
  reviews.md.
- M-08: L01 of `rev11-limitations-register.md:546` cited at 550fa93f6 (the line checked at that commit).
- M-09: defined at first use: "rulings" (the research rulings file, at 4227c8866), class D (b70 part 2's A-D
  disposition classes, at 631eb6157), OD-R8-1 (owner decision, experiments.md Section 5.5), RC1-3 (REV-10 closeout
  item, rev10-fidelity-and-oracles.md:326) and O17 (owner's budget activation, candidate-studies.md Section 7).
- M-10: Table 11's "new" row no longer points to SLOT J; rows 38-40 point to the planned reproduction order and to Slot
  I's sentence on which reproduction steps ran.
- M-11: T1 added to the lists at the Abstract's RC1 paragraph, "Status of results" and Section 9 item 21. Section 8.3
  item 31 ("Later lines are outcome-informed") was left as is: whether T1 belongs there is a judgement for the lead.
- M-12: item 41's conditions (RP-031 stage 2, R-1 to R-6 and all 40 offline entries recorded, research's written
  verdict) added in Section 4.5 and Table 11 row 41 (checked against deviations.md item 41).
- M-13: Slot B partly filled with process facts: candidate commit 3190b5597, toolchain from
  `docs/lab/engineering/rounds/round6/freeze-env.json` (committed at 3b30d4a9b, the MG-769 T016 freeze commit) and the
  46-file bin-root manifest (cddd8b152). The Qt version is not stated because freeze-env.json does not record it. Run
  window and per-run operator environment stay empty for T6.
- M-14: "read as abstract only" added (the reference list already says "abstract read").
- M-15: X6 and X7's 360 unlogged `analyze` runs (deviation 9) added to Section 4.6.
- M-16: Ding (2026) under C01 marked as context, counted under C02, C05 and C06 (checked in the matrix: C02-R4, C05-R3,
  C06-R1); Decomposer (Kim et al. 2026) marked as related work only with no reviewed evidence record.
- M-17: b46 item 11's two points added to 8.2 item 22.
- M-18: the Abstract and Introduction now say that none of the sixteen reports a replay test of the LLM's output path
  and that validity or control is tested in a minority (Table 1). No count was written: Table 1's cells admit more
  than one reading (b97 names StruSpec, Libretto, SeraEdit and Text2Score; MuseCoco's attribute accuracy and the task
  success of IteraSong and DAWZY could also count as control tests), so a number would be a new judgement.
- M-19: technical report Status uses the manuscript's listening wording.
- M-20: technical report Section 5.2 heading and paragraph updated to 50 entries (23-50 added 2026-12-07 to
  2026-12-10); the stale "Entry 42 is on the main branch" sentence removed.
- M-21: Numbering note says T13-T15 were added later and keep their numbers (no renumbering, so no cross-reference
  changes).
- M-22: Table 11 caption notes the file order 42, 44, 45, 43, 46 (item 43's number reserved in item 44).
- M-23: taxonomy and P1 result files named with commits (`mgl-error-taxonomy.json` at 3b75143aa, `p1/RESULTS.md` at
  78cd3859a; both the paths REV-04 names in rev04-x8-disclosure.md:84-85).
- M-24: "copied" -> "declared" under the Observed label (Abstract, Section 1 summary, Section 7.1); "copying" kept in
  the post hoc explanation (Section 5.8) and Section 7.3.
- M-25: the lab sweep cited (`docs/lab/params/REPORT.md`, 2026-12-02: seven lead engines, "the five chord-blind
  engines", REPORT.md:52), in the manuscript and in technical report Section 2.3.
- M-27: kept, with "status fixed by ruling before T6" added beside E44 (Slot D), E43/E63 (Slot E) and Slot H's
  declared not-run list.

## Skipped

- M-26 (interval-width projections, Section 10.3): no source for "about 0.09 to 0.25" or "about 0.05 to 0.14" at
  n = 100 was found in candidate-studies.md, discordance-yield.md or the agents-1210b study-400 drafts. Citing a
  calculation that cannot be located would be a lead fact not verifiable in the repo. The research lead names the
  calculation file, or the sentence drops the numbers.
- M-28 ("every review of it was a simulated, AI-assisted pass"): depends on who performs the receipt 2 review, a fact
  that exists only after that review. Not editable now.
- M-29 (matrix row C01-R2, arxiv:2609.23742, `supports` but `counted = False`): the fix is a note in the generated
  `validation-report.md`, outside the two target files, and the reason the generator left the row uncounted cannot be
  confirmed without running or reading the generator (the row has an empty bibkey, which may be the cause; unverified).
  No manuscript total changes (b97 B5).

## Old -> new, per edit

### 1. M-18 (manuscript.md)

Old:

```text
Among the sixteen systems we compared, these choices are rarely tested
for validity, control and repeatability apart from listening quality.
```

New:

```text
Among the sixteen systems we compared, none reports a replay test of the
LLM's output path, and validity or control is tested apart from listening quality in a minority of them (Table 1).
```

### 2. M-18 (manuscript.md)

Old:

```text
but in the sixteen systems we compared (Section 2) they are rarely tested apart from listening quality.
```

New:

```text
but in the sixteen systems we compared (Section 2) none reports a replay test of the LLM's output path, and validity or control is tested apart from listening quality in a minority of them (Table 1).
```

### 3. M-24 (manuscript.md)

Old:

```text
overlapping notes. The 176 scored plans copied
the stated key and hinted tempo
```

New:

```text
overlapping notes. The 176 scored plans declared
the stated key and hinted tempo
```

### 4. M-11 (manuscript.md)

Old:

```text
Later studies on the same machine (T1b, T2, RR, protocol O
```

New:

```text
Later studies on the same machine (T1, T1b, T2, RR, protocol O
```

### 5. M-02 (manuscript.md)

Old:

```text
118 by analogy, 78 as background (limitation 15).
```

New:

```text
118 by analogy, 78 as background (REV-09, `research-review-audit/rev09-evidence-separation.md` at 026197f34;
limitation 15).
```

### 6. M-11 (manuscript.md)

Old:

```text
started after the freeze (T1b, T2, RR, protocol O with its O-min pilot, and plan16k)
```

New:

```text
started after the freeze (T1, T1b, T2, RR, protocol O with its O-min pilot, and plan16k)
```

### 7. M-24 (manuscript.md)

Old:

```text
176 plans scored copied the stated key and the hinted tempo into their metadata, and the 10 whose prompt stated a
metre copied it;
```

New:

```text
176 plans scored declared the stated key and the hinted tempo in their metadata, and the 10 whose prompt stated a
metre declared it;
```

### 8. M-04 (manuscript.md)

Old:

```text
found
   23 statements that needed correction or scoping
```

New:

```text
found
   23 items (20 distinct issues) that needed correction or scoping
```

### 9. M-16 (manuscript.md)

Old:

```text
(Ding 2026; Kim et al. 2026)
```

New:

```text
(Ding 2026; Kim et al. 2026, related work only, with no reviewed evidence record)
```

### 10. M-07 (manuscript.md)

Old:

```text
re-checked against the papers in REV-07 (except three details:
```

New:

```text
re-checked against the papers in REV-07 (at 2cb5b5766; except three details:
```

### 11. M-25 (manuscript.md)

Old:

```text
An exploratory lab sweep found that 5 of 7 lead engines largely ignore the
```

New:

```text
An exploratory lab sweep (`docs/lab/params/REPORT.md`, 2026-12-02, at 78cd3859a; technical report Section 2.3) found
that 5 of 7 lead engines largely ignore the
```

### 12. M-13 (manuscript.md)

Old:

```text
whose environment check against the freeze record fails before it starts is recorded as not run (environment mismatch). **[RC1 SLOT B, empty:
candidate SHA, toolchain, run window and operator environment as recorded per run.]**
```

New:

```text
whose environment check against the freeze record fails before it starts is recorded as not run (environment mismatch). The
candidate is commit `3190b5597e03c27e7654af6060f7b9c455e4675c`. Its freeze environment record
(`docs/lab/engineering/rounds/round6/freeze-env.json`, committed at 3b30d4a9b) gives MSVC 19.51.36260.0 with MSBuild,
the dynamic C runtime, ucrtbase 10.0.26100.10248 and isolated Python 3.12.10; the bin-root manifest
(`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`, commit cddd8b152) lists the sha256 and size of
all 46 frozen release files. **[RC1 SLOT B, partly filled: run window and operator environment as recorded per run.]**
```

### 13. M-12 (manuscript.md)

Old:

```text
Item 41 lets the next engineering round merge into the main branch once research rules that the last evidence line
has ended,
```

New:

```text
Item 41 lets the next engineering round merge into the main branch once RP-031 stage 2, supplement blocks R-1 to R-6
and all 40 RC1 offline entries are recorded and research rules in writing that the last evidence line has ended,
```

### 14. M-15 (manuscript.md)

Old:

```text
in about 27 seconds of logged wall time. X4 sent
```

New:

```text
in about 27 seconds of logged wall time. X6 and X7 values also rest on 360 unlogged `analyze` runs
(deviation 9). X4 sent
```

### 15. M-14 (manuscript.md)

Old:

```text
for local models in one preprint; Rover et al. 2026)
```

New:

```text
for local models in one preprint, read as abstract only; Rover et al. 2026)
```

### 16. M-23 (manuscript.md)

Old:

```text
The 37 / 9 split is in the committed error taxonomy; the 9 codes are
derived from the committed error taxonomy and the P1 results (REV-04 section 3a).
```

New:

```text
The 37 / 9 split is in the committed error taxonomy
(`docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json` at 3b75143aa); the 9 codes are
derived from that taxonomy and the P1 results (`docs/lab/p1/RESULTS.md` at 78cd3859a; REV-04 section 3a, at
5a561c6e2 and 6b2069231).
```

### 17. M-03 (manuscript.md)

Old:

```text
parser read the stated key in 18 of 30 prompts, so
```

New:

```text
parser read the stated key in 18 of 30 prompts (its 20 scored hits include 2 that coincide with default keys;
technical report Section 6.8), so
```

### 18. M-04 (manuscript.md)

Old:

```text
Every item but one is now
stated for the pinned build;
```

New:

```text
Every item but one (item 17, a rule on how work
not yet gated is cited, on which no sentence depends) is now stated for the pinned build;
```

### 19. M-09 (manuscript.md)

Old:

```text
suffix fixed before any count was read (rulings §70.3):
```

New:

```text
suffix fixed before any count was read (rulings §70.3; here and below, "rulings §N" is section N of the research rulings file `docs/lab/research-review-audit/rulings-2026-12-10.md`, at 4227c8866):
```

### 20. M-09, M-27 (manuscript.md)

Old:

```text
(class D, final; rulings §72)
```

New:

```text
(class D, final: not usable for an effect, in the A-D disposition classes of
  `research-review-audit/agents-1210b/b70/part-2-reuse.md` at 631eb6157; status fixed by ruling before T6, rulings §72)
```

### 21. M-09, M-27 (manuscript.md)

Old:

```text
holdout stays sealed (OD-R8-1) (not run / not estimable, status confirmed from the run list)
```

New:

```text
holdout stays sealed (owner decision OD-R8-1, `experiments.md` Section 5.5) (not run / not estimable; status fixed by
  ruling before T6 and confirmed from the run list)
```

### 22. M-09 (manuscript.md)

Old:

```text
(an unregistered description, RC1-3)
```

New:

```text
(an unregistered description, closeout item RC1-3 of REV-10,
  `research-review-audit/rev10-fidelity-and-oracles.md:326` at 945d6986f)
```

### 23. M-27 (manuscript.md)

Old:

```text
  (item 29); each status is confirmed from the run list or result file.
```

New:

```text
  (item 29); each status is fixed by ruling before T6 and confirmed from the run list or result file.
```

### 24. M-22 (manuscript.md)

Old:

```text
**Table 11.** Disclosures to report beside the RC1 slots (short summaries; `deviations.md` keeps the full text and approvals):
```

New:

```text
**Table 11.** Disclosures to report beside the RC1 slots (short summaries; `deviations.md` keeps the full text and approvals).
Item 43's number was reserved in item 44, so the file order is 42, 44, 45, 43, 46; the table follows the item numbers:
```

### 25. M-10 (manuscript.md)

Old:

```text
never called an independent-host reproduction; adds no RC1 estimate | Reproducibility statement; SLOT I |
```

New:

```text
never called an independent-host reproduction; adds no RC1 estimate | Reproducibility statement (planned reproduction order); SLOT I's sentence on which reproduction steps ran |
```

### 26. M-10 (manuscript.md)

Old:

```text
"not reproduced (platform patch needed)"; adds no RC1 estimate | Reproducibility statement; SLOT I |
```

New:

```text
"not reproduced (platform patch needed)"; adds no RC1 estimate | Reproducibility statement (planned reproduction order); SLOT I's sentence on which reproduction steps ran |
```

### 27. M-10 (manuscript.md)

Old:

```text
"Windows recompute check (diagnostic)" label; adds no RC1 estimate | Reproducibility statement; SLOT I |
```

New:

```text
"Windows recompute check (diagnostic)" label; adds no RC1 estimate | Reproducibility statement (planned reproduction order); SLOT I's sentence on which reproduction steps ran |
```

### 28. M-12 (manuscript.md)

Old:

```text
merge into the main branch, and gating may resume, once research rules in writing that the last evidence line has ended,
```

New:

```text
merge into the main branch, and gating may resume, once RP-031 stage 2, supplement blocks R-1 to R-6 and all 40 RC1 offline entries are recorded and research rules in writing that the last evidence line has ended,
```

### 29. M-10 (manuscript.md)

Old:

```text
with a short summary.]** | the entry or slot it touches; SLOT J |
```

New:

```text
with a short summary.]** | the entry or slot it touches |
```

### 30. M-24 (manuscript.md)

Old:

```text
Separately, the 176 scored plans copied the stated key and hinted tempo into their metadata, where
```

New:

```text
Separately, the 176 scored plans declared the stated key and hinted tempo in their metadata, where
```

### 31. M-16 (manuscript.md)

Old:

```text
Ding (2026) reports that 81.03% of LLM-written music programs compiled
```

New:

```text
Ding (2026; a counted link under C02, C05 and C06, cited here as context, not as C01 support) reports that 81.03% of
LLM-written music programs compiled
```

### 32. M-01, M-07 (manuscript.md)

Old:

```text
(REV-09 audit of the 392 counted links).
```

New:

```text
(REV-09 audit of the 392 counted links, at 026197f34 and ce69d9197).
```

### 33. M-01 (manuscript.md)

Old:

```text
By direct evidence, the
   weakest claims are C07, C09, C08, C19 and C03. C12's direct evidence all comes from outside music (general LLM
   systems and other fields).
```

New:

```text
Ranked by the number of reasons with at least two direct works, then by distinct
   direct works (REV-09 Section 3), the weakest claims are C07, C09, C08, C19 and C03. C12's direct evidence all comes
   from outside music (general LLM systems and other fields), and C10 and C11 have no direct evidence from music at all.
```

### 34. M-07 (manuscript.md)

Old:

```text
16. **Metric validity** (REV-12 audit). Only 8 of the 124 metrics
```

New:

```text
16. **Metric validity** (REV-12 audit, `research-review-audit/rev12-metric-validity.md:437` at 3a90162ba: construct
   sensitivity untested for about 116 of 124 metrics). Only 8 of the 124 metrics
```

### 35. M-08 (manuscript.md)

Old:

```text
It did not read all 547 files of the paper folder or all 807 cached PDFs in full.
```

New:

```text
It did not read all 547 files of the paper folder or all 807 cached PDFs in full (REV-11 register item
   L01, `research-review-audit/rev11-limitations-register.md:546` at 550fa93f6).
```

### 36. M-17 (manuscript.md)

Old:

```text
minutes, counts only (Section 6.4). It cannot show quality
```

New:

```text
minutes, counts only (Section 6.4). The owner built the system and knows that two builds are compared, and 45 s
   excerpts do not test form, endings or whole-song structure. It cannot show quality
```

### 37. M-09 (manuscript.md)

Old:

```text
paid pilot, to be spent only after budget activation (O17).
```

New:

```text
paid pilot, to be spent only after budget activation (O17, the owner's separate budget activation in the readiness
tracker, `candidate-studies.md` Section 7).
```

### 38. M-06 (manuscript.md)

Old:

```text
a rebuild of the same commit gave different bytes for 7 of 8 tool binaries.
```

New:

```text
a rebuild of the same commit gave different bytes for 7 of 8 tool binaries (the T017 rebuild,
`v2/reproduction-rules.md:76`).
```

### 39. M-11 (manuscript.md)

Old:

```text
studies (T1b, T2, RR, protocol O with its O-min pilot, plan16k)
```

New:

```text
studies (T1, T1b, T2, RR, protocol O with its O-min pilot, plan16k)
```

### 40. M-19 (technical-report.md)

Old:

```text
One team worked on one Windows host, with no human participants and no listening.
```

New:

```text
One team worked on one Windows host, with no human participants. No listening result is reported; the only
listening planned is the owner's own blind session, counted as limited evidence and reported apart (manuscript Section
6.4).
```

### 41. M-21 (technical-report.md)

Old:

```text
Its tables carry a T prefix (Tables T1-T15).
```

New:

```text
Its tables carry a T prefix (Tables T1-T15).
Tables T13-T15 were added after the first numbering and keep their numbers, so they do not follow the order of
appearance (T13 in Section 2.1, T14 and T15 in Section 6.8).
```

### 42. M-25 (technical-report.md)

Old:

```text
An exploratory lab sweep found
that 5 of 7 lead engines
```

New:

```text
An exploratory lab sweep (`docs/lab/params/REPORT.md`, 2026-12-02, at
78cd3859a) found that 5 of 7 lead engines
```

### 43. M-20 (technical-report.md)

Old:

```text
### 5.2 Deviations (entries 1-22 of 42)
```

New:

```text
### 5.2 Deviations (entries 1-22 of 50)
```

### 44. M-20 (technical-report.md)

Old:

```text
As of 2026-12-09 the
file has 42 entries. Entries 23-42 were added from 2026-12-07 to 2026-12-09. They concern the regenerated X38 corpus,
the RC1 runs and their reproduction, not X1-X7. They are not copied here; Section 6.8 cites deviation 23. Entry 42 is
on the main branch and reaches this branch at its next merge of main. 
```

New:

```text
As of 2026-12-10 the
file has 50 entries. Entries 23-50 were added from 2026-12-07 to 2026-12-10. They concern the regenerated X38 corpus,
the RC1 runs, their reproduction and the later exploratory studies, not X1-X7. They are not copied here; Section 6.8
cites deviation 23. 
```

### 45. b46 §0 line map (b46-limitations-draft.md)

Old:

```text
## 0. Where the current section is (docs/lab/paper/manuscript.md, research/paper working tree after b90's edits)

| Line | Heading or block |
|---:|---|
| 1115 | `## 8. Limitations` |
| 1117 | `### 8.1 Threats to validity` |
| 1121 | **Construct validity.** (X3, X6, X7 symbolic metrics; metrics read the plan; no oracle beyond registered) |
| 1132 | **Internal validity.** (X2 ceiling, X4, X6/X7 unlogged runs, X8 analysis timing) |
| 1138 | **External validity.** (one machine, one build, template prose, one fixture author, X8 development prompts) |
| 1142 | **Conclusion validity.** (small n, no sample-size analysis, X6/X7 shared-preset dependence) |
| 1148 | **Simulated reviews.** |
| 1151 | `### 8.2 Listed limitations` (items 1-20) |
| 1211 | item 19: silent offline fallback in the RC1 build (already in the manuscript; overlaps item 40 below) |
| 1212 | item 20: `**[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**` |
| 1216 | `## 9. Claims not made` |

Related lines outside Section 8: :8-16 (Status: "no human participants and no listening"; "exploratory and
descriptive"), :896 (6.1 "Every RC1 result is exploratory"), :918-929 (Slot E), :936-939 (Slot H), :943-961 (Table 11).
```

New:

```text
## 0. Where the current section is (docs/lab/paper/manuscript.md, research/paper working tree after b99's placement and b100's minor fixes)

Line map refreshed by b100 (2026-12-10, EST). The draft below is now placed as manuscript Section 8.3 (see the
placement note above); the map shows where Section 8 stands after that placement.

| Line | Heading or block |
|---:|---|
| 1232 | `## 8. Limitations` |
| 1234 | `### 8.1 Threats to validity` |
| 1238 | **Construct validity.** (X3, X6, X7 symbolic metrics; metrics read the plan; no oracle beyond registered) |
| 1249 | **Internal validity.** (X2 ceiling, X4, X6/X7 unlogged runs, X8 analysis timing) |
| 1255 | **External validity.** (one machine, one build, template prose, one fixture author, X8 development prompts) |
| 1259 | **Conclusion validity.** (small n, no sample-size analysis, X6/X7 shared-preset dependence) |
| 1265 | **Simulated reviews.** |
| 1268 | `### 8.2 Listed limitations` (items 1-23) |
| 1330 | item 19: silent offline fallback in the RC1 build (kept; this draft's item 40 was dropped in its favour) |
| 1331 | item 20: `**[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**` |
| 1338 | item 23: lane O ran beside the frozen lines (this draft's item 33) |
| 1344 | `### 8.3 RC1 limitations` (this draft, 31 items after renumbering) |
| 1488 | `## 9. Claims not made` |

Related lines outside Section 8: :8-16 (Status: "No listening result is reported here; the only listening planned is
the owner's own blind session"; "exploratory and descriptive"), :921 (6.1 "Every RC1 result is exploratory"), :944-972
(Slot E), :984-993 (Slot H), :997-1030 (Table 11).
```

### 46. b46 §1(a) (b46-limitations-draft.md)

Old:

```text
- Two consistency edits elsewhere, both **[after T6]**: (a) the Status line (:9) says "no listening"; if the O4 owner
  listening runs, it becomes "no human participants beyond one blind owner listening session". (b) Slot E (:918-929)
  and Slot H (:936-939) take the b38 E31 wording, as §46 already rules. Until (a) applies, 8.2 item 16 (:1200-1202)
  says the owner session is planned and has not run (b90), which agrees with the Status line.
```

New:

```text
- Two consistency edits elsewhere: (a) is done and no longer waits for T6: the Status line (:9) no longer says "no
  listening"; it says that no listening result is reported and that the only listening planned is the owner's own
  blind session, reported apart (manuscript Section 6.4), which agrees with 8.2 item 16 (the owner session is planned
  and has not run). After T6 it states whether that session ran. (b) **[after T6]** Slot E (:944-972) and Slot H
  (:984-993) take the b38 E31 wording, as §46 already rules.
```

### 47. b46 item 20 citations (b46-limitations-draft.md)

Old:

```text
    <!-- source: deviations.md items 32-41; item 42 (74acb434b), items 43-45, item 46 (main ca639d7ac); manuscript.md :931-949 -->
```

New:

```text
    <!-- source: deviations.md items 32-50 (all on this branch; file order 42, 44, 45, 43, 46-50); manuscript.md Table 11 (:997-1030) -->
```

### 48. b46 §4 'ends at item 41' (b46-limitations-draft.md)

Old:

```text
- Item 20 cites deviation items 42-46, which are on main, not yet on this branch's deviations.md (it ends at item 41).
```

New:

```text
- Item 20 cites deviation items 32-50. All are on this branch's deviations.md, which has 50 items (checked by b100,
  2026-12-10; the earlier note that it ended at item 41 is stale).
```
