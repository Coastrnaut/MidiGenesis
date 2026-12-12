# Research: Album cross-track motif link rate with a chance baseline

- **What exists**: the all-voice fingerprint (MG-687), the motif map for declared motifs (MG-703) and the near-duplicate
  guard (MG-746). None gives a link rate for undeclared material.
- **Unit**: the fingerprint unit of four steps (six notes), transposition and tempo invariant. Shorter units link everything,
  longer ones miss inner-voice quotes.
- **Rate**: pooled share of distinct figures. **Alternatives**: share of song pairs with any common figure (near 1 for any
  real album), share of songs (the same problem).
- **Null**: steps of each voice line in random order. It keeps each song's step frequencies, so an album of scale runs gets a
  high baseline. **Alternative**: exchanging songs with other albums, not possible for a single workspace.
- **Known limit**: step shuffling also removes repetition inside a song, so shuffled songs have more different figures than
  real ones. Both rates are shares of different figures, which keeps them comparable; the report prints both counts.
- **Held out**: exact step match with a declared motif. Developed forms (inversion, changed rhythm) are not removed; stated
  in the output note.
- **Name and result key**: `studio album links` and `rate_over_chance`, as the E31 entry reads them.
- **MG-746 decision kept**: the fingerprint step rule is repeated in the new unit because the public call returns located
  units only, not the step lines the null needs; the test compares both on the same songs.
