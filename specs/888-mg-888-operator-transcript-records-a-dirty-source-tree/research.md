# Research: MG-888

- **Decision**: keep the suffixed commit and add `source_dirty`. **Rationale**: the suffix is what the build says
  (MG-645 provenance); dropping it would hide the state, and a separate boolean is explicit for readers. **Alternatives**:
  strip the suffix and keep only a boolean (loses the raw value the replay compares); keep only the suffix (implicit).
- **Decision**: schema field optional. **Rationale**: transcripts recorded under MG-737 have no such field and must keep
  verifying (SC-003); schema id stays `transcript/1`. **Alternatives**: bump to `transcript/2` (needless for an additive
  optional field).
- **Decision**: the test plants the dirty value. **Rationale**: test results must not depend on the developer's tree
  (FR-005); re-linking the hash chain after editing the header uses the existing transcript_common helpers.
- **Finding**: why the 4 tests failed on a dirty configure: the header's `source_commit` failed the schema pattern, so
  `op verify --schema` returned `schema_invalid` in the schema test and in the chain/redaction/replay paths that verify
  with `--schema` or plant a hex commit.
