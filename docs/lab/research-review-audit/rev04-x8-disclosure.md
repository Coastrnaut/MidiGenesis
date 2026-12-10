# REV-04: X8 numbers after the loss of the raw MG-286 record

Date: 2026-12-09. Status (22:10 EST): final. Most of section 4 is already in the working manuscript (section 4
gives the state per item). The remaining changes are in `rev04-manuscript-proposals.md` as exact old -> new text.
REV-04 closes when the manuscript owner applies them (or a shorter form) and the lead updates the REV-04 row in
`rev18-reconciliation.md`. The 48 / 77 / 58 split stays a stated limitation: it cannot be re-verified.
Class: Limitation (governing decision G1). Nothing here changes a recorded result, a registration or a frozen file.

Read for this note:
- `rev18-reconciliation.md` (REV-04 row, requests 1.2-3 and 5.4-b);
- the REV-04 first pass, commit 5a561c6e2 (`docs/lab/research-review.md`, section 10B);
- `docs/lab/round7/x38-verification-2026-12-08.md`;
- `docs/lab/paper/deviations.md` items 22-25;
- `docs/lab/paper/manuscript.md`, read only (X8 passages);
- the committed result files `docs/lab/paper/exp/x8-results.json`,
  `docs/lab/engineering/rounds/round6/results/corpus-census.json` and `.../results/mgl-error-taxonomy.json`;
- the committed audit records that recomputed X8 figures from the raw file before the loss
  (`docs/lab/paper/archive/review-wave2/fact-audit-A.json`, `fact-audit-D.json`,
  `docs/lab/paper/evidence/literature/review-round15-stats.json`).

No raw file was opened: the MG-286 record is gone from disk (deviation 23).

Manuscript line numbers are as read at 19:07 EST on 2026-12-09. Another agent is editing the file, so the lines move.
Each row also gives an anchor phrase to search for.

## 1. Verification classes

- **C (committed record).** The number is written in a committed, machine-generated result file. Two separate
  readers agree on the shared counts: the X8 scripts (run 2026-12-03) and the corpus loader census (a77af7308,
  2026-12-04). The numbers cannot be recomputed now, because the inputs are gone. The committed hashes would verify
  a restore: 187 per-file input hashes in `x8-results.json` (manifest, from line 2729) and the per-source
  `files_sha256` in the census (MG-286 Claude line 299, Qwen line 322).
- **D (derived).** Arithmetic on class C numbers. Checkable now.
- **G (git).** Comes from committed source code or git history. Re-verifiable now.
- **R (raw only).** Read from the raw `cells.jsonl` or `real-run-meta.json` and written into prose. No committed
  machine-generated file holds it. Committed audit notes recomputed some of these before the loss; they show the
  records agree, not that the number can be re-checked. **Not re-verifiable after the 2026-12-07 loss.**
- **P (proxy re-run).** Parser-only proxies that need only the committed prompts and the pinned binary. Re-runnable if
  the pinned `midigenesis.exe` (hash d5590d71...f67b7, manifest) is kept. Not re-run for this note.

## 2. Every X8 number in the manuscript

| # | Number | Manuscript (line, anchor) | Committed source | Class |
|---|---|---|---|---|
| 1 | 229 recorded cells; 56 / 55 / 59 / 59 by arm; all keys unique | 582 "Accepted plans exist for 183"; 2131 "Inputs per arm"; 30, 674, 1016 | x8-results.json:6,12,18,24 (`recorded_cells`), :2947 (`cells: 229, unique: 229`); census:122 (by arm) | C |
| 2 | 183 accepted; 54 / 55 / 46 / 28 | 102, 582, 623, 674, 1016, 2131 | x8-results.json:2-27 (`recorded_ok`, `plan_files`); census:7-15 (`accepted_plans`, total 183) | C |
| 3 | 46 failed: 2 Claude, 44 Qwen | 583 "the 2 Claude and 44 Qwen" | D from rows 1-2; census:25 (`status_failed: 46`) | C, D |
| 4 | 46 = 37 without diagnostics + 9 with (4 syntax, 3 unknown names, 2 other) | 583 "Of these 46, 37" | taxonomy:375-379 (`unbindable:status_failed` 9 / 37); taxonomy:404-413 (MG-286 with diagnostics: 2 Claude, 7 Qwen); the codes of the 9 by elimination, section 3a | C (split), D (codes) |
| 5 | The 37 failed "on the output budget or the tool protocol"; the 4 syntax failures came "after truncated earlier turns" | 583-584 | Not in a committed result file. The reason words come from the raw error strings (taxonomy:457 counts 38 uncoded strings across all sources, without classes). That all 9 coded failures came at a repair turn is committed (section 3a); "truncated" is not | R |
| 6 | Grammar-constrained decoding: at most 4, or 7 | 586 "Grammar-constrained decoding" | D from row 4 | D |
| 7 | 48 / 77 / 58 by repair turns | 587 "Of the 183, 48 were"; 2143-2144; 30, 674, 1016 (the 58) | None. Recomputed from raw cells before the loss: fact-audit-A.json:86, fact-audit-D.json:877, review-round15-stats.json:157 | R |
| 8 | By arm 0 / 14 / 6 / 28 without repair; 42 Claude direct and 16 Qwen direct after two; full split 0/12/42, 14/41/0, 6/24/16, 28/0/0 | 588; 2143-2144 | As row 7 (fact-audit-D.json:877) | R |
| 9 | Tool calls: all 28 Qwen-tools plans and 6 of 14 Claude-tools zero-repair plans | 588; 2143-2144 | As row 7 (fact-audit-C.json:696, fact-audit-D.json:877) | R |
| 10 | 125 of 183 accepted within one repair turn | 883 "125 of 183 accepted within"; 2144 | D from row 7, so it inherits R | R |
| 11 | Harness allowed two repair turns (`maxRepairs = 2`; run meta `"repairs": 2`) | 579-580, 2131-2141 | The loop code at d1a4b24a (`bench::generateRealArm`) is in git. The run-meta value is raw; its file hash is in census `metadata_files` | G (code), R (meta value) |
| 12 | Product allows one repair turn (`kMaxLlmPlanRepairTurns = 1`) | 580, 2141 | `include/midigenesis/orchestration/llm_song_plan.h` at f30c9b8d | G |
| 13 | Every plan file matched its recorded hash (183 / 183) | 589 | x8-results.json:2-27 (`plan_sha256_matches_record`); census:28 (`hash_mismatches: []`) | C |
| 14 | 176 scored plans (seeds 2026 and 7: 28+26, 30+25, 23+19, 13+12); 7 seed-99 plans (4 + 3) in other measures only | 33, 590, 654, 676; 2131 (seed 99) | x8-results.json m5 `per_arm` (from line 1649); seed-99 counts from the input file names in the manifest | C, D |
| 15 | Seed 7 has 25-26 prompts | 590 | x8-results.json m5 `per_arm` (cells 26 / 25 / 25 / 25) | C |
| 16 | 1,036 commands, 26 s, 0 non-zero exits, 0 provider calls, 187 inputs hashed | 434, 606, 1051, 2123 | x8-results.json:2722-2729, :2919, :2923 | C |
| 17 | Table 6: valid and compile 183; byte-identical rerun 183; roundtrip identical 181 (minimum 0.989); census 181 direct + 2 via version-1 re-encoding | 610-623 | x8-results.json:28-160 (m1-m4) | C |
| 18 | 8 note events lost in 2 overlap plans, 0 added | 628-630, 2176 | x8-results.json:143 | C |
| 19 | 79 plans with unrealised constructs (38 / 23 / 5 / 13) | 633 "In 79 of 183"; 986 | x8-results.json:38,51,64,77 | C |
| 20 | Table 7 and Table G8a (realised / cells, key and tempo PP and ITT, metre) | 640-652; G.8 | x8-results.json m5 `per_arm` (from line 1649) | C |
| 21 | P-text 20/30 key, 1/30 tempo; P-hint 20/30 key, 30/30 tempo; parser read the key in 18 of 30 | 650-652, 662 | x8-results.json m5 `per_arm`, :1943 (`proxy_key_misses_seed2026`), bare-tonic hits | C, P |
| 22 | Key b = 10, 10, 7, 4 and c = 0; exploratory p values | 658-660; G.8 | x8-results.json:252 | C |
| 23 | Declared-scale share 0.98-1.00; 2 of 45 Qwen direct below 0.8; P-text 0.98 | 663-666 | x8-results.json:208 | C |
| 24 | Construct counts (measure 6), median 5 sections and 5 tracks, themes in 17-54 plans | 668-671; Table G8c | x8-results.json:2238 | C |
| 25 | Code distance: 315 commits, 10 files, +164/-19, three commits | 548-552; 2159 | git (`git diff --stat d1a4b24a f30c9b8d`, ids re-pointed in RP-187) | G |
| 26 | Generation timestamps (Claude first request 21:43:34 UTC; Qwen 11:37-18:08 UTC) | 2149 | Read from the raw cells and wire logs | R |
| 27 | Same-team repetition reproduced both result files byte for byte | 608, 1051 | Research ledger outcome only; the working note is not in the repository | Neither re-runnable nor committed as a log |

Summary:
- 19 rows rest on committed result files or git (C, D, G, P). The shared counts agree across two readers. None of
  the C rows can be recomputed from inputs now, but every input hash is committed.
- 6 rows rest on the raw record only (R): the repair-turn split and its arm split (rows 7, 8), the tool-call counts
  (row 9), the 125 derived from them (row 10), the failure-reason words (row 5) and the generation timestamps
  (row 26). Row 11 is mixed: the run-meta value `"repairs": 2` is raw, but the code that sets it is in git.
- 1 row (27) is a recorded outcome with no committed log.

## 3. The denominator flow (final)

Arms in the order Claude direct / Claude tools / Qwen direct / Qwen tools. File abbreviations: x8 =
`docs/lab/paper/exp/x8-results.json`; census = `.../round6/results/corpus-census.json`; taxonomy =
`.../round6/results/mgl-error-taxonomy.json`; p1 = `docs/lab/p1/RESULTS.md`.

| Step | All | By arm | Source (file:line) | Class |
|---|---|---|---|---|
| Recorded cells (one model answer each) | 229 | 56 / 55 / 59 / 59 | x8:6,12,18,24; x8:2947 (229 unique keys) | C |
| Failed, no plan | 46 | 2 / 0 / 13 / 31 | recorded minus accepted (x8:6-25); census:25 (`status_failed` 46) | C, D |
| - with no compiler diagnostic | 37 | 0 / 0 / 37 across the two Qwen arms | taxonomy:375-379 (37); Claude 0 is derived: both Claude failures carry a diagnostic (taxonomy:404-408) | C, D |
| - ended on a compiler diagnostic | 9 | 2 / 0 / 7 across the two Qwen arms | taxonomy:375-379 (9); taxonomy:404-413 (2 Claude, 7 Qwen) | C |
| -- syntax (`mgl.parse.*`) | 4 | 0 / 0 / 4 Qwen | taxonomy:91-131 | C, D (section 3a) |
| -- unknown names (engine, parameter, instrument) | 3 | 0 / 0 / 3 Qwen | taxonomy:49-66, 177-215 | D (section 3a) |
| -- other checks (`mgl.compile.engine_failed`, `mgl.patch.overlap`) | 2 | 2 / 0 / 0 / 0 | taxonomy:68-87, 135-152 | C, D |
| Accepted (conditioned on the earlier build's acceptance, after up to two repair turns) | 183 | 54 / 55 / 46 / 28 | x8:7,13,19,25 (`recorded_ok`); census:7-15 | C |
| - accepted with no repair turn | 48 | 0 / 14 / 6 / 28 | lost raw record only; fact-audit-D.json:877 | R |
| - after one repair turn | 77 | 12 / 41 / 24 / 0 | as above | R |
| - after two repair turns (beyond the product's limit) | 58 | 42 / 0 / 16 / 0 | as above | R |
| Scored in measure 5 (seeds 2026 and 7) | 176 | 54 / 55 / 42 / 25 | x8 m5 `realised`: 28+26, 30+25, 23+19, 13+12 (x8:1776, 1798, 1820, 1842, 1864, 1886, 1908, 1930) | C |
| Seed 99, measures 1-4 and 6 only | 7 | 0 / 0 / 4 / 3 | 183 - 176 by arm; manifest file names | C, D |

The per-arm split of the 37 and of the 7 Qwen coded failures between Qwen direct and Qwen tools is not in a committed
file: the taxonomy splits by source (`mg286-qwen` covers both Qwen arms), not by arm.

Checks done for this note (all arithmetic on the cited values):
- 56 + 55 + 59 + 59 = 229; 54 + 55 + 46 + 28 = 183; 229 - 183 = 46; 2 + 0 + 13 + 31 = 46.
- 37 + 9 = 46; the census (46) and the taxonomy (37 + 9) agree.
- Claude failed 2, both with a diagnostic, so all 37 without a diagnostic are Qwen: 44 - 7 = 37.
- 4 + 3 + 2 = 9.
- 176 + 7 = 183; per arm 54 - 54, 55 - 55, 46 - 42 = 4, 28 - 25 = 3.
- 48 + 77 + 58 = 183, and each arm's 0 / 1 / 2 split sums to its accepted count (0+12+42 = 54, 14+41+0 = 55,
  6+24+16 = 46, 28+0+0 = 28). This only shows that the raw-derived figures are consistent with the committed accepted
  counts. It does not re-verify them.

What is not verifiable: the split of the 183 into repair turns exists only in the lost record. So do the tool-call
counts, the reason words for the 37 and the word "truncated" for the 4 syntax failures.

## 3a. Failure classes of the 46

The committed taxonomy gives the 37 / 9 split for the X8 failed cells (taxonomy:375-379) and the MG-286 records with
a diagnostic by source: 2 Claude, 7 Qwen (taxonomy:404-413). Its code table pools all sources and does not split codes
by source. The codes of the 9 X8 failures follow by elimination:

- Qwen side. Codes seen at a repair turn from the local provider: `mgl.parse.expected` 1 and
  `mgl.parse.unexpected_token` 3 (taxonomy:91-131), `mgl.sem.unknown_engine` 1 and `mgl.sem.unknown_param` 1
  (taxonomy:177-215), `mgl.arr.unknown_instrument` 1 (taxonomy:49-66), `mgl.sem.duplicate_name` 1 attempt with 7
  occurrences (taxonomy:156-173) and `mgl.arr.too_many_tracks` 1 (taxonomy:30-45). That is 9 local attempts, equal to
  the local provider's 9 records with a diagnostic (taxonomy:387-391). Two belong to pilot P1, not X8:
  `duplicate_name` x7 is Q1 and `too_many_tracks` is Q3 (p1:14, p1:16). The 7 left are X8's Qwen failures: 4 syntax and
  3 unknown names (an engine, a parameter and an instrument).
- Claude side. The two Claude X8 failures are both in Claude direct (Claude tools failed none, x8:12-13). The codes
  recorded at a repair turn for Claude are `mgl.compile.engine_failed` 1 (taxonomy:68-87) and `mgl.patch.overlap` 1
  (taxonomy:135-152): the "engine precondition after validation" and the "patch overlap" of the manuscript.
  `lint.range.role_gate` (taxonomy:4-26) is not an X8 failure. (Corrected 2026-12-09, see the correction note at the
  end.) The taxonomy does not say which of its two attempts was removed (first claude 1, repair unrecorded 1, removed 1,
  `no_next_turn` 1), so counts alone do not exclude it. Three other facts do: only stage records can have a next turn,
  while cell and call records keep `next` null (`attemptsOf`, `src/analysis/corpus_taxonomy.cpp:202-261`; `next` is set
  only for stage records, line 248), so the removed attempt is a stage record, not an X8 cell; the code is a lint-stage
  code (`"stage": "lint"`, locators 31:1 and 33:1, taxonomy:4-26); and the X8 harness repairs a first-turn diagnostic
  (`src/evolution/comparative_benchmark.cpp:529-569` at d1a4b24a), so an X8 failure ends at a repair turn.
- Turn. Each of these 7 codes has an empty `first` field and a `repair` count (taxonomy:72-215). So all 9 coded X8
  failures came at a repair turn, none on the first turn. (For cell records "no next turn" holds by construction,
  since their `next` is always null, so `no_next_turn` adds no evidence here.)
- Unstated step, now stated: the 9 `status_failed` records with a diagnostic are exactly the 9 MG-286 ones. P1 rows are
  graded `bindable` (`corpus_taxonomy.cpp:189-190`), and `status_failed` is set from an MG-286 LLM-arm cell's status
  (`src/analysis/corpus.cpp:378-390`; record ids `cell:MG-286:...`, line 366). The only other `status_` reason is a
  client session's error subtype (line 529). The other 4 records with a diagnostic (bindable 3, stage_refused 1;
  taxonomy:349-368) are therefore not X8 cells: bindable 3 = P1 2 + MG-642 1 and stage_refused 1 = MG-642, as the red
  team reads them (rev-tonight-redteam.md, "Checks asked for"). Both files
  are cited at main 74acb434b; `corpus_taxonomy.cpp` does not exist at the pin f30c9b8d.

Limits of this derivation:
- It assumes that each code attempt is one record, as the totals agree: 13 attempts in the code table and 13 records
  with a diagnostic (taxonomy:381-396: Claude 3, local 9, unrecorded 1). The taxonomy includes the P1 refusal rows
  by design (taxonomy:2).
- The three names were read from the code names only. The manuscript says "the engine and theme names enumerated in
  the grammar". The committed codes name an engine, a parameter and an instrument, not a theme. Proposal M2 rewords it.
- Why the 37 failed ("the output budget or the tool protocol") and that the 4 syntax failures followed "truncated
  earlier turns" come only from the lost error strings (class R).

## 3b. The repair-turn difference (harness vs product)

| | X8 harness (MG-286 `real_validation bench`) | Product |
|---|---|---|
| Repair turns allowed | 2 (`maxRepairs = 2`, loop at d1a4b24a; run meta `"repairs": 2`, raw) | 1 (`kMaxLlmPlanRepairTurns = 1`, `include/midigenesis/orchestration/llm_song_plan.h` at f30c9b8d) |
| Repair content | full diagnostics with hints | diagnostic codes and locations only, without the rejected plan (`llm_song_plan.cpp:155-166` at f30c9b8d, as cited in the manuscript Section 5.8) |
| Accepted with 0 / 1 / 2 turns | 48 / 77 / 58 (raw only) | not measured |

Consequences for the text:
- The 58 accepted after two turns would have been refused by the product's turn limit.
- The 77 accepted after one turn were within the product's turn limit, but not under its repair content. They do not
  estimate what the product would accept. Nor do the 125 (48 + 77) accepted within one turn.
- X8 is conditioned on the harness's acceptance. It measures what the pinned build does with accepted plans, not an
  acceptance rate of the product or the models.

These three points are in the working manuscript (Section 5.8 inputs, Table 7, Section 9 item 4), except the second
for the 77 row of Table 7, which proposal M1 adds.

## 4. Proposed disclosure text (for the manuscript owner; not applied here)

Proposed text only. Another agent owns `manuscript.md`.

State in the working manuscript (uncommitted edits, read 22:07 EST on 2026-12-09; lines as then):

| Item | State | Where |
|---|---|---|
| 4a raw-record sentence | in | ms:647-651 "These repair-turn counts and the tool-call counts" |
| 4b flow table | in, as Table 7, more detailed | ms:657-668; source cell of the "Failed" row and the 77 row need fixing: proposal M1 |
| 4c failure sentence | in | ms:641-643; names and per-provider basis: proposal M2 |
| 4d marks on the 58 | in (abstract: optional proposal M5) | Abstract ms:39 "(Section 5.8)"; Scope ms:757; Conclusion ms:892 |
| 4e "Repair content" threat item | item no longer in the manuscript; Section 7.2 C06 says "counts from the lost raw record" instead | ms:956-958 |
| 4f Appendix G.8 | Appendix G.8 is no longer in the manuscript | none |
| 4g reproducibility statement | in | ms:1250-1254 |
| 4h Limitations item | in, as item 17 | ms:1103-1106; "the 125" is not defined elsewhere now: proposal M4 |
| 4i X38 paragraph | in | ms:670-673 |
| Section 7.2 C01 failure sentence | not aligned with Section 5.8 | ms:924-926: proposal M3 |

The original drafts follow for the record.

**4a. Section 5.8, after "77 after one and 58 after two (42 Claude direct, 16 Qwen direct)."**

> These repair-turn counts and the tool-call counts were read from the raw MG-286 cell file on 2026-12-03. The raw
> MG-286 record was found missing from disk on 2026-12-07 (deviation 23). No committed result file holds these counts,
> so they can no longer be re-verified. The other X8 counts are kept in committed result files (`exp/x8-results.json`
> and the corpus census). Those cannot be recomputed either, because their inputs are gone. Their 187 input hashes are
> committed and would verify a restore.

**4b. Section 5.8, a flow table after the paragraph on inputs (answers request 1.2-3).**

> **Table 5a.** X8 denominators.
>
> | Step | Count | Source |
> |---|---|---|
> | Recorded cells | 229 | committed results |
> | Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed results |
> | Accepted (0, 1 or 2 repair turns: 48, 77, 58) | 183 | committed results; the split from the lost raw record only |
> | Scored for stated attributes (seeds 2026 and 7) | 176 | committed results |
> | Seed 99, measures 1-4 and 6 only | 7 | committed results |

**4c. Section 5.8, the failure sentence.** Replace "37 failed on the output budget or the tool protocol" with:

> 37 failed with no compiler diagnostic (by their error strings, on the output budget or the tool protocol; those
> strings were in the lost raw record)

**4d. Scope of X8 (anchor "183 of 229 cells, 58 after"), Abstract (anchor "58 needed a second
validator-guided") and Conclusion (anchor "of 229 recorded cells, 58 after").** Add after the 58, in each place:

> (a count from the raw record, which was lost and cannot be re-checked)

If the abstract has no room, add it in Section 5.8 and the Scope paragraph only, and mark the abstract's 58 with
"(Section 5.8)".

**4e. Threats to validity, "Repair content" item (anchor "125 of 183 accepted within").** Replace "so the 125 of
183 accepted within one repair turn do not estimate the product" with:

> so the 125 of 183 accepted within one repair turn do not estimate the product; that count also rests on the lost
> raw record

**4f. Appendix G.8, first paragraph (anchor "except the repair-turn and code-distance").** Add after "(post hoc,
pass 3)":

> The repair-turn paragraph, the tool-call counts and the generation timestamps cannot be re-verified: their source
> files were lost (deviation 23). The code-distance paragraph comes from git and can still be checked.

**4g. Reproducibility statement (anchor "X8's 187").** Replace "`x8_run.py` and `x8_analyze.py` regenerate its
results" with:

> `x8_run.py` and `x8_analyze.py` regenerated its results until the inputs were lost (deviation 23); the hashes remain
> and would verify a restore

**4h. Section 9, Limitations list, a new item.**

> **The X8 inputs are lost.** The raw MG-286 record, from which X8's plans came, was found missing on 2026-12-07. X8's
> committed counts stand as recorded but cannot be recomputed. The repair-turn split (48, 77, 58), the tool-call
> counts and the 125 within one turn came only from the raw file and cannot be re-verified. A regenerated corpus
> (X38) is a new sample, not a restore (Section 5.8, deviations 23-25).

**4i. Section 5.8, where the regenerated corpus is first named.**

> A regenerated corpus (X38, deviations 23-25) reran the same prompts, settings, seeds and turn structure on two later
> builds. It is a new sample, not the record: its plans have new bytes and hashes, and the Claude tools arm covers
> seed 7 only. Figures measured on it are reported beside the originals and labelled as a new sample. They neither
> confirm nor correct the 48, 77 and 58.

## 5. What the X38 regenerated corpus can and cannot stand in for

Facts (x38-verification-2026-12-08.md; deviations 23 and 25):
- Same 30 tuning prompts, models, settings, seeds and harness turn structure (two repair turns with full diagnostics;
  read-only tools in the tool arms).
- Built on 6d4cc7969 (local arms) and 17c4a82bd (Claude arms). Both are later than the pin f30c9b8d. The two differ
  only in statistics sources and one added function.
- The Claude tools arm covers seed 7 only (25 prompts). Seed 2026 of that arm was not regenerated.
- The model snapshot may differ. Each run note says "a new sample on this build, not the record".
- Integrity was checked (manifests, 0 failures). No metric or outcome on it is committed yet.

It **can** stand in for:
- A new, labelled sample of the same benchmark design, for the entries deviation 23 moved onto it (E13, E56, E57,
  E58, and the recorded-plan strata of E02, E04, E07, E29, E44, E59).
- A fresh repair-turn split, tool-call counts and failure classes for that new sample, measured from files that
  exist and with the manifests to check them. That gives the internal paper a verifiable split, labelled as a
  new sample.
- A re-measurement of X8 measures 1-4 and 6 on new plans: validity, determinism and roundtrip on the frozen build.

It **cannot** stand in for:
- The record itself. Its plans have new bytes and hashes; none will match the 187 committed input hashes.
- Re-verifying 48 / 77 / 58, the arm split, the tool-call counts or the 125. A different new split would not show
  the old one wrong. The same split would not prove it.
- X8's cross-build identity claim. That claim compares the generation build d1a4b24a with the pin f30c9b8d. The new
  plans were made on builds after the pin, so they test a different build pair.
- The recorded MIDI hashes (export version 1) and measure 4 against them.
- The Claude tools arm at seed 2026 (30 cells). The new tools arm has 25 cells, so arm denominators differ.
- A pooled sample with the original 229 cells. The two are reported side by side, never merged.
- The 183 as the n for E58: E58's n is the accepted plans of the regenerated corpus (run-readiness matrix, E58 row).

## 6. Next steps

1. Manuscript owner applies proposals M1-M5 in `rev04-manuscript-proposals.md` (or a shorter form). REV-04 then
   closes as a Limitation: requests 1.2-3 (conditioned on acceptance; flow table) and 5.4-b (denominators and failure
   classes) are answered by Table 7 and Section 5.8. The 48 / 77 / 58 split, the tool-call counts and the reason words
   stay unverifiable, and the manuscript says so. The lead updates the REV-04, 1.2-3 and 5.4-b rows in
   `rev18-reconciliation.md` (not edited here).
2. When the X8 re-measurement on the X38 corpus is committed, add its repair-turn split beside the original, labelled
   as a new sample (deviation 23, "Effect on the paper").
3. If the raw record is ever restored, check it against the committed hashes, then re-verify rows 5, 7-10 and 26.

## Correction note (2026-12-09, red team rev-tonight-redteam.md m1)

Section 3a, Claude-side and Turn bullets. Old text:

> `lint.range.role_gate` (taxonomy:4-26) is not an X8 failure: one of its two records was removed by a later turn and
> the other has no recorded provider.

> ... So all 9 coded X8 failures came at a repair turn, none on the first turn, and none had a next turn (`no_next_turn`).

Why changed: the taxonomy does not say which role_gate attempt was removed, so the first reason does not follow from
the counts; the exclusion now rests on the stage-only `next` rule (`corpus_taxonomy.cpp:202-261`, line 248), the
lint stage and locators, and the X8 harness repair loop (`comparative_benchmark.cpp:529-569` at d1a4b24a). The
`no_next_turn` clause is qualified as true by construction for cell records. The unstated step (the 9 `status_failed`
records with a diagnostic are the 9 MG-286 ones) is now stated with `corpus_taxonomy.cpp:189-190` and
`corpus.cpp:378-390` at main 74acb434b. The conclusion of 3a (4 syntax, 3 unknown names, 2 Claude codes) is unchanged.
