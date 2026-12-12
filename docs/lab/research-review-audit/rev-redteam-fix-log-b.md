# Red-team fix log B (2026-12-09)

Fixes from [rev-tonight-redteam.md](rev-tonight-redteam.md) (committed at fd0438a9a) applied to eight audit files.
Research, 2026-12-09 (EST). Not committed; nothing built, run or tested. `manuscript.md` and `technical-report.md`
are not touched (another agent owns them). Every code claim was re-read with `MSYS_NO_PATHCONV=1 git show <rev>:<path>`
before it was written. Each file carries a dated correction note that quotes or lists the old text. Line endings
stay LF, as in the originals.

Revisions used: product pin f30c9b8d; main 74acb434b (for files that do not exist at the pin); harness at the
version that ran (x8_run.py f35e7e9c5, x567_run.py 5a8cd45f0); research/paper fd0438a9a for the literature recounts.

## Per file

| File | Red-team items | What changed |
|---|---|---|
| rev16-pipeline-diagram.md | M1, M2, M3, m8 | Diagram edge B->P, row 2 and Figure 2: the plan request uses the caller's output limit (studio: the provider's derived limit, `src/gui/ai_connection.cpp:350-352` at f30c9b8d); 4096 only when 0 is passed (`llm_song_plan.cpp:159`, `llm_song_plan.h:50`). Row 1 and Figure 2: tempo (default 120) and metre (default 4/4) always sent (`plan_editing.h:48-49`, `plan_editing.cpp:438-439`). Code-pin paragraph: harness lines at f35e7e9c5 (CRLF sha256 = manifest `d666df97...`, x8-results.json:2930; checked), later commits named; x567_run.py at 5a8cd45f0 (LF sha256 = artifact-manifest.json line 26). Eleven `x8_run.py` and two `x567_run.py` line ranges re-cited. m8: offline CLI is `planWithFallback(nullptr)` (main.cpp:93) which calls `compilePrompt` (ai.cpp:287); "preview compile" added to the validator; parse class gains `mgl.tx.schema`, `mgl.decompile.midi`; generation class and `mgl.invalid` added. New section 6 lists the old text |
| rev04-x8-disclosure.md | m1 | 3a role_gate exclusion now rests on the stage-only `next` rule (`corpus_taxonomy.cpp:202-261`, line 248), the lint stage and locators, and the X8 repair loop (`comparative_benchmark.cpp:529-569` at d1a4b24a). `no_next_turn` qualified as true by construction for cell records. Unstated step stated: `status_failed` comes from MG-286 LLM-arm cells (`corpus.cpp:378-390`), P1 rows are `bindable` (`corpus_taxonomy.cpp:189-190`); both cited at main 74acb434b (absent at f30c9b8d). Correction note at the end |
| rev04-manuscript-proposals.md | M4 | M1 source cells of the three coded rows and the shorter alternative now "derived from the committed error taxonomy and P1 results"; M2 new text "The 37 / 9 split is in the committed error taxonomy; the 9 codes follow from it and the P1 results by elimination (REV-04)". Correction paragraph near the top |
| rev09-evidence-separation.md | m2, m3, m4, m5, m6 | Rule 2: the tool does not check independence (`integrate.py:31-39`), independence is procedural (search-design.md:44-45). Rule 4: `cache_source_url` also accepted (`integrate.py:346`). "lines 208-209" -> "lines 208-210". "195 carry revision 0 or 2" -> 82 at revision 2 and 113 with no field (read as 0, line 348); recounted. `merged_from` rule stated (case-insensitive `scout`, else `redteam`, else other; recounted 92 / 32 / 15) with the 32-35 range. Correction note at the end |
| rev09-manuscript-proposals.md | m4, m7 | P1: "a link review recorded it as read in full (`access = full_text`) and supporting"; background named beside analogy. P2: "196 are indirect: 118 by analogy, 78 as background". Correction paragraph near the top |
| rev10-fidelity-and-oracles.md | m9, m10, m11 | 6.1 row "rev b methods" split into oracle (still missing) and product (present at main 74acb434b: Pratt, bootstrap HL, exact Wilcoxon-inverted HL, `bcaCi`, paired Newcombe). 6.2 brief-manifest row: status line (was open, now placed in READY E16 rev e). 6.6: dated status line (38e72d300, 48db4314e; eight of nine NS-10 placed, NS-10-2 waits for A5) and a correction note with the old 6.1 text; NS-10-1 product part narrowed |
| rev13-status-2026-12-09.md | m11 | Dated status lines in sections 3, 4 and 5: O5, O7, O8 closed in writing (4b1009bb1, 22:14), open O1-O4 and O6; PROT 15 replaced in protocol rev g; NS-13-1..7 placed. Correction note at the end |
| rev15-artifact-manifest.md | m11 | N1: "Gap found and closed (KIT A15, 38e72d300 and 48db4314e)" status line; N6: status line, NS-15-1..5 placed (E19, O21, O07 still open). Correction note at the end |

## Findings that differ from the red-team report or the brief

1. **Paired Newcombe is in the product at main.** The brief and red-team m9 say only paired Newcombe (method 10) is
   absent from the product. At main 74acb434b, `pairedRiskDifference` (`include/midigenesis/analysis/experiment_stats.h:216`;
   `src/analysis/experiment_stats_proportion.cpp:220-243`, method `newcombe_paired_score`, with the phi correction)
   exists, added in MG-900 (2d379d9dd, 2026-12-06). The product also has an exact Wilcoxon-inverted HL interval
   (`hlExactInterval`, header lines 166-167; `experiment_stats_paired.cpp:434`), which m9 lists as missing. What the
   product lacks is the "fewer than 20 non-zero differences" percentile fallback (`bcaCi` falls back only below 2 units)
   and an HL interval from normal-approximation ranks, if DES keeps that wording. At the pin f30c9b8d,
   `experiment_stats.h` does not exist, so none of these methods is in the pinned build. Header lines for Pratt and
   `bcaCi` are 145-155 and 268-270 at main, not 146-152 and 261-269 as the red team gives.
2. **m10 is already resolved.** READY rev e (38e72d300) names the brief-manifest check in E16; it was not there at
   e9ef97f94. The row is marked open-then-placed with a status line.
3. **m1 attribution.** "bindable 3 = P1 2 + MG-642 1; stage_refused 1 = MG-642" is the red team's reading. The totals
   (bindable 3, stage_refused 1 with a diagnostic, taxonomy:349-368) were checked; the per-source split is not in
   the taxonomy and is attributed to the red team in the text.
4. **x567_run.py** also changed after its run (4278ffabe). Its cited lines are re-cited at 5a8cd45f0, whose LF bytes
   match the artifact-manifest hash. The x8 hash matches CRLF bytes; the x567 hash matches LF bytes.

## Not fixed here

- Red-team m11's technical-report T12 citation (`rev13-reproduction-plan.md:90`) is in `technical-report.md`, which
  this pass may not edit; noted in the rev13 correction note.
- `docs/lab/paper/v2/reproduction-rules.md:75` (still says "blob" next to f3557d99, m11) is outside the eight files.
- rev16 open item 1 ("diagnostic P019") and the other rev16 content not named by the red team are unchanged.

## Correction (2026-12-10, rulings §36 and its update)

- Finding 1 (line 29) says `pairedRiskDifference` computes `newcombe_paired_score` "with the phi correction". That is
  wrong. At 74acb434b, src/analysis/experiment_stats_proportion.cpp line 234 sets
  `phi = (a * d - b * c) / sqrt(den)`: a plain phi with no continuity correction. That is Newcombe's method 8. The
  code calls it method 10, which uses the corrected numerator max(ad - bc - n/2, 0) when ad > bc (Newcombe 1998,
  p. 2639). The rest of finding 1 stands: a paired Newcombe function is in the product, but it is method 8. The
  method-10 function is MG-1129 (post-run sweep).
