# Research

- Decision: one line, then redaction, then the cut. Alternative: cut first; rejected, half a secret at the cut would no longer be recognised.
- Decision: a control character becomes a blank. Alternative: leave it out, as the title did; rejected, two words would become one and a private
  word would not be found. The title follows; only titles with a control character between two letters change.
- U+0080..U+009F, U+2028 and U+2029 are line breaks or controls too and are treated the same.
- The musical tools (src/mcp) answer in JSON with their own length limit; a line break there is written as an escape.
