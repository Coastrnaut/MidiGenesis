# Quickstart: check MG-4024

1. Write a plan with sections A and B of 4 bars and a setting in B that has no effect. `midigenesis mgl validate PLAN` names bar 5, tick
   7680 and the line.
2. `midigenesis mgl validate PLAN --json`: the same as `place`.
3. Save the plan as JSON (`midigenesis mgl format`) and validate it: bar and tick are there, and "no MGL line".
4. Give the title an invisible character: "whole song".
5. Repeat 1 with `--lint --json`, with `--brief`, and through the MCP tools `mgl.validate` and `mgl.lint`: the same place.
6. `ctest -R "mg4024|mgl.validate.warning_bar_tick_line"`.
