# REV-01: source archive reconciliation (research lead, 2026-12-07)

REV-01 is item 1 in the action register of [../research-review.md](../research-review.md), section 8. Its acceptance asks for four things:
- both repositories pinned;
- the archive restored and hash-verified;
- exact matches, version mismatches, unavailable works and duplicate hashes reported;
- a full-text read ledger.

This note covers the first three and seeds the ledger. Reading the sources in full is REV-02, and that has not started.

## Pins

| Repository | Commit |
|---|---|
| MidiGenesis research/paper (evidence register, sources) | 6fb973372c8661b817f7990bc1ce408868511913 |
| MG-doc (private source archive) | 78819abaa293f4807db526fa6268f1850f7fb7b9, the snapshot the review used |

Section 10A of the review joined the register to `index.csv`, which compares one recorded hash with another. This check hashed the actual bytes of every archive file. The archive's PDFs are not redistributed here. This note and the ledger hold only file names, hashes and locators.

## 1. The archive itself

- **868 PDFs in `pdf/`, 868 rows in `index.csv`.** Every file's sha256 and size match its index row, with none missing on either side.
- **807 distinct contents:** 58 groups of byte-identical files (119 files) carry different names, for example an `arxiv-` and a `figaro-` name for the same FIGARO v4 PDF. These are duplicates, not different editions, so counts must use distinct hashes, not file names.
- **One empty file:** `neto2026.pdf` is 0 bytes (the sha256 of empty input). No tracked file names it. It should be removed from MG-doc or replaced with the real PDF. That needs the owner, because MG-doc is their private repository.
- **The local cache `docs/lab/pdf` holds the same 868 PDFs.** Every one of them is in the archive. The cache also holds 25 non-PDF files (XML, HTML, Markdown, DOCX, text), which the archive does not back up.

## 2. The 392 counted links

| Where the link's source is | Links | How it was matched |
|---|---:|---|
| MG-doc archive, recorded hash = archive bytes | 363 | exact |
| MG-doc archive, no recorded hash, the only local edition is the archive file | 3 | edition reconciled, see section 3 |
| `docs/lab/pdf`, non-PDF full text (JATS XML, HTML, Markdown, DOCX), recorded hash = cached bytes | 10 | exact |
| Gitignored working folders of earlier audits (`out/rp179`, `out/rp180`, `out/paper-cache`), recorded hash = file bytes | 8 | exact |
| Gitignored working folders, no recorded hash, a single local edition | 8 | edition reconciled, see section 3 |
| **Total** | **392** | **0 unavailable** |

The review counted 363 exact, 5 candidate-only and 24 unmatched links. The 363 hold on the actual bytes. The other 29 all resolve:
- **18 have a recorded hash that matches a local file exactly.** Their bytes are a non-PDF full text or a copy kept in an earlier audit's working folder. The index-only join could not see either.
- **11 have no recorded hash.** For each, exactly one edition exists locally, and section 3 checks it against the link.

None of the 20 work keys the review listed as unmatched is a missing work. Each one's file exists on this machine.

The whole register gives the same picture: 460 of 493 links (counted or not) are in the archive, 12 in `docs/lab/pdf`, 8 in working folders, and 13 record no hash. Across `sources.json`, 591 of 697 works have a recorded hash present in the archive. Another 11 match non-PDF files and 28 match working-folder copies. 67 record no hash, and no recorded hash lacks a local file.

## 3. Links with no recorded hash: edition check

For each of the 11 links, every local copy was hashed and its text extracted with `pdftotext -layout`, into a gitignored folder. The check looked at two things:
- which edition the copy is (the arXiv stamp);
- whether the numbers the link quotes in its finding occur in that edition's text.

| Reason | Work | Local edition | Check |
|---|---|---|---|
| C01-R2 | arXiv 2305.13971 (grammar-constrained decoding) | v6, `arxiv-2305.13971.pdf` in MG-doc | the finding quotes no numbers; its phrases (input-dependent grammars, cIE, ED, CP) occur in the text |
| C01-R3 | arXiv 2305.12295 (Logic-LM) | v2, working folder | 4/4 numbers found |
| C02-R1 | arXiv 2510.05881 (segment-factorized full song) | v1, working folder | 11/11 |
| C02-R1 | arXiv 1612.04742 (constrained structure, COCONET line) | v4, working folder | 3/3 |
| C05-R1 | doi:10.1145/3689728 = arXiv 2409.00921 (typed holes) | v1, working folder | 2/2 |
| C11-R1 | arXiv 2601.06118 (token probabilities) | v1, working folder | 2/2 |
| C13-R1 | arXiv 2510.05881 | v1, working folder | 8/8 |
| C13-R1 | arXiv 2509.00051 (evaluation-metrics survey) | v1, `arxiv-2509.00051.pdf` in MG-doc | the finding quotes no numbers; Sec 4.1 and 4.3 and the quoted limitation (poor correlation with human perception, no standard benchmarks) found in the text |
| C15-R2 | arXiv 2609.32788 (motif injection) | v1, working folder | 15/15 |
| C15-R3 | arXiv 2610.02837 (repetition and copying) | v1, `arxiv-2610.02837.pdf` in MG-doc | 5/5 |
| C17-R1 | arXiv 2612.00553 (Aria-Structure) | v1, working folder | 9/9 |

There is no version mismatch: no link has two local editions to choose between. The check is weak, because numbers appearing in the text does not prove the finding is entailed. It identifies the edition only, and the edition becomes the target for REV-02.

## 4. Findings

1. **The archive does not cover the evidence.** 26 counted links (22 works) have their bytes only on this machine, outside MG-doc:
   - 10 links (7 works) as non-PDF full texts in `docs/lab/pdf`;
   - 16 links (15 works) in an earlier audit's working folders, which are gitignored and could be cleaned up.

   A fresh checkout restored from MG-doc could not verify them. **Proposed:** copy these 22 files into MG-doc flat, with unique names, and add index rows. MG-doc is the owner's private repository, so research does not push to it without the owner's go-ahead.
2. **11 counted links record no hash.** The edition is now known for each (section 3). **Proposed:** record their sha256 in the literature records (`cache_sha256`), so the register carries them. This waits until the folder move (`paper/lit` to `paper/evidence/literature`) has merged, to avoid editing the same records on two branches. The records' citation-integrity hashes then change through engineering's usual regeneration. **Checked 2026-12-12 (RP-466):** done. All 11 links carry `cache_sha256` in `paper/evidence-register.json`, and so do all 392 counted links.
3. **The `sources.json` cache summary is stale.** It reports 9 hash-verified works, because it was generated before the cache was restored. Today 591 works' recorded hashes are present in the archive. **Proposed:** rerun `build_sources.py --offline` after the move merges. That change touches only the cache columns of the views, and the diff is reviewed before commit.
4. **Duplicates:** count distinct hashes (807), not file names (868), whenever archive coverage is reported. The empty `neto2026.pdf` goes to the owner (section 1).

## 5. The read ledger

[rev01-link-ledger.csv](rev01-link-ledger.csv) has one row per counted link (392 rows), with these fields:
- the link's index in `evidence-register.json`, its claim, reason and work key;
- the recorded hash, how it matched and where the bytes are (the archive file name, or the gitignored local folder);
- the arXiv edition where checked, the locator and the REV-01 check;
- `full_text_read`, which is "not yet (REV-02)" for every row.

No row claims a source was read. REV-02 fills that column, link by link, with page coverage and a verdict.

## 6. REV-01 status

- **Done:**
  - both repositories pinned;
  - the archive hash-verified on the actual bytes;
  - exact matches, editions, duplicates and the empty file reported;
  - all 392 counted links located, with none unavailable;
  - the ledger seeded.
- **Open, each needing a decision or a later step:**
  - back up the 22 files to MG-doc (owner);
  - record the 11 missing hashes and rerun `build_sources.py` (after the move merges);
  - deal with `neto2026.pdf` (owner).

REV-01 is closed once those land. REV-02, reading the cited passages in full, starts from the ledger.
