# Quickstart: MG-4036 checks

After the combined build (no build is started by this feature's agent):

```
ctest --preset agent-ninja-release -R "^(core\.send_rights|qt\.send_rights_chain|gui\.send_rights_routes|cli\.studio_critique\.local_qwen|cli\.ws_mcp_send_rights|governance\.send_rights_routes|governance\.send_rights_routes_selftest|core\.mg2356_privacy_notice)" -j 8
```

Expected: every test passes; each names its planted fault in its source. All providers are stand-ins (no network).
