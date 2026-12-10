# Research: MG-1118

## R1 Copy versus pinned-commit read
- Decision: byte copy under tests/fixtures with a sha256 constant.
- Rationale: CMake script mode has no clean way to read a commit object without a child process; shallow CI clones; the hash proves equality with the paper pin.
- Alternatives: reading the commit object through `execute_process` (rejected: process dependency, shallow clones).

## R2 Table stability
- Decision: keep `hashes_v2.tsv`.
- Rationale: brief rows store brief id and the prose-string sha256; the file path is not in the table, so the move changes no row.
