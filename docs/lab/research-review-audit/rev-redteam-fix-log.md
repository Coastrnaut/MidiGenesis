# Red-team fix log (rev-tonight-redteam.md)

## A. Manuscript and technical report

Source: `docs/lab/research-review-audit/rev-tonight-redteam.md` (M1-M4, m7, m11). Code claims were checked with
`MSYS_NO_PATHCONV=1 git show <rev>:<path>` at the revisions named.

| Item | File and place | Change | Checked against |
|---|---|---|---|
| M1 | manuscript Figure 2 (request line) | "at most 4,096 output tokens" -> "with the provider's output token limit (4,096 if none is set)" | f30c9b8d: `src/orchestration/llm_song_plan.cpp:159` (`maxTokens > 0 ? maxTokens : kDefaultLlmPlanMaxTokens`), `include/midigenesis/orchestration/llm_song_plan.h:50` (4096), `src/gui/ai_connection.cpp:350-352` (studio passes `limits.maxOutputTokens`, MG-588), `src/gui/ai_song_flow.h:45` (0 = default) |
| M1 | technical report Table T13 row 2 | "max tokens (default 4,096 ...)" -> the caller's limit; the studio passes the provider's derived output limit; 4,096 only when the caller passes 0; `provider.h:58-65` kept as the struct location | same as above; `include/midigenesis/ai/provider.h:58-65` is `StructuredRequest` (its own member default is 1024, so the old "default 4,096" pointed at the wrong default) |
| M2 | manuscript Figure 2 (brief line) | "optional genre, key, tempo (integer BPM), metre" -> optional genre, mood, key, target seconds, instruments, constraints; tempo (integer BPM, default 120) and metre (default 4/4) always sent. Bracket column kept at 74 | f30c9b8d: `include/midigenesis/orchestration/plan_editing.h:48-49` (`tempoBpm = 120`, metre 4/4); `src/orchestration/plan_editing.cpp:427-449` (`planBriefText`; lines 438-439 always write Tempo and Metre). The red team's paths were right apart from the folder (`orchestration/`). The prose-tempo fix 08892d1e8 is after the pin (f30c9b8d is its ancestor) |
| M2 | technical report Table T13 row 1 | tempo and metre now "(default 120) ... (default 4/4) are always written into the request text", citing `plan_editing.cpp:438-439` | as above; `plan_editing.h:35` is `kMaxPlanFieldBytes = 64` |
| M3 | technical report T13 intro and row 9 | No sentence in either file said the X8/X5-X7/X12 scripts did not change after the runs. Added a provenance note: row 9 harness lines are at f35e7e9c5, whose CRLF sha256 equals `d666df97...` (`exp/x8-results.json:2930`); x8_run.py changed at 1dd8a5a2c (prompts path), d2ffc2471 and 7dbbb02ed (a comment), 4fdf5fee3 (RP-185 log renaming and song keeping) after 826ebb787 (2026-12-03 18:58). Re-cited row 9: `x8_run.py:39-54` -> `35-51`; `181-185` -> `166-170`; `66, 99` -> `62-65` (binary mismatch stops) and `95` (plan hash recorded per row); `45-47` -> `41-44` (600 s timeout recorded) | `git show f35e7e9c5:docs/lab/paper/exp/x8_run.py` read line by line; sha256 of its CRLF bytes = d666df97e016...; diffs of the four later commits read |
| M4 | manuscript Section 5.8 text and Table 7 | "The 37 / 9 split and the 9 codes are in the committed error taxonomy" -> "The 37 / 9 split is in the committed error taxonomy; the 9 codes are derived from the committed error taxonomy and the P1 results (REV-04 section 3a)". Table 7 source cells of the syntax, unknown-name and other-checks rows -> "derived from the committed error taxonomy and the P1 results"; the 37-row cell kept | rev04-x8-disclosure.md row 4 (split C, codes D, section 3a); red team M4 keeps the split as committed (taxonomy:375-379) |
| m7 | manuscript Section 1 (line 91) | "(196) bear on their reason only by analogy" -> "(196) are indirect: 118 by analogy, 78 as background" | rev09-evidence-separation.md:14 |
| m11 | technical report Table T12 (Git blob id row) | Dropped `rev13-reproduction-plan.md:90` as a mislabel; `paper/v2/reproduction-rules.md:75` cited as still carrying "blob sha256 f3557d99..."; noted the rev13 line was corrected at e1a3f60dc | line 90 of rev13 at HEAD reads "file sha256 f3557d99... of the LF bytes, Git blob 874881e3"; reproduction-rules.md:75 still says "blob sha256" |

Skipped or not found:
- M3 "scripts did not change" sentence: not present in the manuscript or technical report (the claim was in rev16 only).
- Manuscript lines 233 and 387 ("optional structured fields") do not name tempo or metre and were left.
- Not changed, for a later pass: technical report `exp/x12_run.py:57` (metre scoring) is a HEAD line number; the
  first committed version (1420d236b) has it at line 52, and x12_run.py changed after its run (1c60a74f1, ac51a874e,
  RP-185 song keeping). The run-time version was not established here.

Constraints after the edits: manuscript.md all CRLF (1526 of 1526 line ends), one "## 5. Results", 0 `r6:`, 0 `<!--`,
0 `[@`, doi: 73, arXiv: 85. technical-report.md LF (0 CR).
