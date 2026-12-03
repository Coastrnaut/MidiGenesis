# Research: Evidence C10-R4

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use `docs/pdf/`. On 2026-12-03 all three were present with full sha256 equal to the scout records:
  `arxiv-2502.13172.pdf` (agent memory, ACL 2025), `arxiv-2602.10684.pdf` (CHI 2026 walkthrough),
  `arxiv-2610.41045.pdf`. Re-checked at implementation.

## R2. Identity keys

- **Decision**: ACL 2025 keeps `doi:10.18653/v1/2025.acl-long.1227` (arXiv 2502.13172 noted; ACL Anthology record
  checked); CHI 2026 keeps `doi:10.1145/3772318.3791054` (arXiv 2602.10684 noted; Crossref checked). Where the arXiv
  version is read, the locator sections are confirmed to exist in it and any difference is noted. arXiv 2610.41045 is a
  preprint key, shared with C10-R2 with identical identity and cache fields.

## R3. Clause mapping and placement

- **Decision**: All three go to `links`. Clause mapping (FR-013): agent memory → "a retained store is exposed"
  (extraction of stored private queries; transfer limit: memory used as demonstrations, attacker query access);
  CHI walkthrough → "retention is default elsewhere" (contrast with opt-in); arXiv 2610.41045 → "transcripts contain
  sensitive material" (synthetic, health domain). Directness by the C10 rule: agent memory direct, CHI walkthrough
  direct (study of LLM platforms), arXiv 2610.41045 decided on the full text (default indirect).

## R4. Concessions and note form

- **Decision**: 4 sentences: (1) content, three counted methods (Mireshghallah with Presidio caveat, Zhang, Tran
  self-report); (2) a retained store is extractable (agent memory) and platforms keep histories by default (CHI
  walkthrough); (3) entailment: opt-in retention avoids creating the store by default; (4) concessions: no work
  evaluates opt-in encrypted local stores, the memory attack targets an active agent not a passive archive, and
  retention controls do not limit what users send (Zhang Sec 5.3.1). `argument_note_revision` → 4.
