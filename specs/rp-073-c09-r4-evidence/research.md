# Research decisions: RP-073 (C09-R4)

## D1 Verification order
- **Decision**: Crossref identity on each DOI → cached PDF sha256 vs scout `cache_sha256` (fallback `out/paper-cache`,
  then one lawful re-fetch from `source_url`) → read each locator → merge.

## D2 Hentschel et al. 2025 (Scientific Data)
- **Decision**: `links`, `directness` "direct" (provisional), with `limitations` stating it is a deployment report
  without measured reuse on other machines; read Background p. 2-3, Methods release steps p. 4, Data Records p. 5.
- **Rationale**: symbolic-music corpus snapshots packaged with machine-readable metadata and archived; same standard as
  MOODS (design report) accepted as direct in round 2.
- **Alternatives**: indirect (rejected for now; the re-review may relabel it).

## D3 Polfreman et al. 2006 (Organised Sound)
- **Decision**: indirect (live electronics, audio settings); `scout_directness` "direct". Read Sec 1, Sec 2, Sec 6.
  If the text reports re-realising works from self-describing documentation on other equipment → `links`; if it reports
  only obsolescence of saved settings → `contrary` with bearing beside Guercio et al.
- **Rationale**: spec clarification 2; avoids padding links with a caveat.

## D4 Boutard and Guastavino 2012 (CMJ)
- **Decision**: `contrary`, indirect; bearing: a-posteriori documentation misses process knowledge, so an archive is
  only as complete as what was captured. Read abstract p. 59 and Discussion p. 74-75.

## D5 Argument note (<= 4 sentences)
- (1) RO-Crate (metadata packaging for transfer) and CDE (captured files plus dependencies rerun elsewhere) as the
  counted base; (2) Hentschel et al. (pending re-review) as a music-domain deployment of versioned snapshots plus
  descriptors, reuse not measured; Polfreman if merged as a link; (3) concession: Guercio, Polfreman/Boutard (as
  contrary) and CDE limitations: archives depend on readers and on what was captured; ReproZip partial, not support;
  (4) no measured transfer study in music.

## D6 No-direct queries
- **Decision**: >= 6 queries over OpenAlex and Crossref: "music project archive portability", "DAW project file
  preservation", "symbolic music corpus snapshot release reproducibility", "music software project interchange
  archive", "digital preservation music composition files", "MIDI project archive metadata", plus one chaining step
  (works citing RO-Crate with music in title). Tag `RP-073 no-direct`.
