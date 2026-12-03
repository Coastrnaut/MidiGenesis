# Research: Evidence C19-R2

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use `docs/pdf/`. On 2026-12-03 all three were present with sha256 prefixes equal to the scout records:
  `arxiv-2312.06646.pdf` (d5911ab8..., Deng et al. v5), `zenodo-1416970-flexer14.pdf` (5ecdcd59..., Flexer),
  `osf-76fmq-v5.pdf` (1e1b6dc0..., Daikoku et al. v5). Full hashes re-checked at implementation.
- **Alternatives considered**: `out/paper-cache` only if a file disappears.

## R2. Identity keys

- **Decision**: Deng et al.: `arxiv:2312.06646` (working paper, v5 read; OpenAlex W4389707967). Flexer:
  `doi:10.5281/zenodo.1416969` resolved through DataCite/OpenAlex; Zenodo record 1416970 (file source) recorded.
  Daikoku et al.: `doi:10.31234/osf.io/76fmq` (PsyArXiv, v5 read); OpenAlex checked for a published twin, recorded if
  found, key changed only if that text is read.
- **Rationale**: Worker brief; the same study counts once.

## R3. Placement and directness

- **Decision**: Deng et al. → `links` (supports; the miss of broad causal contributions stated in `counterevidence`);
  Flexer and Daikoku et al. → `contrary` with `bearing`. Directness by the C19 rule: all three measured on music, so
  `direct`, modality in `context` (Deng: audio and symbolic generation per text, to be confirmed; Flexer: audio;
  Daikoku: audio). Scout labels "indirect" for the two contrary works are relabelled and the change logged. Contrary
  entries never raise the direct count.
- **Rationale**: Lead decision for C19 ("direct" = measured on music; note audio vs symbolic).

## R4. Strongest counterevidence and note form

- **Decision**: 4 sentences at most: (1) Yin et al. and Malandrino et al. show similarity measures flag overlap with
  known material; Deng et al. (if merged) show perceived similarity found the most influential training samples;
  (2) Velardo et al. place melodic similarity at the base of plagiarism detection; (3) concession: similarity has no
  ground truth (Velardo), human graders disagree, capping algorithms (Flexer), automated audio measures barely track
  human judgement outside their repertoire (Daikoku et al.), and similarity misses diffuse influence (Deng et al.);
  both contrary studies are audio while the screening at issue is symbolic; (4) hence a flag marks possible overlap,
  never proof of copying or of originality. `argument_note_revision` is created with value 4.
- **Rationale**: Owner's outline rule; spec FR-009 and FR-013.
