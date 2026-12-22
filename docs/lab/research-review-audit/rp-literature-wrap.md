# Literature records: state of seven research items

Research, 2026-12-22 (EST). Branch `research-litwrap`, cut from research/paper at 9e6c798b4. No build, no model call, no
PDF fetched, no ledger or manuscript edit. "Counted links" are the source links the papers rely on: 392 before and after.

| Item | Acceptance | In one line |
|---|---|---|
| RP-260 | met | 16 systems are in the register, four were read in full, licences were checked |
| RP-385 | met | The project's own X7 result is out of the literature lists and counts |
| RP-386 | not met | 44 copies must be put in the private PDF archive; two builder changes are open |
| RP-388 | partly met | No link is without a review now; the builder checks and the `supersedes` column are missing |
| RP-396 | met, lead to confirm | Samples checked online; earlier full reads cover the findings |
| RP-627 | not met | The checks were run by hand and are listed here; the integrator does not run them |
| RP-692 | met | Engineering corrected the six records on main (MG-3535, recorded pass) |

## What was fixed

1. **X7 (RP-385).** The entry moved from the contrary list of C14-R1 to a new list, `internal_evidence`, in `C14.json`, with its
   text unchanged. The register has 692 works (was 693) and 533 contrary entries (was 534). Rules page updated.
   `counterarguments.md` still names X7 once, in a reviewer's old note; that is history.
2. **C05-R3, arXiv 2505.08203.** The record said an edit answered a request for swing. The paper's request was for fewer
   notes in a swing groove. Corrected. The link is not counted.
3. **Seven links without a review (RP-388, also RP-278).** I read them against the public arXiv text and wrote
   `review-round19-wrap.json`: five support their reason, two support it in part (2505.08203 in C05-R3 and Composer's
   Assistant 2 in C07-R4). All other numbers in the seven findings matched. None is counted, because no copy is archived.
4. **Novelty matrix (RP-260).** The line "model licences were not checked" now points to the check of 2026-12-22.

The generated registers were rebuilt on a copy and copied back, except `bibliography.bib`. Before any edit, the same steps
gave the committed files exactly.

## What is left

**RP-260.** Text2Score's model licence is unknown. Twelve systems were not read again; their cells rest on the reading of
2026-12-03. The MGChart paper already uses the proposed related-work text.

**RP-386.**
- 44 works have a recorded hash but no file in the archive. All 44 files were found on this machine with the right hash.
  They sit in one untracked folder, so they could be lost. `rp-literature-wrap-copies.tsv` lists each hash and path. The
  lead or owner must copy them, because the archive is read-only for agents.
- 7 compared systems have a file but no recorded hash, because the builder has no place for one.
- 15 works have no copy under their own name. Reasons:
  - Nine arXiv texts were read as web pages and one as an abstract; no PDF was saved: 2407.14700, 2501.17011, 2505.08203,
    2512.14629, 2601.17768, 2604.25737, 2608.03999, 2610.36715, 2611.29283 and (abstract) 2511.07585.
  - One journal article is recorded as full text with no saved copy (doi:10.30535/mto.11.4.2).
  - Three were read as abstracts only: doi:10.1109/access.2026.3751322, 10.1145/3839592.3839710 and 10.21203/rs.3.rs-9096283/v1.
  - The SeraEdit deposit is archived under the key of its journal article.
- All 58 works without an open PDF link carry a reason in `sources.json`.
- The builder still infers "full text" when a file exists, and still lists a folder of one worktree as a second cache.
- In the archive, `neto2026.pdf` is empty and `collbergTR.pdf` is a saved "403 Forbidden" page. No record uses either file.

**RP-388.**
- Already right: no work is listed twice in one contrary list, and directness agrees between records and matrix for all 501 links.
- 274 of 546 contrary entries have no `review_status`, and 55 say `awaiting-re-review`. The 546 include 13 under replaced reasons.
- 15 screening reversals have their `supersedes` values ready (`lit-register-fixes.tsv` lines 429 to 443), but the column does not
  exist. I did not add it, because it changes the file format.
- The validation report does not say why a supporting link is not counted; `assertionoutline.md` does. There are six: five
  have no archived copy, and C01-R2 (2609.23742) has a finding judged only partly accurate.
- Builder fault: `build_sources.py` does not test for a missing hash, but `integrate.py` does. With a plain "yes" for the
  locator, the five links above would count in `sources.json` and not in the evidence register. The new review file says
  "html only" there, which is true and avoids the difference. The builder checks are engineering item MG-3446 (pending).

**RP-396.**
- Register: 70 of 692 works (seed 20261222) compared with OpenAlex, Crossref and DataCite on title, first author and year. 64
  match. Two more differ only by an accent and one by online or print year (2015 or 2016). Three have no DOI or arXiv
  number and were not looked up. None is retracted.
- Citation-health file: 67 of 665 works compared with OpenAlex. 57 were answered. No retraction; one wrong title in this dated file
  (FIGARO), already right in the register. Ten were not answered; five of those have no identifier.
- Evidence register: every counted link was read at its source in REV-02, and 373 links were read again on 2026-12-04 (RP-176). That is
  far more than a 10% sample, so no new sample was read. Its work list differs from `sources.json` in 16 fields: 12
  missing DOIs, two name orders and two title spellings.
- The input manifest was recomputed on 2026-12-12: right at its own commit, 24 of 150 files changed by the pin. Not repeated.
- Not checked: the stored PDF version records in `sources.json`, and the citing-page samples.

**RP-627.** Run by hand today:
- 35 links carry a stronger proposed label than their review verdict. None is counted.
- 105 links have no `source_url` (186 on 2026-12-12). The rest were left empty on purpose, because the source of the file is not proven.
- All 501 links are `direct` or `indirect`. 156 contrary entries have no rating.
- One status phrase in the papers is out of date (below). The dated notes in the technical report are right for their dates.

**RP-692.** On main, S170 to S172 name the decided owner decisions, S431 states the KLM limit, and S453 and S971 are corrected. The
copy on research/paper is older and follows at the next merge.

## Wording the papers need

1. `manuscript.md:1774`: "so the register now holds 534" becomes "and the project's own X7 result was moved out of the literature
   list (2026-12-22), so the register now holds 533".
2. `manuscript.md:1769-1770`: "Proposed links with no review for the reason they sit under (7 at the last regeneration) are not
   counted" becomes "Every proposed link now has a review; the 109 that are not counted include five that support their reason
   but have no archived copy".
3. `manuscript.md:1795` and `technical-report.md:2140`: "693 works" is right for 2026-12-12. Optional: add "(692 since X7 was moved out)".
4. `mgchart-manuscript.md:181`: "(MG-3649, pending)" is out of date; the engineering ledger records MG-3649 as pass.
   It delivers a trace for chart edits. The author must check that this is the trace the paper means before changing
   "do not exist yet" in the sentence before.
