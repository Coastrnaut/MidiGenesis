# Red team of tonight's REV outputs (2026-12-09)

Independent red team, 2026-12-09 (EST), research/paper at e1a3f60dc. Read-only except this file. Nothing was built,
run or committed. No path under out/, the holdout, its backup, MidiGenesis-out or .autonomy/evidence was opened or
searched. Code at the pin was read with `git show` and `git grep`. Counts were recomputed from committed files only
(matrix, `C??.json`, taxonomy, census, x8-results).

Scope: rev04-x8-disclosure.md (sections 3, 3a, 3b) and rev04-manuscript-proposals.md; rev09-evidence-separation.md
(sections 8-10) and rev09-manuscript-proposals.md; rev16-pipeline-diagram.md; rev10-fidelity-and-oracles.md
(section 6); rev13-status-2026-12-09.md; rev15-artifact-manifest.md ("New study"); technical-report.md section 6.2
X2 registration note and Table T12.

## Sample and pass rate

190 numeric claims and `file:line` citations were opened at their source. Weighting: rev04 section 3/3a (37 items,
every taxonomy, census, x8 and P1 citation) and rev09 sections 8-10 (48 items, including every row of the section 9
history table and a full recount of the per-reason distribution, the cap at three, the revision split and the
`merged_from` split).

| File | Checked | Pass | Partial | Fail |
|---|---|---|---|---|
| rev04 (3, 3a, 3b, proposals) | 37 | 36 | 1 | 0 |
| rev09 (8-10, proposals) | 48 | 43 | 3 | 2 |
| rev16 | 60 | 56 | 1 | 3 |
| rev10 section 6 | 6 | 4 | 1 | 1 |
| rev13 status | 11 | 10 | 1 | 0 |
| rev15 new study | 4 | 3 | 0 | 1 |
| technical report (6.2 note, T12) | 24 | 23 | 0 | 1 |
| **All** | **190** | **175** | **7** | **8** |

Pass rate: 175 of 190 (92.1%). Counting partials as half: 178.5 of 190 (93.9%).

Severity counts: **0 blockers, 4 majors, 11 minors.**

No claim in the sampled text needs an RC1 run output. rev13 and the technical report state that no reproduction step
has run. rev16 row 2 names the RC1 experiment file as "read only" and draws nothing from it. rev04 section 5 defers
the X38 split to "post-run".

## Checks asked for

**rev04 failure-class elimination (3a).** The conclusion holds. The arithmetic is right: 9 local attempts
(1 + 3 + 1 + 1 + 1 + 1 + 1, taxonomy:30-215) equal 9 local records with a diagnostic (taxonomy:387-391); 13 code
attempts equal 13 records with a diagnostic (taxonomy:381-396); mg286-claude 2 and mg286-qwen 7 (taxonomy:404-413).
One step is unstated: that the 9 `status_failed` records with a diagnostic are exactly the 9 MG-286 ones. The code
proves it. P1 rows are graded `bindable` (`src/analysis/corpus_taxonomy.cpp:189-190`), and `status_failed` is set only
for MG-286 LLM-arm cells (`src/analysis/corpus.cpp:378-390`). So bindable 3 = P1 2 + MG-642 1 and stage_refused 1 =
MG-642. See minor m1 for the Claude side.

**rev09 counting rule vs integrate.py.** Rules 1-3 match `countable()` and line 349 exactly. Rule 4 is narrower than
the code: integrate.py accepts `source_url` or `cache_source_url` (line 346). Rule 2's word "independent" is not
enforced by the code: any `review-*.json` link review counts, the latest by `review_order` winning (lines 31-39). The
gate (line 364), the bounds text (line 479) and the indirect line (line 482) match. Minors m3 and m4.

**rev16 units vs code at f30c9b8d.** 56 of 60 citations are right to the line (llm_song_plan.cpp:155-168, 186-213,
215-265, 344-356, 363-380; provider.h:58-65, 104-117 and the 21 failure kinds; compiler.h:26-63; exit_codes.cpp:8-16;
score.h:18-29, 112-131; smf.h:27-61; analysis.h:29-39; service.h:75-104, 217-221; ws_cli.cpp:34, 976; mgl_cli.cpp:267-299;
decompiler.cpp:44, 382; plan_editing.h:35, 45-69; ast.h:238-254; editor.h:77-85). Two units at the brief and provider
boundaries are wrong (majors M1, M2), and the harness provenance sentence is false (major M3).

## Blockers

None.

## Majors

**M1. rev16: the studio plan request is not capped at 4,096 output tokens.**
- Where: rev16 diagram edge B->P ("maxTokens 4096"); proposed Figure 2 line "at most 4,096 output tokens".
- Evidence: 4096 is the planner's fallback when the caller passes 0 (`llm_song_plan.cpp:159`, `llm_song_plan.h:50`).
  The studio passes the derived provider limit instead: `c.maxTokens = std::max(1, providerSettings().limits.maxOutputTokens)`
  (`src/gui/ai_connection.cpp:352` at f30c9b8d), with the comment "not the planner's fixed 4096, so a local reasoning
  model is not cut off by its reasoning" (lines 350-351). `src/gui/ai_song_flow.h:45` says 0 means the default.
- Fix: diagram "maxTokens = caller's limit (studio: the provider's derived output limit, ai_connection.cpp:352);
  4096 only when none is given". Figure 2: "one request: system text and one user turn, with the provider's output
  token limit (4,096 if none is set)". Table row 2 already says "default 4096" and can stay.

**M2. rev16: tempo and metre are not optional in the brief; every request carries them.**
- Where: table row 1 "optional fields: genre, mood, key ..., tempo in integer BPM, metre ..."; Figure 2 "Brief:
  prose, plus optional genre, key, tempo (integer BPM), metre".
- Evidence: `PlanBrief` has `int tempoBpm = 120` and `meterNumerator = 4, meterDenominator = 4`
  (`plan_editing.h:48-49`). `planBriefText` always writes "Tempo: N BPM" and "Metre: n/d" (`plan_editing.cpp:438-439`);
  only genre, mood, key, target duration, instruments, constraints and sections are skipped when empty. So a brief
  with no stated tempo still sends "Tempo: 120 BPM" and "Metre: 4/4". This matters for any reading of tempo adherence.
- Fix: "Brief: prose; optional genre, mood, key, target seconds, instruments, constraints, sections; tempo (integer
  BPM, default 120) and metre (default 4/4) are always sent". Add the default note to row 1.

**M3. rev16: "those scripts did not change after the runs" is false; cited harness lines are of a later version.**
- Where: rev16 section 1 "Code pin" paragraph; rows 3, 5, 9 cite `x8_run.py` lines at a0c1cff24.
- Evidence: x8-results.json was committed 2026-12-03 18:58 (826ebb787). `x8_run.py` changed afterwards at 1dd8a5a2c
  (prompts path), d2ffc2471, 4fdf5fee3 (RP-185, +15/-2: `keep_songs`, `set_aside`, `songs.keep` inside the cited range
  87-123) and 7dbbb02ed. The manifest's script hash `d666df97...` (x8-results.json:2930) equals the CRLF bytes of
  x8_run.py at f35e7e9c5, not HEAD. `x567_run.py` (4278ffabe, 12-05) and `x12_run.py` (12-05) also changed after their
  runs. The changes do not touch measurement logic as far as read, but the sentence and the line numbers misstate
  provenance.
- Fix: "Harness lines are at f35e7e9c5 for x8_run.py, the version whose CRLF sha256 equals the manifest hash
  (x8-results.json:2930). Later commits (1dd8a5a2c, d2ffc2471, 4fdf5fee3, 7dbbb02ed) changed paths, song keeping and log
  renaming, not the measures." Re-cite the line numbers at f35e7e9c5 (for example `git show f35e7e9c5:docs/lab/paper/exp/x8_run.py`).

**M4. rev04 proposals M1-M3: "the 9 codes are in the committed error taxonomy" overstates what the file shows.**
- Where: rev04-manuscript-proposals.md M2 new text ("The 37 / 9 split and the 9 codes are in the committed error
  taxonomy"); M1 source column "committed error taxonomy" on the syntax, names and other-checks rows; M1 shorter
  alternative "(total, the 37 / 9 split and the 9 codes)".
- Evidence: the taxonomy's code table pools all sources (taxonomy:2-216; no source field per code). The 37 / 9 split is
  in it (taxonomy:375-379). The assignment of codes to X8 is a derivation: remove the two P1 codes (p1:14, 16), use the
  provider split, and rely on the loader grading rules (minor m1). rev04 section 3 itself classes the codes "D
  (section 3a)", not C. This is the same kind of provenance slip REV-04 corrects in the old Table 7.
- Fix: M2 "The 37 / 9 split is in the committed error taxonomy; the 9 codes follow from it and the P1 results by
  elimination (REV-04)". M1 source cells for the three coded rows: "derived from the committed error taxonomy and P1
  results". Same in the shorter alternative.

## Minors

**m1. rev04 3a: the Claude-side and turn reasoning has two loose steps.**
- `lint.range.role_gate` is excluded because "one of its two records was removed by a later turn and the other has no
  recorded provider". The taxonomy does not say which attempt was removed (taxonomy:4-26: first claude 1, repair
  unrecorded 1, removed 1, no_next_turn 1). Counts alone allow the claude first-turn record to be the unremoved one.
  The exclusion still holds, for other reasons: only stage records can have a next turn (`corpus_taxonomy.cpp`
  `attemptsOf`; cell and call records keep `next` null), the code is a lint-stage code with locators 31:1 and 33:1,
  and the X8 harness repairs a first-turn diagnostic (`comparative_benchmark.cpp:529-569` at d1a4b24a).
- "none had a next turn (`no_next_turn`)" is true by construction for cell records (their `next` is always null). It
  adds no evidence.
- Fix: cite `corpus.cpp:378-390` and `corpus_taxonomy.cpp:189-190, 202-262` (`attemptsOf`; only stage records set `next`, line 248) for the grade and turn rules, give the
  stage-only `next` argument for role_gate, and drop or qualify the `no_next_turn` sentence.

**m2. rev09 section 9: "195 carry revision 0 or 2".** Recount: 82 carry revision 2 and 113 have no `revision` field
(integrate.py treats a missing value as 0, line 348). Fix: "195 carry revision 2 (82) or none (113, read as 0)".

**m3. rev09 section 8 rule 4 names only `source_url`.** integrate.py also accepts `cache_source_url`
(line 346: `l.get("source_url") or l.get("cache_source_url")`). Fix: "a recorded `source_url` (or `cache_source_url`)
and `cache_sha256`".

**m4. rev09 section 8 rule 2 and proposal P1 say "independent review".** The tool does not check independence; it
takes the latest link review from any `review-*.json` (integrate.py:31-39). Independence is procedural
(search-design.md:44-45). Fix: "a link review (by the review process, an independent reviewer) records ...", and in
P1 "an independent review read it in full" -> "a link review recorded it as read in full (`access = full_text`) and
supporting".
**Checked 2026-12-12 (RP-466):** two reviews of one link cannot both count. The tool keeps one review per reason and
work, the latest (integrate.py line 39), and the register holds each of the 392 counted links once.

**m5. rev09 section 8 cites "section 5, lines 208-209" for 13 and 8 reasons.** Line 208 is the 59, 209 the 13, 210 the
8. Fix: "lines 208-210".

**m6. rev09 section 9 `merged_from` split (92 / 32 / 15).** The 92 scouts recount exactly. The 32 / 15 split depends on
string matching: 2 links "C07-R4 (RP-144 merge)" (RP-144 is in the red-team range RP-138..157) and 1 "C07-R3 measurement
reassigned (red team ...)" fall in "other". A reader cannot reproduce 32 without the rule. Fix: state the rule
("`merged_from` contains `redteam`"), or give 32-35.

**m7. rev09 proposal P2: "Half of the 392 ... (196) bear on their reason only by analogy".** By REV-02, the 196 are
118 analogous and 78 background (rev09 Summary). Background is not analogy. Fix: "Half of the 392 counted links (196)
are indirect: 118 by analogy, 78 as background (limitation 15)".

**m8. rev16: three smaller unit and class gaps.**
- The offline CLI calls `ai::planWithFallback(nullptr, ...)` (`main.cpp:93`), not `compilePrompt` directly. Fix:
  "`planWithFallback` with no provider (main.cpp:93), which parses with `compilePrompt`".
- Validation is `checkPlan` = load + preview compile, so generation-class codes such as `mgl.compile.engine_failed` can
  arrive at validation and trigger the repair turn (X8's Claude failure did). Figure 2 lists "engine failure" only at
  the engines step. Fix: add "preview compile" to the validator line.
- Rejected-plan classes omit the fallback reason `mgl.invalid` (`llm_song_plan.cpp:237-240`) and the parse class omits
  `mgl.tx.schema` and `mgl.decompile.midi` (`exit_codes.cpp:10-11`). Fix: add them or say "for example".

**m9. rev10 section 6: the product side already has several rev b methods.** "missing (NS-10-1)" is right for the
oracle (`tests/oracles/stats/stats.cpp:311-487`: exact Wilcoxon, rank-biserial r, Holm only). But
`include/midigenesis/analysis/experiment_stats.h` already has Pratt zero handling (146-152), Hodges-Lehmann with a
percentile bootstrap (161-165) and `bcaCi` (261-269), pinned in `tests/r6/stats/r7/r7_stats_check.cpp:381-399`;
`newcombeHalfwidth` (282) is the unpaired form, not method 10. Fix: say what exists and narrow NS-10-1's product part
to the paired Newcombe method 10, the 20-difference fallback rule and the Wilcoxon-inverted HL interval; lower its
effort.

**m10. rev10 6.2: the "brief manifest equals the frozen list hash" row is neither covered nor gapped.** The 25
(7 / 11 / 7) and the nine proposals recount exactly, but this row ("proposed in DES; not yet in READY E16") falls in
neither. Fix: count it as open, or name the READY row that will hold it.

**m11. Statuses went stale six minutes after commit; one T12 citation is already fixed.**
- rev10/13/15 were committed at 22:09 (e9ef97f94). At 22:15, 38e72d300 (design rev c, protocol rev g, readiness rev e)
  and 48db4314e (KIT) folded most proposals in: NS-15-1 is now in KIT A15 (r14-brief-authoring.md:53-58), and DES/PROT
  name NS-10-1, 3-9, NS-13-1..7 and NS-15-1..5. Yet rev15 N1 still says A15 "cannot be made as written", rev15 N6 and
  rev13 section 5 say "none placed", rev10 6.6 says nine gaps await owners, and rev13 section 4 calls PROT 15 stale.
- rev13 says CMD "open items O1-O8 ... must close first". O5, O7 and O8 are already "closed in writing"
  (trackA-commands.md:654-657); five remain, as its next clause says.
- Technical report T12 cites `rev13-reproduction-plan.md:90` as a note that "put[s] the word 'blob' next to
  f3557d99". At HEAD that line reads "file sha256 f3557d99... of the LF bytes, Git blob 874881e3" (fixed in e1a3f60dc).
  `paper/v2/reproduction-rules.md:75` still has the error.
- Fix: add a dated status line to rev10 6.6, rev13 section 5 and rev15 N6 naming 38e72d300 and 48db4314e and the
  proposals placed; change rev15 N1's "Gap found" to "Gap found and closed (KIT A15, 48db4314e)"; say "O1-O4 and O6"
  in rev13; drop the rev13-plan citation from T12 or say "corrected at e1a3f60dc".

## Verified without finding (selection)

- rev04: x8:2-27, 38/51/64/77, 143, 1776-1930 (`realised` 28, 26, 30, 25, 23, 19, 13, 12), 2722-2729, 2919, 2923,
  2947; census:7-15, 25, 28, 122, 299, 322; taxonomy lines as cited; p1:14, 16; fact-audit-A:86, fact-audit-C:696,
  fact-audit-D:877, review-round15-stats:157; `kMaxLlmPlanRepairTurns = 1` (llm_song_plan.h:49 at f30c9b8d);
  `maxRepairs = 2` in `generateRealArm` (comparative_benchmark.cpp:499-569 at d1a4b24a); repair content
  llm_song_plan.cpp:161-165; 315 commits d1a4b24a..f30c9b8d; all section 3 sums.
- rev09: validation-report.md lines 6 and 9 at all seven commits of the section 9 table (201/126, 248/140, 351/160,
  366/158, 385/173, 392/179, 392/196); "Links without any review: 2" from 3dc20cd66 to a6f090f39; per-reason counts
  1/13/27/16/8/8/5/1/1 (sum 80 reasons, 392 links); capped total 239; 153 beyond the third; revision 3/4/5 =
  191/2/4; 139 `merged_from`; matrix rows 26, 27, 96, 118, 122, 177-179, 315, 316 (no reviewer, `counted = False`);
  citation-integrity.json:4110, 4622; citation-integrity.md:5, 10, 12; citations.py:141-162; C04.json:1896-1897;
  C05.json:1854; review-round3-C05.json:116; review-round8-C05.json:160; assertionoutline.md:211-212, 272-273;
  search-design.md:44-47; protocol.md:6, 14; research.md:21; WORKER-BRIEF.md:88-100; rev18:50, 86-88;
  research-review.md:69, 668; no `"standard"` value in `C??.json`; 501 - 392 = 109.
- rev16: artifact-manifest.json lines 56, 58, 64; experiments.md:303; x8-results.json:2152 (P019 is a prompt id);
  `git grep P019 f30c9b8d -- src include` empty; X1 72/60 pairs, X4 320 cases in 8 workspaces, X5 57,529 events match
  the manuscript and technical report.
- rev13: deviation items 38-40 on origin/main at 8d24fd057, cb74b0013, eaaf3d76d with the quoted labels and owner
  words; rev18 REV-13 row text; the record pins in reproduction-rules.md are on research/paper and not on origin/main.
- Technical report: preregistration.json:10, 23-28; exp/stats.py:30-53, 56-63 (both two-sided); x12_analyze.py:53-73;
  x12_run.py:57; blob 874881e3 and committed-bytes sha256 f3557d99 for the bin-root manifest (47 lines, 46 files, LF);
  reproduction-rules.md:74-79; rev01-archive-reconciliation.md:16-24 (868 files, 807 distinct); sources.json:88-94;
  C01.json:31, 37; experiments.md:453.
