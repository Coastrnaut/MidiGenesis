# Verification: C20-R2 candidates (RP-115)

Date 2026-12-03. Identity by DataCite or Crossref plus OpenAlex (bearer header, never printed). Hashes recomputed on
`docs/pdf/`. Locators read in pdftotext output.

| Candidate | Identity | sha256 | Locator read | Half | Directness (scout → final) | music_domain |
|---|---|---|---|---|---|---|
| Bittner et al., mirdata (doi:10.5281/zenodo.3527749) | DataCite + OpenAlex W2991509031 match | equal | Sec. 1 pp. 99-100; Sec. 4.1-4.2 pp. 101-102, Figs. 2-5 | confound (shared loader proposed, not tested as a swap) | direct → direct | true |
| Six et al., TISMIR 2018 (doi:10.5334/tismir.4) | Crossref + OpenAlex W2891814689 match | equal | Sec. 3.1 pp. 61-62: excerpt choice, unspecified settings, r = 0.92 and 0.66-0.67 | confound | indirect → direct (relabel: replication test of a music-computing system) | true |

## Duplicate check

Neither candidate was already in the C20-R2 links or contrary entries, by DOI or by title.

## Conditional search (T011)

Search not needed. C20-R2 now has 4 supporting links:
- 2 counted (mir_eval, Musgrave et al.);
- 2 merged, pending re-review.

That meets the target of 3. The MusPy and MARBLE partial links are unchanged.

## MARBLE label (for the lead)

MARBLE (arxiv:2306.10548) carries directness "direct" in lit/C20.json and is partial in the matrix. Under the C20 rule
(reproducibility tested on music-computing instruments) it is a benchmark design, not a test of isolation. Its
label is left as it is, per the lead's decision of 2026-12-03, and reported here. The analyze report described it as
"indirect"; the file actually holds "direct".
