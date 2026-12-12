# Quickstart: validate MG-1024

From the slot root, through the build/test tokens (`-DMODE=try` while a gate runs):

1. Build `agent-ninja-release` (-j 8).
2. `ctest --preset agent-ninja-release -R "^core\.util_(json_int|json_utf8|json_order|float_repr)$" -j 4 --timeout 900`
   -> 4/4 pass.
3. Regression: `ctest ... -R "mgl|^core\.r6_studio|repo_check" -j 4 --timeout 900` -> unchanged results.
4. `ctest ... -R "^(governance|docs)\."` -> only the four known round8/integ failures.
5. Default-mode table (data-model.md) is asserted inside `core.util_json_int` and `core.util_json_utf8`, so a change
   of default behaviour fails the build's tests.
