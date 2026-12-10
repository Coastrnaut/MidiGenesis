# Feature Specification: Recipes interface, validation, CLI and MCP tools

**Feature Branch**: `round8/mg-1068-1069-recipes` (group G16; spec folder `specs/1068-mg-1068-recipes-interface-validation-cli-mcp`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1068 (Round 8, handle F19-a, group G16, wave 3, start PRE: branch only, merged into main only through the
Round 8 batch gates). Master plan `round8-master-plan.md` section R8F19 (curated first-song recipes and strategy
lifecycle) and acceptance R8F19-AC01 (stable id) and R8F19-AC03 (recipe). Predecessors MG-1010, MG-1018, MG-1023,
MG-1030 and MG-1032 (merged into the branch first). Files named by the plan: the recipes interface header (published
first as the contract), its implementation, the `recipes` CLI command, the MCP recipe tools and tests. MG-1069 (recipe
lifecycle and promotion) builds on this interface and keeps its own lifecycle table; MG-1056, MG-1059, MG-1063,
MG-1066 and MG-1072 order themselves after it.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Which compose settings may a caller override, and which come only from the recipe? → A: Only the tempo (inside the
  recipe's tempo range), the seed and the title; key, meter, form, roles, strategies, instruments and ranges come only
  from the recipe. A different key or form is a different recipe (or a new version).
- Q: How is a recipe document identified as a recipe, and how is it versioned as a format? → A: A JSON object with
  `"schema": "mg.recipe/1"` (required, exact); members are closed (an unknown member is `recipe.bad_json`); the built-in
  catalog serialises to the same format, so `recipes show --json` output validates unchanged.
- Q: Can one recipe use the same role twice (for example two lead parts)? → A: No: one entry per role, so the song has
  one track per role (`recipe.duplicate_role`); a second part of the same kind needs a different role.
- Q: What does the range move do when a note cannot be moved into the declared range? → A: It always can: a pitched
  range spans at least an octave (FR-006 `recipe.range`), so an octave move always lands inside; locked notes do not
  exist in a freshly composed song. The moves are counted per role in the manifest.
- Q: Is the order of findings and of the catalog part of the contract? → A: Yes: catalog order is the built-in order of
  FR-003; findings are ordered by field path in document order (top-level members in FR-002 order, then roles by index),
  so CLI, MCP and tests compare lists exactly.

## User Scenarios & Testing *(mandatory)*

The users are a person who wants a first audible song sketch without any account or key (CLI first, studio later),
an AI client on the MCP server that needs to know which curated combinations exist and whether a proposed one is valid,
and the engineers and researchers who will compare and promote recipes (MG-1069, the experiment kit).

A **recipe** is a small, named, versioned, curated combination of existing registered generator strategies: which
roles play, which strategy and instrument each role uses, the pitch range each role may use, a tempo range with a
default, a key, a meter and a form. A recipe adds no new generation algorithm.

### User Story 1 - List, show and compose a curated recipe (Priority: P1)

A person runs `midigenesis recipes list`, picks the pop first-sketch recipe and runs `midigenesis recipes compose
pop_first_sketch --seed 7 --out sketch.mid --manifest sketch.json`. They get a Standard MIDI File with exactly the
recipe's roles and form, offline, and a manifest that states what was produced.

**Why this priority**: R8F19-AC03 and the R8F19 goal of a first audible coordinated sketch without key or account
(the pop-first slice of the master plan, section 3.3).

**Independent Test**: compose every built-in recipe with fixed seeds; an independent reader of the written MIDI file
checks the track roles, the section layout, the tempo and that every pitched note lies inside its role's declared
range.

**Acceptance Scenarios**:

1. **Given** the built-in catalog, **When** `recipes list` runs, **Then** every recipe is listed once with its id,
   version, name, use case and roles, in a stable order.
2. **Given** `pop_first_sketch`, **When** it is composed with seed 7, **Then** the MIDI file has one track per recipe
   role (and no other), the sections of the recipe form in order, the recipe's default tempo, every pitched note inside
   its role's declared range, and the manifest names recipe id, version, seed, tempo, key, meter, form, the per-role
   strategy and note counts and the SHA-256 of the MIDI bytes.
3. **Given** the same recipe, seed and build, **When** composed twice, **Then** the MIDI bytes are identical.
4. **Given** a tempo inside the recipe's tempo range, **When** given with `--tempo`, **Then** it is used; **Given** a
   tempo outside it, **Then** the command is refused (`recipe.tempo_range`) and no file is written.

---

### User Story 2 - Validate a recipe and refuse invalid ones (Priority: P1)

A person or an AI client writes a recipe (a JSON document) and validates it with `midigenesis recipes validate --file
my.json` or the MCP tool `recipe.validate`. Every problem is reported at once, each with a code and the field it
concerns; nothing is composed or written.

**Why this priority**: R8F19-AC03 negative (invalid pairing refused) and the planned `recipes validate` command.

**Independent Test**: a table of planted invalid recipes, each with exactly one defect, gives exactly the expected code
and field; the valid built-ins give no finding.

**Acceptance Scenarios**:

1. **Given** a recipe whose bass role uses a drum strategy, **When** validated, **Then** it is refused with
   `recipe.role_pairing` naming the role and strategy.
2. **Given** a recipe naming a strategy that does not exist, **Then** `recipe.unknown_strategy`; a disabled strategy,
   **Then** `recipe.disabled_strategy`; in both cases no other strategy is substituted.
3. **Given** a role range that is reversed, narrower than an octave, outside 0..127, outside the role instrument's
   range or outside the role's arrangement lane, **Then** `recipe.range` naming the role.
4. **Given** a tempo range that is reversed, outside 40..200 BPM, or a default outside the range, **Then**
   `recipe.tempo_range`.
5. **Given** an unknown base preset, form, instrument, key scale, a duplicated role, no roles, an unsupported meter, an
   unknown or out-of-range strategy parameter, or a malformed id or version, **Then** the matching code (see FR-006).
6. **Given** a recipe with several defects, **Then** all of them are reported, in field order.

---

### User Story 3 - Stable recipe ids and explicit migration (Priority: P1)

A saved composition, a script or a later experiment refers to a recipe by id. Loading that id later gives the same
recipe; if a recipe was renamed, the old id resolves only through an explicit migration entry that is reported; an
unknown id is refused, never replaced by another recipe.

**Why this priority**: R8F19-AC01.

**Independent Test**: a synthetic catalog with one migration entry resolves the old id to the new recipe with a
reported migration; an unknown id fails with `recipe.unknown`; a composed song records the recipe id and version.

**Acceptance Scenarios**:

1. **Given** a recipe id in the catalog, **When** resolved, **Then** that recipe is returned with no migration note.
2. **Given** an id listed only as a migration source, **When** resolved, **Then** the target recipe is returned and
   the result states the old id, the new id and the recorded reason; the CLI prints that line.
3. **Given** an unknown id (including near misses such as a different case or a trailing space), **When** resolved,
   **Then** `recipe.unknown` and no recipe; no suggestion is applied automatically.
4. **Given** a recipe that names a strategy, **When** composed, **Then** the composition records exactly that strategy
   id for the role (never a hidden replacement) and records `recipe` = `<id>@<version>`.
5. **Given** a catalog whose migration entry points to a missing recipe, or reuses a recipe id as a migration source,
   **Then** the catalog is refused with `recipe.bad_migration`.

---

### User Story 4 - MCP clients read and check recipes (Priority: P2)

An AI client on the MCP server lists the recipes, reads one, and checks a proposed recipe, all read-only and typed.

**Why this priority**: the plan's MCP recipe tools; AI clients must not have to guess combinations.

**Independent Test**: call `recipe.list`, `recipe.describe` and `recipe.validate` through the tool registry; outputs
match the CLI's for the same recipe; unknown ids and invalid inputs are typed errors; no tool changes any session,
project or file.

**Acceptance Scenarios**:

1. **Given** the server, **When** `recipe.list` is called, **Then** it returns the same ids, versions and order as
   `recipes list`.
2. **Given** `recipe.describe` with a known id, **Then** the full recipe and any migration note; unknown id, **Then**
   a typed error `recipe.unknown` at `/id`.
3. **Given** `recipe.validate` with a recipe object, **Then** `valid` and the findings list equal the CLI validation
   of the same JSON.
4. **Given** any of the three tools, **Then** its side-effect class is read-only and its input schema is closed
   (unknown properties refused by the registry).

### Edge Cases

- A recipe JSON file larger than 256 KiB, not UTF-8, with duplicate keys or not an object: refused with the JSON
  helper's code before validation (no partial read).
- A recipe whose form has a section shorter than the recipe's chord length: allowed, as for presets (the song engine
  already falls back to one bar per chord).
- A role whose minimum section energy silences it in every section of the form: `recipe.silent_role` (a role that
  never plays is a recipe defect).
- A drum or percussion role: no pitch range is required; a range given for it is refused (`recipe.range`), since drum
  pitches are instrument keys, not a register.
- `--seed` 0 and the largest 64-bit seed are accepted.
- Composition fails inside the song engine (for example a strategy fails in a section and the engine's documented
  fallback runs): the fallback is reported in the manifest and on standard output, as the song engine already reports
  it; nothing is hidden.
- `--out` path cannot be written: exit code 3, no manifest written.
- Composing an invalid recipe (from `--file`): refused with exit 5 and the same findings `validate` prints; nothing
  is composed or written.
- MCP inputs arrive already parsed by the protocol layer (which refuses malformed JSON); the tool schema bounds the
  document (string lengths, role and parameter counts), so oversize or malformed documents never reach validation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recipes interface MUST be one public header of the Qt-free core (no Qt, no network, no file I/O in
  the core functions; the CLI does the file I/O) published before its implementation as the feature contract.
- **FR-002**: A recipe document (JSON object, `"schema": "mg.recipe/1"`, closed members) MUST carry: id (stable, ASCII `[a-z][a-z0-9_]{2,47}`), version (integer 1..999), name, use case,
  description, base preset id, tempo range and default (BPM), key (tonic and scale), meter, form (template id or inline
  `label:bars,...`), and exactly one entry per role (no role twice) with role name, strategy id, instrument name (optional), pitch range
  (pitched roles), minimum section energy and strategy parameter values (optional).
- **FR-003**: The built-in catalog MUST contain, in this order, first-sketch recipes for the five genres of the
  MIDI-for-Ableton briefs over existing strategies only: `pop_first_sketch`, `rock_first_sketch`, `lofi_first_sketch`,
  `rnb_first_sketch`, `trap_first_sketch`, each version 1, each valid, each with a short form of 16 to 32 bars for a
  first sketch; their exact contents are the table in data-model.md ("Built-in recipes"). The table starts from each
  role's strategy and instrument in the existing preset of that genre and departs from it only where the preset's
  strategy does not declare the role (rock guitar, lofi bass and rnb strings; data-model.md implement note);
  validation (not assumption) proves every strategy serves its role. The catalog carries an explicit migration table, empty at first.
- **FR-004**: Resolving an id MUST return the recipe with that exact id, or, when the id is only a migration source,
  the target recipe with a migration note (old id, new id, reason); otherwise `recipe.unknown`. No case folding,
  trimming, prefix or similarity matching.
- **FR-005**: Validation MUST check every field and return every finding (code, field path, message) in field order;
  a recipe is valid only with zero findings. Validation never composes.
- **FR-006**: Finding codes: `recipe.bad_id`, `recipe.bad_version`, `recipe.bad_text` (empty or over-long name, use
  case or description, or a non-printable byte), `recipe.unknown_preset`, `recipe.tempo_range`, `recipe.bad_key`,
  `recipe.bad_meter`, `recipe.bad_form`, `recipe.no_roles`, `recipe.duplicate_role`, `recipe.unknown_role`,
  `recipe.unknown_strategy`, `recipe.disabled_strategy`, `recipe.role_pairing` (the strategy does not declare the
  role), `recipe.unknown_instrument`, `recipe.range` (pitched role range: see data-model.md; the lane is the song
  engine's default arrangement lane of the role, and a pitched role without a lane is bounded by its instrument only),
  `recipe.bad_param` (unknown name, out of range, fraction for an integer parameter, and `min_energy` outside 0..1), `recipe.silent_role`, `recipe.bad_migration` (catalog only), `recipe.unknown`
  (resolution only) and `recipe.bad_json` (document shape: wrong type, unknown or missing member).
- **FR-007**: Composing a recipe MUST use the existing song engine; the base preset supplies only the harmonic
  grammar, bars per chord, groove and humanization settings; everything else comes from the recipe: roles, strategies, instruments,
  ranges, tempo, key, meter and form, and MUST pass each pitched role's declared range to its engine; after
  arrangement, any pitched note outside its role's declared range is moved by octaves into the range and the number of
  such moves is reported (never silent). Every existing compose path without a recipe MUST stay byte-identical.
- **FR-008**: A composition made from a recipe MUST record `recipe` = `<id>@<version>` and the per-role strategy ids
  in its metadata.
- **FR-009**: `midigenesis recipes` MUST offer (only `--tempo`, `--seed` and `--title` override a recipe at compose time) `list [--json]`, `show ID [--json]`, `validate (ID | --file PATH)
  [--json]` and `compose (ID | --file PATH) [--seed N] [--tempo BPM] [--title T] [--out FILE.mid] [--manifest
  FILE.json]`. Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation or unknown id, 6 composition failure. Unknown
  options are usage errors naming the option.
- **FR-010**: The compose manifest (`mg.recipe.compose/1`) MUST name the generator build version, recipe id, version, any migration note, seed,
  tempo, key, meter, form sections (label, start bar, bars), per role: strategy, instrument, declared range, actual
  lowest and highest pitch, note count and range moves, engine fallbacks, and the MIDI byte count and SHA-256.
- **FR-011**: The MCP server MUST offer `recipe.list`, `recipe.describe` and `recipe.validate`: read-only, closed and
  bounded input schemas, capability `catalog.read`, typed errors; no tool composes, stores a candidate, writes a file
  or connects anywhere. Existing tools, their schemas and their `tool_version` values are unchanged; the tool-count
  goldens change only by these three tools.
- **FR-012**: Recipe validation and composition MUST never contact a provider or the network and need no key or
  account.

### Key Entities

- **Recipe**: the versioned curated combination described in FR-002.
- **Recipe role**: one role entry of a recipe (role, strategy, instrument, range, minimum energy, parameters).
- **Recipe catalog**: the ordered list of recipes plus the migration table; the built-in one is fixed in the build.
- **Migration entry**: old id, new id, reason.
- **Finding**: code, field path, message.
- **Compose manifest**: the record of one composed recipe (FR-010).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All five built-in recipes validate with zero findings and compose for seeds 1, 7 and 42, and in 100% of
  those 15 songs the independent check of the MIDI file finds the recipe's roles, form sections, tempo and every
  pitched note inside its declared range.
- **SC-002**: Each planted single-defect recipe (at least one per finding code of FR-006 except `recipe.bad_migration`
  and `recipe.unknown`, which concern catalogs and resolution and are covered by SC-003) is
  refused with exactly its expected code and field; zero planted recipes are accepted.
- **SC-003**: An unknown recipe id is refused in 100% of the planted near-miss cases; a migration source resolves to
  its target with the migration reported in 100% of cases.
- **SC-004**: Composing a recipe twice with the same seed gives identical MIDI bytes; every existing song-engine,
  pipeline and catalog fingerprint test passes unchanged.
- **SC-005**: Composing and writing `pop_first_sketch` (seed 7, Release build, development machine with no other build
  running) takes under 10 seconds of wall time, with no key, account or network.

## Assumptions

- The five first-sketch recipes are curated technical combinations of existing strategies (taken from the existing
  pop, rock, lo-fi hip-hop, R&B and trap presets with explicit ranges and a short form); they carry no listening or
  quality claim. Promotion, evidence grades, retirement and version pairs are MG-1069.
- Saved projects do not yet store a recipe reference other than the composition metadata of FR-008; the studio
  integration of recipes is later Round 8 work (F20/F23).
- Recipe files are written by people or AI clients and are untrusted input: bounded size and strict JSON.
- The MCP tools are read-only; an AI client composes through existing tools or the CLI; adding recipes to the curated
  per-role tool subsets is out of scope.
