# Quickstart: MG-3645
1. Build Release (`agent-ninja-release`) through the build token.
2. `ctest --preset agent-ninja-release -R "mg3645|^catalog\.|chart_writer" --timeout 900`.
3. Expect the four `catalog.mg3645_*` cases to pass and `catalog.f08_params` to report the table fresh with 13
   `in_place` rows and the two clavinet rows.
