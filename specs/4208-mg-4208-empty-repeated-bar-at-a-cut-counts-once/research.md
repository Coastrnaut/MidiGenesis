# Research: MG-4208

- Decision: an empty `BAR` line is one with only blank or `#` lines before the next line of the pattern.
  Rationale: a comment adds nothing to the MIDI; any overlay or setting line under it would be lost or doubled.
  Alternatives: count only note lines as content (rejected: an overlay under the first line would then be dropped).
- Decision: the second line is checked against the bar before the empty one.
  Rationale: keeps the "a bar may be missing" check; the doubled line is read as if it were written once.
  Alternatives: skip all checks after a doubled line (rejected: a lost bar could pass).
- Decision: the text is not edited. Rationale: research's export of w2063:001 gives the same MIDI with and without the
  doubled line; leaving the text keeps the record true to the replies. Alternatives: take out the empty line (rejected:
  an edit nobody asked for).
- Decision: only the final bar check marks the seam. Rationale: the reading decision runs the rule on trial texts.
