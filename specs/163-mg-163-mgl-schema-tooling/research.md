# Research: MG-163 MGL schema tooling

## R-163-1 Schema dialect
- **Decision**: JSON Schema draft 2020-12 (`$schema: https://json-schema.org/draft/2020-12/schema` as an identifier only; never
  fetched), using `$defs`/`$ref`, `additionalProperties: false`, `required`, `enum`, `const`, `pattern`, `minItems`,
  `minLength`/`maxLength`, `minimum`/`maximum`, `oneOf`.
- **Rationale**: current published specification (json-schema.org, "JSON Schema: A Media Type for Describing JSON Documents",
  2020-12, and the Validation vocabulary); widely accepted by structured-output and validator tools.
- **Limitations**: `pattern` uses ECMA-262 regular expressions; the patterns used here are a portable subset (anchors,
  classes, alternation, bounded repetition) that `std::regex` ECMAScript grammar evaluates identically. `maxLength` counts code
  points, while the loader limits the title in bytes (≤ 256): the schema states 256 code points and documents the byte rule.
- **Alternatives**: hand-written static JSON file (drifts from code); third-party validator library (new dependency) — rejected.

## R-163-2 Source of truth and agreement
- **Decision**: one field table in core mirroring the closed loader; agreement proven by tests (soundness over every fixture,
  rejection of schema-level invalid fixtures, maximal plan, pattern-vs-notation corpus).
- **Rationale**: the loader is the canonical contract implementation (MG-147); the tests make divergence visible.

## R-163-3 Pinning
- **Decision**: SHA-256 (existing `core/hash.h`) of the canonical text; constants in the header; revision integer.
- **Rationale**: deterministic, reviewable; changes require explicit edits (FR-002).

## R-163-4 Model-facing examples
- **Decision**: short canonical text plans (≤ 20 lines), original material only, each exercised by the compiler; reference text
  is concise Markdown (rules ≤ 25 lines + examples).
- **Rationale**: few-shot examples are the most effective format guidance for language models (OpenAI/Anthropic structured
  output guides recommend schema + examples); concise to save context.

Provenance: schema generation and validation are standard practice; nothing novel claimed; all examples are
original compositions written for this feature; no copied songs, melodies or lyrics, no artist imitation.
