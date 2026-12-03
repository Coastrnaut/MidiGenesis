# Research: Evidence C10-R3

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use `docs/pdf/`. On 2026-12-03 all five were present with full sha256 equal to the scout records:
  `arxiv-2602.22450.pdf` (Silent Egress), `arxiv-2406.13352.pdf` (AgentDojo), `arxiv-2403.04960.pdf` (IsolateGPT),
  `arxiv-2509.10540.pdf` (EchoLeak), `arxiv-2611.10395.pdf`. Re-checked at implementation.

## R2. AgentDojo identity

- **Decision**: The cached `arxiv-2406.13352.pdf` (v3) is AgentDojo by Debenedetti, Zhang, Balunovic, Beurer-Kellner,
  Fischer and Tramèr (ETH Zurich, Invariant Labs), NeurIPS 2024 Datasets and Benchmarks Track (first page, read
  2026-12-03). The scout's author list (Andriushchenko et al.) belongs to a different benchmark paper. At implementation
  the authors are replaced from the arXiv/OpenAlex record, the correction is logged, and the Sec 4 / Fig. 9 tool-filter
  finding (7.5% targeted attack success; fails where planned tools suffice) is checked in the text.
- **Rationale**: identity must be "as resolved" (worker brief); the work key and PDF agree, only the author field is
  wrong.
- **Alternatives considered**: drop the candidate; rejected unless the finding is absent, because the error is in a
  metadata field, not the work.

## R3. Identity keys for published works read as arXiv

- **Decision**: Silent Egress `doi:10.1109/eit68936.2026.11670372` (arXiv 2602.22450), IsolateGPT
  `doi:10.14722/ndss.2025.241131` (arXiv 2403.04960), EchoLeak `doi:10.1609/aaaiss.v7i1.36899` (arXiv 2509.10540): each
  confirmed via Crossref (title, authors, venue) and the arXiv ID noted. arXiv 2611.10395 stays an arXiv key.

## R4. Mechanism classes and SC-002

- **Decision**: Silent Egress = destination (domain) allowlist at tool time; AgentDojo = tool/capability allowlist
  fixed before untrusted data (same class as Progent); IsolateGPT = data-flow/isolation policy (mediated, permission-
  gated interfaces); EchoLeak = destination (CSP) allowlist bypassed via an allowlisted relaying host; IFC limits =
  data-flow policy cost. Only Silent Egress can satisfy SC-002.
- **Rationale**: the round-2 reviewer called the tool-call → host-allowlist transfer an analogy.

## R5. Strongest counterevidence and note form

- **Decision**: Concede EchoLeak's relay bypass (qualifier: allowlisted hosts must not proxy or redirect) and the
  counted concession that policies cannot stop manipulation within allowed flows. Note in 4 sentences: (1) principles
  (Saltzer and Schroeder) and exposure (Greshake); (2) measured blocking (Progent, CaMeL, AgentDojo tool filter as one
  benchmark family; Silent Egress domain allowlist, single 7B model); (3) entailment; (4) concessions (relay bypass,
  authors' bypass caveats, allowed-flow manipulation). AgentDojo, Progent and CaMeL are not presented as independent
  replications. `argument_note_revision` → 4.
