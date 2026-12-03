# Research decisions: RP-103 (C17-R2)

## D1 Verification order
- **Decision**: duplicate check (against links, contrary and `dropped_links`) → identity (DataCite/OpenAlex for Zenodo
  DOI; Crossref/OpenAlex for the Frontiers DOI; HAL and OpenAlex W2589014638 for Agres et al.) → cached PDF sha256 →
  locator read → merge.
- **Rationale**: the duplicate check removes Hooked before any network call.

## D2 Hooked 2013 (two scout entries)
- **Decision**: skip both (`doi:10.5281/zenodo.1417599` from scout-music, `openalex:W1500657326` from scout-theory):
  same work as dropped `ismir:2013-000101`. Screening rows: `exclude`, "previously dropped (revision 2 review: fails why
  test); no new grounds".
- **Alternatives**: re-merge as direct (rejected: the review verdict stands until the lead re-reviews; scout labels
  are not authoritative).

## D3 Van Balen et al. 2013 (chorus features)
- **Decision**: `links`, indirect, `music_domain: true`. Locator Abstract; Sec 2.1-2.3; Sec 3, Table 1; Sec 4-5.
  Why test: choruses (the most repeated sections) are acoustically prominent and repetition remains the stronger
  marker. Same group as Van Balen 2015 (not independent). Hash check uses `ismir2013-vanbalen-chorus-features.pdf`; the
  duplicate copy `vanbalen2013-ismir-chorus.pdf` is noted.

## D4 Agres et al. 2016
- **Decision**: `links`, indirect, `music_domain: true`; counterevidence kept (moderate repetition liked least).
  Locator Sec II.B-F, Fig. 2. Venue ICMPC14 (HAL deposit).

## D5 Kaneshiro et al. 2017
- **Decision**: `links`, indirect, `music_domain: true`; OpenAlex ID resolved via DOI and added. Locator Sec 2; Sec 3.3,
  Fig. 4. Counterevidence kept (chorus onset effect weaker than vocal onset).

## D6 Argument note (<= 4 sentences)
- (1) Dai et al. 2020 measure that repeated sections dominate POP909 songs; Van Balen et al. 2015 link repetition
  features to section recognisability, and (pending re-review) Van Balen et al. 2013 find choruses acoustically salient
  (same group), Kaneshiro et al. find listener queries rising after salient structural events.
- (2) Huron 2013 (partial, not counted): fifty recorded works, vocal works excluded, selected for repetition units, so
  the 94% is partly by construction.
- (3) Jointly: recurring material is pervasive and perceptually salient in popular songs.
- (4) Conceded: evidence is correlational or perceptual; Agres et al. (pending re-review) found preference
  non-monotonic in repetition; no study shows hooks anchoring generation or brief adherence.

## D7 Search trail
- **Decision**: no new topic search (R2 has a counted direct link); identity lookups logged with tag `RP-103 identity`.
