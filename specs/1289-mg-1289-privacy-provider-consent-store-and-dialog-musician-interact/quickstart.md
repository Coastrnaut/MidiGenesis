# Quickstart: MG-1289

    ctest --preset agent-ninja-release -R "backlog\.cap_0003\.|gui\.offline_fallback_panel|gui\.provider_handoff_dialog|gui\.composer_journey|core\.provider_handoff|core\.offline_fallback" -j 8 --timeout 900

Qt tests with QT_QPA_PLATFORM=offscreen. Expected: all pass; the core check prints `notice_handoff_offline_check: OK`.
