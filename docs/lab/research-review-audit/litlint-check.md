# Literature records check (RP-383, 384, 385, 387, 391, 542, 627, 692)

Done 2026-12-12 on branch research/xc-litlint. This note proposes changes; no register, manuscript or ledger file was edited.
`litlint-defects.tsv` lists each metadata or consistency defect: path, record, field, current value, correct value, where
the correct value comes from, and what to do. `litlint-links.tsv` lists the verdict for each literature link.

- Correct values come from page 1 of the cached PDF, the Crossref record or the arXiv record (497 of 497 arXiv ids and
  363 of 370 DOIs answered). Where none of these gives the value, the row says OPEN. Nothing was guessed.
- "keep" means the difference is real but the record is right, and the row gives the reason.
- Paths name the hand-edited file (`C01.json` to `C20.json`, `redteam-C??.json`). `sources.*`, `SOURCES.md` and the
  `redteam-register.*` files are generated from them and follow after regeneration.
- The PDF archive was not audited as a whole.

## RP-384: register and red-team metadata

715 works and 368 red-team evidence entries checked. 555 rows: 289 to fix, 121 to keep with a reason, 142 open, 3 closed.

| Kind | Rows | Fix | Keep | Open |
|---|---|---|---|---|
| Year vs index date | 8 | 4 | 4 | 0 |
| Type vs published version | 106 | 95 | 11 | 0 |
| Author or venue text in title | 26 | 26 | 0 | 0 |
| Authors blank | 21 | 20 | 0 | 1 |
| Year blank | 21 | 20 | 0 | 1 |
| Version blank | 119 | 63 | 0 | 56 |
| OpenAlex id blank | 76 | 33 | 43 | 0 |
| PDF, DOI or key mismatch | 4 | 2 | 2 | 0 |
| Wrong arXiv id | 1 | 1 | 0 | 0 |
| Author mismatch | 12 | 8 | 3 | 1 |
| Author list truncated | 17 | 17 | 0 | 0 |
| Repeated sha256 | 58 | 0 | 58 | 0 |
| Citing data incomplete | 83 | 0 | 0 | 83 |

- **Samuel and Mietchen 2024.** `C20.json` C20-R1 links[3] still has arXiv 2209.04308, which is another paper. Correct:
  2308.07333, as in `C09.json` and the manuscript. The finding says the file read was that preprint. The C20 record says
  the PMC XML was read, and its sha256 matches `PMC10783158.xml`. So correct the id and keep the edition as written.
- **Wrong edition.** Ji et al., ACM Computing Surveys (10.1145/3597493), is recorded with arXiv 2011.06801 and that PDF.
  The PDF is a 2020 survey with a different title, and neither record links the two. The contrary entry C15-R1 must
  cite the arXiv survey that was read, or the ACM article must be read. Not cached, so not settled here.
- **Type.** Most type rows have one cause: `venue_type()` in `tools/build_sources.py` guesses from the venue text. Use the
  Crossref type first and the guess only without a DOI. Do not edit rows by hand.
- **redteam-C05.json.** The zenodo numbers 23072906 and 23072657 are a version and its concept DOI, so no mismatch. The
  author is Abhinav Tharamel Baiju on page 1 of the PDF; line 842 drops the last name. Two more author errors are in C05-R1.
- **Three C05 works.** The OpenAlex ids are confirmed by the recorded lookup (same id, same title). `argument-nodes/C05.md`
  still says pending.
- **Repeated hashes.** All 58 are one paper used under several reasons. No hash is shared by two different works.
- **Citation tool.** In the archived `citation-health.json`, 5 works have a citing count and an empty list, and the others
  listed have citing works dated 2027 or without venue or DOI. The tool should flag these. Its 1,161 citing links point to
  126 hosts; whether each host belongs to the work cannot be told from the file, so that part is open.

Remains: apply the fixes; whoever read the 56 works without a version must state the edition; add the citation-tool flags
(tool work is with RP-285); confirm one Zenodo author and year, one Zenodo date and one name order.

## RP-385: own experiments in the literature register

One entry: "paper X7 (repository experiment, not literature)", a contrary entry of C14-R1. It reaches five generated files
from `C14.json` and is counted as one of 715 works and one of 540 contrary entries.

Proposed: move it to a separate `internal_evidence` list of C14-R1, make the two generators skip that list, and regenerate.
The counts become 714 works and 539 contrary entries. Any text that gives 715 or 540 changes with it. C14-R1 keeps the
result as its own evidence, with the same wording.

Remains: apply it.

## RP-391: reasons under the 3-link target

The register now counts 392 of 501 links. One reason of 80 is under three counted links: **C14-R1, with 2 (both direct)**.

| Reason | Ledger tally (counted / direct) | Register now |
|---|---|---|
| C02-R1 | 2 / 0 | 5 / 5 |
| C05-R2 | 2 / 1 | 3 / 2 |
| C09-R4 | 2 / 0 | 3 / 0 |
| C12-R2 | 2 / 0 | 6 / 0 |
| C14-R1 | 2 / 0 | 2 / 2 |
| C16-R2 | 2 / 0 | 4 / 3 |
| C17-R2 | 2 / 1 | 3 / 1 |
| C19-R1 | 2 / 0 | 3 / 0 |
| C20-R2 | 2 / 2 | 4 / 3 |

- The ledger's tally differs from the register for 74 reason items in all (rows in the defects file).
- Eight reasons have no direct work: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2, C12-R3, C18-R3 and C19-R1. Manuscript
  limitation 15 already names them, but not C14-R1. Proposed sentence: "One reason, C14-R1, has two counted links (both
  direct), below the planned three."
- The note in `C14.json` says C14-R1 has one direct link; the register has two.

Remains: add the sentence, correct the note, refresh the ledger tallies.

## RP-627: records consistent with the ledger

| Check | Result |
|---|---|
| Proposed against effective verdict | 30 links: the label says supports or include, the review says partial. None is counted, so no total changes |
| Missing source_url | 186 links; 175 can be filled from `sources.json`, 11 have no URL there |
| Directness vocabulary | All 501 links are direct or indirect. Two contrary entries use other text and 162 have no rating |
| Paper status phrases | None contradicts the ledger. "Work not yet gated" (manuscript line 920) is a citation rule, and the "not yet gated" at technical report line 2735 is corrected three lines below |

`verdict_proposed` holds about 20 free-text values. Proposed rule for the integrator: accept only supports, partial and
contrary; print a line when the review differs; print a line for a missing source_url; accept only direct, indirect or
"not rated".

Remains: that rule (tool change) and the fills.

## RP-692: evidence category of source-register records

The register has no category for owner decision, method note, deferred, research-only or tooling. Its `category` field is
a subject (hci, legal-license and so on), and the role is only in the decision text.

| Records | Role read from the record | Result |
|---|---|---|
| S170, S171, S172 | Owner decision | Stale: each still calls its decision open. OD-2 (verify, then ship), OD-1 (written offer) and OD-5 (named as tested example) are decided |
| S200, S201 | Owner decision | Correct |
| S971 | Owner decision OD-2 | Text correct; subject is api-spec while its siblings use legal-license |
| S311, S313, S316 | Method note | Correct |
| S431, S432 | Method note | Correct; S431 needs the sensitivity limit below |
| S429 | Research only | Correct; S453 records the same page again |
| S1123, S1125 | Tooling | State the purpose (MG-639 build cache) but no outcome |

**Sensitivity of the KLM predictions** to the mental operator (M, 1.2 s, one before each step), recomputed from the 12
plans in `usability-baseline.json`. M is 37% of predicted time overall, 27% to 54% per plan.

| M time per step | Change in a plan's prediction | Plan pairs that swap order, of 66 |
|---|---|---|
| None | -54% to -27% | 1 |
| Half (0.6 s) | -27% to -13% | 0 |
| 1.35 s | +3% to +7% | 0 |
| Double (2.4 s) | +27% to +54% | 1 |

So the order of the plans hardly depends on M, but the times in seconds do. Proposed limit for S431: "Predicted times
change by up to about half with the M rule; the order of the plans is stable. No timing with people was done."

Remains: engineering owns these files, so it must apply the edits and decide whether to add a role field.

## RP-387: links named in the item

606 rows in `litlint-links.tsv`: 10 links without a reviewer, 540 contrary entries and 56 sweep works.

| Set | Reviewed | Candidate, not judged | Other |
|---|---|---|---|
| Links without a reviewer (10) | 3: all partial, indirect | 7 (6 works, none in the archive) | 0 |
| Contrary entries (540) | 464 accurate, 15 overstated, 2 inaccurate | 58 (not in the archive) | 1 own experiment (RP-385) |
| Sweep works (56) | 0 | 41 | 15 already in the register, with their verdict there |

**Read for this check** (cached PDF, hash checked)

- **RoCo, C04-R3: partial, and it presses against the claim.** Both of its arms keep the validation signal, and only the
  detailed failure reasons differ. Success was higher with the reasons on 5 of 6 tasks and equal on one (0.80 against
  0.35 at best), although the arm without them had twice the episodes (Sec 5.1, Table 2). C04-R3 says the gain comes from
  the signal and resampling "rather than critique content". RoCo is not cited as contrary. Proposed: cite it as a
  qualifier and limit the clause to the studies that show it.
- **Epperson et al., C05-R4: partial.** Numbers confirmed. The six participants were four graduate students and two
  research scientists, so "developers" should go.
- **Laban et al., C07-R4: partial.** About 25% content loss confirmed; no arm with enforced scope. The record still says
  the paper is unread and uncached. It also opposes C05 in part and is already contrary there (C05-R1).

**Contrary entries.** Verdicts come from the REV-08 source check (2026-12-07) and the RP-393 check (2026-12-12). They were
joined by reason and work, and all 539 literature entries have a row. The 55 "awaiting re-review" entries all have a REV-08
verdict. Three with no other review file were read again here and hold: C06-R1 (arXiv 2206.05802), C09-R3 (Sterman et al.)
and C14-R4 (Shadbahr et al.). The 17 overstated or inaccurate findings were compared with the current records: each
has been corrected since.

**Stale wording.** 133 screening rows still say a review is awaited or pending. 54 now have a link verdict and 77 a
contrary check. The other 2 are cross-claim notes: C17-R1 (10.1109/icassp49357.2023.10095098) and C19-R1 (arXiv 2510.08062).

**Candidates.** None of the 41 sweep candidates was judged; only abstracts were read. Two are in the archive and can be read
now: arXiv 2511.03942 and 2610.34247. The two uncounted scoped-edit supports of C07-R4 are ARRANGE and Composer's Assistant 2,
neither cached.

Remains: obtain the candidates' PDFs (needs the owner or a download step), set the review status in the records from the
links file, and decide the C04-R3 wording.

## RP-383: did the first counter-evidence search cover each claim?

The scout files for C02, C08 and C15 are empty lists. The scout's log (`search-log.jsonl`, 47 lines) has 44 queries, and no
query names a claim. Only line 47, a screening note, names one (C12). So for all three claims: **no search record names
the claim**. Whether nothing was found or nothing was searched cannot be told from the log.

Some queries are close in topic, which is an inference, not a record: lines 37 and 40 (C02); 25, 36 and 39 (C08); 38 and 41 (C15).

Later red-team searches do name each claim and found opposing work for all three:

| Claim | Log | Calls | Screened R1 / R2 / R3 / R4 | Opposing |
|---|---|---|---|---|
| C02 | search-log-redteam-C02.jsonl | 50 | 122 / 114 / 121 / 124 | 2 / 7 / 0 / 8 |
| C08 | search-log-redteam-C08.jsonl | 253 | 404 / 391 / 392 / 418 | 9 / 6 / 5 / 2 |
| C15 | search-log-redteam-C15.jsonl | 135 | 154 / 166 / 190 / 243 | 0 / 3 / 0 / 0 |

Proposed note for the three scout files: "Empty. The scout log names no claim, so it does not show whether this claim was
searched. See search-log-redteam-C02 (or C08, C15) for the search that names it." A future scout log needs a `claim` field.

Remains: add the note. The 44 old queries cannot be assigned to claims without inventing a record.

## RP-542: screening logs and unread leads

**First searches (one log per claim): not every hit is logged.** The screening files hold 1,208 rows, but the logs
report 5,313 results examined, and that is a minimum because 384 of 1,398 log lines give no count. The share of hits that
support or oppose a claim therefore cannot be worked out from them. No record of the missing hits exists.

| Claim | Log lines | Lines with a count | Results examined | Rows screened |
|---|---|---|---|---|
| C01 | 136 | 136 | 592 | 79 |
| C02 | 76 | 76 | 429 | 62 |
| C03 | 109 | 109 | 725 | 83 |
| C04 | 66 | 66 | 518 | 86 |
| C05 | 54 | 54 | 401 | 69 |
| C06 | 77 | 67 | 294 | 74 |
| C07 | 70 | 2 | 3 | 62 |
| C08 | 38 | 4 | 24 | 47 |
| C09 | 98 | 53 | 478 | 61 |
| C10 | 46 | 46 | 145 | 47 |
| C11 | 76 | 76 | 317 | 50 |
| C12 | 63 | 63 | 206 | 53 |
| C13 | 62 | 62 | 269 | 55 |
| C14 | 72 | 72 | 259 | 53 |
| C15 | 46 | 1 | 12 | 48 |
| C16 | 52 | 0 | 0 | 52 |
| C17 | 50 | 50 | 365 | 56 |
| C18 | 60 | 0 | 0 | 41 |
| C19 | 60 | 8 | 77 | 60 |
| C20 | 87 | 69 | 199 | 70 |

**Red-team searches: logged per hit.** Those files hold 372 to 1,736 rows each, with a reason and a stance. Example, C12:

| Reason | Screened | Opposes | Supports | Mixed |
|---|---|---|---|---|
| C12-R1 | 194 | 0 | 34 | 17 |
| C12-R2 | 157 | 7 | 26 | 13 |
| C12-R3 | 163 | 17 | 9 | 11 |
| C12-R4 | 168 | 20 | 19 | 7 |

**Unread leads for the budget claim (C12): 11 when this check was made. On 2026-12-12 five were read, four were found as abstracts only and two could not be read (`rp542-c12-leads.md`).** They are Demers et al. 1989 (fair
queueing), Sun 2026, IdempotencyBench, and eight alert-fatigue or automation-bias works that were screened on the
title and excluded. `C12.json` already says all of these are unread. Five other C12 leads (progress bar, overclaiming, work
reports, progress drift, false execution status) were read in full on 2026-12-04 and are recorded.

Proposed sentence for the method section: "For the first searches only the works considered were logged, not every hit, so
hit rates are reported for the red-team searches only."

Remains: obtain and read the 11 leads, and add the sentence.

## Proposed status

| Item | Status |
|---|---|
| RP-383 | Partial: pointers exist for the three claims; the old queries cannot be assigned |
| RP-384 | Partial: fixes listed; 56 editions and the citation-tool flags remain |
| RP-385 | Pass once the entry is moved |
| RP-387 | Partial: candidates need their PDFs |
| RP-391 | Pass once the sentence, note and tallies are applied |
| RP-542 | Partial: 11 leads unread; first-search hits were never logged |
| RP-627 | Partial: the integrator rule is not built |
| RP-692 | Pass once engineering applies the edits |
