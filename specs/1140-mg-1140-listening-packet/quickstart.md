# Quickstart: MG-1140 validation

Prerequisites: a Round 8 slot build (agent-ninja-release), copied out of the build tree for any operator use.

1. Targeted tests: `ctest --preset agent-ninja-release -R "listen|loudness_bs1770|listening_check|^(governance|docs)\." -j 8`
   (through the build token). Expected: all pass, including the pinned draw_codes.py expectations (SC-001) and the
   tone cases within 0.1 LU (SC-002).
2. Planted packet (oscillator): `midigenesis_studio_core studio listen packet --config <test lp-config.json> --packet
   <tmp>/packet --key-dir <tmp>/key --bin-manifest <tmp>/bin.manifest --build-branch round8/x --build-commit <sha>
   --renderer osc --json` -> exit 0; prints selection_sha256 and mapping_sha256.
3. `mg_evidence listening-check --packet <tmp>/packet --key-dir <tmp>/key --json` -> exit 0, 0 leaks.
4. Unblind a planted synthetic sheet with `--locked-sha256` of its bytes -> results.csv and counts.json labelled synthetic.
5. Operator use (research, runbook steps 7-9): only with the copied-out binary listed in the bin-manifest, offline,
   outside the quiet window; compare mapping_sha256 with draw_codes.py.
