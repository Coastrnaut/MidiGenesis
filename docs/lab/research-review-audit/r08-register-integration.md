# R08 full reads: integration into the claim records

Date: 2026-12-09. Source: [r08-full-reads.md](r08-full-reads.md) section 6 (seven draft register rows) and section 3
(the full-read findings). Method: as in [lit-sweep-integration.md](lit-sweep-integration.md). manuscript.md,
technical-report.md, candidate-studies.md, the argument nodes and the P06 protocol draft were not changed.

## Method

- Each work went into the hand-edited claim JSON under `docs/lab/paper/evidence/literature/` at the reason its full-read
  finding bears on. A supporting finding became a `reasons[].links` entry, and a qualifier or contradiction became a
  `reasons[].contrary` entry. Every addition has a `wording_log` entry tagged "R08 full reads 2026-12", a screening row
  and one search-log line per claim. Each contrary entry also has a `review_response` item (round "R08 full reads
  2026-12", id R8F-01).
- Identity was rechecked on 2026-12-09 against the arXiv API, DataCite `/dois`, Crossref `/works`, OpenAlex `/works`
  (no key) and the Zenodo ISMIR community records. Requests used a generic client name and carried no project name or
  personal data. No PDF was downloaded and nothing was cached.
- Findings, locators and limitations come from the full reads (arXiv HTML, or the IJCAI proceedings HTML). The work
  key is the version of record where a DOI for it exists (MIDI-GPT, MMM-C, Composer's Assistant 2), and the edition read
  is named in `version`.
- Directness follows the REV-02 rule. All eight entries are indirect: four are audio-domain or not music, three test
  learned generators rather than the reason's pipeline, and one (Not that Groove) is a borderline case rated indirect.
- None of the entries counts. The links have no independent review and no cached PDF hash, so under the `countable`
  rule their verdict is `unreviewed`. Contrary entries are never counted.

## Additions

| Claim / reason | Work | Kind | Directness | Counted |
|---|---|---|---|---|
| C13-R1 | Cervera et al. SMEBENCH. arXiv 2610.36715v1 (preprint) | link (supports) | indirect (audio) | no: unreviewed, no cached PDF hash |
| C13-R1 | Vishe et al. Evaluating Music Context Preservation (MuseCPEval). arXiv 2512.14629v2 (preprint; ISMIR 2026 per arXiv comment) | link (supports) | indirect (audio) | no: unreviewed, no cached PDF hash |
| C05-R3 | Zhang. Not that Groove. arXiv 2505.08203v2 (preprint) | link (supports, with its stated limit) | indirect (borderline) | no: unreviewed, no cached PDF hash |
| C01-R4 | Malandro. Composer's Assistant 2. ISMIR 2024, DOI 10.5281/zenodo.14877367 (read as arXiv 2407.14700v1) | link (supports) | indirect | no: unreviewed, no cached PDF hash |
| C07-R4 | Composer's Assistant 2 (same work) | link (supports, mechanism only) | indirect | no: unreviewed, no cached PDF hash |
| C01-R4 | Pasquier et al. MIDI-GPT. AAAI-25 39(2):1474-1482, DOI 10.1609/aaai.v39i2.32138 (read as arXiv 2501.17011v2) | link (supports) | indirect | no: unreviewed, no cached PDF hash |
| C04-R1 | Dylan et al. At Equal Inference Cost. arXiv 2609.04217v1 (preprint; identity unverified) | contrary, **supplementary only**, with the date caveat | indirect (not music) | no (contrary entry) |
| C06-R2 | Bougueng Tchemeube et al. MMM-C usability study. IJCAI-23, pp. 5769-5778, DOI 10.24963/ijcai.2023/640 | contrary, stance mixed (qualifier) | indirect | no (contrary entry) |

Why each placement:

- **SMEBENCH, C13-R1.** The best system depended on the metric (CLAP-Text against the target-reference metrics, Sec
  4.3, Table 3). Each measure captures its own construct, and none stands for edit quality. The measures are audio
  metrics, not symbolic ones.
- **MuseCPEval, C13-R1.** Validity varied by facet: metric-human agreement was 100% for rhythm, 65.9% for harmony and
  structure and 45.5% for melody. Structure metrics also moved under non-structural edits. This supports checking each
  metric separately. All metrics run on rendered audio, and only MotifRecall is defined on notes.
- **Not that Groove, C05-R3.** Symbolic unit tests of LLM drum edits agreed with one drummer's labels (TPR 89%, TNR
  94%, 31 development items). The swing case is an edit that passed but was wrong, which matches R3's own limit that
  passing does not show an accepted edit is right. Rated indirect because the tests score edits offline and do not
  reject proposals before commit. It also bears on C06-R4 (missed unspecified regressions); no second entry was made.
- **Composer's Assistant 2, C01-R4.** A learned realiser followed explicit controls only partly: the medium
  rhythmic-interest bin was hit 42% of the time against 35.2% unconditioned (Sec 5.2).
- **Composer's Assistant 2, C07-R4.** Only selected track-measures are infilled, and unselected items stay unchanged
  in the DAW. As for Composer's Assistant (2023) under the same reason, this is mechanism only: preservation is not
  counted.
- **MIDI-GPT, C01-R4.** Density control was mostly exact, and polyphony control was weaker than duration control (Sec
  7.3). The realiser delivered attributes unevenly. It was not placed under C07-R4, because the paper does not say
  that non-selected bars are copied exactly.
- **At Equal Inference Cost, C04-R1.** This is a matched-call null result: ALFWorld 0.769 vs 0.754 (p = 0.80) and
  WebShop 0.185 vs 0.245. R1 already claims no accuracy benefit. The entry is marked `evidence_role: supplementary
  only`, its version field carries the date caveat, and the identity is recorded as UNVERIFIED. The matched-budget
  point still rests on arXiv 2604.02460 and 2601.12307.
- **MMM-C, C06-R2.** Users of selection-and-regenerate with one temperature control rated ease of control 5.23/10
  against a desire for more control of 9.54/10, and they regenerated repeatedly to get usable output. Confining
  regeneration to selected bars did not give users control. The study has no preservation measure and does not say
  whether material outside the selection is locked, so it is a qualifier and not a contradiction of R2.

## Identifier resolution

- **Composer's Assistant 2: found (DataCite).** DataCite has two ISMIR 2024 ConferencePaper records with the same
  title, author (Malandro) and issue date (2024-11-10), both in the Zenodo `ismir` community:
  - version DOI 10.5281/zenodo.14877367 (concept 10.5281/zenodo.14877366), whose file `000047.pdf` is 434,045 bytes;
  - version DOI 10.5281/zenodo.14877074 (concept 10.5281/zenodo.14877073), whose file of the same name is 226 bytes.

  The record used is **10.5281/zenodo.14877367**, the one holding the proceedings PDF. The choice follows the stored
  Composer's Assistant (2023) record, which also uses the version DOI. The 226-byte twin is recorded in `version` and
  is not used. Neither DOI is in Crossref (both are DataCite-registered) or in OpenAlex, so `openalex` is the arXiv
  work W4406072155, the edition read. The Zenodo PDF was not read.
- **MuseCPEval: not found.** No ISMIR 2026 proceedings DOI was found in DataCite (title and author queries), Crossref
  (bibliographic query) or OpenAlex (title search). The Zenodo ISMIR community's newest records are ISMIR 2025 papers
  (created 2025-12-04), so the 2026 proceedings do not appear to be deposited yet. The record is keyed by the arXiv
  id, and its `version` field names the search. No identifier was guessed. Its venue string avoids "proceedings" and
  "ISMIR" so that `build_sources.py` classifies it as a preprint, not a conference paper.
- **MIDI-GPT.** Crossref confirms 10.1609/aaai.v39i2.32138: AAAI 39(2), pp. 1474-1482, issued 2025-04-11, seven
  authors. OpenAlex W4409346471.
- **MMM-C.** Crossref confirms 10.24963/ijcai.2023/640: IJCAI-23, pp. 5769-5778. OpenAlex W4385764036.
- **SMEBENCH.** DataCite gives the licence as arXiv non-exclusive distribution. OpenAlex W7224108808 reports
  cc-by-nc-sa for its best OA location. The full read's licence was kept and the mismatch is noted in the record.
- **Not that Groove.** OpenAlex has no record for the arXiv DOI, so `openalex` is empty.
- **arXiv 2609.04217, date caveat.** The arXiv API gives v1 as published 2026-06-25. DataCite records Submitted
  2026-06-25, Updated 2026-09-07 and Available 2026-09, with the DOI registered 2026-09-07. OpenAlex W7211870663 has
  publication date 2026-06-25 and was created 2026-09-08. That fits a June submission first announced in September,
  but no registry says why, and the paper names no venue. The identity therefore stays unverified and the work is
  supplementary only.
  - The PDF cache already held `docs/lab/pdf/arxiv-2609.04217.pdf` (gitignored, from an earlier session; sha256
    ed4f51c1...). The register shows it as `name-only`. Its first page carries an IEEE TPAMI template header and the
    stamp "arXiv:2609.04217v1 [cs.MA] 25 Jun 2026". The header is a template, not evidence of publication.
  - The cache was not used as evidence, and its hash was not recorded.

## Wording

No claim or reason wording changed. Every placement either fits the current wording or is a qualifier that the
wording already covers:

- C01-R4 already says that learned realisers deliver attributes unevenly.
- C04-R1 already says that no accuracy benefit is claimed.
- C05-R3 already says that validation does not show accepted proposals are right.
- C06-R2's claim concerns checked properties, not perceived control.
- C07-R4 already counts region infilling as mechanism only.
- C13-R1 already says that validity must be checked per metric.

The wording changes in r08-full-reads.md section 5 target the R08 novelty prep and the P06 protocol, not a claim
JSON. They were not applied here and stay with the P06 author.

## Red-team answers (review_response, round "R08 full reads 2026-12")

- **C04 R8F-01, At Equal Inference Cost (answer c).** Conceded and consistent with the claim. Supplementary only, with
  the date caveat. No wording change.
- **C06 R8F-01, MMM-C (answer c).** Conceded as a qualifier outside the claim's scope: region regeneration did not give
  users control. There is no preservation measure. No wording change.

## Other fix

[continuity-oracle-proposal.md](continuity-oracle-proposal.md) section 10 said that FIGARO is stored under an older
title. Following [register-identity-fixes.md](register-identity-fixes.md), the bullet now says:

- the stored title is the ICLR 2023 venue title, while arXiv and OpenAlex keep the v1 preprint title;
- the edition read is arXiv v4;
- Composer's Assistant's ...291 is the version DOI, which OpenAlex resolves to the concept DOI ...290.

The section 2 table cell had the same wrong wording ("stored under an older version title") and was corrected the same
way.

## Regeneration and counts

From docs/lab/paper: `python -I tools/integrate.py`, then `python -I tools/build_sources.py --offline` (0 network
requests). The tool's online mode was not used for two reasons:

- It cannot be limited to these works. It would query every work missing from its resolution cache, including the
  ten lit-sweep works, which were also regenerated offline.
- Its User-Agent carries the project name.

The OpenAlex ids needed were looked up directly (see above) and written into the records.

| Measure | Before | After |
|---|---|---|
| Counted links | 392 | 392 |
| Unique works with a counted link | 317 | 317 |
| Indirect counted links | 196 | 196 |
| Links proposed | 495 | 501 |
| Links without any review | 4 | 10 |
| Contrary entries | 537 | 539 |
| Works in the source register | 707 | 714 |
| Reasons with at least 2 counted links | 80 | 80 |
| Venue type conference / preprint | 294 / 237 | 297 / 241 |
| Cache status not-cached / name-only | 45 / 23 | 51 / 24 |
| With a licence | 360 | 360 |

No counted total moved. Every addition is either an unreviewed link or a contrary entry. The six links stay uncounted
until an independent review reads them and a PDF is cached and hashed. Licences of the new works are not filled
because the offline build has no resolution-cache record for them.

Files changed: C01, C04, C05, C06, C07 and C13 `.json`, with their `screening-*.csv` and `search-log-*.jsonl`; the
integrate and build outputs (SOURCES.md, assertionoutline.md, claim-evidence-matrix.csv, counterarguments.md,
evidence-register.json, redteam-register.json/.md, screening.csv, search-log.jsonl, sources.csv, sources.json,
validation-report.md); continuity-oracle-proposal.md; this log.
