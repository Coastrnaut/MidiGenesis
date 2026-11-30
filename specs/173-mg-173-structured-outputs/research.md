# Research: MG-173 Structured outputs

Official Anthropic documentation fetched on **2026-11-30** (living documents; re-verify at MG-181/MG-298).

| Page | URL (accessed 2026-11-30) | Facts verified |
|---|---|---|
| Structured outputs | https://platform.claude.com/docs/en/build-with-claude/structured-outputs.md | Request carries the schema in `output_config.format` with `type: "json_schema"` and `schema`; the JSON is returned "in the response's text content block". Supported: basic types, `enum`/`const` (strings, numbers, booleans, nulls only), `anyOf`/`allOf` (with exceptions), local `$ref`/`$defs`/`definitions`, `default`, `required`, `additionalProperties` "must be set to `false` for objects", listed string formats, array `minItems` only 0 or 1. Not supported: recursive schemas, `oneOf`, `not`, complex types in enums, external `$ref`, numerical constraints (`minimum`, `maximum`, `multipleOf`), string constraints (`minLength`, `maxLength`), array constraints beyond `minItems` 0/1, `additionalProperties` other than `false`, `anyOf` in the same object as `type`/`properties`; unsupported features give a 400. Invalid outputs: refusal (`stop_reason: "refusal"`, 200, billed, may not match schema) and `max_tokens` (may be incomplete; retry with higher `max_tokens`). Enum/const capitalization is not guaranteed; compare case-insensitively. Explicit limits per request: 20 strict tools, 24 optional parameters (across all strict schemas), 16 union-typed parameters; "Schema is too complex for compilation" 400 beyond internal limits; 180 s compilation timeout. `output_format` is deprecated (moved to `output_config.format`). Incompatible with citations and message prefilling. Available on all models. |
| Strict tool use | https://platform.claude.com/docs/en/agents-and-tools/tool-use/strict-tool-use.md | `strict: true` top-level in the tool definition; guarantees tool `input` follows `input_schema` and `name` is valid; same schema subset. |
| Handling stop reasons | https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons.md | `max_tokens`: raise or continue; `pause_turn`: send the assistant content back; `refusal`: read `stop_details`; `model_context_window_exceeded`: treat as truncated. |

## R1 Two-layer validation

- Decision: wire schema (provider subset only) validated locally + semantic validator for ranges and
  catalogue membership (presets, engines, instruments, bar/track limits).
- Rationale: the provider subset forbids numeric/length constraints; schema conformance therefore cannot
  express "tempo 40..200"; acceptance requires semantic failure despite schema validity.
- Alternatives: sending `minimum`/`maximum` (rejected: documented 400); trusting constrained decoding
  (rejected: refusals/truncation and casing caveat documented).

## R2 Repair loop

- Decision: total attempts default 2 (1 repair), maximum 4; repair turns: assistant excerpt (<= 2000
  chars) + user reason; never repair refusal, truncation, pause or provider failures.
- Alternatives: raising `max_tokens` automatically on truncation (rejected: spend increase needs MG-176
  budgets and user limits).

## R3 Local provider-subset check

- Decision: refuse before sending (`structured.schema_unsupported`) when the wire schema uses a
  documented unsupported feature or exceeds 24 optional / 16 union parameters.
- Alternatives: let the provider return 400 (rejected: paid round trip, opaque error).

## R4 Bounds

- Decision: reply <= 256 KiB, depth <= 32, <= 100000 nodes; schema depth <= 32; `$ref` resolution depth
  <= 16 (and recursive references rejected).

## R5 Plan schema

- Decision: `planOutputSchema()` mirrors `planToJson`: required title, genre (enum of preset ids), tempo
  (number), key {tonic integer enum 0..11, scale string}, sections[{label, bars, energy; optional type,
  harmony}], tracks[{role enum of role names, engine; optional instrument, notes}]; optional meter, mood,
  themes, provenance. 8 optional parameters, 0 unions.
