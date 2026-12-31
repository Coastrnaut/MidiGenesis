# Quickstart: MG-1303

`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0017\.|test_ai_connection_e2e$|test_verb_reply_kept$|test_cli_send_preview$|test_mg4793_unreadable_cli_route$|test_resilience$)"` with QT_QPA_PLATFORM=offscreen and MG_NO_LIVE_CALLS=1.

Expected: all pass; no network, and Claude Code is never started by the summary.
