# Quickstart: MG-1439

1. Build `midigenesis` and `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0126\.ac01_draw_target_tension_curve_bar$"`: the rising curve
   ranks rising.mgproj first, the falling curve falling.mgproj first; both correlations carry "not a quality measure".
