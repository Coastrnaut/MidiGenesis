# Quickstart: MG-833 validation

In the slot (Git Bash), after `cmake --preset windows-msvc`:

```bash
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(gui\.r6_composer_respects_session_limits|gui\.r6_cost_panel_shows_spend|core\.r6_role_request_journalled)"
R6RX='^^(gui\.r6_composer_respects_session_limits^|gui\.r6_cost_panel_shows_spend^|core\.r6_role_request_journalled)' \
  cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Expected: `Total Tests: 3`; all three pass; scripted providers only, 0 USD. Core-release: skipped in the slot (B6).
Evidence: `.autonomy/evidence/MG-833/spend-safety.md`.
