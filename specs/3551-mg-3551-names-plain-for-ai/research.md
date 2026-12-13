# Research

- Decision: one line, then redaction, then the cut. Alternative: cut first; rejected, half a secret at the cut would no longer be recognised.
- Decision: a control character becomes a blank. Alternative: leave it out, as the title did; rejected, two words would become one and a private
  word would not be found. The title follows; only titles with a control character between two letters change.
- U+0080..U+009F, U+2028 and U+2029 are line breaks or controls too and are treated the same.
- The musical tools (src/mcp) answer in JSON with their own length limit; a line break there is written as an escape.

## Part 2

- Decision: only a name that is changed by the cleaning carries the number. Alternative: a number field for every track; rejected, it would change every
  registered request and need new prompt versions for songs that have no problem.
- Decision: the number is the track's id. Alternative: its place in the list; rejected, it changes when a track is added between request and answer.
- Decision: the number stands inside the name. Alternative: a second field that the answer must repeat; rejected, the answer form is registered and closed.
- Decision: at most 64 bytes for a track name with its number, the limit an answer already has (`kMaxIngestTrackNameBytes`).
- Decision: the answer's name is looked for among the song's own names first, then among the sent names. No sent name that was changed can equal a name of
  the song, because it gets a further number in that case.
- Withheld names: the filter that replaces names by roles knows the names of the song only. It is given the cleaned form as a second name of the track.
- The default text of an action is not part of a registered prompt; it may change (lead, 2026-12-13).
