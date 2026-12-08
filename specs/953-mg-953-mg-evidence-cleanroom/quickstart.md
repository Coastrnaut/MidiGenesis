# Quickstart: `mg_evidence cleanroom` (MG-953)

Prerequisites: a Release slot build with mg_evidence, midigenesis, midigenesis_studio_core and midigenesis_ws; MG-910
and MG-950 on the branch. Planted inputs only.

1. Compare two fixture bundles (from the MG-791 fixture run folder, built by the test in a temporary folder):
   `mg_evidence cleanroom --reference <tmp>/ref/fixture-run/bundle.zip --candidate <tmp>/cand/fixture-run/bundle.zip --report-dir <tmp>/report`
   Expect outcome identical, exit 0, and the two report files byte-equal to evidence.py's.
2. Development clean room on the planted git root: `mg_evidence cleanroom --root <planted> --commit HEAD --reference
   <ref>/bundle.zip --dev-bin <slot bin>`. Expect identical, worktree_removed true, main_checkout.unchanged true.
3. Run the CTests through the build token, below-normal, -j 8:
   `ctest --preset agent-ninja-release -R "^(evidence\.r7_cleanroom|governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)$"`.
