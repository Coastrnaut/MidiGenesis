# Quickstart: MG-5379

Prerequisite: a Release build tree (docs/guides, build guide) with `mg_core_tests`, `mg_studio_tests` and `mg_qt_tests`. The window tests run offscreen (`QT_QPA_PLATFORM=offscreen`).

1. `ctest --preset agent-ninja-release -R "^backlog\.mg_5379\.|^backlog\.mg_3025\.|^backlog\.mg_5350\.|test_studio_promotion"`: all pass.
2. By hand: open a song with a draft, choose Promote candidate and pick it. The window shows the text of the
   [contract](contracts/promotion-words.md). Enter and Esc close it and the version list is unchanged.
