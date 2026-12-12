# Data model: MG-1169

- **GlossaryEntry** (`docs/glossary.md`): `## <Term>` heading, definition paragraph of at most 40 words with no regex
  and no abbreviation missing from the glossary, optional `See: <link>` line.
- **MaintainedDoc** (`tests/docs/jargon/maintained-docs.txt`): one repository path per line, `#` comments, no
  wildcards; must exist.
- **AllowedWord** (`tests/docs/jargon/allowed-words.txt`): one ordinary capitalised word per line (README, TODO, OK, ...).
- **Finding**: `file:line: <rule>: <term>` with rules `undefined-abbreviation`, `readme-opening-missing`,
  `readme-regex`, `missing-listed-path`, `duplicate-listed-path`, `glossary-definition`, `glossary-duplicate`; `unused-glossary-entry` is a note, not a failure.
