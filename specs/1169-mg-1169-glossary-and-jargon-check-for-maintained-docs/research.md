# Research: MG-1169

## R1. Abbreviation detection without regex
- **Decision**: scan prose characters; a token is a maximal run of letters, digits, `-` and `'`; it is an
  abbreviation when, after removing a trailing `s` or `'s`, it has two or more characters, starts with a capital and
  has no lower-case letter (spec FR-005: EBR, MGL, X06, T6). Tokens of the form letters-dash-digits (MG-1169, RP-224,
  R6-265) are ids and skipped.
- **Alternatives**: regex (forbidden, FR-012).

## R2. Prose only
- **Decision**: skip fenced code blocks (lines between ``` fences), inline code between backticks, link targets
  (`](...)`), and HTML comments.

## R3. First-use definition
- **Decision**: a term is defined in a doc when its first occurrence is followed in the same sentence by a parenthesis
  holding a plain expansion (`EBR (evidence-backed record)`) or preceded by its expansion with the term in
  parentheses (`evidence-backed record (EBR)`). A later definition does not count (Edge Cases).

## R4. README opening
- **Decision**: first section = text before the second heading line; the check looks for lines starting
  `What this is:` and `How to run it:`; regex markers as FR-007, found with plain `find` calls on argument tokens.

## R5. Doc list
- **Decision**: build the first list from `git ls-files '*README.md'` outside specs/ and docs/lab/ plus docs/*.md and
  living docs/lab/engineering files that are not dated records; the list is committed, not computed at run time.
