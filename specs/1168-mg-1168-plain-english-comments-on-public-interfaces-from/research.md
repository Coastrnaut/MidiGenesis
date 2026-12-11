# Research: MG-1168

## R1. Finding public declarations without a compiler
- **Decision**: a plain scanner that skips comments and literals, follows namespace and class braces and access labels,
  and treats as public: namespace-scope declarations outside `detail`/`internal` namespaces, and public members of
  classes and structs (struct default public, class default private). A declaration starts at a line beginning a
  function, `class`, `struct`, `enum`, `using`, `constexpr`/`const`/`inline` variable or macro use at that scope.
  Enum values and members of a commented type are covered by the type's comment (spec Edge Cases).
- Alternatives: clang tooling (rejected: new dependency).

## R2. Grouped overloads
- A comment followed by contiguous declarations with no blank line between them covers the group.

## R3. History-only rule
- Remove feature ids (a capital-letter prefix, a hyphen and digits, such as MG-123 or RP-45, spec FR-011), dates (`YYYY-MM-DD`), paths (contain `/`
  or end in a known extension) and URLs; count the remaining words; fewer than three means history-only.

## R4. Tool command tables
- mg_repo_check prints usage from a plain string today (tools/repo_check/main.cpp `usage()`); mg_ledger, mg_evidence
  and job_run have their own dispatch. Each gets one table `{name, description, handler}`; help prints from it and
  `mg_repo_check header-comments` reads a `--list-commands` output from each built tool, so source and help can never differ.

## R5. Baseline
- `tools/repo_check/header-comments-baseline.txt` holds `count N`; the check fails if the current count is above N,
  and may only lower N. When N is 0, any uncommented item fails.

## R6. Pinned
- Pinned files: the 23 registration paths, files named in any tracked `*frozen.json` and schema SQL under src/. None
  are headers today, but the rule is kept so a future move cannot slip through.
