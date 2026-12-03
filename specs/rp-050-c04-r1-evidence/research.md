# Research: Evidence C04-R1

Phase 0 decisions. Pre-check (2026-12-03, read-only): all 9 scout entries (7 works) carry a `cache_sha256` that matches a file
in `docs/pdf/` (AI Chains -> `arxiv-2110.01691.pdf`; AI Song Contest -> `arxiv-2010.05388.pdf`; Novice-AI ->
`louie2020-chi-cococo-authorcopy.pdf`; Personas -> `acl-2024.findings-emnlp.888.pdf`; AgentVerse ->
`arxiv-2308.10848.pdf`; Scaling Agent Systems -> `arxiv-2512.08296.pdf`; Single-or-Multi -> `arxiv-2505.18286.pdf`).
No new download is expected.

## D1 Identity source
- **Decision**: Crossref for DOIs (AI Chains CHI 2022, Novice-AI CHI 2020, Personas EMNLP Findings 2024); OpenAlex for
  arXiv-only works (AI Song Contest, AgentVerse, Scaling Agent Systems, Single-or-Multi), checking for a published
  version.
- **Rationale**: worker brief; Semantic Scholar is blocked.
- **Alternatives**: arXiv API (not allowed by the brief).

## D2 Preprint PDF for a published DOI
- **Decision**: AI Chains is cited by its CHI DOI but cached as arXiv 2110.01691; accept if title and authors match and
  the locator exists in the preprint; record `version` and the preprint ID.
- **Rationale**: umbrella rule: same study in two forms counts once, prefer published, read lawful OA copy.

## D3 Bearing decides the list
- **Decision**: Scaling Agent Systems, Single-or-Multi and Personas go to `contrary`; AI Chains, AI Song Contest,
  Novice-AI and AgentVerse go to `links` if verified.
- **Rationale**: the first three report no benefit or loss of role/agent partitioning at matched budgets or with
  stronger models; the others report partitioning improving completeness (by humans or by prompts).
- **Alternatives**: keep scout labels (rejected: scout-llm labelled two contrary works "direct" support).

## D4 Directness
- **Decision**: all new C04-R1 links indirect (the music studies test human partitioning of generation, not role
  prompts); existing labels unchanged.
- **Rationale**: umbrella definition; clarification in spec.

## D5 Argument note
- **Decision**: rewrite to at most 4 sentences: (1) joint entailment from ComposerX, ChatDev, Self-collaboration, SPP
  plus merged AI Chains/music co-creation; (2) SPP "without extra agents or calls" but longer generations; (3) concede
  budget-matched parity (Tran and Kiela; Scaling Agent Systems except decomposable tasks; Single-or-Multi shrinking
  gains) and CoComposer; (4) conclusion: role prompts partition, separate agents not shown better.
- **Rationale**: round-2 reviewer fix; owner's counterargument rule.

## D6 Concurrency on `lit/C04.json`
- **Decision**: Phase B only after "proceed"; reload the file immediately before each edit and change only C04-R1 keys.
- **Rationale**: another agent edits the file in Phase A; sibling features edit other reasons.
