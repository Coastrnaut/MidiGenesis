# mg_oracle_theory contract (MG-1049)

What this is: the contract cases of the independent music theory oracle.
How to run it: nothing to run here; the test `oracle.theory_contract` reads them (run with `ctest --preset
windows-msvc-release`).

- `notes/<case>.notes.json`: mg.theory.notes/1 passages, mostly the definitions' worked examples (theory-definitions.md
  sections 3-12), written as data before the oracle code existed.
- `expected/<case>.json`: the hand expectation: `working` (the worked-example number or the hand working), `findings`
  (listed fields only), `absent` (rules with no finding), `not_applicable`, `key` (key.estimate evidence fields) and
  `tol` (absolute tolerances for 4-decimal key scores).
- `planted/<name>.json`: an expectation with one field changed (`planted_field`, `planted_case`); must be rejected.
- `cases.txt`: golden rows `case | notes | definitions | profile | expected |`, mutation rows with a test-only plant
  that must make compare fail, `exit | name | args | code` rows and `number | name | A B REL | code` rows for the
  test-only `compare-number` subcommand (MG-1050).
- `manifest.sha256`: sha256 of the LF-normalised text of every case file; rewrite only with a recorded reason:
  `cmake -DDIR=tests/oracles/theory/contract -DMODE=write-manifest -P tests/oracles/theory/TheoryContract.cmake`.

Whole-document parity with the Python reference is MG-1050's parity check, not this contract.
