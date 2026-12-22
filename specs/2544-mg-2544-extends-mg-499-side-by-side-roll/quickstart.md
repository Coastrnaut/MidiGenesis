# Quickstart: MG-2544

Regex: `^(backlog\.r8_271\.ac01|test_side_by_side_panel|test_compare_dock)$`

Expected: the new slot `sectionVersions` lists 3 for "chorus", 2 for "verse", never the crossing or the empty version, shows the chosen one, and leaves the workspace bytes unchanged. Run through the test token:
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --test-dir build/windows-msvc-ninja -C Release -R "<regex>" -j 8 --timeout 900`
