# Research: MG-2765

- **Decision**: verify facts by `git show fa57165b3` once at spec time, not in the test. **Rationale**: tests do not
  depend on git history (shallow CI clones). **Alternative**: a git call in the test (rejected: CI clones are shallow).
- **Decision**: fixed substrings (clarification 1). **Rationale**: no regex knowledge needed (CLAUDE.md readability
  rule). **Alternative**: CMake regex (rejected).
- **Decision**: cut the requested record out of the ledger text (from its `"id": "<ID>"` line to the next record's
  `"id": "MG-` line) and read only that slice's `notes` with `string(JSON)`. **Rationale**: the ledger is ~10 MB and
  `string(JSON)` re-parses its input on every call, so walking all features is too slow. **Alternative**: substring
  search over the whole file (rejected: another record could carry the phrases).
- **Facts checked**: fa57165b3 (2026-12-08 19:03:32 -0500) touches studio.py in two hunks at lines 741 and 804, both in
  `class api`; amendment 003 is dated 2026-12-08 (~17:30 EST); MG-769 pass 2026-12-10T01:25:04Z at 539659b55.
