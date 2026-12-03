# Verification trace: RP-111 (C19-R2), 2026-12-03

| Candidate | Identity | Cache (docs/pdf) and sha256 | Locator read | Directness and placement | Decision |
|---|---|---|---|---|---|
| Flexer 2014, On inter-rater agreement in audio music similarity (doi:10.5281/zenodo.1416969) | DataCite: Flexer, 2014, Zenodo; related 10.5281/zenodo.1416970; ISMIR 2014 | zenodo-1416970-flexer14.pdf, 5ecdcd59...195a recomputed, equal | Abstract; Sec. 4.1 with Table 2 (average pairwise grader agreement 6.54 on the 0-10 FINE scale, AMS 2006); Sec. 4.2 (bound reached in 2009, not surpassed) | Relabelled direct from scout "indirect" (audio, measured on music); `contrary` with bearing | Merged (revision 3, scout-contra) |
| Daikoku et al. 2020, Agreement among human and automated estimates of similarity (doi:10.31234/osf.io/76fmq) | Crossref: PsyArXiv, posted 2020-07-13, 8 authors; no published twin found | osf-76fmq-v5.pdf, 1e1b6dc0...00d6 recomputed, equal | Sec. 4.1 with Figure 2 (algorithms vs human r < .2; algorithms with each other r = .33); Sec. 4.2 (moderate human agreement); 62 participants, 30 songs | Relabelled direct (audio); `contrary`; a separate finding from Flexer | Merged (revision 3, scout-contra) |
| Deng et al. 2023, Computational Copyright (arXiv 2312.06646) | arXiv v5; OpenAlex W4389707967, 8 authors | arxiv-2312.06646.pdf, d5911ab8...3b83 recomputed, equal | Sec. 4.3.1-4.3.4 and summary (pp. 12-14): similarity vs retraining Spearman 0.014-0.068 (TheoryTab, Table 2); 15-listener study; "hidden influencers" | Direct (symbolic MIDI); `links`, miss stated in counterevidence; claim_reason notes the lead's assignment | Merged (revision 3, scout-eval) |

## Counts

Links: counted 3 (Yin et al., Malandrino et al., Velardo et al.; all direct) + merged pending 1 (Deng et al., direct,
symbolic). Contrary: Velardo et al. (existing) + merged pending 2 (Flexer; Daikoku et al.; both audio). Dropped 0.
