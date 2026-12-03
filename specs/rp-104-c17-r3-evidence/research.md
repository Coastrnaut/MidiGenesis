# Research decisions: RP-104 (C17-R3)

## D1 Verification order
- **Decision**: duplicate check (links, contrary, `dropped_links`) → identity (OpenAlex; Crossref for MTO DOIs;
  DataCite for Zenodo DOIs) → cached PDF sha256 → locator read → directness by own reading → merge.

## D2 Directness rule for R3
- **Decision**: direct = two-sided seam generation tested for fit, or a boundary convention checked on generated
  symbolic output; corpus or analytical statistics alone = indirect (consistent with the reviewer's label for Dai 2020
  Sec 5). Scout labels overridden are traced.
- Expected: Tan et al. direct; Dai et al. 2021 direct; Temperley indirect (scout said direct; traced); Nobile, Dahale
  et al., Huang et al. indirect; Chang et al. aligned to indirect (matrix; traced).

## D3 Tan et al. 2022
- **Decision**: `links`, direct, `music_domain: true`. Locator Sec 5, Table 2; Sec 6, Table 3 (91 raters; MOS figures
  read). Check for a published version (ISMIR 2022) via OpenAlex; prefer it if lawfully readable, else `preprint`.
  Counterevidence: over-copying of structural context (Sec 6, Fig. 7).

## D4 Dai et al. 2021
- **Decision**: `links`, direct, `music_domain: true`. Locator Sec 4.2 (section-end tonic 86.6% data vs 87.6% generated;
  phrase-end 49.0% vs 48.3%). Resolve `doi:10.5281/zenodo.5625667` and `doi:10.5281/zenodo.5574609` (C01-R1 key) in
  DataCite; key by the one that resolves to this paper, record the other in `limitations`, report the mismatch to the
  lead. Not independent of Dai 2020 (same lab, POP909).

## D5 Temperley 2011, Nobile 2022, Dahale et al. 2022
- **Decision**: `links`, indirect, `music_domain: true`, counterevidence kept (41% without sectional cadence;
  post-1991 texture replaces harmony; Dahale preprint, drums only).

## D6 Huang et al. 2020 (AI Song Contest)
- **Decision**: read Sec 4.2 (stitching, latent-space bridging) and Sec 5.2. If the bridging between per-section
  latent spaces is described as generating a transition from both neighbouring sections, merge as indirect
  (qualitative, no fit measurement). If the finding bears only on the need for coordination, drop from R3 with
  "better fit C17-R1, noted for the lead".

## D7 de Clercq 2017
- **Decision**: `contrary`, `bearing` (boundary and label agreement about 77% and 67%, cited figures, so seam checks
  meet genuine ambiguity), `music_domain: true`; `limitations` says the figures are cited.

## D8 Argument note (<= 4 sentences)
- (1) Chang et al. and Pati et al. generate a span from both neighbours and test its fit; Tan et al. (pending
  re-review) add a listener test where structure-aware infilling connected contexts better.
- (2) Dai et al. 2020 show checkable harmonic and durational boundary conventions; Dai et al. 2021, Temperley and Nobile
  (pending re-review) add a generated-output check and rock and pop cadence conventions (Dannenberg-lab items not
  independent).
- (3) Jointly: seams can be generated from both sides and checked against stated conventions.
- (4) Conceded: Pati et al.'s listeners did not prefer two-sided inpainting; boundaries are ambiguous (de Clercq) and
  cadences optional and style-relative (Temperley 41% without; Nobile post-1991), so a passed check is not a seamless
  transition.

## D9 Search trail
- **Decision**: no new topic search (1 counted direct link); identity lookups logged with tag `RP-104 identity`.
