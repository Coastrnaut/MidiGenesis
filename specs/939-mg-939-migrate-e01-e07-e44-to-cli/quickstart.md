# Quickstart: validate the E01, E07 and E44 migration (MG-939)

Prerequisites: MG-907 and MG-909 on main and merged; slot built with the agent Ninja preset through the build token.

1. `mg_evidence entry describe --entry E01|E07|E44`: constants match the census tables in equivalence/e01.md, e07.md,
   e44.md.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(01|07|44)$" --timeout 900`: pinned tests (E44: 480
   rows in 24 clusters, default family byte-identical, kept-declared counted), refusals, overrides, key presence,
   old/new equivalence on D/P and class I hashes.
3. `ctest --preset agent-ninja-release -R "^research\.r6_e(01|07|44)$"`: old tests on the exported oracle.
4. `freeze --check` OK; equivalence reports show 0 different fields.
