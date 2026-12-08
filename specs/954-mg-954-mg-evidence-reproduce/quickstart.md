# Quickstart: `mg_evidence reproduce` (MG-954)

Prerequisites: a Release slot build with mg_evidence, midigenesis, midigenesis_studio_core and midigenesis_ws; MG-950,
MG-911, MG-914, MG-916 and MG-953 on the branch. Planted roots only.

1. Build the MG-823 planted root in a temporary folder (tests/r6/pipeline/reproduce harness, `committed_root`).
2. `mg_evidence reproduce --root <planted> --build-dir <planted bin root> --out <tmp>/repro`: expect reproduced, exit 0,
   reproduce-report.json byte-equal to evidence.py's for the same inputs.
3. Plant a ratio change of 5e-10 in a committed result and run with `--track B`: expect that entry
   reproduced_within_tolerance with cause float_order; with `--track A`: failed.
4. Run the CTests through the build token, below-normal, -j 8:
   `ctest --preset agent-ninja-release -R "^(evidence\.r7_reproduce|evidence\.r7_reproduce_tracks|governance\.r6_reproduce_.*)$"`.
