# Research: Evidence C10-R1

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use the cached files in `docs/pdf/`. On 2026-12-03 all five were present and their full sha256 equal
  the scout records: `arxiv-2604.12064.pdf`, `popets-2026-0015.pdf`, `arxiv-2505.02502.pdf` (POMACS read as arXiv),
  `arxiv-2606.10173.pdf`, `arxiv-2609.07115.pdf`. The hash is re-checked at implementation.
- **Rationale**: The brief requires a cached PDF with sha256; refetching wastes requests.
- **Alternatives considered**: `out/paper-cache` (legacy fallback) only if a file disappears.

## R2. Identity keys for works read as arXiv versions

- **Decision**: POMACS keeps the published key `doi:10.1145/3788097`; the arXiv ID 2505.02502 and the title difference
  ("Unveiling the Landscape ..." vs "Mapping the Landscape ...") are recorded. Ollama in the Wild keeps the scout key
  `arxiv:2609.07115` unless Crossref resolves the IMC DOI 10.1145/3777912.3839823 to the same title and authors, in which
  case the DOI becomes the key and the arXiv ID is noted. PoPETs keeps `doi:10.56553/popets-2026-0015`.
- **Rationale**: Worker brief: same study counts once; prefer the published version.

## R3. Placement and directness

- **Decision**: `verdict_proposed` decides placement: LLM-Redactor and PoPETs → `links`; POMACS, arXiv 2606.10173 and
  Ollama in the Wild → `contrary`. Directness by the round-2 C10 rule (study of LLM applications or agents): LLM-Redactor
  direct (LLM request pipeline), PoPETs direct (LLM app ecosystem), POMACS direct (deployed LLM services), Ollama in the
  Wild direct by the same rule (the scout said indirect; the label is decided on the full text and logged), arXiv
  2606.10173 indirect (documentation audit). Contrary entries do not raise the direct count.
- **Rationale**: Spec clarifications; lead's standing decision that round-2 labels are authoritative for counted links.

## R4. Strongest counterevidence for the note

- **Decision**: Concede that local inference servers are often exposed without authentication (POMACS; Ollama in the
  Wild, cited as one finding), answered with the qualifier "loopback-bound, access-controlled local serving"; keep the
  PAPILLON quality concession. LLM-Redactor's local-route zero leakage is by construction and is not cited as a
  measurement; its measured residual leakage of cloud-bound transforms and partial local coverage are.
- **Rationale**: Owner's outline rule (counterarguments answered); round-2 reviewer's definitional-100% correction.

## R5. Note length and form

- **Decision**: 4 sentences: (1) normative and architectural basis (Kleppmann, Spiekermann and Cranor, Hoepman);
  (2) LLM measurements (PAPILLON, LLM-Redactor, PoPETs: networked LLM apps pass user data to operators); (3) entailment;
  (4) concessions (exposed local servers; weaker local models). `argument_note_revision` → 4.
- **Alternatives considered**: A fifth sentence for on-device aggregation; rejected by the 4-sentence limit (kept in
  `contrary`).
