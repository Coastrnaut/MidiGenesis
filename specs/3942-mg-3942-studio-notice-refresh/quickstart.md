# Quickstart: MG-3942

Build (combined studio-parts build):
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_ai_settings_notice_refresh test_ai_settings_page`

Run offscreen (test token): `ctest --preset agent-ninja-release -R "^(test_ai_settings_notice_refresh|test_ai_settings_page)$" --timeout 900`

Expected: title, track-name and context-size-limit changes mark the notice with the right names; Refresh notice clears the
mark and shows the core text for the current choices; 50 checks and refreshes start no detection or key test; one alert
per new state; the existing page test passes.
