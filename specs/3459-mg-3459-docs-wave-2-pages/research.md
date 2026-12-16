# Research: MG-3459

## D1: How is "repeated elsewhere" shown for 239 notes?

- **Decision**: four passes. (a) Every source number of the note is in the register. (b) Every figure and code name outside the
  source table is looked up in the register, the feature's folder and the product's code. (c) Every figure with its unit is looked
  up in the feature's folder. (d) Each sentence with more than a quarter of its words missing there (867 of 8,744) is read by the agent.
- **Rationale**: reading all 750 KB by eye would tire and miss things; a word count alone can be fooled by common words.
- **Result**: the eight measurement pages stood out at once. Of the rest, (b) and (c) found observed results in a few
  storage and playback notes; these passages move. Pass (d) found repeated limits ("automated checks only", "nothing was downloaded") and
  no further fact.
- **Limit**: wording that exists only in a note (a nuance in a limits line) leaves the tree. It stays in version control at the
  commit named in the table.

## D2: Which notes stay?

- **Decision**: a note stays when a program, a test, the register, the ledger or a research record names it, and also
  `mg-588-automatic-provider-parameters.md` (a user guide cites its table of model families) and `song-level-metrics.md`.
- **Alternatives**: editing the register so that its eight named notes can go. Refused here: another branch is editing that file, and its
  text is a record of what was tested.

## D3: How is a comeback noticed?

- **Decision**: a new row kind `retired` in the moved-paths check, with the same search area.
- **Alternatives**: the kind `no-reader` (it means "still there, nobody reads it"); a new check (a second program for the same question).

## D4: Form of the schema file

- **Decision**: one JSON object, name to schema, one schema per line, sorted by name.
- **Rationale**: a change to one schema is one changed line; the core reader can read it; names stay those of the free-text list.
- **Found while packing**: `evidence-transcript.schema.json` was not valid JSON: the pattern `^op\.(chain|schema)\.[A-Za-z_]+$` stood with
  single backslashes. The packed copy has them doubled. The other 30 are equal, field order included.
- **Alternatives**: delete them (they are the only description of the records); one file per group (no gain).

## D5: Old schema paths in records

Two recorded texts name old schema paths: the reconciliation table of MG-965 (a pinned file) and the equivalence report of
the orchestration move (named in the ledger). Both keep their text. For that reason the schemas are not in the retired list, which would report the
pinned file. The text-boundary test guards them instead: an evidence schema that comes back to the old folder fails it.

## Checks made by hand (no test was run)

- Results page: all 479 lines of the eight pages and all 26 observed results are in it; every link of it leads to a file.
- Deleted paths equal the table rows with another action than `keep` (278); every place named in the table exists and every source
  number in it is in the register. S399 in the note of MG-309 is the end of a number range, not a source.
- Changed paths: none on the hold list, the registration list, the pin list or in a frozen record; the execution ledger names no removed page.
- Old paths outside `specs/` are left in the two dated inventories of `docs/lab/process/cleanup-2026-12/`, in `docs/lab/paper/ledger.json` (25 schema paths, read at a fixed revision) and in `round7/equivalence/orchestration.md`. Nine links in spec pages
  of passed features lead to removed notes and stay, because those pages are closed; no check reads links in `specs/`.
- `docs/`: 1,234 files before, 957 after.

## Open point: the MG-965 table

`tests/governance/r8/mg965_reconciliation.tsv` lists in its column `consumers` every file that names certain Python modules, and
`governance.r8_python_census` compares that column with the tree. The table is NOT changed here; the lead decides. Differences found by
repeating the search by hand:

- From this feature: row T009 loses `docs/cli/schema/evidence-freeze.schema.json` and row T018 loses the schemas `evidence-deviation-summary`,
  `evidence-deviations`, `evidence-preflight`, `evidence-run` and `evidence-transcript` of that folder; both gain `tools/evidence/record-schemas.json`.
- From earlier moves out of `docs/`: T007 and T008 lack `tests/resources/generated/reference/cli/command-catalog.md`; T008 also lacks
  `tools/repo_check/data/research/register/sources.jsonl` and `tools/repo_check/data/research/source-register.md`; T009 also lacks
  `tests/resources/generated/engineering/backlog/backlog.md`.

Until the table is corrected, that check is expected to fail.
