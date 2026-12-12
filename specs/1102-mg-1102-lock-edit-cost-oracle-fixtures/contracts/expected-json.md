# Contract: contract/expected.json and the test

- One file, `mg.oracle.lock.cases/1`, fields as in data-model.md; every expected value copied from S-6 at 41942816c
  (and the second pass rulings for G12b and G22), with the S-6 section as `derivation`.
- `manifest.sha256` lists `expected.json`, every `hex/*.hex` and every `mid/*.mid` of this folder.
- The test (`LockContract.cmake`) fails on: a manifest mismatch, a re-derived `.mid` that differs from its hex, an
  S-6 digest other than `9fad50fa…ff6c`, a G17 file whose sha256 differs from `g17_digests`, any case mismatch, any
  planted value accepted, any defect switch that no case catches, a G21 key label that differs.
- Final line: `oracle lock contract: <g>/21 S-6 groups, G22 <n>/1, <k>/<k> planted values rejected, <m>/<m>
  mutations caught; product: not run (MG-1045)` (or `product: <p>/<p> cases, <q>/<q> planted` when `-DPRODUCT=` is
  given).
