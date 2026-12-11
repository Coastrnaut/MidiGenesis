# RP join and completeness check (Codex 11.7.69 item 2)

Date: 2026-12-11, research/paper worktree. Static read only, nothing committed.

Inputs:
- research: merged/c-subtypes.tsv (1,879 rows), merged/rp-mapping.tsv;
- engineering and Codex: origin/review/discovery claude-c-subtypes-001.tsv (620 rows: 535 findings, 84 residuals, 1 seal), merged/rp-mapping-eng.tsv and rp-mapping-eng-addendum-67.tsv;
- docs/lab/paper/findings/*.tsv (65 tables after the gap fix: 20 RP-239..258 tables and 45 addenda tables, 1,929 rows; first pass 59 tables, 1,894 rows);
- docs/lab/paper/ledger.json (252 records).

Row-level result: merged/rp-join-check.tsv. Its columns are key, source, rp, status, findings_at and section.

## Task 1: two-way join (updated after the gap fix)

| Source set | Listed rows | Distinct rows | Linked to a findings row and an RP in the ledger | Not linked |
|---|---|---|---|---|
| research c-research | 451 | 451 | 451 | 0 |
| research c-none | 951 | 944 | 951 (7 as `:copy2`) | 0 |
| research c-theme residuals coded `c` | 22 (21 rows) | 22 | 22 (added) | 0 |
| research c-theme residuals coded `b:RP-NNN` | 13 (11 rows) | 13 | 13 (added as addenda) | 0 |
| eng/Codex c-research | 269 | 269 | 269 | 0 |
| eng/Codex c-none | 223 | 223 | 223 | 0 |
| eng/Codex residuals with a `c` or `r` destination | 15 | 15 | 9 covered through the research row they quote (all in RP-253) | 6 (engineering's) |
| **Total** | **1,944** | **1,937** | **1,929 findings rows (1,922 distinct), plus 9 covered** | **6** |

- **Links:** every one of the 1,929 findings rows has exactly one source key: 1,437 research (1,430 distinct) and 492 eng/Codex.
  - This includes 155 addenda rows in 45 addenda tables: 142 from the first pass and the 13 `b:RP` residuals. The 22 `c` residuals went into the question and folder tables.
  - All RP ids are in ledger.json, and each link's RP equals the RP in rp-mapping.tsv or rp-mapping-eng(+addendum-67).tsv.
  - For the 112 RP-routed c-research rows the RP also equals the one the route cites (0 mismatches), and for the 13 `b:RP` residuals it equals the residual's code.
- **Duplicates:**
  - No key appears in two findings tables or twice in one table.
  - Seven research ids are listed twice in c-subtypes.tsv, from two slices each: R-IDEA-4174, 6213, 7615, 7618, 8000, 8059 and 8060.
  - Their second findings row is kept as `<key>:copy2`, and its rationale now says "duplicate listing in c-subtypes.tsv; counted once".
  - Counts: 1,402 research c-research and c-none rows listed, 1,395 distinct. Across all findings rows, 1,929 listed and 1,922 distinct.
- **Orphans:**
  - No findings row lacks a source key.
  - No RP id is missing from the ledger.
  - No rp-mapping key lacks a source row.
  - The only orphans left are the 6 eng residuals below, which are engineering's to place.
- **The 22 research c-theme residuals coded `c` (added):** row_key `<path>:<lines>:research:<id>:res<N>`, subtype `c-theme-residual`, all 10 columns filled.
  - RP-250: R-IDEA-0047#1, 41308#2, 41689#2 (owner) and 31416#1 (owner).
  - RP-257: 43950#1, 13023#1, 6498#1 (owner) and 11945#1 (owner).
  - RP-244: 41349#2, 41669#2 and 42315#2.
  - RP-245: 41354#3.
  - RP-243: 31440#1, 6219#1 and 6267#1 (all owner).
  - RP-246: 31463#1 (owner).
  - RP-242: 31508#1 (owner).
  - RP-248: 6500#2.
  - RP-247: 7077#1, 7077#2, 7588#1 and 7593#1 (all owner).
  - The 13 owner-only checks and decisions have reopen_if "owner decision".
  - R-IDEA-6309 and R-IDEA-7587 keep a first-pass `=> c` in the route column, but their current residuals are coded `b:MG-865` and `b:MG-963`. They are not counted.
- **The 13 `b:RP-NNN` residuals (added as addenda):**
  - RP-227: 44019#1.
  - RP-189: 31415#1.
  - RP-225: 32297#1 and 6509#1.
  - RP-194: 32297#2.
  - RP-207: 7244#1 and 7245#1.
  - RP-031: 7298#1.
  - RP-224: 7298#2.
  - RP-188: 7300#1.
  - RP-219: 7671#1.
  - RP-206: 13018#1.
  - RP-232: 13020#1.
  - New addenda files: RP-194, RP-206, RP-224, RP-225, RP-227 and RP-232.
- **Eng/Codex residuals with no findings row (engineering's):**
  - RS-045 quotes R-IDEA-30321, which is c-theme on the research side, so it is not covered.
  - RS-068: estimator accuracy and drum energy range.
  - RS-071: preserving an imperfect fragment.
  - RS-072: novice choice overload, owner rule.
  - RS-073: scope and visibility across workspace levels.
  - RS-083: reports separate eligibility, edit and judgement.
  - All six have an empty reopen_if and destination_pending in the receipt.

### Codex wave 018 onward (separate section)

No source or findings row is from wave 018 or later. claude-c-subtypes-001.tsv ends at CS-0535 (the seal row), and review/discovery, fetched 2026-12-11, holds crosswalks only up to codex-016-017. The receipt file is unchanged since a3583aa1d. This section is empty until Claude covers wave 018.

## Task 2: completeness

The check before the fix covered 1,894 rows:
- (a) a further-analysis question was retrievable for 1,752 rows, from the "Research question" and "Further analysis" text in the descriptions of RP-239..258. It was missing for the 142 addenda rows, because the older RP records (RP-001..RP-236) have no question text.
- (b) a disposition-changing observation was stated in no row and in no RP description. Acceptance lists only the three end states. reopen_if names a trigger event, not the result that would change the disposition. So (b) was missing for all 1,894 rows.
- (c) reopen_if was present in all 1,894 rows, as were summary and rationale.

So 1,894 rows lacked at least one of the three before the fix.

**Fix (mechanical):** every table gets column 9 `analysis_question` and column 10 `would_change_if`. Columns 1-8 are byte-unchanged.
- `analysis_question`:
  - RP-239..258 rows: the RP's research question plus a row question. For c-research rows the row question applies the RP's further analysis to the summary. For c-none rows it asks whether the summary still holds against the cited lines, the run evidence and current records.
  - Addenda rows: "Within RP-NNN (title): does RP-NNN's recorded work settle ...?"
  - For the 67 Codex wave 016/017 rows whose summary is only a crosswalk pointer ("CX016-0195 (claude-ledger-crosswalk...)"), the question uses the acceptance_to_cover text of that crosswalk row.
- `would_change_if`: one rule per rationale category, filled per row with the row's own RP or MG id where the category names one. For example:
  - "Already ledgered as MG-x" becomes "MG-x is withdrawn, fails or does not cover the row".
  - "Route already cites RP-x" becomes "RP-x's result leaves the row uncovered or contradicts it".
  - Metric-validity, literature, matched-run, listening, statistics, records, copy/licence, offline-privacy, Done, Superseded, Decision record, Partly done and funding each get their own rule.
  - No row needed the generic fallback.
- After the fix, 0 rows lack (a), (b) or (c). The 35 residual rows added later were written with all 10 columns.
- **Open:** the 67 pointer-only summaries in column 5 still carry no content. Column 5 was left unchanged on purpose.

**Source spot check:** one row per findings table (59) and one per c-none folder group (20) was checked against its cited lines, opened in the working tree or on review/discovery for eng paths. One random row was taken per table or group, preferring citations of 12 lines or fewer.
- Results: 67 match, 7 partial, 4 line drift or wrong anchor, 1 not checkable (the owner folder, which the brief bars).
- Partial:
  - RP-025: the range holds the RP-025 record, and the "open before citing" list sits elsewhere.
  - RP-190 / R-IDEA-10436: a multi-source row whose findings row keeps only its first source, and the silent-span rule is in part-1-design-v6.5.md:91, not in v6.3-changes.md:11.
  - RP-251: the cited evidence supports a derived proposal.
  - RP-236 / CS-0515 and RP-246 / CS-0498: the summary is a crosswalk pointer only.
  - DR docs/lab/paper: the deviation-log line motivates the proposed test.
  - DR docs/lab/songs: build.py:1 anchors a whole-lab summary.
- Line drift or wrong anchor:
  - RP-189 / R-IDEA-13022: cited 187, content at 186.
  - RP-255 / R-IDEA-43637: cited 102, content at 104.
  - DR docs/lab/round6 / R-IDEA-31657: cited experiments-r6.md:23, content at 22.
  - DR research-review-audit / R-IDEA-11618: the "line" 6 is a section number (6.5), so it points at a blank line, and the content is in rev14-new-study-protocol-draft.md:333-336.
  - These are anchor errors. The summaries are right.
- Corrected anchors for R-IDEA-13022, 43637, 31657, 11618 and 10436, with evidence, are in merged/anchor-corrections.tsv. ideas.tsv and findings columns 3-4 are not edited.

## Task 3: inferred c-subtypes

No provenance column exists:
- c-subtypes.tsv, c-subtypes.md and the scratchpad first pass (outNN.tsv, out02.v1.bak, outNN.v2.tsv, cpNN.txt, bN.txt, crows.tsv) record neither "inferred" nor "read from lines" per row.
- The brief told the slice agents to decide "from summary AND detail" and said they "do not need to open repo files at all". Strictly, then, all 1,879 subtypes come from the inventory text, not from cited lines.
- The v1 to v2 amendment changed routes and residuals only. Subtypes in out02.v1.bak and out02.tsv are identical, 0 of 316 changed.

merged/c-subtypes-inferred.tsv lists the 67 rows whose inventory basis was itself inferred or unread. This matches Codex's "about 60". The three heuristics do not overlap:
- **H1 (26 rows):** the inventory evidence type is inference: "inference", "inference from code" or "observed result plus inference".
- **H2 (21 rows):** the evidence or detail says "not verified", "gap not verified", "not located" or "unverified".
- **H3 (20 rows):** the cited source has no line numbers (13), or its "line" is a section number such as `:6.5` (7).

By subtype: 34 c-theme, 18 c-research, 15 c-none.

One more check, outside this list: 236 rows of slice02 were joined to their ids by row position (j.sh with b1-b3 and b6-b8), not by id. Of the 124 non-none rows, 110 share words with their summary. The other 14 are theme rows routed to broad RPs (RP-030, RP-218, RP-222) and are aligned, so no misalignment was found.
