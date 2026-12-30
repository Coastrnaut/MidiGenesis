# Quickstart: The not-tried line names every grammar item

Needs a build (see CLAUDE.md for the presets).

```text
ctest --preset agent-ninja-release -R "value_ranges_register|mgl.identical_output_ranges"
```

Expected: core.value_ranges_register_register, _nottried, _same and _planted, cli.value_ranges_register and _planted, and mgl.identical_output_ranges pass.
With the tests of this branch and the code of b8f8474f4c the core program doesn't compile (it asks for the list of a plan), and
cli.value_ranges_register fails on the last line.

By hand: `midigenesis mgl validate PLAN --value-ranges` on a plan with `ENDING FADE` ends with the line of [contracts/output.md](contracts/output.md).
