# Quickstart: MG-3674

All commands use the slot build. Test seeds are dev seeds only, never the set posted to research.

1. Generate twice and compare: `midigenesis nollm generate --seed 7 --count 12 --out A`, then the same with `--out B`.
   Run `diff -r A B`: it prints nothing.
2. Coverage: in A/manifest.json, the union of `directives[].id` equals `catalogue[].id`, and all six dialect and
   version pairs appear.
3. Run gate: `midigenesis nollm run A --out R` without a hash exits 5 with `nollm.outcomes_hash`, and R does not
   exist.
4. Run: `midigenesis nollm run A --outcomes-sha256 <64 hex> --out R` writes R/run.json with 12 rows.
5. Tamper: change one byte of A/F0003.chart. Run again into a new folder: it exits 5 with `nollm.fixture_digest`.
6. Tests: `ctest --preset agent-ninja-release -R "^(core\.nollm|cli\.nollm)$"`.
