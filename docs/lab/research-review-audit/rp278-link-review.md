# RP-278: link review and the re-read audit manifest

Research, 2026-12-22 (EST). Ledger item RP-278 (parent RP-176). Branch `research/rp-278-link-review`, cut from
research/paper 0786b9471. Doc-only: no build, no test, no paid call, no web access.

## 1. Result in brief

| Part | Status |
|---|---|
| Re-read audit manifest pinned to the current register | **done**: `docs/lab/paper/archive/reread-audit/manifest-2026-12-22.json` |
| Every counted link has a cached file with a matching sha256 | **done**: 392 of 392, refetch list empty |
| Relative Markdown links in research docs | **checked**: 286 do not resolve. 1 was a real break and is fixed; 285 are quoted text, drafts or patch text written for another folder |
| `file:line` references in research `.md` docs | **checked**: 6,319 references, 2,024 still point at the cited text; the rest are listed with the current location where one was found |
| References to deleted scripts | **listed only** (RP-288 fixes them): 223 rows |
| 7 links with no review (not counted) | **open**: still need a reader who did not write them |
| Jaques et al. 2017 re-check | **done**: supports the sentence narrowly; no edit |

Full list: `docs/lab/research-review-audit/rp278-reference-census.tsv`. It has one row for each reference that is not
fine, with these columns: doc, line, reference, result, current location or note, citing commit.

## 2. Re-read audit manifest

The 2026-12-04 manifest (`manifest.json`, pin 541a5aa6, 373 links) is left as it was, because the RP-176 reads were
made against it. The new file uses the same shape (contract `specs/rp-176-reread-audit/contracts/manifest.md`) and
adds three metadata keys. The audit tool skips any key that starts with `_`.

- `_pin`: commit dffbdc1ea (the last commit that changed `evidence-register.json`), register sha256 f8346772…6952,
  `counted_links` 392, built 2026-12-22, `refetched` empty.
- `C01`..`C20`: each counted link with its reason, work_key, title, authors, year, the path of the cached file,
  `pdf_exists` and `sha_ok`. The file is found by its recorded name in the old manifest when that file's sha256
  matches. Otherwise it is found by sha256 among the 1,151 files in the PDF cache.
- Invariant checked: the multiset (claim, reason, lower(work_key)) equals the register's counted links, 392 = 392.
- `_changes_since_2026-12-04`: 13 renamed keys (same reason, same file bytes), 20 added links, 14 old keys no longer
  counted under that name (the 13 renames plus 1 dropped), and 2 changed file hashes:
  - C13-R2 arxiv:2008.01951: a new cached file with the recorded hash.
  - C20-R1 doi:10.1093/gigascience/giad113: the reviewed full text is `PMC10783158.xml` (non-PDF full text, as REV-01
    records). The old manifest named a different PDF.
- `_refetch_list`: empty. Every counted link has a cached file whose bytes match `cache_sha256`.

This closes finding i40700 and the outcome's "a new manifest needs the PDF archive". The archive is the local cache,
`C:/GIT/MidiGenesis/docs/lab/pdf`, which is not tracked. The MG-doc copy was not needed.

## 3. Links and file:line references

### 3.1 Scope and method

- Files: every tracked file under docs/lab on research/paper. Left out: `docs/lab/engineering/**`,
  `docs/lab/owner/**`, `docs/lab/pdf/**`, and any path containing "holdout" or "steer". That leaves 3,032 files:
  938 `.md` files plus TSV, CSV and TXT records.
- A link or file is fine when its target exists on research/paper or on origin/main.
- Relative Markdown links `[text](path)`. The target is resolved from the doc's folder and from the repository root.
- `file:line` references in `.md` docs:
  - The **cited text** is the target's lines at the commit that last wrote the citing line (`git blame`).
  - That text is compared with the target now, on research/paper and then on origin/main.
  - When the text has moved, the new line is recorded, but only when the moved text appears exactly once.
  - When the file has moved, its new path is found by its file name.
  - I spot-checked this method against the stated pin of `findings-backlog.md` (32c168faf):
    `studio_stats.cpp:681` and `main.cpp:133-136` cite the same text at the pin and at the blame commit.
- `file:line` references in TSV, CSV and TXT records (mostly `idea-inventory/` and `claude-code-arm/` data): only
  the file and the line count were checked. These counts appear in section 3.4 but not in the census.

### 3.2 Markdown links

There are 286 relative links that do not resolve.

- 237 are in `process/cleanup-2026-12/docs-inventory.md`. They are links quoted from the files that inventory
  lists, so they resolve from those files' folders.
- 22 are in the `idea-inventory` packets and recheck TSVs. They are quoted excerpts.
- 15 are in `paper-readme-draft.md`. The draft says its links are written as they will resolve from `docs/lab/paper/`.
- 7 are in `songwriter-guide-review.md`. They are replacement text for the songwriter guide.
- 3 are patch text in `doc1-patches.tsv` and `slotk-rp193-patches.tsv`.
- 1 is a deliberate example in `b1-merge-map-outside-paper.md` (`[x](x.md)`).
- 1 was a real break: `xc27-check.md:81` linked `technical-report.md#merged-from-…` from research-review-audit.
  It is fixed to `../paper/technical-report.md#…`; the heading exists at technical-report.md:2663.

### 3.3 file:line references in .md docs

There are 6,397 references in 283 docs. 78 of them name a path with "steer" in it; they are left out (see section 5).

| Result | Count | Meaning |
|---|---|---|
| ok | 2,024 | the cited text is at the cited lines now |
| drifted | 1,331 | same file; the text is now at another line, given in the census |
| moved-same-line | 208 | the file moved; same lines at the new path |
| moved-drifted | 143 | the file moved and the text is at another line |
| text-changed | 1,356 | the cited text is no longer in the current file; read it at the citing commit |
| text-repeats | 34 | the text occurs more than once now, so it cannot be placed |
| target-gone | 136 | the file is on neither branch and no file of that name holds the text |
| no-target-at-citing-commit | 650 | there was no such file in the repository when the line was written. Mostly run folders in MidiGenesis-out and MidiGenesis-tmp, and the `claude-ledger-crosswalk-*.tsv` files, which were never committed |
| ambiguous-at-citing-commit | 151 | a bare file name that matched several files when the line was written |
| out-of-range-when-written | 31 | the lines were already past the end of the file when cited |
| blank-cited-text | 34 | the cited lines were blank when written |

**Why most of these are not edited.** The docs that hold most of the fixable rows say their line numbers belong to a
revision:

- `technical-report.md:17` and `:352`: "Code locations are at the pin `f30c9b8d`".
- `manuscript.md:239`: the code is described at `f30c9b8d`.
- `findings-backlog.md`: its Pins table names 32c168faf, and handoff lines refer to b3a560b02.
- `round6/inventory.md`: pinned at `f008bc68`.
- `paper-code-mismatches.md`: re-read at 7d54b2d0.
- The review, ruling, closeout and agent records under research-review-audit are logs of reads made at their own
  revision.

Moving these line numbers to today's lines would break the pins they state. So the census gives the current location
as a pointer and leaves each record unchanged. I found no fixable reference in a doc that does not state a pin.
`songwriter-guide.md:116` (`src/cli/main.cpp:133-136`, now 134-137) is one candidate, but the guide is quoted by
`songwriter-guide-edits.md`, so it is listed rather than changed.

### 3.4 References in data records (TSV, CSV, TXT)

There are 10,373 references in these records.

- 3,887 point to run folders outside the repository (`rc1-supp/`, `rp031/`, `midi/`, `x38/` cell files in
  MidiGenesis-out). Those folders were not opened.
- 3,886 name files that are in neither branch nor history, almost all the never-committed
  `claude-ledger-crosswalk-*.tsv` files.
- 1,216 use an ambiguous bare file name.
- 638 point past the end of a file that has since shrunk.
- 684 point to files that moved.
- 50 name restricted files, which were not opened.
- 12 point to files deleted from history.

These are provenance pointers inside generated inventories, each valid at its source revision, and they are not
edited.

## 4. References to deleted scripts (for RP-288; not changed here)

There are 223 rows, marked `script-reference (RP-288)` in the census. The largest groups:

- `process/cleanup-2026-12/docs-inventory.md`: 140
- `agents-1210b/h1-staging/rt-recheck-0b56d5abd.md`: 20
- `rc1-corpus-entries-ruling-draft.md`: 16
- `lanes/exploratory-closeouts.md`: 7
- `macos.md`: 5
- `lanes/closeout-nonwriter-check.md`: 5
- `h1-runbook-v3-note-003.md`: 4
- `r8-oracle-coverage-ruling.md`: 4
- `rulings-2026-12-10.md`: 3
- 2 each in `eng-support/r5-traceability.md`, `paper/deviations.md`, `paper/v2/deviation-log.md`,
  `scripts-inventory.md`, `b63-e31-round8-proposals.md`, `trackA-commands.md` and
  `round7/equivalence-review-2026-12-08.md`
- 1 each in 9 more docs

`deviations.md` and `deviation-log.md` are on the never-edit list.

## 5. What was not checked, and one scope slip

- Not checked:
  - Whether anchors (`#section`) exist, except for the one link I fixed.
  - Absolute paths outside the repository.
  - Run folders in MidiGenesis-out and MidiGenesis-tmp.
  - Line references inside data records beyond the line count.
  - Whether text that moved still says the same thing in context.
- **Scope slip, reported as the rules require.** To compare lines, the drift script read file contents with
  `git cat-file`. That included `docs/lab/engineering/steer.md` (60 references cite it) and five research-review-audit
  files whose names contain "steer". The script compared lines in memory. No content from those files was printed,
  shown to me or written anywhere, and their rows were removed from the census. Holdout, `codex-wave-*`,
  `codex-exchange-*` and owner paths were never read: their names are filtered out of every listing, and none
  resolved in the script.

## 6. Remaining parts of RP-278

- **7 links with no review, none counted:**
  - C01-R4 doi:10.5281/zenodo.14877367 and doi:10.1609/aaai.v39i2.32138
  - C05-R3 arxiv:2505.08203
  - C07-R4 arxiv:2611.29283 and doi:10.5281/zenodo.14877367
  - C13-R1 arxiv:2610.36715 and arxiv:2512.14629

  The register shows empty review fields and no `cache_sha256` for all seven. They do not change any count. Each
  still needs a reader who did not write it, and a cached file before it could ever be counted. **Open.**
- **The not-counted item:** settled by ruling 192, as the ledger outcome says. No change.
- **Two counted links with no review (finding i7592):** every one of the 392 counted links now has a review. Closed.
- **Jaques et al. 2017 (manuscript.md:951, C13-R3):** checked against the cached text extract, Sec 5.1 p. 6 and
  Fig. 2b. A melody RNN trained only on music-theory rewards improved on those rules. Meanwhile its data
  log-likelihood under the trained note model fell to an average of -3.65, about a random policy. So the citation
  supports "a proxy can rise while a second measure falls". The second measure is data likelihood, not musical
  quality, and the paper does not use proxy-and-target terms; Gao, Schulman and Hilton 2023a is the direct source.
  Verdict: **supports, narrowly**. No edit is needed; adding "(data likelihood)" after Jaques would be optional. I did
  not check whether C13 is closed.
