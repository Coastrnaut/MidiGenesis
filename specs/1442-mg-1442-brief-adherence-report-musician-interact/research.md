# Research: Find a genre profile by text and metre

## R1 Where the words come from

- Decision: the alias table of prompts (ids, names, synonyms), already normalised to lower-case words.
- Rationale: one table; a search and a prompt agree on what "boom bap" means.
- Alternatives considered: a second list in the command. Rejected: it would drift.

## R2 How words are compared

- Decision: both sides lose the spaces between words, then the text must be contained.
- Rationale: "lo fi", "lo-fi", "lo_fi" and "lofi" become one text. "Pop" also finds "Synth pop", which a search should.
- Limit: "artrock" finds "art rock", and a text can match across two words ("kpo" in "k pop"). Harmless in a list of this size.
