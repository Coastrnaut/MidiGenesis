# Quickstart: MG-2998

1. Build `mg_core_tests`, `midigenesis` and `midigenesis_studio_core` through the build token.
2. `ctest -R "^backlog\.mg_2998\."` -> 2 pass.
3. `ctest -R "^(cli\.metrics_batch|core\.metrics_batch_units|core\.r6_studio_catalog_|governance\.interface_index)"` -> green.
