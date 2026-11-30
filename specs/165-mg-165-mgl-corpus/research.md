# Research: MG-165 MGL corpus

## R-165-1 Genre families and forms
- **Decision**: pop, rock, house (electronic dance), lo-fi hip-hop, jazz, ambient, folk, cinematic, latin; forms built from
  generic section types (intro/verse/chorus/bridge/breakdown/outro); harmony from common-practice and genre-idiomatic generic
  progressions (e.g. ii-V-I, i-VI-III-VII patterns), which are not protectable expression.
- **Rationale**: covers the engine families in the catalog (drums, bass, comp, pad, arp, melody, rhythm, sequence, chaos,
  counterpoint) and both theme and engine tracks.

## R-165-2 Reproduction evidence
- **Decision**: SHA-256 of the SMF bytes written by the existing writer for `compile(plan, seed)`; plus a CLI compile twice
  with `compare_files` for one song.
- **Rationale**: MIDI is the user-visible artifact; the writer is deterministic (MG-015).

## R-165-3 Originality guards
- **Decision**: provenance statement, deny-list of well-known titles, no free text, unique motif identities (MG-153 `mot1-`
  content identity) within the corpus and against existing fixture themes.
- **Limitation**: guards cannot prove non-infringement; melodies were written by hand for this project and are short.
  No external material was consulted or copied.

License: MIT like the repository.
