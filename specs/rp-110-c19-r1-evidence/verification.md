# Verification trace: RP-110 (C19-R1), 2026-12-03

| Candidate | Identity | Cache (docs/pdf) and sha256 | Locator read | Eligibility and directness | Decision |
|---|---|---|---|---|---|
| Souza et al., Workflow provenance in the lifecycle of scientific machine learning (doi:10.1002/cpe.6544) | Crossref: CCPE 34(14), online 2021-08-22, 13 authors; OpenAlex W3090519803 links arXiv 2010.00330 | arxiv-2010.00330.pdf, f147a3e9...9e9e recomputed, equal | Abstract; Sec. 2 and Table 1 (pp. 3-6; forward and backward queries defined p. 6); Sec. 5 (pp. 12-14): 393 nodes, 946 GPUs, overhead under 1% (0.67% in the stress test) | Peer-reviewed; indirect (scientific ML); music_domain false. The WORKS 2019 version (arxiv-1910.04223.pdf, 3f720e38...) is the same study, not a second link | Merged (revision 3, scout-eval) |
| Morreale et al., Attribution-by-design (arXiv 2510.08062) | arXiv v1 9 Oct 2025; OpenAlex W4416401403 (DataCite DOI 10.48550/arXiv.2510.08062); Crossref title search: no published twin | arxiv-2510.08062.pdf, f1a7c372...fa4a recomputed, equal | Abstract; Sec. 2 (p. 2: similarity does not entail causal influence); Sec. 3.1-3.2 (pp. 3-4: inference-time attribution by design) | Reasoned framework with literature review in a marked preprint, so not opinion only under lit/WORKER-BRIEF.md; finding worded as the authors' argument; relabelled from scout "direct" to "indirect" (argued, not measured on music); music_domain true | Merged (revision 3, scout-eval) |

## Direct-link search (US2)

OpenAlex list searches returned HTTP 429 on every retry on 2026-12-03 (rate-limit headers: search budget exhausted, reset
in about 8.6 h); OpenAlex identity lookups by ID still worked. The search therefore ran on Crossref (6 queries) and
DataCite (2 queries), 10 results examined per query. No result measures provenance tracing on music. The three nearest
titles (a generative-AI provenance proposal, a cryptographic provenance framework preprint, a copyright-aware melody
generation platform) were screened out at title stage with "RP-110:" rows. Outcome: `no_direct_search` added; R1 has
no direct support.

## Counts

Counted 2 (Miles et al., Missier et al.; both indirect) + merged pending 2 (Souza et al., Morreale et al.; both
indirect). Foscarin et al. unchanged (partial, not counted). Dropped 0. Supporting links counted or newly merged: 4,
so the target of 3 is met only once the merged links pass re-review; counted direct links: 0.
