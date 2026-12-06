# Research: Studio CLI pack reference (MG-754)

## R1. Where the generator lives

- Decision: a `cli-reference` command of scripts/experiments/evidence.py (Python 3 stdlib, `python -I`).
- Rationale: the R6-244 design names evidence.py; the evidence release (MG-826) runs the whole pack from it; the
  project allows Python only for the experiment and paper-evidence pipeline and asks to add to an existing file.
- Alternatives: a C++ mode of mg_core_tests reading the command table in process (rejected: the reference must be
  read through the shipped CLI, `studio --help --json`, as the evidence was produced through it).

## R2. Source of the command table

- Decision: run `<midigenesis_ws> studio --help --json` once (no shell, cwd a temporary folder, 120 s timeout) and
  read `result` (schema `mg.studio.catalog/1`: commands with id, summary, side_effect, needs, output_schema,
  exit_codes).
- Rationale: it is the program's own table; `cli.r6_studio_help_json` already proves it equals the in-process table.

## R3. Used commands

- Decision: (a) every `studio_steps` string of evidence_registry.json entries (each `studio <words>`); (b) every
  `ctx.studio(<config>, <program>, [<literals>...])` call in scripts/experiments/**/*.py: the leading string literals of
  the list up to the first option (`-...`) or non-literal are the command words; a list holding only `--help` is
  help-only and skipped; a call whose third argument is not a list literal is catalog-driven (counted, covered by the
  reference listing every catalog command). The command is the longest catalog id that the words start with; words
  matching no id are an `unknown` defect.
- Rationale: these are exactly the places that call the CLI; MG-738's docs check already covers the cookbook.
- Alternatives: parsing Python with `ast` (chosen for the scripts: robust to line breaks; still standard library).

## R4. Determinism

- Decision: the rendering uses only catalog content in table order; no timestamps, paths, timings or host values
  beyond the catalog's own `host.program`; LF line endings; written in binary.
- Deterministic check: two help calls, two renders, byte-equal, and equal to the committed file (else `stale`). The
  committed file is compared after turning CRLF into LF, since checkouts with core.autocrlf write CRLF (the repository
  stores LF).

## R5. Without the program

- Decision: when the program argument is `none` or missing, `deterministic` prints `skip: ...` and its OK line;
  `check` compares the used commands with the commands listed in the committed reference and states that the
  command-table comparison was skipped.

## R6. Planted entry

- Decision: `check` re-runs its used-command comparison with an extra planted registry entry `E99` whose studio step
  is `studio planted-undocumented-command`; it must produce a defect naming `E99`; otherwise the check fails.
