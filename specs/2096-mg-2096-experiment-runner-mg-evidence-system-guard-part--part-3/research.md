# Research: Package check refuses test-only libraries (MG-2096)

## Name patterns

- Decision: lower-case name prefix and suffix match: prefixes `qt6test`, `qt5test`, `qt6quicktest`, `qt5quicktest`,
  `gtest`, `gmock`, `catch2`, `boost_unit_test_framework`, `boost_prg_exec_monitor` with suffix `.dll`; prefixes
  `libqt6test.so`, `libqt5test.so` (any suffix after, for versioned names).
- Rationale: covers release and debug names (`Qt6Testd.dll`) and versioned shared objects without regex (plain-language
  rule of the repository).
- Alternatives considered: a list of exact names (misses debug and versioned variants); a regex (the repository asks for
  no regex knowledge in documented tools).

## Where the rule lives

- Decision: beside the existing excluded-component and forbidden-suffix rules in `staticChecks`.
- Rationale: same walk, same report, same exit code.

## Test registration

- Decision: the acceptance name runs `check-package --self-test`, which builds each planted package in a scratch folder.
- Rationale: the rule is proven by the same program a release runs.
