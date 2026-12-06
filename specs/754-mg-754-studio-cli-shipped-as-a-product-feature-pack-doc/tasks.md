# Tasks: Studio CLI shipped as a product feature: pack documentation (MG-754)

**Input**: Design documents from `specs/754-mg-754-studio-cli-shipped-as-a-product-feature-pack-doc/`
**Tests**: test-first; named tests `governance.r6_cli_reference_complete`, `governance.r6_cli_reference_deterministic`.

## Phase 1: Setup

- [X] T001 Create tests/r6/cli_reference/cli_reference.cmake registering governance.r6_cli_reference_complete (`evidence.py cli-reference check --program <ws|none> --root <repo>`) and governance.r6_cli_reference_deterministic (`... deterministic ...`), LABELS governance, PASS_REGULAR_EXPRESSION `r6_cli_reference_<mode>: OK`, TIMEOUT 300, program `$<TARGET_FILE:midigenesis_ws>` when `TARGET midigenesis_ws` exists else `none`; include it from tests/r6/experiments.cmake

## Phase 2: Foundational

- [X] T002 In scripts/experiments/evidence.py add `cli-reference` dispatch in `main` (before argparse, like `results`), options `--program`, `--root`; help call `<program> studio --help --json` (no shell, temporary cwd, timeout 120 s; exit 3 when the program is missing, 5 when the answer is not a `mg.studio.catalog/1` catalog)

## Phase 3: User Story 1 - Generated reference (P1)

**Independent test**: governance.r6_cli_reference_deterministic

- [X] T003 [US1] Render function in scripts/experiments/evidence.py: header, links (docs/cli/README.md#start-here, docs/lab/reference/cli/command-catalog.md), envelope paragraph (`mg.studio.cli/1` fields), exit-class table, `## Commands` with `### studio <id>` per command in table order (purpose, side effect, needs, answer fields = top-level `output_schema.properties` names, exit classes `code key`); LF only, no dates, paths, timings
- [X] T004 [US1] Modes `write` (writes docs/lab/engineering/rounds/round6/evidence-release/cli.md) and `deterministic` (two help calls and renders byte-equal; equal to the committed file read with CRLF turned into LF, else `stale`; `skip: ...` with the OK line when the program is `none` or absent; closing line `r6_cli_reference_deterministic: OK bytes=B sha256=H`)
- [X] T005 [US1] Generate docs/lab/engineering/rounds/round6/evidence-release/cli.md with the Release midigenesis_ws

## Phase 4: User Story 2 - Completeness check (P1)

**Independent test**: governance.r6_cli_reference_complete

- [X] T006 [US2] Used-command collector in scripts/experiments/evidence.py: registry `studio_steps` (source `registry:<id>`) and `ctx.studio(config, program, [literals...])` calls in scripts/experiments/**/*.py parsed with `ast` (leading string literals up to the first `-` option; help-only skipped; non-list third argument counted as catalog_driven; source `<path>:<line>`); longest catalog id prefix match, else `unknown`
- [X] T007 [US2] Mode `check`: used vs reference headings (undocumented), headings vs table (not_in_table, missing; skipped with a note without the program), planted entry `E99` with step `studio planted-undocumented-command` must yield an undocumented defect naming E99 (else plant_missed); JSON result schema `midigenesis.r6.cli_reference.v1`, `FAIL <kind> <detail>` lines, closing line `r6_cli_reference_complete: OK commands=N used=U catalog_driven=C` only with 0 defects; exit 0 with the verdict in `outcome`

## Phase 5: Polish

- [X] T008 Reconfigure, run both tests and the governance/docs tests; negative runs (a removed `### studio` section, a changed byte, a planted unknown registry step in a scratch root) fail; write `.autonomy/evidence/MG-754/named-tests.log`
- [X] T009 Update the docstring of scripts/experiments/evidence.py (usage line for cli-reference) and scripts/experiments/README.md if it lists the commands

## Dependencies

T001 and T002 first; US1 (T003-T005) before US2 (T006-T007), which reads the reference's headings. T008-T009 last.

## Parallel opportunities

None worth splitting: every code task edits scripts/experiments/evidence.py.

## Implementation strategy

Test registration first (fails: no command), then the reference (US1, MVP), then the check (US2).

## Phase 6: Convergence

- [X] T010 Name the defect kind `nondeterministic` (two generations differ) in specs/754-mg-754-studio-cli-shipped-as-a-product-feature-pack-doc/data-model.md, as scripts/experiments/evidence.py reports it, per FR-004 / data model (partial)
