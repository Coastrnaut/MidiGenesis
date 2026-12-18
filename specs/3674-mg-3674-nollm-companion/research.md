# Research: MG-3674

## R1. Where coverage comes from

- **Decision**: The catalogue enumerates directive types. Every chart writes every type that is in the catalogue for
  its dialect and version, with seeded values. Charts of alternate rounds (((k-1) div 6) odd) also write every type
  the catalogue does not list for their pair (including `take.overlap` and `other.unknown`), marked
  `in_place: false`. The other charts read cleanly, so their edit plans reach the writer.
- **Rationale**: Coverage is guaranteed by construction, not by chance. The off-catalogue uses give research
  refusal data.
- **Alternatives**: Random sampling of directives. Rejected, because coverage would then depend on the seed.

## R2. What `in_place` means

- **Decision**: `in_place` says only whether the generator's catalogue lists the type for this dialect and version.
  It is a fact about the generator. It is not a claim about what the product will do.
- **Rationale**: Research asked for "the list of directive ids and types", with no expected effects. The flag
  describes the input, not the result.

## R3. Seeds

- **Decision**: The chart seed is splitmix64 of (set seed + chart number), using the existing core function. Inside a
  chart, one splitmix64 stream picks values.
- **Rationale**: Each chart can be regenerated alone, and the same function is already used and tested in the core.

## R4. Boundary values

- **Decision**: Each bounded value takes the minimum, the maximum or a seeded middle value, rotating by chart
  number. Every boundary therefore appears within the first three charts of each dialect and version pair. Same-pitch
  overlaps are written in every chart, as their own catalogue type `take.overlap`. Order clauses use count 1, 128
  or a seeded middle value.
- **Rationale**: Deterministic, and small sets still reach every boundary.

## R5. The product report

- **Decision**: For the check, record checkJson verbatim. For the build, use compileChart: the error code and message,
  or the SMF sha256 and size. For edits, extractChart then writeChart, recording their code and message or the
  written sha256 and note counts.
- **Rationale**: The record holds the product's own words, never an interpretation.

## R6. The outcomes hash gate

- **Decision**: `--outcomes-sha256` must be 64 lower-case hex characters. It is recorded and never resolved to a
  file.
- **Rationale**: The release order agreed with research: exports come only after their frozen hash is posted. The
  runner cannot know research's file, and must not.
