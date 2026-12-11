# B97: closeout receipt 2 review packet (reviewer brief and pre-T6 dry review)

Doc-only research agent, 2026-12-10 (EST), review-prep lane. Written for the research lead. Nothing was built, run,
sent or committed, and no existing file was edited.

**Outcome-blind.** This packet holds no RC1 result, no adherence value, no rank and no count taken from results. It
uses the manuscript text, the technical report, the claim-evidence matrix, `deviations.md`, the b46 limitations draft,
git objects and process records only. No result field, cells.jsonl `status`, RC1 result file or rulings §55 was opened.
No sealed-set path was opened, listed or searched.

**Inputs, as read** (research/paper at `e306c2a0b`, 2026-12-10 12:56 EST):
`docs/lab/paper/manuscript.md` (1,657 lines), `docs/lab/paper/technical-report.md` (2,047 lines),
`docs/lab/paper/claim-evidence-matrix.csv` (501 rows), `docs/lab/paper/deviations.md` (items 1-50),
`agents-1210b/b46-limitations-draft.md` (revision 3, 44 items), `agents-1210b/b85-r6-research-input.md` §1.2 (the
accepted receipt 2 terms), `docs/lab/research-review-audit/rev09-evidence-separation.md`,
`agents-1210b/b70/part-4-study400-verdict.md` §4 (MCP wording rule). Line numbers below refer to these files at that
commit; they will move with the next edit.

**Counts.** Pre-T6 dry review: **2 blockers, 11 majors, 29 minors** (42 findings). Placeholders: **17 in the
manuscript, 3 in the technical report** (20), plus 6 time-bound sentences to refresh at T6. Dangling or mismatched
cross-references: **11** (all inside the findings). Section and table numbers: **0 broken** (every manuscript section
reference, all 33 distinct technical-report section references and Tables 1-11 and T1-T15 resolve). Claim-evidence
matrix: **all 7 manuscript totals reproduce**; 2 statements rest on REV-09, not on the matrix. Table 11 against
`deviations.md`: **items 26-50 all present, 25 of 25 consistent in substance**, 2 omissions of detail. Section 8.2
against b46: **22 manuscript items: 4 matched (16, 19, 21, 22; two only partly), 1 slot (20), 17 pinned-build items
outside b46's scope; 34 of b46's 44 items not yet in the manuscript.**

---

## Part A. Reviewer brief

### A1. What this review is

Closeout receipt 2 of steer 13.R5 §1, as research accepted it in 13.R6 (b85 §1.2, row 2): an **independent scientific
and manuscript review**, which research classifies as **internal review, not peer review**. "Independent" means a
reviewer not anchored on the author's notes. Every finding gets a disposition: fixed, deferred with an id, or rejected
with a reason. The receipt closes at X06, not at T6.

Acceptance (b85 §1.2 row 2, with this packet's update in finding D-12):

1. Every slot (manuscript A-L, the U/L suffix, Table 11's "new" row; technical report slots 7, 7.1 and 7.2) is filled
   from verified result files only, with its full denominator.
2. Method-8 labels are kept, with the method-10 correction beside them (Section 6.4, T1).
3. Every b74, b82 and REV finding, and every finding of this review, has a disposition.
4. **0 open blocker and 0 open major** at sign-off.
5. The research lead signs the scientific verdict on a **named research/paper SHA**; the PM gives a separate verdict;
   the owner signs X06.

The review report goes to `docs/lab/paper/reviews.md` as the REV-17 rerun (XC-25). The reviewer writes no other
permanent file.

### A2. What is frozen (do not ask for changes to these; report problems as findings against the text instead)

| Object | Identity | Rule |
|---|---|---|
| Pinned build of X1-X8 | `f30c9b8df05c47f5569f60d12fd0d29c05294b0a` | Section 3 describes this build only |
| X1-X7 analysis plan | `preregistration.json`, commit `8e671c2c` (2026-12-03 04:36:45 UTC) | frozen; departures only as deviations |
| X8 analysis plan | commit `0f939fec` (2026-12-03 23:53:39 UTC) | frozen |
| RC1 frozen build | commit `3190b5597`; bin-root manifest commit `cddd8b152` (46 files) | the only exact identity of what ran |
| Deviations | `docs/lab/paper/deviations.md`, items 1-50 | append-only; never edited |
| Grade rules | `docs/lab/paper/v2/decision-rules.md` | read only |
| Assertion outline | `docs/lab/paper/assertionoutline.md` | byte-identical (b85 receipt 2 destination note) |
| Registered entries, families, constants | the R6 registration and multiplicity registry | never re-opened by the review |

The manuscript and technical report are **not** frozen: they are the objects under review. The claim-evidence matrix
may gain rows only through the literature process, never to make a sentence pass.

### A3. What the reviewer may read

**Before T6 (now):** the manuscript, the technical report, `deviations.md`, `claim-evidence-matrix.csv`,
`evidence/literature/*.json`, `reviews.md`, `validation-report.md`, `final-audit.md`, `v2/decision-rules.md`,
`v2/reproduction-rules.md`, `candidate-studies.md`, the research-review-audit files cited by the manuscript (REV-04,
REV-07, REV-09, REV-12, rev11), the b46 draft, this packet, and source code at `f30c9b8d` and `3190b5597` through
`git show`.

**Not before T6:** any `result_outcome` or `result.*` field; any cells.jsonl `status` value; any RC1 result file or
fill sheet with values; T1 and T2 reports (`t1-report.md`, `agents-1210b/t2-result/`); research rulings §55; any
glimpse log that reproduces values. Process files (run inventory columns: status class, runner exit, manifest sha256,
intended and attempted denominators) only through the research lead's process extract.

**Never:** any path containing the word "holdout", in any form (open, list, search, quote). Every `find`, `grep` or
`du` under `out/` or the repository root prunes that folder before it descends.

**After T6 release:** the verified result files named in each slot's fill sheet, in the order the fill sheets give.

### A4. Outcome-blind rules until T6

1. The pre-T6 part of the review judges text, structure, wording, references and process facts only.
2. No finding may propose wording that depends on which way a result came out. A finding that needs a result is
   parked as "[after T6]" with the slot it concerns.
3. If any value is seen by accident, it is not recorded or used, the research lead is told the field name and file
   (not the value), and it goes to the disclosure register as a glimpse.
4. No reviewer proposes a new analysis, threshold, family, exclusion or label after any result is visible.
5. After T6: each slot is checked against its verified file before any sentence around it is reworded.

### A5. What the reviewer must check

| # | Check | Method | Pass |
|---|---|---|---|
| 1 | **Claim-evidence matrix against the manuscript** | Recompute the totals the manuscript states (Section 1 line 92; 8.2 item 15) from `claim-evidence-matrix.csv`; for each Literature sentence in Section 7.2, find the matrix row (claim, reason, bibkey, locator) or the contrary entry in `evidence/literature/Cxx.json`; check that "direct" and "by analogy" wording matches the `directness` column | every total reproduces; every cited work has a row or a contrary entry under the claim it is cited for; no "supports" verb where the row says `partial` |
| 2 | **Every number traceable** | For each number in the abstract, Sections 1, 5, 6, 7 and 8: a committed file with line, a commit, a technical-report section that holds the file:line, or a stated "lost record, cannot be re-checked" | no number without one of these; Part B8 gives the starting list |
| 3 | **Section 8.2 against b46** | Use the crosswalk in Part B6; decide placement of b46's Section 8.3 | every b46 item placed, merged or rejected with reason; no duplicate (8.2 item 19 against b46 item 40) |
| 4 | **Deviations 26-50 against Table 11** | Part B7; after T6 add every new item to the "new" row | every item present with the same entries and the same limits |
| 5 | **Wording rules** | (a) no "MCP" for the study arm or the in-process role tools until MG-1135 is recorded pass on the study build, and never "Claude Code over MCP" (b70 part 4 §4); the arm is "typed musical tool access" or "in-process song tools"; (b) no tested-Live or tested-DAW claim (no export was opened in a DAW; no manual DAW step); (c) exploratory lines (T1, T1b, T2, RR, O, O-min, plan16k, the E32 rerun, the E44 analysis-only line) never pooled with RC1 rows or estimates; (d) evidence-label verbs (Section 1 table) per label; (e) no "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory"; (f) "not run" never written as null, zero or no effect | 0 violations |
| 6 | **Slots** | Part B3; after T6, each filled slot against its verified file | every slot filled or closed as "not run / not estimable (reason)"; no blank read as 0 |

### A6. How to report

One row per finding: id, class (blocker: misstates evidence, breaks a hard wording rule or invites pooling; major:
claim beyond its cited evidence, a stale or contradictory fact, or a promise the text does not keep; minor: missing
locator, undefined label, clarity), file:line, issue, proposed fix, disposition. Keep this packet's ids (D-nn, M-nn)
where a finding is the same.

---

## Part B. Pre-T6 dry review

### B1. Summary

| Class | Count | Ids |
|---|---:|---|
| Blocker | 2 | D-01, D-02 |
| Major | 11 | D-03 to D-13 |
| Minor | 29 | M-01 to M-29 |
| **Total** | **42** | |

No sentence of the manuscript states an RC1 outcome value. Two sentences state RC1 run statuses fixed by ruling before
T6 (E44 in Slot D, line 928; E43, E63 and E32 part 2 in Slots E and H); see M-27.

### B2. Blockers and majors

| Id | Class | Location | Issue | Proposed fix |
|---|---|---|---|---|
| D-01 | blocker | manuscript.md:12, :30, :85, :1352, :1361, :1395 | The 400 USD study's re-scoped primary is called "MCP tool use on full songs". The rule (b70 part 4 §4, part-4-study400-verdict.md:121-126) forbids "MCP tools", "MCP transport" or "over MCP" until MG-1135 is recorded pass on the study build. | Replace with "typed musical tool access on full songs" (or "in-process song tools"). Line 1395: "whether the product's in-process song tools improve full MIDI songs". |
| D-02 | blocker | manuscript.md:1025-1027 (RR bullet), :960-962 (Slot G), Table 11 rows 36 and 45 (:993, :1002) | Deviation 45 names RR's lines as further samples of the paid-supplement arms ("A samples", "B samples", "C sample 4", "D draw 3"), continuing item 36's numbering (item 36: "a third and partial fourth arm C sample", "a second arm D draw"). The manuscript says RR is "not pooled into any registered analysis" but never says RR samples stay apart from item 36's supplement cells or from Slot G's arm rows. A Slot G fill that counts "arm C samples" could pool RR with RC1. | Add to the RR bullet and to Slot G: "RR's A, B, C and D lines are post-RC1 samples. They are reported only in Slot K, never added to Slot G's arm rows or to item 36's supplement rows, and never pooled with either." Add the same clause to Table 11 row 45. |
| D-03 | major | manuscript.md:332; technical-report.md:452 | "Each role gets at most 16 MCP tools" describes the in-process role tool loop as MCP. Same rule as D-01 (the stdio MCP server is a separate product component, and parity is MG-1135). | "Each role gets at most 16 tools from the musical tool registry (the registry the stdio MCP server also serves)". Keep "MCP server" where it names that component (:221, :227, :412). |
| D-04 | major | manuscript.md:227-231, Figure 1 (:255-258), Table 2 row 3 (:395), Section 3.5 (:330-333) against 8.2 item 19 (:1300) | Section 3 states "no silent offline fallback" for the plan path and is silent on the role path. The truncation branch that 8.2 item 19 describes for the RC1 build is already at the pin (`role.cpp:400` at `f30c9b8d`: `failWith("answer truncated at the token budget")`; `role.cpp:422` at `3190b5597`). Separately, the code b46 item 40 cites (`specialist_util.cpp:161-163` at `3190b5597`) is inside `providerCommentary` and sets `prov.source = Offline` and `prov.fallbackReason`, so "without recording it" (8.2 item 19) may overstate if that provenance reaches a stored record, and it shows a commentary fallback, not by itself a note-writing fallback. | Add to Section 3.5: "A role answer cut off at the output token limit is refused, and the role's part may be filled offline (Section 8.2, item 19); this role path is separate from plan validation." Before T6, the lead confirms from rulings §70 the note-writing call site and whether `Provenance.source` is persisted, and words 8.2 item 19 to match. |
| D-05 | major | manuscript.md:517 | "The deviations file has 22 entries" is false: it has 50. The next paragraph lists items 23-50. | "Entries 1-22 of the deviations file concern X1-X8: ..." |
| D-06 | major | manuscript.md:1005 (Table 11 row 48) | Row 48 says lane O ran "never in the quiet window (contention disclosed as a limitation)", but no limitation in Section 8 states the contention. It is b46 item 33, not placed. | Place b46 item 33 in Section 8 (or 8.3) and point row 48 to its item number. |
| D-07 | major | manuscript.md:960-962 (Slot G), :1016-1017 (6.4 cost rule) | Slot G asks for "cost per arm" but carries neither the booked-versus-billed rule (stated only for Section 6.4 studies) nor the unreconciled spend residue (b46 item 35: about 6.40 USD, "unreconciled, under review", never booked as 0; receipt 3 acceptance in b85 §1.2). | Add to Slot G: "Cost is billed USD from the wire logs, with booked but not billed USD beside it; the unreconciled residue (rulings §62) is stated beside every cost total until the per-send list closes it." |
| D-08 | major | manuscript.md:919 (6.1 suffix); :1036-1037 (Slot K) | The fixed suffix "includes offline fallback parts where roles were truncated (U = __, L = __)" binds "every results row of a paid line" in RC1. b46 item 40 also lists the MIDI lane, T1, T1b, T2, RR and O. Slot K has no such rule. | Extend the suffix rule to every Slot K row that counts or scores model output. |
| D-09 | major | manuscript.md:933-955 (Slot E), :970-971 (Slot H) | Slot E covers "the 17 entries registered as primaries" and lists exceptions (E08, E31, E43, E63, E10, E59, E32) but not E52, which is a primary (technical-report.md:1478-1479) that Slot H already assigns to "no estimate". Slot E also does not say that secondaries are adjusted by BH within each entry while one registration text says Holm (b46 item 17). | Add E52 to Slot E's exceptions with a pointer to Slot H and "keeps p = 1 in Holm" if the result file confirms it. Add one sentence on secondary adjustment. |
| D-10 | major | manuscript.md:1012-1013, :1019-1022 (T1), :1033-1034 (plan16k) | Section 6.4 says each later study "was fixed in its own protocol or deviation entry before its first send". T1's protocol is called "the protocol cited by item 43", but item 43 is T2; T1 has no Table 11 row. plan16k cites only research rulings §1 and §27, which are neither a protocol nor a deviation entry. | Name T1's protocol file with its commit and the date fixed; for plan16k, cite the protocol or say "fixed in research rulings §1 and §27 before its first send". If neither is dated before the first send, drop "before its first send" for that study. |
| D-11 | major | manuscript.md:1392, :1397-1398, :1419-1421; b46 item 38 | The 400 USD study's status contradicts itself: "A design was chosen but not registered" (:1392) against "A sealed primary changes only by a prospective amendment" (:1397) and "The sealed funding rule then gives 'Release'" (:1419), while :1420-1421 says the owner may still fund a paid block. b46 item 38 describes a different earlier endpoint (share of eight-bar windows accepted on the first attempt) that the manuscript never mentions. | State once what is sealed (which rule, which file, which commit) and what is not; say whether the owner's decision record can override "Release". Reconcile b46 item 38 with Section 10.3 before placing it. |
| D-12 | major | b85-r6-research-input.md:121 (receipt 2 acceptance) | The acceptance criterion names "A-J slots". The manuscript now has slots A-L, the U/L suffix and Table 11's "new" row, and the technical report has slots 7, 7.1 and 7.2. | Update the receipt checklist to the 20 placeholders of Part B3. |
| D-13 | major | manuscript.md Section 8 (:1204-1306); b46 Sections 1-3 | b46's Section 8.3 (44 items) is not placed. 34 b46 items have no counterpart in the manuscript (Part B6), among them items 13 (Newcombe mislabel), 31 (T2 block range), 32 (agent glimpses), 33 (lane O contention), 35 (spend residue), 39 (tool flag) and 43 (model drift). 8.2 item 19 and b46 item 40 duplicate each other and differ (only 8.2 item 19 has the U and L bounds of rulings §70.3). | Place 8.3 before the fill. Keep 8.2 item 19 (newer) and drop b46 item 40, or merge them. See B6 for b46's stale parts. |

### B3. Slot and placeholder register

| # | Slot | File:line | What fills it | Source | When |
|---|---|---|---|---|---|
| 1 | SLOT A | manuscript.md:53-54 | One sentence: RC1 attempted, completed, valid, failed and not-run counts | run inventory (receipt 1), verified counts | after T6 |
| 2 | Section 1 post-run arm C vs D | :88-89 | Arm C against arm D: exploratory estimate, interval, n, cost per arm | Slot G | after T6 |
| 3 | Section 1 post-run negative result | :139 | An RC1 negative result of comparable weight, or "none was found" | Slots C-H; b46 item 44 (nulls equal weight) | after T6 |
| 4 | SLOT B | :446-447 | Candidate SHA, toolchain, run window and operator environment per run | freeze record; per-run environment check | SHA and toolchain now (process facts, see M-13); run window after the last run |
| 5 | 6.1 suffix U, L | :919 | Truncated role answers (upper bound U) and roles affected (lower bound L) per paid line | rulings §70.3; b83 B9 | after T6 |
| 6 | SLOT C | :923-924 | Planned, attempted, completed, valid, failed, skipped, not-run per entry and arm; unique MIDI files, duplicates, seeds, models and versions, cost | run inventory | after T6 |
| 7 | SLOT D | :925-932 | Product tests and censuses; E44 not run and E44-r2-analysis apart; E15 guard line | result files; rulings §72 | after T6 |
| 8 | SLOT E | :933-952 | 17 primaries: estimate, interval, raw p, family Holm p with m, MDE; guard lines for E10 and E59 | result files; multiplicity registry | after T6 |
| 9 | SLOT E, E32 rows | :953-955 | E32 lines 1 and 2; line 3 "planned, no result" until verified | E32-r2 and E32-r3-analysis result files | after T6 |
| 10 | SLOT F | :956-959 | E56, E57, E58; the RC1-3 tool-call share or the line that it is not reported | result files | after T6 |
| 11 | SLOT G | :960-962 | Arms A+B, D and C; cost per arm; failures (see D-02, D-07) | paid result files, wire logs | after T6 |
| 12 | SLOT H | :963-972 | Not run and not estimable parts with reasons | run list, result files | after T6 |
| 13 | Table 11 "new" row | :1008 | Deviations added during or after the runs, by item number | `deviations.md` | after T6 |
| 14 | SLOT K | :1036-1037 | One row per later study: intended, attempted, completed, missing with reasons; cost; primary estimate and interval where the protocol has one | later-study result files | after T6 |
| 15 | SLOT L | :1047-1048 | Owner preference and garbage-screen counts, session date and length | recorded ratings | after the session, if it runs |
| 16 | SLOT I | :1153-1155 | One sentence per pipeline step on what RC1 adds; which reproduction steps ran | Slots C-H; reproduction records | after Slots C-H |
| 17 | SLOT J | :1301 (8.2 item 20) | Limitations that appear only in the RC1 outputs (b46 proposes a pointer to 8.3 instead) | b46 [after T6] items | after T6 |
| 18 | TR SLOT 7 | technical-report.md:1445 | RC1 entry detail | run inventory | after T6 |
| 19 | TR SLOT 7.1 | technical-report.md:1449 | Per-entry detail | run inventory | after T6 |
| 20 | TR SLOT 7.2 | technical-report.md:1503 | Historical grades under `v2/decision-rules.md` | result files, family table, fill sheets (Holm step 1.7) | after T6 |

**Time-bound sentences to refresh at T6** (not slots): manuscript.md:52 and :910 ("had not ended when this text was
written"); :1289-1290 (owner session "planned and has not run"); :1483-1484 ("None of the three steps has run");
:541-542 (items 38-40 "None has run"); :1352 and :1395 (400 USD study primary "being re-scoped"). b46 adds 12 items
marked [after T6] and two consistency edits.

### B4. Minors

| Id | Location | Issue | Proposed fix |
|---|---|---|---|
| M-01 | manuscript.md:1274-1276 | "The weakest claims are C07, C09, C08, C19 and C03": the ranking basis is not stated; the matrix's direct-row counts give a different order (C09 3, C07 4, C19 6, C08 7; C03 ties five others at 9). REV-09 ranks by reasons with at least two direct works, then distinct direct works (rev09-evidence-separation.md:95). REV-09 also names C10 and C11 as having no direct evidence from music (:103); the text names only C12. | Add the ranking rule and cite REV-09 §3; add C10 and C11 to the "outside music" sentence. |
| M-02 | manuscript.md:92 | "118 by analogy, 78 as background": the matrix holds only direct and indirect; the split is from REV-09 (rev09-evidence-separation.md:14). | Cite REV-09 with its commit. |
| M-03 | manuscript.md:829 against :44-45, Table 9 (:818) | "The parser read the stated key in 18 of 30 prompts" next to P-text's 20 of 30 and the abstract's "parser's 20". The 2-prompt gap (hits that coincide with default keys) is explained only in technical-report.md:1263-1266. | Add: "(its 20 scored hits include 2 that coincide with default keys; technical report Section 6.8)". |
| M-04 | manuscript.md:148 against :896-898 | Contribution 1 says "23 statements"; Section 5.12 says "23 items (20 distinct issues)" and "every item but one" without naming it. | Use "23 items (20 distinct issues)" in both; name the one item not stated for the pinned build. |
| M-05 | manuscript.md:167-168 | "fifteen were read in full text" does not say which was not. technical-report.md:30-31 says the same. | Name the system read only partly, or say "SeraEdit was read from its R1 manuscript" if that is the sixteenth. |
| M-06 | manuscript.md:1482 | "a rebuild of the same commit gave different bytes for 7 of 8 tool binaries" has no source. | Cite `v2/reproduction-rules.md:76` (the T017 rebuild). |
| M-07 | manuscript.md:1282-1283; :1479 | "Only 8 of the 124 metrics" while REV-12 states "About 116 of 124" (reviews.md:54). Line 1479 says review records "are named by commit", but REV-04, REV-07, REV-09 and REV-12 appear without one. | Cite the exact count source or write "about 8"; add commits for each REV cited (reviews.md lists REV-12 at `3a90162ba`). |
| M-08 | manuscript.md:1297-1299 | "547 files" and "807 cached PDFs" have no locator. | Cite rev11-limitations-register.md:546 (L01). |
| M-09 | manuscript.md:928, :944, :958, :964, :1393; all "rulings §" cites | Undefined labels: "class D", "OD-R8-1", "RC1-3", "O17" (defined only in candidate-studies.md:652), and "research rulings" with no file named. | Define each at first use; name the rulings file once with its commit. |
| M-10 | manuscript.md:1008; :995-997 | Table 11's "new" row points to SLOT J, which is the limitations slot (8.2 item 20), not a deviations slot. Rows 38-40 point to SLOT I, a one-sentence summary in Section 7.2. | Point the "new" row to "the entry or slot it touches" only; for rows 38-40 point to the reproducibility statement and Slot I's re-execution sentence explicitly. |
| M-11 | manuscript.md:52, :100-101, :1346 | Lists of later studies (T1b, T2, RR, O, O-min, plan16k) omit T1, which Section 6.4 lists and pools with RR-1. | Add T1 to all three lists. |
| M-12 | manuscript.md:541-543; :998 | Item 41's summary omits its condition list: RP-031 stage 2, R-1 to R-6 and all 40 offline entries recorded, with research's written verdict. | Add "once RP-031 stage 2, R-1 to R-6 and all 40 offline entries are recorded and research rules in writing ...". |
| M-13 | manuscript.md:446-447 against :1300, :1478, :1483 | Slot B leaves the candidate SHA empty, but 8.2 item 19 already names `3190b5597` and the reproducibility statement names manifest `cddd8b152`. | Fill Slot B's build identity and toolchain now (process facts); leave the run window and per-run environment for T6. |
| M-14 | manuscript.md:586-588 | Rover et al. (2026) numbers (22.1% against 95.6%) come from an abstract-only read of a non-peer-reviewed preprint (technical-report.md:834; reference list). The text says only "in one preprint". | Add "(abstract only)". |
| M-15 | manuscript.md:557-559 against :1223 | Section 4.6 reports 1,096 logged commands "all with exit code 0" but not the 360 unlogged runs behind X6 and X7 (deviation 9). | Add "X6 and X7 values also rest on 360 unlogged `analyze` runs (deviation 9)". |
| M-16 | manuscript.md:1091 (C01), :156 | Ding (2026) is cited as Literature under C01, but the matrix links Ding only under C02, C05 and C06. Kim et al. (2026, Decomposer, arXiv:2607.01849) has no `evidence/literature` record (only sources.csv and the novelty matrix). | Either cite Ding under a claim it is linked to or add a reviewed C01 row through the literature process; mark Decomposer as related-work only. |
| M-17 | manuscript.md:1305-1306 against b46 item 11 | 8.2 item 22 lacks b46's points that the listener built the system and knew two builds were compared, and that 45 s excerpts do not test form, endings or whole-song structure. | Add both clauses. |
| M-18 | manuscript.md:23-24, :64 | "rarely tested for validity, control and repeatability" is too broad for validity: Table 1 shows StruSpec (contracts over 4,000 generations), Libretto (29 axes), SeraEdit (180 invalid patches) and Text2Score (matched baseline) testing validity or control. Repeatability holds: only MidiGenesis has a replay test in Table 1. | "Among the sixteen systems compared, only one reports a replay test, and validity and control are tested in a minority (Table 1)", with the count. |
| M-19 | technical-report.md:7 | "with no human participants and no listening" is stale: the owner's blind session is planned (manuscript.md:9, :1039-1045). | Use the manuscript's Status wording. |
| M-20 | technical-report.md:683-688 | "Deviations (entries 1-22 of 42)" and "As of 2026-12-09 the file has 42 entries. ... Entry 42 is on the main branch" are stale: 50 entries on this branch. | Update the heading and sentence. |
| M-21 | technical-report.md:344, :629, :1122, :1169 | Table numbers do not follow the order of appearance (T13 before T2; T14 and T15 between T6 and T7). | Renumber or say in the Numbering note that T13-T15 were added later. |
| M-22 | deviations.md (items 44, 45 before 43) | The file order is 42, 44, 45, 43, 46. The file is append-only, so it stays. | Add one line to Table 11's caption: "item 43's number was reserved in item 44; the file order differs". |
| M-23 | manuscript.md:719 and Table 7 (:738-741) | "The 37 / 9 split is in the committed error taxonomy; the 9 codes are derived from the committed error taxonomy and the P1 results" names neither file. | Give both paths with commits. |
| M-24 | manuscript.md:131, :1064 | "copied the stated key" is a mechanism claim under the Observed label, whose verbs are "ran, produced, refused, matched, failed". What was observed is that the plans declared the key. | "declared the stated key and hinted tempo"; keep "copying" for the Post-hoc explanation at :824. |
| M-25 | manuscript.md:310-312 | "An exploratory lab sweep found that 5 of 7 lead engines largely ignore the chord" has no source. | Cite the lab file or technical report Section 2.3 with its locator. |
| M-26 | manuscript.md:1455-1460 | Interval-width projections (0.09-0.25 and 0.05-0.14 at n = 100) have no source. | Cite the candidate-studies.md calculation. |
| M-27 | manuscript.md:928-929, :943-944, :963-965 | Pre-T6 text states RC1 statuses (E44 not run, class D, final; E43, E63 and E32 part 2 declared not run). They are ruled process facts, but the reviewer should confirm with the research lead that each is cleared for pre-T6 text. | Keep; add "(status fixed by ruling before T6)" or move to the fill. |
| M-28 | manuscript.md:8-9, :1237, :1343 | "every review of it was a simulated, AI-assisted pass" stays true only if the receipt 2 reviewer is an AI agent. | After the review, state who reviewed (kind of reviewer and session) and keep 9 item 19. |
| M-29 | claim-evidence-matrix.csv (C01-R2, arxiv:2609.23742) | One row has verdict `supports` but `counted = False` (reviewer independent-review-round16-pl). All manuscript totals still reproduce. | Confirm why it is uncounted (validation-report.md) and note it there. |

### B5. Claim-evidence matrix check (performed)

| Manuscript statement | Matrix value | Result |
|---|---|---|
| 392 counted links (:92, :1272) | 392 rows with `counted = True` | match |
| 196 indirect (:92, :1274) | 196 indirect, 196 direct | match |
| 317 distinct works (:1279) | 317 distinct `work_key` among counted | match |
| 239 if capped at three per reason (:1280) | 239 | match |
| 8 of 80 reasons with no direct work: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2, C12-R3, C18-R3, C19-R1 (:1276-1277) | the same 8 of 80 | match |
| two-work minimum enforced (:1278) | every reason has at least 2 counted links | match |
| 10 proposed links with no review (:1281) | 10 rows with empty reviewer and verdict | match |
| 118 analogy / 78 background (:92) | not in the matrix | from REV-09 (M-02) |
| weakest-claim ranking (:1275) | not derivable from row counts | from REV-09 (M-01) |

Section 7.2 Literature citations against the matrix: Bhandari (C01-R3), Liu and Tang (C01-R1, R4), Shih (C02-R2), Dai
2022 (C02-R3), Yao 2023 (C05-R1, indirect), Gou 2024 (C05-R1), Stechly (C06-R4), Yang and Lerch (C13-R1, R2), Lerch
2025 (C13-R1, indirect), Gao 2023 (C13-R3, indirect), Trisovic and Pimentel (C20-R1) all have counted rows under the
claim cited. Ding 2026 under C01 has none (M-16). Laban, Rajesh, Olausson, Pillai and Tam are cited as "but see" works;
they are in the claim files' contrary lists (`evidence/literature/C05.json`, `C06.json`, `C07.json`, `C01.json`), not
in the matrix, which is correct for contrary entries. Yao 2023 and Gao 2023 are indirect rows; the text's scoping ("in
search and arithmetic settings", "a proxy can rise") matches.

### B6. Section 8.2 against b46

| 8.2 item | Topic | b46 item | Status |
|---|---|---|---|
| 1-15, 17, 18 | pinned-build X1-X8 limits, literature audit | b46 §1 keeps them as they are | outside b46's scope; 17 overlaps b46 42 (X8 corpus lost) |
| 16 | metric validity; owner session not run | 8, 9, 11 | partly matched; b46 §1(a) consistency edit is already applied at :9 |
| 19 | silent offline fallback | 40 | duplicate; 8.2 is newer (U, L bounds); see D-04, D-13 |
| 20 | SLOT J | §1 proposes a pointer to 8.3 | decision pending |
| 21 | RC1 was a dry run | 1 | matched |
| 22 | one listener | 11 | partly matched (M-17) |

b46 items with no counterpart in the manuscript (34): 2, 3, 4, 5, 6, 7, 10, 12, 13, 14 (only Slot H's "design finding"
wording), 18, 20 (Table 11 covers the item list, not the limitation), 21, 22, 23, 24 (6.4 only), 25, 26, 27 (partly in
the reproducibility statement), 28, 29, 30, 31, 32, 33, 34, 35, 36, 37 (Slot D only), 38, 39, 41, 43, 44. Items 15, 16
and 17 are covered in substance by Slots E and H; items 1, 8, 9, 11, 19, 40 and 42 match 8.2 (table above).

**Stale parts of b46 itself:** §0's line map (`## 8. Limitations` at :1115; it is now :1204); §1(a) (the Status line no
longer says "no listening"); §4's note that `deviations.md` ends at item 41 on this branch (it has 50); item 20 cites
items 42-46 only (47-50 now exist); item 38 conflicts with Section 10.3 (D-11).

### B7. Deviations 26-50 against Table 11

All 25 items are in Table 11 (rows 26-50) with the same entries and limits. Checked in detail: item 26's 13 entries
(E04, E07, E13, E15, E17, E32, E44, E49, E50, E51, E56, E57, E58; E06 is in the item's closed list, correctly left out);
item 27 (main-01, five copy types, no statistic); item 28 (one of 672); item 30 (30 runs, clean-4, exit codes only);
item 31 (2 of 288, logs unread); items 32-35 (600 s, 1.00 USD margin, measured cost, model pin); item 35's "newest Opus
in the official model list on 2026-12-09"; item 47 (two lines, 150.00 USD cap, protocol file not edited); item 48 (40
pairs, key 5 only, 300.00 USD cap, contention disclosed); item 49 (900 s bound, no spend); item 50 (segments of about 10,
lane O exclusion). Detail omitted: item 41's condition list (M-12); row 48's limitation pointer that has no target
(D-06). Table 11 also lists items 22, 23 and 25 as Section 4.5 says; item 24 is correctly absent (funding source of X38
only).

### B8. Number traceability (starting list)

| Number (manuscript line) | Source | Status |
|---|---|---|
| 229, 183, 46 cells; arm splits (:713-714, Table 7) | `exp/x8-results.json`; technical report Table T14 | committed; arithmetic of Table 7 checked (rows and columns sum) |
| 48 / 77 / 58 repair turns; tool-call counts (:721-726) | lost raw MG-286 record | disclosed as not re-checkable (:724, 8.2 item 17) |
| 37 / 9 failure split (:714-719) | "committed error taxonomy" and P1 results | file not named (M-23) |
| 2,505 of 57,529 (4.4%); 2,521 lost (:650, :656) | technical report Section 6.5, Table T5 | arithmetic checked (4.35%) |
| X2 McNemar b = 18, c = 0, p = 7.6e-6 (:608) | technical report Table T3 | arithmetic checked (2 x 0.5^18) |
| X8 key b = 10, 10, 7, 4 (:827) | technical-report.md:1255-1257 | p values checked (0.00195, 0.0156, 0.125) |
| 8.13 and 20.2 non-dominated by chance (:699, :865) | formula for independent continuous objectives | checked (8.130, 20.17) |
| about 18 velocity steps (:684) | 0.05 x 64 / 0.18 | checked (17.8) |
| 126 = 101 + 9 + 16 constructs (:292) | technical report Section 2.2 | sum checked |
| 71 of 110 metrics unreachable (:1249-1250) | 110 - 39 | checked |
| 392 / 196 / 317 / 239 / 8 / 10 (:92, :1272-1281) | claim-evidence matrix | checked (B5) |
| 118 / 78 (:92) | rev09-evidence-separation.md:14 | not cited (M-02) |
| 315 commits d1a4b24a..pin (:759) | git history | checked (`git rev-list --count` = 315) |
| 8e671c2c at 04:36 UTC, 11 minutes before the first run (:429) | git | commit time checked; first-run time not checked here |
| 0f939fec at 23:53:39 UTC (:768) | git | checked |
| Repair turn sends codes and locations only (`llm_song_plan.cpp:155-166` at f30c9b8d, :712) | source | checked (lines 161-163 append code and location only) |
| 7 of 8 binaries differ on rebuild (:1482) | v2/reproduction-rules.md:76 | not cited (M-06) |
| 46 frozen files, manifest cddd8b152 (:1478, :1483) | commit exists | file count not checked here |
| 1,096 commands / 27 s; 2,387 / 132 s; 1,036 / 26 s (:557-559) | technical report Sections 5.3 and 6.8 | not checked here |
| 10 files, +164/-19 (:760-761) | technical report Section 6.8 | not checked here |
| 81.03% and 15.98% (Ding 2026, :184) | technical report Section 1.1 | literature number |
| 22.1% against 95.6% (Rover et al. 2026, :587) | abstract only | M-14 |
| 547 files, 807 PDFs (:1298) | rev11-limitations-register.md:546 | not cited (M-08) |
| 8 of 124 metrics (:1282) | REV-12, reviews.md:54 ("about 116 of 124") | M-07 |
| at least 18 repository tests (13 + 5) (:346-347) | technical report Section 3.4 | not checked here |
| Deviation item numbers in Table 11 | deviations.md | checked (B7) |
| All commit ids cited (f30c9b8d, 8e671c2c, 0f939fec, d1a4b24a, cb7a4656, 3190b5597, cddd8b152, 8555d5e46, 65bcd68d7, c268946b9, febaab8dd, 51932a979, 738e97a45, 943095e2f, fed116b43, 3a90162ba) | git | all resolve to commits |

### B9. Wording rules (performed)

| Rule | Result |
|---|---|
| No "MCP" for the study arm or in-process role tools before MG-1135 | 7 violations: D-01 (6 lines), D-03 (1 line, plus technical-report.md:452). "MCP server" as a product component (:221, :227, :412) and Table 1's IteraSong and DAWZY cells are fine. technical-report.md:1407's "exploratory MCP trial" is a real stdio MCP session (docs/lab/mcp-trial.md) and is fine. |
| No tested-Live or tested-DAW claim | 0 violations: every DAW mention says no export was opened in a DAW (:173, :272, :374, :377). No "Ableton" or "Live" claim. |
| Exploratory lines never pooled with RC1 | 1 blocker (D-02, RR samples). "T1 and RR-1 pooled" (:1026) pools two non-RC1 lines and is labelled; fine. Every other later line is stated as never pooled (:52, :101, :546, :1000-1007, :1013, :1346-1347). |
| Evidence-label verbs | 1 minor (M-24, "copied"). |
| "significant" | 1 use (:871, "Holm-significant in that study's own analysis; read here as exploratory"): acceptable. |
| "not run" never null or zero | stated rules hold (:116, :968-970). |

---

## Part C. Limits of this dry review

- The technical report was checked for structure, slots, stale facts and the sections the manuscript cites, not read
  line by line; Sections 1, 3, 9, 10, 11 and 12 need the reviewer's full read.
- Numbers marked "not checked here" in B8 were not traced to their files.
- Literature locators in the matrix were not opened at their PDFs.
- D-04's code reading covers two call sites only; the rulings §70 analysis was not read.
- No result was read, so no slot could be checked against a value.
