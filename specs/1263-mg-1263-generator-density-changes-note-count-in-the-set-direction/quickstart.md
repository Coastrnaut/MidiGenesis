# Quickstart: MG-1263

1. Build Release (`agent-ninja-release`, through the build token).
2. `ctest --preset agent-ninja-release -R "density_level|param_integrity|chord_aware|catalog|golden" -j 8`.
3. Manual: `midigenesis preview contour_arch --param density_level=0.4 --seed 1 --bars 8` and `=0.6`: the second
   reports more notes.
