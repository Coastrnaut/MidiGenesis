# Quickstart: MG-698

1. `midigenesis_ws studio toolsafety fuzz --per-tool 20 --json` → outcome `pass`, 0 false passes.
2. `ctest --preset windows-msvc-release -R "r6_schema_fuzz|r6_toolsafety_fuzz|r6_fuzz_oracle_selftest"` → all pass; the
   planted validator bug shrinks to a minimal counterexample.
