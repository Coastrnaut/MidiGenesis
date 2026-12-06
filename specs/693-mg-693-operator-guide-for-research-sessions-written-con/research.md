# Research: MG-693 operator guide

## R1 Test language
- Decision: `cmake -P` script.
- Rationale: owner rule 2026-12-04 (tooling is C++ and CMake); needs no build, so a doc-only agent can run it.
- Alternatives: `python -I` (named by the plan text, rejected by the newer owner rule); a C++ check in mg_repo_check
  (needs a native build; overkill for a table lookup).

## R2 Source of the studio catalog
- Decision: the committed generated page docs/lab/reference/cli/command-catalog.md, headings `## studio <command>`.
- Rationale: generated from the registration table and kept fresh by `governance.r6_studio_catalog_docs`; reading it
  needs no binary.
- Alternatives: `midigenesis_ws studio --help --json` (needs a built binary in a docs test).

## R3 Commands that do not exist yet
- Decision: each row has status `exists` or `planned: MG-NNN`; a planned row is accepted while its source does not list
  it and rejected once it does (stale marker).
- Rationale: the guide must be written before its successors (MG-729 depends on MG-693); the stale check makes the
  later update mechanical.
- Alternatives: omit future commands (fails the plan's scope); mark them exists (false).

## R4 Mentions in prose
- Decision: the test scans the guide text for `op.py <verb>`, code spans starting `studio `, skill names `r6-*` /
  `speckit-*`, and `scripts/experiments/*.py` paths; each must have a table row.
- Rationale: makes "every command the guide names" checkable without trusting the table alone.

## R5 Sources cited by the guide
- Pineau et al. 2021, arXiv:2003.12206 (complete, runnable procedures); Sandve et al. 2013,
  doi:10.1371/journal.pcbi.1003285 (record every step). Both as named in the plan's prompt.
