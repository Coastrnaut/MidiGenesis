# Quickstart: MG-1262

1. `midigenesis catalog catalan_contour` -> `seed_sensitive=false`; `midigenesis catalog contour_arch` -> `seed_sensitive=true`.
2. `ctest --preset agent-ninja-release -R "(cli\.catalog_seed_sensitive|catalog\.lab_seed_sensitive|catalog\.discovery_lab$)"` - pass.
