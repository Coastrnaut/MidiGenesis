# Contract: `mg_core_tests catalog_verify_tool profiles [OUT.tsv]`

- Writes the run table (data-model.md) to OUT.tsv when given.
- Prints `profiles: P (attack-motion M), lanes 4, runs R: changed C, no-op N, role-gated G, refused F`, one line per
  no-op kind with its count, and ends with `profiles: V contract violations, D nondeterministic`.
- Exit 0 only when V = 0 and D = 0. CTest `catalog.f06_profiles` matches
  `profiles: 0 contract violations, 0 nondeterministic`.
