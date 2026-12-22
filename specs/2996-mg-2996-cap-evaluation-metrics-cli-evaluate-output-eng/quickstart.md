# Quickstart: MG-2996

1. Build `midigenesis_ws` and `mg_core_tests` through the build token.
2. `ctest -R "^backlog\.mg_2996\."` -> 3 pass.
3. `ctest -R "^(cli\.studio_analyze_reports|cli\.studio_analyze|core\.r6_studio_catalog_|governance\.interface_index)"` -> green.
