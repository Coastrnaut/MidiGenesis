# Research: MG-147 MGL design contract

## R-147-1 Canonical representation

- **Decision**: Versioned JSON AST is authoritative; text syntax is a projection compiling to it.
- **Rationale**: autocreator.md section 2 mandates it; JSON is the format provider tools and
  structured outputs use (research register R14: schema-constrained output still needs semantic
  checks, so the loader is strict and MG-150 adds semantics).
- **Alternatives**: text as canonical (rejected: harder for tools; ambiguity in formatting);
  MusicXML/ABC-style notation (rejected: those are score formats, which would create the forbidden
  second score model).

## R-147-2 JSON engine

- **Decision**: Reuse `mg::Json` (bounded parser, duplicate-key refusal, sorted-key canonical dump).
- **Rationale**: Already audited in MG-013; deterministic; no new dependency.
- **Alternatives**: third-party JSON schema validator (rejected: new dependency, license review,
  heavier than a closed hand-written schema walk).

## R-147-3 Plan vs score

- **Decision**: AST holds intent (sections, harmony symbols, motif pitches, engine choices), never
  rendered events. Exact-note directives (MG-155) will be patch nodes applied to `mg::Composition`
  through the compiler, not a stored note list.
- **Rationale**: Gate "no second competing canonical score model".

## R-147-4 Time notation

- **Decision**: Durations as reduced whole-note fractions with dots and explicit tuplet ratio
  (`"1/8t3:2"`); positions as 1-based bar + 1-based rational beat. Integer tick conversion with an
  explicit PPQ and meter happens in MG-151 using `mg::TimeMap`.
- **Rationale**: Exact rationals avoid floating error and map to `mg::Rational` (reduced, checked denominator).

## R-147-5 Pitch spelling

- **Decision**: Scientific pitch notation strings, C4 = 60, octave -1..9, accidentals `#`, `##`, `b`, `bb`.
- **Rationale**: Keeps spelling intent for harmony; MIDI number derived in MG-150.

## R-147-6 Safety

- **Decision**: Closed identifier alphabet `[A-Za-z_][A-Za-z0-9_]{0,63}`; titles are the only free
  text and are inert strings (never interpreted). No expression, include, import, path or URL node exists.
- **Rationale**: Untrusted provider output must not be able to express side effects.

## Sources

- autocreator.md §2 "Music language (MGL)"; register R14 (structured outputs), R19 (representation background only).
