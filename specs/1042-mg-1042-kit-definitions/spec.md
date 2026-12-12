# Feature Specification: Typed kit experiment definitions (`mg.kit.definition/1`)

**Feature Branch**: `round8/mg-1042-1110-expkit` (spec folder `specs/1042-mg-1042-kit-definitions`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze; implement waits for MG-1022, MG-1023, MG-1024 and MG-1032)

**Input**: User description: "MG-1042 (F46 KIT-01, group G10): `mg.kit.definition/1` typed experiment definitions
stored outside docs, read by the Qt-free mg_evidence tool; strict schema with explicit migration or refusal of other
versions; redesign mapping of legacy entries to successor definitions. Acceptance R8F29-AC01, AC04, AC05, AC06."

Sources: `docs/lab/engineering/rounds/round8/round8-plan.md` entry MG-1042; `round8-master-plan.md` section 5 (5.1,
5.4 KIT-01) and section 6 (R8F29-AC01..AC06); the F46 planning note on `round8/plan-f27-f06`
(`docs/lab/engineering/rounds/round8/planning/F46.md`, sections 3.1, 6, 8).

## Clarifications

### Session 2026-12-09

- Q: Is a duplicate definition id checked only inside one file, or also across several definitions validated
  together? → A: Both: `kit validate` accepts `--definition` more than once and refuses two files with the same `id`
  (`evidence.kit.duplicate_id`, naming both files); inside one file arm, check and seed ids must be unique (FR-004).
- Q: Which fields does `definition_sha256` cover? → A: The whole canonical definition, `question` text included
  (any edit is a new content identity); catalog files are hashed separately and reported beside it.
- Q: Where does the difference list of a successor record come from? → A: `kit map` writes one row per legacy field
  with the disposition of the FR-009 table plus a required `--differences FILE` (`mg.kit.differences/1`, one
  `{field, legacy, successor, note}` row per change written by a person); an empty list is refused
  (`evidence.kit.differences_empty`), because "no difference" is an equivalence claim.
- Q: How is "no docs read" observed at run time? → A: Every kit command takes `--trace-opens FILE`, which writes
  the list of files the command opened (one canonical path per line); the test compares it with the expected list.
  The option is off by default and writes nothing else.
- Q: Before MG-1043 lands, where does the operation catalog come from? → A: An explicit `--operations FILE`
  (`mg.kit.operations/1`); this feature ships a dev catalog under `tests/evidence/kit/`; MG-1043 later writes the
  real catalog from its registry. The validator never hard-codes operation ids.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Validate a comparison written as data (Priority: P1)

An engineer or research operator writes a small JSON file that describes a comparison of existing operations
(question, brief set and version, seeds, design unit and pairing, arms as operation id + version + parameters,
checks, prespecified analysis, outputs, requested mode and requested budget). `mg_evidence kit validate` reads it,
refuses anything malformed with a named code and field path, and otherwise prints the canonical form of the
definition and its sha256. Two runs on the same file give the same bytes.

**Why this priority**: every later kit step (plan, run, records, checks, promotion) starts from a validated
definition. A new comparison must need a data file only, no code and no rebuild (master 5.1).

**Independent Test**: validate the planted valid definition twice (same canonical bytes and sha256), then each
planted invalid definition (duplicate arm id, missing id, unknown field, wrong type, out-of-range seed, unknown
operation version, path-like id) and check the exit code, error code and field path.

**Acceptance Scenarios**:

1. **Given** a valid two-arm offline definition, **When** it is validated twice, **Then** both runs exit 0 and print
   byte-identical canonical JSON and the same `definition_sha256`.
2. **Given** a definition with two arms named `B`, **When** it is validated, **Then** it is refused with
   `evidence.kit.duplicate_id` naming `arms[1].id`, and nothing is written.
3. **Given** a definition with no `id`, **When** it is validated, **Then** it is refused with
   `evidence.kit.missing_field` naming `id`.
4. **Given** a definition whose arm names an operation id or version the operation catalog does not list, **When**
   it is validated, **Then** it is refused with `evidence.kit.operation_unknown` naming the arm.
5. **Given** a second, different comparison written only as a new JSON file, **When** the same binary validates it,
   **Then** it passes with no rebuild and no source change.

---

### User Story 2 - Versions are migrated explicitly or refused, never coerced (Priority: P1)

A definition names its schema version. The current version is accepted as is. The one older supported form, a
legacy registry entry, is turned into a version-1 draft only by an explicit migration command that lists every
difference. Any other version string is refused; no field is guessed, renamed or defaulted silently.

**Why this priority**: R8F29-AC04 (explicit migration or refusal, no coercion); old experiments are reproduced from
their release, not by promising they run on future builds (master 5.1).

**Independent Test**: validate a definition with `schema` `mg.kit.definition/2`, `/0` and a missing `schema`; run
the migration on a planted legacy entry and compare the draft and its difference list with a golden.

**Acceptance Scenarios**:

1. **Given** a definition with `"schema": "mg.kit.definition/2"`, **When** it is validated, **Then** it is refused
   with `evidence.kit.version_unknown` and the message names the supported version.
2. **Given** a definition missing `schema`, **When** it is validated, **Then** it is refused with
   `evidence.kit.missing_field` naming `schema` (never treated as version 1).
3. **Given** a planted legacy registry entry, **When** `kit migrate` runs on it, **Then** it writes a version-1 draft
   definition plus a migration block that lists every legacy field with its disposition (mapped, not representable,
   or needs a research decision), equal to the golden; the draft is marked `draft` and is refused by `kit validate`
   until the not-representable items are resolved by hand.
4. **Given** a definition with a field of the right name but the wrong type (seed as a string `"101"`), **When** it
   is validated, **Then** it is refused with `evidence.kit.type` (no string-to-number coercion).

---

### User Story 3 - Definitions never depend on prose under docs (Priority: P2)

The definition reader takes every input from an explicit path or an id resolved through an explicit catalog file.
It never opens a file under `docs/`, and a definition cannot point at one.

**Why this priority**: R8F29-AC05 (no prose read; planted dependency caught); shared execution with R8F42-AC02.

**Independent Test**: a definition whose brief-set id or parameter value is a path (`docs/lab/x.md`, `../x`, an
absolute path) is refused; the kit sources are covered by the repository's docs-literal scan, and a planted
`docs/` literal in a kit source file is reported with file and line.

**Acceptance Scenarios**:

1. **Given** a definition whose `brief_set.id` is `docs/lab/briefs.md`, **When** it is validated, **Then** it is
   refused with `evidence.kit.path` (ids are simple ids, never paths).
2. **Given** a planted kit source file containing a `docs/` path literal, **When** the docs-literal repository check
   runs over the kit sources, **Then** it fails naming that file and line.
3. **Given** a valid definition and a decoy `docs/` tree beside it, **When** it is validated with an open-file trace,
   **Then** the trace lists only the definition, the operation catalog and the brief-set catalog given on the
   command line.

---

### User Story 4 - Map a legacy entry to its successor without claiming equivalence (Priority: P2)

When a legacy registered entry is redesigned as a kit definition, `kit map` writes a successor record: the legacy
entry id and its registry hash, the successor definition id and sha256, the explicit difference list, and an
equivalence field that stays `not_claimed` until research signs off. The legacy registry and every old result stay
byte-unchanged.

**Why this priority**: R8F29-AC06 (differences explicit, old result unchanged, no false equivalence; evidence
research signoff).

**Independent Test**: run `kit map` on a planted legacy registry copy and a successor definition; compare the record
with a golden; check the registry copy's sha256 before and after; try to write `equivalence` = `equivalent`
without a signoff reference and expect a refusal.

**Acceptance Scenarios**:

1. **Given** a planted legacy entry and a successor definition, **When** `kit map` runs, **Then** it writes
   `mg.kit.successor/1` with `equivalence` = `not_claimed` and a non-empty difference list, and the registry file's
   sha256 is unchanged.
2. **Given** `--equivalence equivalent` with no `--signoff` reference, **When** `kit map` runs, **Then** it is
   refused with `evidence.kit.equivalence_unsigned`.
3. **Given** a legacy entry id that the registry does not list, **When** `kit map` runs, **Then** it is refused with
   `evidence.kit.legacy_unknown`.

---

### User Story 5 - Scaffold a minimal offline definition (Priority: P3)

`kit scaffold` writes a minimal valid version-1 definition for a given id: offline development mode, budget 0, one
placeholder arm pair taken from the operation catalog. It never plans or dispatches anything.

**Why this priority**: KIT-01 slice ("scaffold never dispatches"); reuses the MG-752 new-experiment concept as a
tiny typed scaffold (master 5.3).

**Independent Test**: scaffold into an empty folder, validate the result (pass), check no other file was written and
the command has no network or process side effect.

**Acceptance Scenarios**:

1. **Given** an id `dev-x1-pocket`, **When** `kit scaffold` runs, **Then** it writes one file that `kit validate`
   accepts, with `requested_mode` `offline_development` and `requested_budget_usd` `"0"`.
2. **Given** an existing output file, **When** `kit scaffold` runs, **Then** it is refused and the file is unchanged.

---

### Edge Cases

- A definition larger than the bounded input size (1 MiB) or nested deeper than the bounded depth is refused before
  parsing completes (`evidence.kit.too_large`).
- Duplicate JSON object keys are refused (`evidence.kit.duplicate_key`), never last-wins.
- Invalid UTF-8 or a byte-order mark is refused.
- Integers outside the 64-bit signed range, fractions where an integer is required, and seeds outside 0..2^32-1 are
  refused; nothing is rounded.
- An empty `arms` or `seeds` list is refused; one arm is refused (a comparison needs at least two arms).
- `requested_mode` `offline_development` with a non-zero `requested_budget_usd` is refused
  (`evidence.kit.mode_budget`); a definition never grants authorization in any mode.
- Money is an exact decimal string with at most 6 decimals; a JSON number for money is refused.
- A parameter object holds only scalars and lists of scalars; nested objects in `params` are refused.
- A legacy registry file that is unreadable, not JSON, or has no `entries` list is refused before any output
  (`evidence.io.read` exit 3, or `evidence.kit.type` exit 5 naming `entries`).
- `kit scaffold` with an operation catalog of fewer than two operations or an empty brief-set catalog is refused
  with `evidence.kit.range` naming the catalog; nothing is written.
- The same file validated under Windows and Linux line endings gives the same canonical bytes (canonical form is
  re-serialised, not the input bytes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence kit validate --definition FILE --operations FILE --brief-sets FILE` MUST read exactly
  those three files and refuse any definition that is not a JSON object of schema `mg.kit.definition/1` with exactly
  the fields of the data model (required: `schema`, `id`, `question`, `brief_set`, `seeds`, `design`, `arms`,
  `checks`, `analysis`, `outputs`, `requested_mode`, `requested_budget_usd`; no other field).
- **FR-002**: Every refusal MUST exit 5 (validation) with a code from the closed set `evidence.kit.missing_field`,
  `unknown_field`, `type`, `range`, `duplicate_id`, `duplicate_key`, `version_unknown`, `operation_unknown`,
  `brief_set_unknown`, `path`, `mode_budget`, `too_large`, `encoding`, `draft`, `equivalence_unsigned`,
  `legacy_unknown`, `differences_empty`, `exists` and the JSON field path of the first
  fault in document order (the order of the input bytes; for cross-file rules, the later file); nothing is
  written on a refusal.
- **FR-003**: Ids (definition id, arm ids, check ids, analysis ids, brief-set id) MUST be simple ids: 1-64 characters
  from `a-z`, `0-9`, `-`, `_`, `.`, starting with a letter or digit, with no `..`, `/` or `\`; anything else is
  refused with `evidence.kit.path` when it contains a path separator or `..`, otherwise `evidence.kit.range`.
- **FR-004**: Definition ids MUST be unique across the `--definition` files of one run (FR-001 allows the option
  more than once); arm ids MUST be unique within the definition, check ids unique within `checks`, seeds unique within
  `seeds`; a repeat is refused with `evidence.kit.duplicate_id` naming the second occurrence.
- **FR-005**: Each arm's `operation` and `version` MUST be listed in the operation catalog file (`mg.kit.operations/1`,
  id + version list); MG-1043 supplies the real catalog, and this feature ships a dev catalog fixture for tests.
- **FR-006**: `brief_set` MUST be `{id, version}` and be listed in the brief-set catalog file (`mg.kit.brief_sets/1`);
  an unknown id or version is refused with `evidence.kit.brief_set_unknown`.
- **FR-007**: On success `kit validate` MUST print, inside the `mg.evidence.cli/1` envelope, the canonical
  definition (sorted keys, compact, LF) and `definition_sha256` over those canonical bytes, plus the sha256 of the
  two catalog files it used; output is byte-identical across repeated runs and platforms.
- **FR-008**: The schema version MUST be read from `schema` only; any value other than `mg.kit.definition/1` is
  refused with `evidence.kit.version_unknown` naming the supported version; a missing `schema` is
  `evidence.kit.missing_field`. No field is renamed, defaulted or type-converted.
- **FR-009**: `kit migrate --registry FILE --entry ID --out FILE` MUST turn one legacy registry entry
  (`scripts/experiments/evidence_registry.json` form, read from the explicit path) into a version-1 draft
  definition with `"draft": true` and a `migration` block listing each legacy field (`cost`, `depends_on`,
  `depends_reason`, `entry_sha256`, `feature`, `id`, `inputs`, `outputs`, `r6`, `runner`, `studio_steps`) with one
  disposition from `mapped`, `not_representable` or `research_decision`; `kit validate` refuses a draft with
  `evidence.kit.draft` until a person removes the block and resolves each item.
- **FR-010**: The definition reader and every kit command MUST open no file under any `docs/` folder; ids are never
  resolved against the file system except through the two catalog files; legacy `inputs` paths are copied as text
  into the migration block and never opened.
- **FR-010a**: Every kit command MUST accept `--trace-opens FILE` and, when given, write the canonical path of each
  file it opened, one per line; without the option it writes no trace.
- **FR-011**: The kit source folder MUST be added to the docs-literal repository check introduced by MG-1022 (its
  scanned-file list), so a planted `docs/` literal in a kit source is reported with file and line.
- **FR-012**: `kit map --registry FILE --entry ID --successor FILE --out FILE [--equivalence not_claimed|equivalent
  --signoff REF]` MUST write `mg.kit.successor/1` with legacy id, legacy `entry_sha256`, registry file sha256,
  successor id and `definition_sha256`, the difference list (the per-field disposition rows plus the person-written
  rows of the required `--differences FILE`, `mg.kit.differences/1`; an empty list is refused with
  `evidence.kit.differences_empty`), and `equivalence`; the default is `not_claimed`;
  `equivalent` without `--signoff` is refused with `evidence.kit.equivalence_unsigned`; an unknown entry is
  `evidence.kit.legacy_unknown`.
- **FR-013**: `kit migrate` and `kit map` MUST NOT modify the registry, `frozen.json` or any result folder; they
  write only their `--out` file, atomically, and refuse an existing `--out`.
- **FR-014**: `kit scaffold --id ID --operations FILE --brief-sets FILE --out FILE` MUST write one minimal valid
  definition in `offline_development` mode with budget `"0"`, refuse an existing `--out`, and never plan, run,
  start a process or open a network connection.
- **FR-015**: `requested_mode` MUST be one of `offline_development`, `mock`, `replay`, `dry_run`, `local_model`,
  `paid`; `requested_budget_usd` is an exact decimal string (`0` or up to 6 decimals); `offline_development`,
  `mock`, `replay` and `dry_run` require budget `0` (`evidence.kit.mode_budget` otherwise). The definition records a
  request only: no command of this feature grants or checks authorization (that is MG-1043 and MG-1078).
- **FR-016**: Inputs MUST be bounded: `question` 1-500 characters, every other string 1-256 characters except
  `note` texts (at most 1000); definition file at most 1 MiB, JSON depth at most 16, at most 16 arms, 1024
  seeds, 64 checks and 32 parameters per arm; strict UTF-8 with no BOM; duplicate object keys refused.
- **FR-016a**: The schema document `resources/kit/definition-1.schema.json` MUST list exactly the fields, types and
  enumerations the validator accepts; a test compares the two and fails on any difference, so the document cannot
  drift from the reader; the reader's table is printed by `kit validate --describe` for that comparison.
- **FR-017**: The kit code MUST stay Qt-free and network-free (mg_evidence link guard) and use the shared error,
  JSON precision and simple-id helpers of MG-1023, MG-1024 and MG-1032 instead of local copies.
- **FR-018**: Tests MUST use planted dev fixtures only (definitions, catalogs, a planted copy of two legacy registry
  rows); no test reads `out/`, the holdout, or the real registry file.

### Key Entities

- **Definition (`mg.kit.definition/1`)**: one comparison of existing operations; fields listed in FR-001; identity is
  `id`; content identity is `definition_sha256` over the canonical bytes.
- **Arm**: `{id, operation, version, params}`; `params` maps simple ids to scalars or lists of scalars.
- **Operation catalog (`mg.kit.operations/1`)**: list of `{id, version}` the validator accepts; owned by MG-1043.
- **Brief-set catalog (`mg.kit.brief_sets/1`)**: list of `{id, version, sha256}` of approved brief sets.
- **Migration block**: per legacy field, its disposition and note; present only in drafts.
- **Successor record (`mg.kit.successor/1`)**: legacy entry reference, successor reference, differences,
  equivalence (`not_claimed` | `equivalent` with a signoff reference).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F29-AC01): the valid planted definition validates to byte-identical output in 2 of 2 runs, and each
  of at least 12 planted invalid definitions is refused with its expected code and field path (12 of 12).
- **SC-002** (R8F29-AC01, data only): a second comparison added as one new JSON file validates with the same binary;
  the build graph is unchanged (no source or CMake edit in that change).
- **SC-003** (R8F29-AC04): 3 of 3 wrong-version cases (`/0`, `/2`, missing) are refused; 0 fields are coerced in
  the type-mismatch cases; the migration draft of each of 2 planted legacy entries equals its golden.
- **SC-004** (R8F29-AC05): the open-file trace of a validate run lists exactly the 3 named files; the planted
  `docs/` literal is reported with its file and line; 3 of 3 path-like ids are refused.
- **SC-005** (R8F29-AC06): the successor record of each planted entry equals its golden with `equivalence`
  `not_claimed`; the planted registry copy's sha256 is equal before and after 4 of 4 `kit migrate`/`kit map` runs;
  an unsigned `equivalent` claim is refused.
- **SC-006**: the scaffolded definition validates (1 of 1) and the scaffold run writes exactly one file.

## Assumptions

- MG-1043 owns the operation registry; until it lands the validator reads the catalog from an explicit file, and the
  tests use a dev catalog fixture. MG-1043 later produces that file from its registry (`kit operations`).
- Dev definitions and catalogs used by tests live under `tests/evidence/kit/`; the JSON schema document of
  `mg.kit.definition/1` lives in the MG-1018 resources tree (`resources/kit/`), listed in `resources/MANIFEST.json`
  as data (digest-checked, neither embedded nor installed). No definition is stored under `docs/`.
- "Old supported version" (R8F29-AC04) is the legacy registry entry form: there is no earlier kit schema; it is
  handled only by explicit `kit migrate`, never read as a definition.
- Research signs equivalence (AC06 evidence "Research signoff"); engineering never sets it by default.
- Command verbs (`kit validate`, `kit migrate`, `kit map`, `kit scaffold`) follow the F46 note's default (section 8
  item 3); `kit plan` and `kit run` belong to MG-1043.
- Implementation waits for MG-1022 (held until after the paid window), MG-1023/1024 (G6) and MG-1032 (G7); this
  feature is pipelined to analyze only.

## Out of Scope

- Planning attempt ids, pairing, modes, authorization and any execution (MG-1043, MG-1078).
- Attempt records and artifacts (MG-1044), checks and listening packets (MG-1045), dev corpus and promotion (MG-1046).
- Changing `experiments.cpp`, `frozen.json`, `evidence_registry.json`, runner checks or any registered-run rule
  (unchanged until X06; MG-1085 retires entries).
