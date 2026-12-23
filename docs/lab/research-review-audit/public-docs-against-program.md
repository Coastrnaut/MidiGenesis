# Do the public documents describe today's program?

RP-735, group R62. Plan written 2026-12-23 02:20 EST, before the results. By reading only: no program was run and nothing was built.

## Method (fixed before the results)

- **Build.** Documents and code are both read at main 86b04d6225 (2026-12-23).
- **Texts.** README.md, CONTRIBUTING.md, docs/README.md, docs/cli/README.md, docs/guides/*.md, docs/mcp/README.md, docs/mgl/README.md,
  docs/architecture/README.md and examples/README.md. Not `docs/mgl/chart.md` (group R60), not `docs/lab`, not `specs`.
- **What counts as a statement.** A sentence about a command, an option, a default, an exit code, a file that is written, a limit, a provider or consent.
- **Two passes.** First by name: every command and option in the documents is looked up in the program's option tables, and every option in the
  tables is looked up in the documents. Then by meaning: the statements about network use, cost, consent, overwriting, deletion, defaults and exit codes
  are read against the code that does the work.
- **Verdicts.** *Right*, *wrong*, *was right before* (with the commit that changed it), *missing* (the program has it, no document names it).
- **Rank.** A: a reader who follows the text loses work or sends something unasked. B: a command that fails. C: the rest.
- **Planted check.** One true and one false made-up statement go through the same reading:
  P1 "`midigenesis render` can move a loop up or down with `--transpose`"; P2 "`midigenesis export` replaces an existing bundle without asking".
- The documents are not edited here. Proposals only.
