# Research: Evidence C10-R2

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use `docs/pdf/`. On 2026-12-03 all four were present with full sha256 equal to the scout records:
  `arxiv-2408.13247.pdf` (IMC 2025), `arxiv-2410.11876.pdf` (Rescriber), `arxiv-2610.41045.pdf`,
  `arxiv-2604.12064.pdf` (LLM-Redactor). Re-checked at implementation.
- **Alternatives considered**: `out/paper-cache` only as fallback.

## R2. Identity keys

- **Decision**: IMC keeps `doi:10.1145/3730567.3732912` (arXiv 2408.13247 noted); Rescriber keeps
  `doi:10.1145/3706598.3713701` (arXiv 2410.11876 noted). For each, confirm via Crossref that title and authors match
  the arXiv text read, and that the locator sections exist in the arXiv version; differences are noted in
  `verification.notes`. arXiv 2610.41045 and 2604.12064 keep arXiv keys (preprints).
- **Rationale**: one work, one key; prefer the published version.

## R3. Placement and directness

- **Decision**: IMC, Rescriber, arXiv 2610.41045 → `links`; LLM-Redactor → `contrary`. Directness by the C10 rule:
  IMC direct (LLM app ecosystem measurement), Rescriber direct (LLM chatbot user study), arXiv 2610.41045 decided on the
  full text (default indirect), LLM-Redactor direct (field kept; contrary entries do not raise counts).
- **Rationale**: spec clarifications.

## R4. Strongest counterevidence for the note

- **Decision**: Concede residual inferable leakage after content minimization (LLM-Redactor 43.6% combined leak on
  implicit-identity prompts; Staab et al. counted contrary), answered only as rationale: omitting whole content classes
  rather than redacting free text. Keep the utility-cost concession (Ngong: BERTScore 0.57 vs judge 0.82-0.86, partly
  metric artefacts).

## R5. Note length and form

- **Decision**: 4 sentences: (1) principle (Hoepman MINIMISE) and inference risk (Staab); (2) prevalence by two methods
  (Ngong LLM-judged 25.2%; IMC app-spec measurement of tools receiving whole queries) plus Zhang/Rescriber user
  evidence; (3) entailment; (4) concessions (residual leakage; utility cost). `argument_note_revision` → 4.
