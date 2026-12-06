# Quickstart: Hashed evidence bundle

1. Build Release (slot `agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^(governance\.r6_bundle_canonical|governance\.r6_bundle_verify|governance\.r6_bundle_volatile_split)"` passes.
3. By hand on a development run: `python -I scripts/experiments/evidence.py run-all --dev-bin <bin> --out out/r6-pipeline/x`
   then `python -I scripts/experiments/evidence.py bundle out/r6-pipeline/x` twice: the zips are byte-identical;
   `python -I scripts/experiments/evidence.py verify out/r6-pipeline/x/bundle.zip` prints outcome `verified`.
