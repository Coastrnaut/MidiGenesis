# XC-27 artifact and rights check: first pass

Research, 2026-12-12 (EST). First pass, before the manuscript is filled. Not a sign-off: XC-27 stays open.
Checked at 79ab116ec (research/paper), origin/main db4cb7b6b, MidiGenesis-out HEAD and MG-doc HEAD. Every row is in
[xc27-paths.tsv](xc27-paths.tsv). Nothing was edited except these two files.

## 1. Scope and counts

Files read: 115. These are the 109 files of `paper-package-manifest.md`, the 11 files of `paper/README.md` and its
frozen records, with duplicates removed. One row is one citation in one file; repeats are counted in the row.

| Class | Rows | Of these, in the 11 files |
|---|---:|---:|
| Resolves | 3,061 | 1,437 |
| Resolves only in git history | 174 | 46 |
| Broken | 219 | 14 |
| Not a locator (hash prefix, template, file type, tool name, planned output) | 452 | 144 |
| Total | 3,906 | 1,641 |

- Markdown links: 157 of 157 targets resolve. The 7 links with an anchor, in the 18 files checked for anchors, resolve.
- Commit ids: 569 of 569 resolve; 15 of those rows resolve only on unpushed local branches (section 3).
- The 174 history rows: 33 have a working commit on or near the line; 33 resolve at a build pin the paper uses
  (f30c9b8d, 6e97dd06 or 3190b5597), which the line itself may not name; 108 have none. The table gives a locator for
  each of the 108. Most are folders renamed on 2026-12-07: `lit/` is now `evidence/literature/`, `audit/` is
  `archive/reread-audit/`.
- Cached source files are counted apart (50 summary rows, 3,102 mentions). Every cache name was found in the private
  archive or in a local `out/` folder. The exceptions are upstream download names, not cache paths.
- Of the 219 broken rows, 185 are the input list inside `exp/x8-results.json` (one row in the table).
- Not checked: web addresses and DOIs (no web access by rule), 8 mentions of sealed-set paths, and whether the cited
  line numbers still say what the text claims.

## 2. Broken citations

| Where | Citation | Why | Fix |
|---|---|---|---|
| `technical-report.md` 2571, 2513, 2631; `experiments.md` 865 | `.autonomy/evidence/real-runs-20261201/spend.jsonl`, `spend.md` | Missing on disk. Never in git after the 2026-12-05 history rewrite | Matters: it is the named source of the early real-run spend. Add after the path: "(local file, not found on 2026-12-12; the totals here can no longer be re-checked from it)" |
| `technical-report.md` 2147, 2149, 2154, 2320 | `.autonomy/evidence/MG-621/measure_snap.txt`, `measure_snap.py` | Not found | Add at 2147: "(local evidence file, not found on 2026-12-12)" |
| `experiments.md` 898 | `out/p1-2026-12-03/` | Not in MidiGenesis-out and not found locally | Add: "(local output, not kept; the results are in `docs/lab/p1/RESULTS.md`)" |
| `README.md` 133 | `../manuscript.md` in the merged v2 text | Path was right in `v2/` only | Change to `manuscript.md` |
| `exp/x8-plan.md`, `exp/x8-results.json`, `C11.json`, `experiments-r6.md` | MG-286 and MG-642 raw corpus | Lost 2026-12-07 | Already disclosed (deviation 23, manuscript limitation 17). Keep |
| `evidence/literature/C09.json` 377, 790, 1088, 1598 | `.autonomy/evidence/MG-386`, `MG-551`, `MG-577` run folders | Missing on disk | Keep the text; add to the closeout record as lost local gate evidence |
| `experiments-r6.md` 115, 1120; `v2/deviation-log.md` 39 | `scripts/r6/e02/segment_notes.py`, `scripts/r6/controls/trivial.py` | No such file was found in history; planned names | Frozen text: no edit. Name both in the closeout record |
| `deviations.md` 310, 316, 319, 333 (and the same rows of `v2/deviation-log.md`) | `state/p1-censored.txt`, `RRX/p3-censored.txt`, `p1-rerun.txt` | Not found in MidiGenesis-out or the scratch folder. The first two may never have been created | Open: the lead confirms. Append-only log: no edit |
| `songwriter-guide.md` 238, 240, 282, 283 | `out/songs-2026-12-02/`, `out/listening-songs-2026-12-02/` | Deleted by owner decision | Already stated at 282-283. Keep |
| `protocol.md` 14 | `related-work.md` | Planned file, never made | Add: "(not made; related work is in `technical-report.md`)" |

## 3. Cited material with no safe copy

These citations resolve today, but only on this machine. Nothing here should be deleted before it is kept elsewhere.

1. **Build commits on unpushed branches.** 8555d5e46, 65bcd68d7, 0a05f7f21, a5e6992e2, 9b3f7472b and 3df1337d6 are
   cited by `manuscript.md` (1047, 1052, 1055, 1079, 1093, 1399) and both deviation logs. No remote branch holds them.
   `k4/p1-stream` contains all six; the `chore/reserve-*` branches hold some. The build note in MidiGenesis-out
   (`reserve-build/v2-tools-off-65bcd68d7/README.md`) says its branch is pushed; that is no longer true. Hold back the
   deletion of `k4/p1-stream` until one branch or tag with these commits is on a remote, or a git bundle is in
   MidiGenesis-out. A tag needs the owner's separate approval.
2. **X1-X7 outputs.** `out/paper-exp/` exists only in the `research-paper` worktree. All 11 output hashes in
   `artifact-manifest.json` match today. Ask: copy `out/paper-exp/` to MidiGenesis-out before that worktree is removed.
3. **Operator scripts and logs** named by deviation items 56, 59 and 64: `refusal-audit.py`, `billed-split.py`,
   `addon-block3-check.log`, `k4/p1b5-run-test.log`, `r6-share-optimised-cap.jsonl`, `p5-order.txt`, `p2-order.txt`.
   They are only in the `MidiGenesis-tmp` scratch folder. Ask: copy them to MidiGenesis-out (XC-10).

## 4. Citations that the cleanup batches would break

Deleted files: `clean/research-b1` 35, `clean/research-c1` 0, `research/clean-b2` 103. The two-dot comparison also
shows `v2/closing-records-2026-12-12.md` for c1. That file is only newer on main; c1 does not delete it. A later local
branch, `research/clean-b3`, holds b2 plus 10 shortened files and deletes nothing more.

The deletions are the same bytes on main and research/paper. All commits below are on main and were checked with
`git show`. `baseline.md`, `handoff.md`, `final-audit.md`, `manuscript-node-audit.md` and `researchquestions.md` are
already one-line pointers. Their locator must be an older commit, not the parent of the deletion.

| Citation | Replacement wording |
|---|---|
| `technical-report.md` 1152, 1193 | `archive/review-wave2/fact-audit-D.json:877` (git history, 9b6750ccc) |
| `experiments.md` 205 | `fact-audit-C.json` line 489 and `fact-audit-D.json` lines 461-464, both under `docs/lab/paper/archive/review-wave2/` in git history at 9b6750ccc |
| `technical-report.md` 1942 | `archive/review-wave2/fact-fixes.md` (git history, 9b6750ccc) |
| `technical-report.md` 1855, 1951 | The record is in git history at 9b6750ccc, folder `docs/lab/paper/archive/review-wave1/` (1951: `review-wave2/`) |
| `technical-report.md` 1974, 2683; `README.md` 175, 213; `reviews.md` 1344, 1403 | `claim-strength.md` (git history, 9b6750ccc, `docs/lab/paper/archive/review-wave1/`) |
| `reviews.md` 1403, answers | `answers-*.md` of both review waves (git history, 9b6750ccc) |
| `experiments.md` 51, 52, 817, 820 | [technical-report.md, merged baseline text](../paper/technical-report.md#merged-from-docslabpaperbaselinemd-rp-223-wave-2-2026-12-10) section 4.2 (52 and 817: 4.3) |
| `novelty-matrix.md` 117-316, `adversarial-review.md` 5-384, `reviews.md` 341-1132 (`baseline.md`) | One note at the first mention: `baseline.md` is merged into `technical-report.md`; the original is at b3a560b02 |
| `manuscript.md` 82 | The registered primary question (`candidate-studies.md`, merged research questions; original `docs/lab/paper/researchquestions.md` at 9b6750ccc) |
| `manuscript.md` 1309 | The final audit (`reviews.md`, merged final audit; original at b3a560b02) |
| `findings-backlog.md` 315, 423, 536-555 (`handoff.md:NN`) | One note in the source list: line numbers of `handoff.md` refer to b3a560b02 |
| `candidate-studies.md` 31 | `r08-novelty-prep.md` (git history, 584b7a542). b1 already rewrites this line |
| `candidate-studies.md` 311, 732, 912, 954 | `h2-h3-power-check.md` (git history, f82e74039) |
| `candidate-studies.md` 260-915 | `manuscript-study400-consistency.md` (git history, 1cfdb23bf), once at the first mention |
| `candidate-studies.md` 37-962, `findings-backlog.md` 617, 672, 692 | `option3-400-redteam.md` (git history, 315f27e97), once per file |
| `candidate-studies.md` 899 | `t1-grid-redteam.md` (git history, 1bda1bbfc) |
| `reviews.md` 17, 20 | Add: "Deleted files stay in git history at the commits given in their rows." Rows 324, 334, 418, 419, 480, 492, 529-533 already carry working commits |

Batch b2 changes `experiments.md` 51 and 817 to "`baseline.md` (git history)", sections 4.2 and 4.3. That points a reader at the
one-line pointer. Use the wording above instead.

**Hold back from b2** until the package is fixed:

- `archive/review-wave2/fact-audit-D.json` and `fact-audit-C.json`, until the first two rows are applied. D is the
  only committed record found here that checked the lost X8 repair counts (48 / 77 / 58) against the raw files.
- `archive/reread-audit/reread-C01..C20.json` and `reread-summary.md`. The package manifest still lists them (rows 42
  and 90-109) as copied files. Either keep them, or first change the manifest to cite them at 9b6750ccc.
- The same manifest rows name `baseline.md`, `final-audit.md`, `manuscript-node-audit.md` and `researchquestions.md`
  (33, 36, 38, 40). They are pointers now. Remove the four rows.

Nothing in b1 needs holding once its wording rows are applied. The deletions were not checked against product tests.

## 5. Rights rules (REV-15)

| Check | Result |
|---|---|
| Secrets: key, token, bearer, password and PEM patterns | 0 |
| E-mail addresses, OS user names, user-profile paths | 0 |
| Source PDFs or `.docx` tracked in the repository | 0 |
| Quotes in `C01..C20.json` (59 quote fields) | Longest 14 words: within the rule |
| Other quoted passages of 25 words or more | A sample was read: project text or paraphrased findings, no copied source text seen |
| Absolute local paths (`C:/GIT/...`) | 981 lines. In files that may be edited: `technical-report.md` 2438, `findings-backlog.md` 463, `v2/rp031-report.md` 28, `C19.json` (12), `research-review.md` (7). `manuscript.md`: 0 |
| Names of private folders | 515 lines, 392 of them the archive label in `evidence-register.json`. Cleaned on the copy by manifest section 3.1 |
| Owner's account handle | 8 lines. New since the manifest: `reviews.md` 578, a public repository URL, which manifest section 3.1 allows |

Fixes:

- `technical-report.md` 2438: drop the prefix, so the path reads `build/windows-msvc/Release/midigenesis.exe`.
- `v2/rp031-report.md` 28: write "detached worktree at 3190b5597" without the path.

Licence gaps that stay open:

- **No licence recorded: 355 of 715 works** in `sources.csv`. REV-15 says 337 of 697, so its counts are out of date.
  30 more are `other-oa` with no reuse terms. Default stays all rights reserved; nothing is redistributed.
- **`xml.xsd` notice (open item 11).** Still missing in `tests/fixtures/musicxml/xsd-4.0/SOURCE.md` (engineering file).
  Wording to add after line 15: "`xml.xsd`: Copyright (c) World Wide Web Consortium. W3C Software and Document License
  (2023), https://www.w3.org/copyright/software-license-2023/." The licence version follows manifest section 5 and was
  not re-checked on the web.
- **Open item 19.** MIDI Association documents and provider terms per key are still unrecorded.
- **`docs/licenses/THIRD_PARTY_NOTICES.md`** (engineering file) has two stale paths. Line 30: use
  `docs/lab/engineering/licenses-review/packaging-review.md`. Line 75: use
  `docs/lab/reference/guides/instrument-preview.md`.

## 6. Package manifest: changes needed

The manifest predates the 11-file set. It lacks `technical-report.md`, `reviews.md`, `candidate-studies.md`,
`findings-backlog.md`, `v2/paid-supplement-row-draft.md` and `v2/rp031-stage1-commands.md`. Its hit counts are also out
of date: `deviations.md` now has 9 local-path lines (0 in the manifest) and `v2/deviation-log.md` has 9 (0). Both are
append-only, so each needs the sidecar note. Redo the manifest at the package commit.

## 7. Spec folders that research still cites (XC-34)

Read: 2,925 tracked `docs/lab` files, without `engineering/` and `owner/`. Folder names cut short with "..." were
matched by number. The table lists each folder with its citing files and sub-paths.

| Tier | Folders | Rule |
|---|---:|---|
| 1. Cited by a package file | 13 | Do not retire |
| 2. Cited by other paper, review-audit or registration files | 104 | Do not retire before those files are migrated |
| 3. Only in the research ledger | 124 | Keep until the closeout record replaces `paper/ledger.json` |
| 4. Only in other live `docs/lab` files | 58 | Migrate the reader first |
| **Live total** | **299** | |
| 5. Only in idea-inventory working files | 358 | Not a live pin; one row in the table |

**Tier 1:** 621, 682, 766, 784, 889, rp-001, rp-132, rp-146, rp-164, rp-176, rp-184, rp-187, rp-190.

**Tier 2:** 149, 152-155, 215, 375, 637, 661, 728, 769, 818, 944, 947, 967, 1029, 1030, 1045, 1047, 1048, 1055, 1056,
1059, 1061, 1083, 1109, 1140, and 77 research folders (rp-031 to rp-723; see the table).

**Tier 4:** 003, 005, 176, 182, 186-197, 277, 299, 351, 612-620, 622-636, 638-643, 669, 736, 742, 753, 757, 760, 777,
875, rp-173.

Hash pins into `specs/`, found by a sha256 next to the path:

| Folder | Pin |
|---|---|
| rp-184 | `status.md` holds the recorded sha256 of the frozen `v2/decision-rules.md` (cited by `README.md` 140 and `technical-report.md` 2678). **Most important** |
| rp-187 | `status.md`, the commit re-point counts (`README.md` 224) |
| rp-164, rp-176 | research ledger rows; rp-176 also in `agents-1210b/b104-coverage-rows.tsv` 313 |
| rp-197, rp-199 | `agents-1210b/q9-q11/q9-cases.md` 5, `q11-cases.md` 5, `q11-variant-record.md` 6 |
| rp-207 | `lanes/exploratory-closeouts.md` 493 |

rp-190 has no hash next to its path, but it holds the sealed 400 USD study protocol and its amendments. Treat it as
pinned. References that name only an id, without a `specs/` path, were not searched.

## 8. Left for the final pass

1. Rerun the same extraction on the filled manuscript and report. research/paper has already moved to 0848c4bb7
   (25 files, including the manuscript, technical report and RP-031 report). Those changes are not covered here.
2. Re-take each locator after the deletions land (XC-30). Commits in section 4 should stay valid, as they are on main.
3. Apply the wording in sections 2, 4 and 5 after the other edits to the same files are merged.
4. Get answers from the lead on section 3 (three copies) and on the three driver state files.
5. Redo the package manifest at the package commit, then repeat section 5 on the copy.
6. Check web links and DOIs if the owner allows web access for it.
