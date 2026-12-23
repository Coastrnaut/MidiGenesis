# Research: MG-1719

## R1 Which side changes
- Decision: the README follows the tool. Rationale: the usage words are matched by other tests (tests/cli) and the tool
  is the truth an operator meets. Alternative: generate the usage from the README (a build-time doc read, which the
  documentation rules forbid).

## R2 Readers of the old block
- The text block is a plain `text` fence; the docs-check hosts and examples sections only read `mg-verify`/`mg-usage`
  blocks and the command pages (README.md and four guides), so no other check reads it (grep found no other copy).

## R3 Comparison
- CMake `string(REPLACE "\r" "")`, split on newlines; a line that does not start with two spaces is a failure
  (it would be a header the tool added). Lists with `;` or brackets are escaped by comparing indexed lines read with
  `file(STRINGS)`-free splitting (`string(REGEX MATCHALL "[^\n]*\n")`).
