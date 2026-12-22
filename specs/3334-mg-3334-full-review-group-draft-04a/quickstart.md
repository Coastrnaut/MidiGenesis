# Quickstart: MG-3334

Build mg_qt_tests; `ctest --preset agent-ninja-release -R "^(test_smf_located|core\.musicxml_import_foreign|cli\.score_check)$"`.
Expected: the four planted differences located, the planted overlap listed once with the export's rewrite count, the
unchanged diff without --events, and the score drop shape. Then governance.interface_index.
