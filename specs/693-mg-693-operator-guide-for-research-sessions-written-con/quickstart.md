# Quickstart: MG-693

1. Run the check directly (no build needed):
   `cmake -DREPO=<repo> -P tests/r6/operator/guide/check_operator_guide.cmake`
   Expect `r6_operator_guide_commands: OK ... self-test 7/7 planted rejected`.
2. After `cmake --preset windows-msvc` (or the ninja preset) picks up the registration:
   `ctest --preset windows-msvc-release -N -R "^(docs\.r6_operator_guide_commands)"` gives Total Tests: 1, and
   `ctest --preset windows-msvc-release -R "^(docs\.r6_operator_guide_commands)"` passes.
3. Negative by hand: change a `planned` row to `exists` in a copy of the guide and run the script with
   `-DGUIDE=<copy>`; it fails naming the row.
