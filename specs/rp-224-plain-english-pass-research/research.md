# Research: RP-224 decisions

- **D1 Target list.** Decision: T1..T11 of the RP-189 merge map section 3. Rationale: they are research's living topic
  files after the cut; R1..R8 are frozen or registered. Alternative: all 225 living docs today; rejected because most
  merge into the 11 and would be rewritten twice.
- **D2 Timing.** Decision: rewrite each doc only after its last RP-223 wave and RP-235. Rationale: avoids three features
  editing the same file and avoids polishing text that is about to move. Alternative: rewrite now; rejected (collision
  with the two agents editing under RP-223 and RP-235).
- **D3 Sentence length.** Decision: 30 words. Rationale: common plain-language guidance puts average sentences near 15
  to 20 words; 30 is a hard ceiling that flags only the clearly long ones. Alternative: 25; rejected as too many hits
  in tables of reasons.
- **D4 Regex-like markers.** Decision: a short list of marker characters described in words (backslash then one of
  d, s, w, b; dot then star or plus; caret after an opening bracket or quote; a bracketed range such as zero to nine;
  question mark after an opening parenthesis; dollar sign closing a quoted pattern), looked for only inside inline and
  fenced code. Rationale: a first pass over all prose gave hundreds of false hits from bold and italic markers and
  Windows paths; a pattern a reader must read or type is always written as code. Each hit is checked by eye.
  Alternative: a full parser; rejected as overkill for docs.
- **D5 Abbreviations.** Decision: a word of two or more capital letters, or capitals followed by digits, or a letter
  followed by digits used as an id (for example X06, T6). "Used before definition" means its first appearance has no
  explanation in the same or next sentence and no glossary link. The baseline counts candidates by a simple scan; the
  undefined count is checked by hand on a sample (README.md gives the result: an upper bound for strict misses).
- **D6 Glossary owner.** Decision: engineering's MG-1169 owns the one shared glossary; research sends a proposal.
  Rationale: the acceptance says "one glossary"; two would drift.
- **D7 Reader review.** Decision: reviewer is anyone who did not edit the doc in this feature; FAIL lists failed check
  numbers. Rationale: the acceptance names a non-writer review.
