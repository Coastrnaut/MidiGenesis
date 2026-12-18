# Quickstart: MG-3686 validation

Build: build the agent-ninja-release preset through the build token.

Tests: run these through the test pool:
- `core.factory_provenance`, which covers the record build, the seal, the step chain, the check codes and the
  historical inventory;
- `cli.chart_accept`, which covers the historical, forward, legacy, missing and mismatch cases;
- the factory reprove test, which covers `reprove.parent_provenance` and `reprove.provenance_mismatch`;
- the existing factory post and run suites, which must be unchanged (no number moves);
- `governance.r7_thin_wrappers`.

Manual check on a synthetic run:
1. Run `midigenesis factory run` with a mock arm and a pool cell that has an `anchor`.
2. Run `factory post` on the reply.
3. Run `factory provenance check attempt-1/provenance.json --chart attempt-1/chart.mgchart --midi
   attempt-1/song.mid`.

Expected result: `ok`. Changing one chart byte makes it print `provenance_mismatch` and exit 5.
