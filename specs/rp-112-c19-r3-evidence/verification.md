# Verification trace: RP-112 (C19-R3), 2026-12-03

| Candidate | Identity | Cache (docs/pdf) and sha256 | Locator read | Eligibility and directness | Decision |
|---|---|---|---|---|---|
| Stober and Dornis 2026, Generative AI Training and Copyright Law (doi:10.5334/tismir.258) | Crossref: TISMIR 9, pp. 606-624, 2026, 2 authors; OpenAlex W4414836178 links arXiv 2502.15858 | tismir258-copyright.pdf, 031ce5af...d67f recomputed, equal | End of Sec. 3.3.3 and opening of Sec. 4 (PDF p. 617): transparency needed for opt-outs, redress and good-faith compliance; documentation "an indispensable first step"; AI Act summary rule vague | Reasoned legal analysis with cited law in a peer-reviewed journal, so not opinion only; worded as argument; relabelled from scout "direct" to "indirect" (argued, not measured); music_domain true | Merged (revision 3, scout-eval) |
| Bandy and Vincent 2021, Retrospective datasheet for BookCorpus (arXiv 2105.05241) | arXiv v1; OpenAlex W3191483612; published twin NeurIPS 2021 Datasets and Benchmarks (OpenReview, no DOI), not retrieved, so arXiv key kept | arxiv-2105.05241.pdf, 7f8c4367...1f41 recomputed, equal | Abstract; Sec. 4.2 (7,185 unique of 11,038 books; copyright notices restricting redistribution); Sec. 4.3 | Indirect (text); music_domain false; links only | Merged (revision 3, scout-eval) |

## Counts

Counted 3 (Longpre et al., Gebru et al. indirect; Agnew et al. direct) + merged pending 2 (both indirect). Dropped 0.
Counted direct links stay at 1. Ledger baseline 2/0 versus the matrix's 3/1 is reported to the lead (lead fixes
baselines).
