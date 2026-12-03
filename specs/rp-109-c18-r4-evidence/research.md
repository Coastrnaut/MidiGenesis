# Research: Evidence C18-R4

Phase 0 decisions. Pre-check (2026-12-03, read-only): both scout `cache_sha256` values match files in `docs/pdf/`
(Choi -> `arxiv-2509.16662.pdf` 9f1a0f77...; Sturm -> `jcms2021-sturm-ai-challenge.pdf` 4393d206...). No new
download is expected.

## D1 Identity source
- **Decision**: Choi et al. via OpenAlex W4415251942 (arXiv 2509.16662); the Zenodo record 10.5281/zenodo.17706328
  resolved once to test the "ISMIR 2025" claim. Sturm and Maruri-Aguilar via Crossref 10.5920/jcms.950.
- **Rationale**: worker brief (arXiv works through OpenAlex; no arXiv API); one study counted once.
- **Alternatives**: ISMIR 2025 proceedings page (only if the Zenodo record is ambiguous).

## D2 Bearing and list
- **Decision**: both into `links` if verified. Choi: similarity screens find duplicate MIDI versions with measured
  recall at fixed precision (counterevidence: about 34% single-model, 41% union recall at precision 0.9; hashing missed
  most). Sturm: expert screening rejected seven copied transcriptions (counterevidence: no case flagged by all judges).
- **Rationale**: both support "screening detects duplication"; their limits are the measured error the note must
  concede.

## D3 Directness and music_domain
- **Decision**: Choi "direct" (automatic screening measured on a symbolic collection); Sturm "indirect" (human
  judgement); both `music_domain: true`.
- **Rationale**: C18 lead definition (symbolic preferred).

## D4 Preprint handling
- **Decision**: record `version: "preprint"` unless the Zenodo record verifies as the ISMIR 2025 paper with the same
  title and authors; then add the published identifiers and keep one entry.
- **Rationale**: umbrella rule; avoid claiming an unverified venue (the scout itself marked it "not verified").

## D5 Argument note
- **Decision**: keep the reviewed floor statement (Yin, SSIMuse, Batlle-Roca, about 5-10% exact copying in audio);
  add Choi et al. as within-collection symbolic duplicate screening with low recall at high precision and Sturm as
  inconsistent human screening; concede method dependence (SSIMuse baseline, FAD failure) and that within-album
  duplication among generated tracks stays untested; <= 4 sentences.
- **Rationale**: round-2 verdict "sound"; spec Clarifications.

## D6 Concurrency on `lit/C18.json`
- **Decision**: Phase B only after "proceed"; reload before each edit; change only C18-R4 keys.
