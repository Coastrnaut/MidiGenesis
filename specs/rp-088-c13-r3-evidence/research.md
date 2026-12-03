# Research: Evidence C13-R3

Phase 0 decisions. Pre-check (2026-12-03, read-only): all 5 scout entries carry a `cache_sha256` matching the
recomputed hash of a file in `docs/pdf/` (Wu et al. -> `arxiv-2511.17879.pdf`; PESQetarian -> `arxiv-2406.03460.pdf`;
Beirami et al. -> `arxiv-2401.01879.pdf`; Huang et al. -> `arxiv-2503.21878.pdf`; NotaGen -> `arxiv-2502.18008.pdf`).
No new download is expected.

## D1 Identity source
- **Decision**: OpenAlex for all five (arXiv IDs; W4416815079, W4402111353, W4390602519, W4416526658; NotaGen by DOI
  10.24963/ijcai.2025/1134 via Crossref), checking the published venue claimed by the scout (ICLR 2026, Interspeech
  2024, ICML 2025, ICML 2025, IJCAI 2025).
- **Rationale**: worker brief; no arXiv API. A venue that cannot be confirmed is recorded as "per arXiv header".

## D2 Bearing decides the list
- **Decision**: `links`: Wu et al., PESQetarian, Beirami et al.; `contrary`: Huang et al., NotaGen.
- **Rationale**: Wu and PESQetarian show proxy up, target down; Beirami bounds optimisation pressure of finite-pool
  selection, supporting the qualifier; Huang limits that qualifier; NotaGen shows a proxy tracking preference at
  moderate pressure.
- **Alternatives**: Beirami as contrary (rejected: it agrees with the reason as worded); Huang as link (rejected: its
  role is to limit the qualifier, and the scout filed it contrary).

## D3 Directness and music_domain
- **Decision**: Wu et al. direct, `music_domain: true`; PESQetarian indirect, false; Beirami indirect, false; Huang
  et al. contrary, false; NotaGen contrary, true (LLM-style symbolic music generation).
- **Rationale**: umbrella definition; scout labels kept where consistent.

## D4 Argument note
- **Decision**: at most 4 sentences: (1) Gao, Pan and Sequence Tutor (counted) plus Wu et al. and PESQetarian (merged,
  awaiting re-review) show proxies rising while targets fall under strong pressure, including in symbolic music;
  (2) Skalse and Beirami (merged) bound the risk for finite-pool selection, while Huang et al. show it returns for
  large pools; (3) concede NotaGen: moderate optimisation raised proxy and listener preference together;
  (4) conclusion: metrics are guards whose exploitation risk grows with pressure and pool size.
- **Rationale**: the round-2 note was sound; additions are concessions and the music-direct case.

## D5 Concurrency
- **Decision**: Phase B only after "proceed"; reload `lit/C13.json` before each edit; change only C13-R3 keys.
