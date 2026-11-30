# Research: MG-187 Generator tools

## D1 One generic run tool plus typed convenience tools
- **Decision**: `generator.run` accepts any strategy id (pattern-validated, existence checked by the registry); convenience tools
  restrict `strategy` to an enum of strategies serving their roles (computed from the registry at registration).
- **Rationale**: ~250 strategies exceed the 256-value enum bound for one tool and would bloat `tools/list`; discovery is
  `engines.search` (MG-186). Convenience enums give models a closed choice for common parts.
- **Alternatives**: one tool per strategy (rejected: hundreds of tools); one tool per category (rejected: 31 tools, many tiny).

## D2 Parameters as a list
- **Decision**: `params` = array (<= 32) of `{name, value}`; duplicates refused by the handler; names and ranges validated by the
  registry (`registry.unknown_param`, `registry.param_range`) and reported as tool errors at `/params`.
- **Rationale**: input objects must be closed (MG-183); a union object of every parameter name would couple the schema to the
  catalog and could exceed 64 properties.

## D3 Provenance and fingerprint
- **Decision**: provenance = strategy id, version, category, `seed`, `substream` (= strategy id), full parameter map (declared
  defaults filled exactly as the registry does), method origin (catalog `provenance`, <= 512 bytes), context summary and
  `gen::catalogFingerprint(notes)` (SHA-256 of the canonical note list) plus `tool`/`tool_version`.
- **Rationale**: the fingerprint is the catalog's own (MG-059), so tool results can be compared with docs/catalog/strategies.md.

## D4 Context construction
- **Decision**: chords one per bar, cycled, starting at `start_bar`; an item is tried as a roman numeral when it matches the MGL
  roman syntax (`theory::romanToChord` in the key), otherwise as a chord symbol; ChordEvent symbol spelled with the key's
  flat preference, `roman` kept when given. Default chord: the key's tonic triad (degrees 1-3-5 of the scale).
- **Rationale**: roman numerals reproduce the catalog fixture exactly; symbols are what users usually say.

## D5 Apply path
- **Decision**: build `mgl::Transaction{base_revision, [adjust_track{track, engine}, regenerate_phrase{track, section | from..to,
  seed}]}` and call `WorkspaceSessions::createCandidate` (optionally from a candidate). Pre-check section overrides with an
  engine in the region → `mcp.generator.section_override`.
- **Rationale**: candidates must be produced only by the transaction engine (MG-185), which enforces locks and revisions;
  the pre-check keeps provenance truthful. Parameter overrides are not part of the transaction vocabulary, so the plan's track
  parameters apply (documented non-goal).
