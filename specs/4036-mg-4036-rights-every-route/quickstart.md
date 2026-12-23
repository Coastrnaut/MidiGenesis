# Quickstart: MG-4036 checks

After the combined build (no build is started by this feature's agent):

```
ctest --preset agent-ninja-release -R "^(core\.send_rights|test_send_rights_routes|cli\.studio_critique\.local_qwen|cli\.ws_mcp_send_rights|cli\.ws_mcp_send_rights_live|core\.mcp_song_workspace_standalone|governance\.send_rights_routes|governance\.send_rights_routes_selftest|backlog\.mg2356\.ac0[12]|test_send_rights)$" -j 8
```

Expected: every test passes; each names its planted fault in its source. All providers are stand-ins (no network).
