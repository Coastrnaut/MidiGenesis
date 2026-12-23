# Quickstart: MG-2997

1. Build `mg_core_tests` and `midigenesis_ws` through the build token.
2. `ctest -R "^backlog\.mg_2997\."` -> 5 pass.
3. `ctest -R "^(core\.r6_studio_catalog_|governance\.interface_index|core\.metric_|cli\.r6_metric_card)"` -> green.
