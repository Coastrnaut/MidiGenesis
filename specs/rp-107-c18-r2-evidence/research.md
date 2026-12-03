# Research: Evidence C18-R2

Phase 0 decisions. Pre-check (2026-12-03, read-only): both scout `cache_sha256` values match files in `docs/pdf/`
(Baker -> `baker2017-fpsyg-leitmotives.pdf` e251e292...; Savage -> `savage2015-ismir-tunefamily.pdf` 3b079a10...). No
new download is expected.

## D1 Identity source
- **Decision**: Crossref for 10.3389/fpsyg.2017.00662 (Baker; Müllensiefen; 2017; Frontiers in Psychology 8:662);
  OpenAlex plus DOI resolution for 10.5281/zenodo.1417134 / record 1417135 (Savage; Atkinson; ISMIR 2015, pp. 162-168).
- **Rationale**: worker brief; Zenodo DOIs are DataCite, not Crossref.
- **Alternatives**: ISMIR proceedings page as a fallback identity source for Savage.

## D2 Bearing and list
- **Decision**: both into `links` if verified; Baker's limiting results (only Wagner-specific expertise predicted
  recognition; lower recognition for complex motives; 68-70% model accuracy) stay in `counterevidence`.
- **Rationale**: both support "recognised ... detected computationally, with nontrivial error".
- **Alternatives**: Baker into `contrary` (rejected: recognition is measurable and above chance; the limits qualify it).

## D3 Directness and music_domain
- **Decision**: Savage "direct" (symbolic, across separate songs); Baker "indirect" (within one opera, audio stimuli,
  perception rather than detection); both `music_domain: true`.
- **Rationale**: C18 lead definition; consistency with the reviewer's "indirect" for Krause et al. (within-opera).

## D4 In-sample accuracy
- **Decision**: Savage's 22/26 (85%) is reported as the best of several parameter settings on the same tunes.
- **Rationale**: avoids presenting an in-sample result as a held-out error rate.

## D5 Argument note
- **Decision**: minimal edit to the reviewed note: add Savage and Atkinson beside Janssen et al. and Meredith (folk
  variants across pieces), add Baker and Müllensiefen for listener recognition with error, keep the conceded
  counterevidence and the conclusion (checks must be symbolic, transformation-aware, and report error); <= 4 sentences.
- **Rationale**: round-2 verdict "sound"; the reason already passes.

## D6 Concurrency on `lit/C18.json`
- **Decision**: Phase B only after "proceed"; reload before each edit; change only C18-R2 keys.
