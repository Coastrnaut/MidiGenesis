# Research: Shadow projection and pilot

## R1. Include-only pages instead of copies
- Decision: generate small pages under the build folder that include each spec file by path.
- Rationale: the reader sees the file's own bytes at build time; nothing is mirrored or committed (amendment 001).
- Alternatives: copying files into the manual (forbidden); adding `specs/` as a second source root (would make Sphinx
  treat every spec file as a page and possibly write beside it).

## R2. Byte check by hash list
- Decision: SHA-256 of each tracked file under `specs/`, before and after.
- Rationale: simple, exact and readable; matches the drafted acceptance "byte-identical".

## R3. Copy detection by equal hash with a 200-byte floor
- Decision: tracked file outside `specs/` with an equal hash to a spec file of at least 200 bytes.
- Rationale: catches committed copies and mirrors; the floor avoids false hits on empty or tiny shared templates.
- Alternatives: text similarity (fuzzy, needs tuning; rejected).

## R4. Pilot gate
- Decision: amendment file in this feature's `amendments/` with owner words; `pilot-check` refuses otherwise.
- Rationale: follows the project's amendment convention; 11.10 Q5 requires the owner's amendment.
