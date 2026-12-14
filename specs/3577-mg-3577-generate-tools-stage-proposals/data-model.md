# Data model: MG-3577

- **Produces** (enum): Evidence, DryRun, MusicalMaterial, StoredCandidate, HostAction, OutputFile.
- **Keeps** (enum): Nothing, CandidateOnly, SongWithApproval, File.
- **WriteClass**: name (string), produces, keeps, generateClass (bool), hostControl (bool).
- **WriteClassReport**: generateThatKeepSong, hostAdmissible, missing (sorted name lists); ok() = first two empty.
- **ThemeCell**: track (string), section (string), viaPhrase (bool), phrase (string, empty when direct).
- Clone name rule: `<theme>_<track>_<section>` (upper-cased as written in the plan), then `_2`, `_3`... until no theme
  has the name.
