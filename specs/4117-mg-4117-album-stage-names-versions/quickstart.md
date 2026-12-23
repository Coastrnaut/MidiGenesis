# Quickstart: MG-4117

After the build (target mg_core_tests):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^cli\.studio\.album_versions_" -j 8 --timeout 900
```

| AC / FR | Test | Shows | Planted fault rejected |
|---------|------|-------|------------------------|
| AC-1 / FR-001 | cli.studio.album_versions_bible | old song names the old bible after a bible change, new song the new one, edited song unknown; record reads back | today's bible in every receipt |
| AC-2 / FR-002, FR-003 | cli.studio.album_versions_versions | every realised receipt names its version; an edit changes one; --album OLDER names the head and says the songs are today's | receipt without song_version; older record without album_head |
| AC-3 / FR-004 | cli.studio.album_versions_check | --check: good exit 0, cut truncated exit 5, changed digest_mismatch exit 5 | a check that accepts the cut file |
| AC-4 / FR-005 | cli.studio.album_versions_old | v1 and v2 records (written by the unchanged v1 and v2 writers) are readable | a v1 record re-labelled as v2 (schema changed, sha256 re-signed) is refused, so the reader keeps per-version rules |
