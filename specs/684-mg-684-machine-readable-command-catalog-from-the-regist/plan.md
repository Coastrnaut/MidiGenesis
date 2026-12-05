# Implementation Plan: Machine-readable command catalog from the registration table

**Branch**: `feat/mg-684-command-catalog` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/684-mg-684-machine-readable-command-catalog-from-the-regist/spec.md`
**Ids**: MG-684 = R6-062 (theme T15, kind build, cost offline; informs C20-R2, C11-R1, moves no claim reason).

## Summary

`studio --help --json` (both hosts) prints a `mg.studio.catalog/1` document built at run time from the one studio
registration table (R6-061, `mg::studio::Registry`). Each registration row gains an optional trailing catalog record
(parameter schema, output schema, outcomes, side-effect class, needs, examples, deprecation note); the catalog lists every
row and marks rows without a complete record as incomplete. Parameters are validated against the row's parameter schema
before the command runs (`studio.usage.params`, exit 2). One Qt-free C++ check program (`r6_studio_catalog_check`, linked
into the `mg_core_tests` runner) hosts the five named tests: catalog completeness (in process), help JSON on both hosts,
the generated docs page `docs/cli/command-catalog.md`, the experiment coverage check with planted cases, and the
catalog-only sufficiency client.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (Json), mg_mcp schema validator (`mg::mcp::checkSchema` / `mg::mcp::validate`, draft
2020-12 subset) - both already linked by mg_studio_cli; no new dependency.
**Storage**: none (catalog generated in memory; docs page is a committed text file).
**Testing**: CTest; check program `r6_studio_catalog_check` in the `mg_core_tests` runner; host processes started with
`_popen` only by the two `cli.*` modes (as tests/r6/drafts_provenance/compose_rounds_run_check.cpp does).
**Target Platform**: Windows x64 (MSVC); the catalog code is portable standard C++.
**Project Type**: CLI (studio command family).
**Performance Goals**: `studio --help --json` completes in well under 1 s; sufficiency test under 120 s (TIMEOUT 600).
**Constraints**: Qt-free (mg_studio_cli links only mg_core and mg_mcp; allowlist unchanged); offline, 0 USD; no new exit
code; no user paths in catalog, page or evidence; C++ tooling only (owner rule 2026-12-04).
**Scale/Scope**: 3 built-in commands now; later Round 6 features add dozens of rows without editing the catalog code.

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native Windows toolchain | Pass: MSVC/CMake, no new toolchain. |
| II Offline deterministic core | Pass: catalog is pure data, deterministic key order (Json dumps sorted keys); no network, no provider. mg_core untouched. |
| III Modular, enforced dependencies | Pass: code stays in mg_studio_cli (Qt-free); allowlist link checks unchanged; midigenesis_studio_core still links exactly mg_studio_cli and mg_core. |
| IV MIDI correctness | Not affected (no MIDI path change). |
| V Test-first, evidence | Pass: five named tests written before the implementation they guard; evidence under `.autonomy/evidence/MG-684/`. |
| VI Honest claims | Pass: sufficiency is an acceptance test (lead decision D4), not an experiment; ablation rate reported, not claimed. |
| VII Provenance/privacy/license | Pass: no copied content; no paths or credentials in outputs. |

Post-design re-check: unchanged (Pass).

## Design

### D1 Catalog record on the registration row (src/cli/studio_core.h)

```text
struct CatalogExample { std::vector<std::string> args; int exit = 0; std::string description; };
struct CatalogInfo {
    Json params;                       // parameter JSON Schema (null = missing)
    Json output;                       // schema of the envelope `result` (null = missing)
    std::vector<std::string> outcomes; // result.outcome values (empty: no verdict field)
    std::string sideEffect;            // read | propose | write | provider (empty = missing)
    bool needsConsent = false, needsBudget = false;
    std::string baseRevision = "optional"; // none | optional | required
    std::vector<CatalogExample> examples;  // >= 1 required
    std::string deprecated;            // non-empty: deprecation entry (kept listed, never removed)
};
struct CommandRow { ...existing six members...; CatalogInfo catalog; };   // trailing: existing r.add({...}) rows still compile
```

Rows registered by concurrent features (MG-667, MG-677, MG-707, MG-724) without `catalog` still compile and run; they
appear in the catalog as `complete: false` and fail `core.r6_studio_catalog_schema` and the sufficiency test at their
gate (the spec's detectable failure). Filling the record is one designated-member assignment in their own
`studio_<group>.cpp`.

### D2 Catalog generation (new src/cli/studio_catalog.cpp, header src/cli/studio_catalog.h)

- `Json catalogJson(const Registry&, const HostInfo&)`: document of schema `mg.studio.catalog/1` with `version`
  (`{"major":1,"minor":<entries>}`), `host` (`program`, `persistent_store`), `exit_codes` (the full R6-061 table),
  `placeholders`, `invalid_params` (`{"code":"studio.usage.params","exit":2}`), `command_count`, `commands[]`.
- Entry: `id`, `words`, `group`, `summary`, `params_schema`, `output_schema`, `outcomes`, `side_effect`,
  `needs` (`consent`, `budget`, `base_revision`, `persistent_store`), `exit_codes` (`{code,key,meaning}` from the table),
  `examples` (`{args, exit, description}`), `deprecated` (only when set), `complete`, `missing` (field names).
- `std::vector<std::string> catalogDefects(const Registry&)`: per entry, missing fields, schema subset violations
  (`mg::mcp::checkSchema`; parameter schemas with bounds required, output schemas without), side effect outside the four
  classes, base revision outside {none, optional, required}, exit codes outside the table or without 0/1/2, examples
  without `--json`, whose first word is not `studio`, whose words do not name the command, or whose exit is not declared,
  examples using an undeclared placeholder.
- `catalogForWords(registry, host, words)`: entries whose words start with `words`; else the row `Registry::match`
  names; else error `studio.usage.unknown_command`.
- `std::string catalogMarkdown(const Registry&)`: host-independent page (header with generated-by note and the
  regenerate command, version line `Catalog version: mg.studio.catalog/1 minor N`, exit-code table, placeholder table,
  one section per command: summary, side effect, needs, exit codes, outcomes, parameter and output schema as JSON code
  blocks, examples).
- `Status validateParams(const CommandRow&, const Json&)`: when `catalog.params` is a closed object schema, the mg_core
  JSON-Schema validator (`mg::ai::validateJsonSchema`, a superset of the MCP subset); issues -> `studio.usage.params` with
  the first issue's pointer and message. src/cli may not include `midigenesis/mcp/` headers (architecture rule
  cli-core-only, ADR 0006), so the in-library completeness check covers structure only (closed object root, typed output)
  and core.r6_studio_catalog_schema asserts with `mg::mcp::checkSchema` that every catalog schema stays inside the MCP
  subset (Clarification Q1).

### D3 Changes in run() (src/cli/studio_core.cpp, minimal)

- `--help` with `--json`: emit one envelope `{schema mg.studio.cli/1, command "help", ok true, result <catalog>,
  revision null, content_hash null, warnings [], dry_run false}` (or the unknown-command error envelope, exit 2); opens no
  song. Without `--json` the existing usage text is unchanged.
- After the params object is built (CLI or `--request`) and before clock/seed parsing and song opening:
  `validateParams` -> `studio.usage.params` (already exit 2 through the `studio.usage.*` family; no exit-code change).

### D4 Built-in catalog records (src/cli/studio_commands.cpp)

| id | side effect | params (closed objects, bounded strings) | output | example |
|----|-------------|------------------------------------------|--------|---------|
| info | read | `branch` string | workspace, branches, head | `studio info --input {song} --json` -> 0 |
| snapshot | read | `branch`, `revision`, `out`, `format` (enum mid, mgproj, json), `overwrite` boolean | head fields, score_hash, tracks, notes, output | `studio snapshot --input {song} --out {outdir}/song.mid --json` -> 0 |
| do | write | `command` (required, string 1..64), `params` (object), `branch` | object | `studio do branch.list --input {song} --json` -> 0 |

`snapshot` writes only a copy outside the project, so its workspace side effect is `read`. `do` is `write` because it can
run a writing workspace command (worst case). Base revision: `optional` for all three. Outcomes: none.

### D5 Placeholders (catalog `placeholders`)

- `{song}`: an existing song file (.mgl, MGL plan .json, .mid, .midi or .mgproj).
- `{outdir}`: an existing empty folder outside any project (fresh per example).
- `{project}`: a song workspace folder; setup `midigenesis_ws create {project} --title "catalog example"`; only hosts
  with `persistent_store: true` run such examples.

### D6 Coverage check (`covers` mode)

- Inputs (defaults resolved from the repository root argument): `docs/lab/round6/experiments-r6.md`,
  `docs/lab/round6/prompts.md`, `.autonomy/ledger.json`, `docs/lab/engineering/rounds/round6/id-map.json`.
- Experiment entries: split at lines matching `^## E[0-9]+`; owners = R6 ids in the entry's `**Features**:` line.
- Feature instrument text: for each `^## R6-[0-9]+` section of prompts.md, the fenced block under `#### 3. /speckit-plan`
  (the design prompt); owner = the section's own R6 id. The specify block is not instrument text (it may describe planted
  examples, as R6-062's own does).
- References come only from inline code spans. Studio: span text starting `studio `, `midigenesis_ws studio ` or
  `midigenesis_studio_core studio `; command words = following tokens matching `[a-z][a-z0-9._-]*(\|[a-z][a-z0-9._-]*)*`
  until the first other token; `a|b` alternatives expand; no words = not a command reference. Legacy: span text starting
  `midigenesis ` followed by a word.
- Registered when a registered id is a word-prefix of the reference or the reference is a word-prefix of a registered id
  (group reference). Otherwise owners are mapped R6 -> MG via the id map and looked up in the ledger: any owner not in
  state `pass` -> `planned: R6-NNN` (pending owners listed); all owners passed or unknown -> defect.
- Legacy `midigenesis` commands (fixed list in the checker, equal to the spec Assumption): generate, validate, analyze,
  render, export, av, midi-export, batch, campaign, reproduce, catalog, presets, aliases, strategies, preview, pipeline,
  mgl, judge, adherence, listen. Any other word -> defect regardless of owner state.
- Output: one line per reference (`<source> studio <words>: registered|planned: R6-NNN|DEFECT ...`), then
  `covers entries: <E> entries, <F> feature sections, <R> references, <P> planned, <D> defects`; exit 1 on defects.
- Planted cases (tests/cli/studio/catalog/planted/: experiments.md, prompts.md, ledger.json, id-map.json): P1 entry with
  `studio nosuch run` and passed owner -> defect; P2 entry naming `midigenesis bench` -> defect; P3 unregistered command
  with pending owner -> planned; P4 entry with `studio info`, `midigenesis_ws studio do branch.list` and
  `midigenesis analyze` -> clean; P5 feature plan block with an unregistered command and passed owner -> defect. The test
  runs the real check and the planted self-test in one invocation and prints `r6_studio_catalog_check: OK` only when the
  real check has 0 defects and every planted case is classified as expected.

### D7 Tests (one program, five modes; tests/cli/studio/catalog/catalog_check.cpp, registered in catalog.cmake)

| Test | Mode | Preset |
|------|------|--------|
| core.r6_studio_catalog_schema | `schema <catalog schema file>`: builtin registry -> count, completeness (`catalogDefects` empty), catalog document validates against docs/cli/schema/studio-catalog.schema.json; planted registry missing each field -> incomplete with the field named; params validation refusal | every preset (core too) |
| cli.r6_studio_help_json | `help_json <ws> <core> <work>`: both hosts exit 0 with envelope `help`, result equal to in-process `catalogJson` for that host; same command entries on both; group filter for every group; `studio nosuch --help --json` exit 2 `studio.usage.unknown_command`; `studio --help` text exit 0; writes the golden `help-ws.json` to the work dir | Release (needs midigenesis_ws) |
| governance.r6_studio_catalog_docs | `docs <page>`: page equals `catalogMarkdown`; planted stale page and planted higher-minor page refused | Release |
| governance.r6_studio_catalog_covers_entries | `covers <repo root> <planted dir>` (D6) | Release |
| cli.r6_studio_catalog_sufficiency | `sufficiency <ws> <core> <song> <work>`: catalog-only client (D8) | Release |

Regenerate the page: `mg_core_tests r6_studio_catalog_check docs docs/cli/command-catalog.md --write` (refuses a lower
minor). Registration: tests/cli/studio/catalog/catalog.cmake, included by one line in tests/CMakeLists.txt; `cli.*`
only when `TARGET midigenesis_ws`; Qt bin on PATH via `MG_QT_BIN_DIR` like the R6-061 tests.

### D8 Catalog-only client (sufficiency)

Reads only `studio --help --json` output. For every entry and example: fill placeholders (`{song}` = the fixture
`tests/fixtures/mgl/valid/reference_plan.json`, `{outdir}` = fresh folder under the work dir, `{project}` = created with
the catalog's setup recipe), run, compare exit code, parse the envelope, validate `result` against `output_schema` (exit
0) or require `error` (non-zero). Invalid inputs: from `params_schema`, build a minimal type-correct value per required
property (string "x", integer 1, number 1, boolean true, object {}, array [], enum first value), then (a) drop one
required property, (b) set the first declared property to a wrong type; each sent with `--request <file>` and
`--input {song}`; expect `invalid_params.exit` and `invalid_params.code`. Ablation: per entry, run
`studio <id> --input {song} --json --request <minimal params>` and count exit 0 with schema-valid output; print
`schema-only ablation: k/n` (not asserted). The core host runs every example without `{project}`; skipped ones are
counted and printed. Pass line `r6_studio_catalog_check: OK` only at 100% examples and 100% invalid inputs.

### D9 Contract and docs

- docs/cli/schema/studio-catalog.schema.json (catalog document schema, in the validator subset).
- docs/cli/command-catalog.md (generated).
- docs/cli/studio-cli.md: one short paragraph pointing to `--help --json`, the catalog page and `studio.usage.params`.

### D10 Traceability and evidence

| Acceptance scenario | Named test |
|---------------------|------------|
| Story 1 sc. 1, 2, 3 | core.r6_studio_catalog_schema (count, completeness, planted incomplete rows) |
| Story 1 sc. 1, 4, 5, 6 | cli.r6_studio_help_json (both hosts, group filter, unknown word, text help) |
| Story 2 sc. 1, 2, 3 | governance.r6_studio_catalog_docs (committed page, planted stale page, planted higher minor) |
| Story 3 sc. 1-5 | governance.r6_studio_catalog_covers_entries (repository run plus planted P1-P5) |
| Story 4 sc. 1-5 | cli.r6_studio_catalog_sufficiency (examples, required-missing, wrong-type, ablation line, core host skips) |
| FR-006 refusal before work | core.r6_studio_catalog_schema (in-process params refusal) and cli.r6_studio_catalog_sufficiency |

Evidence under `.autonomy/evidence/MG-684/<utc>/`: `summary.md` (command, exit code, log sha256, revision for each named
test and for the full Release ctest), `named-tests.log`, `full-ctest.log`, `help-ws.json` (golden of
`midigenesis_ws studio --help --json`, no paths inside), `covers-report.txt` (coverage check output). No user paths
(redacted to %USERPROFILE% if any appear; sha256 recomputed after redaction), no credentials.

## Project Structure

### Documentation (this feature)

```text
specs/684-mg-684-machine-readable-command-catalog-from-the-regist/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/command-catalog.md
├── checklists/
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
src/cli/studio_core.h            # CatalogInfo / CatalogExample, CommandRow::catalog (trailing)
src/cli/studio_core.cpp          # --help --json path, params validation
src/cli/studio_catalog.h/.cpp    # catalog JSON, defects, group filter, markdown, validateParams (new, picked up by the glob)
src/cli/studio_commands.cpp      # catalog records of info, snapshot, do
docs/cli/command-catalog.md      # generated
docs/cli/schema/studio-catalog.schema.json
docs/cli/studio-cli.md           # pointer paragraph
tests/cli/studio/catalog/catalog_check.cpp, catalog.cmake, planted/
tests/CMakeLists.txt             # one include line
```

**Structure Decision**: everything in the existing Qt-free studio library and one test program; studio_sources.cmake
globs studio_*.cpp, so studio_catalog.cpp needs no CMake source edit (re-configure after adding it).

## Assumptions

- Where did the action audit go? Split out into R6-206 (research-only) so this feature stays a small build feature.
- Lead decision (reversible, owner rule 2026-12-04 C++ first): the doc generator and the coverage check are modes of one
  C++ check program, not `python -I` scripts as the R6 prompt text said; they sit in tests/cli/studio/catalog/ and are
  registered as governance tests. They are not mg_repo_check subcommands because they need the in-process registration
  table (mg_repo_check links only mg_core and starts no process).
- The catalog is wrapped in the standard `mg.studio.cli/1` envelope (command `help`) so clients parse one shape.
- Catalog minor = number of entries (deprecated ones included); the docs regeneration refuses a lower minor.
- Parameter schemas of the built-ins are closed objects; an unknown parameter is now `studio.usage.params` (exit 2), a
  tightening of R6-061 behaviour that only affects invalid calls; `do` now requires `command` in request mode.
- "Instrument text" of a feature = its /speckit-plan design block in docs/lab/round6/prompts.md.
- Ledger states: `pass` = done; every other state (pending, blocked, ...) counts as pending for `planned:`.
- Recommended defaults for checklist coverage: help JSON on both hosts uses the same registry; placeholders are the only
  host-specific example inputs.

## Known issues

- Implementation note: a first draft included the MCP validator header in src/cli and failed governance.architecture
  (rule cli-core-only); fixed at the cause by using the mg_core validator at run time and keeping the subset assertion in
  the test program. The architecture rule is unchanged.

- Concurrent branches (MG-667, MG-677, MG-707, MG-724) that register studio rows without a catalog record will fail
  `core.r6_studio_catalog_schema`, `governance.r6_studio_catalog_docs` and `cli.r6_studio_catalog_sufficiency` once both
  are on main, until they add the record and regenerate the page (by design; reported to the lead).
- Word-prefix matching treats `studio analyze seeds` as covered by a registered `analyze` (positional arguments cannot be
  told from sub-command words in prose).

- Analyze LOW E1: offline and no-path guarantees hold by construction (no network code; catalog and page carry no
  paths); only the evidence step redacts.
- Analyze LOW D1: slot skips Debug and core builds (owner speed rules, B6); the lead gate builds Debug and the core.

## Complexity Tracking

No constitution violations.
