# Quickstart: MG-3941

Build (combined build of the studio parts, slot rules):
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_payload_inspector_excluded test_payload_inspector_dialog`

Run offscreen (test token):
`ctest --preset agent-ninja-release -R "^(test_payload_inspector_excluded|test_payload_inspector_dialog)$" --timeout 900`

Expected: selection-only, private-track and private-region scopes list exactly the core rows and text; a whole-song
scope shows "No bars are left out of this request."; a planted mismatch and a failing listing disable Send with their
messages; the existing inspector test passes unchanged. No server is started.
