# Research: RP-183 source checks (2026-12-05)

## Metadata checks (Crossref, OpenAlex with bearer key; 4 OpenAlex calls)

| Work | DOI | Verified metadata | OpenAlex OA status |
|---|---|---|---|
| Huron 2001, Tone and Voice | 10.1525/mp.2001.19.1.1 | Music Perception 19(1):1-64 | closed |
| Krumhansl & Kessler 1982 | 10.1037/0033-295X.89.4.334 | Psychological Review 89(4):334-368 | closed |
| Temperley 1999, What's Key for Key? | 10.2307/40285812 | Music Perception 17(1):65-100 | closed |
| Albrecht & Shanahan 2013 | 10.1525/mp.2013.31.1.59 | Music Perception 31(1):59-67 | closed |

Crossref carries the abstracts of Huron 2001, Temperley 1999 and Albrecht-Shanahan 2013 (read); none for KK 1982.

## Open copies read

- Huron 2001: author-posted HTML (musiccog.ohio-state.edu/Huron/Publications/huron.voice.leading.html), read through
  its Internet Archive capture of 2016-02-15 because the live host failed the TLS handshake. Read in full: Part I rule
  canon, Part II derivations D4-D22.
- Open Music Theory v1 (openmusictheory.github.io; CC BY-SA 4.0): first species, tendency tones and functional
  dissonances, classical cadence types, harmonic syntax, plagal progressions. OMT v2 (Pressbooks) refused automated
  requests (HTTP 403); not bypassed.
- Hutchinson, Music Theory for the 21st-Century Classroom (musictheory.pugetsound.edu/mt21c; GFDL 1.2+): 7.4 cadences,
  13.1 PAC, 26.3 objectionable parallels, 26.4 voice ranges (values are in a figure, not text), 26.5 rules of melody,
  26.6 spacing, 26.7 root-position voice leading, 27.3 V7 to I.
- Key profiles, open secondary: music21 analysis/discrete.py (BSD-3), Essentia src/algorithms/tonal/key.cpp (AGPL-3,
  values read only), partitura utils/globals.py (Apache-2.0), justkeydding src/keyprofile.cc and
  optimizer/key_profiles.py (MIT), Napoles Lopez et al. 2019 (author-posted PDF), Yust "Probing Questions about Keys"
  (author-posted PDF).

## Decisions

- Decision: KK 1982 values are stated (three open implementations agree to two decimals; partitura cites Krumhansl
  1990 p. 30). Rationale: independent agreement. Gap: the 1982 table itself was not read.
- Decision: Temperley 1999 values are stated with provenance (Essentia attributes them to Temperley 1999; partitura
  labels the same values "CBMS" citing Temperley 2007 Table 6.1). Gap: the 1999 table was not read. Pitfall: music21's
  "temperley" and justkeydding's "temperley" are the Kostka-Payne profile of Temperley 2007, not 1999.
- Decision: Albrecht-Shanahan values listed as GAP with provenance: only one open implementation (justkeydding) holds
  them, in two unexplained variants ("albrecht_shanahan1", 3 decimals; "albrecht_shanahan2"). The abstract confirms
  Euclidean distance and a 490/492 train/test split of kern files.
- Decision: rules Huron does not cover (tendency tones, cadences) cite OMT v1 and Hutchinson. Huron states that
  doubling and some other rules are outside his account, and his canon lists no tendency-tone or cadence rules.
- Alternatives considered: secondary copies on document-sharing sites (rejected: not author or publisher posted);
  course-site copies of the Temperley 1999 paper (rejected: not an authorized open copy).
