# Quickstart: Studio weekly-only usage (MG-3770)

1. Build mg_core_tests and test_factory_ask (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^core\.factory_run$"`: weekly-only usage.json sends, 79% stops, null without
   the flag pauses (AC-3).
3. `QT_QPA_PLATFORM=offscreen ctest --preset agent-ninja-release -R "^test_factory_ask$"`: a weekly-only planted reading
   writes five_hour_percent null and five_hour_reported false (AC-1); a reading with a session figure writes the old
   fields (AC-2).
