# Quickstart: MG-4155

```text
ctest --preset agent-ninja-release -R "^ws\.mg4155_|^ws\.merge_song_parts$|^core\.workspace_selective_merge|^core\.workspace_merge_conflicts|^mcp\.r6_promote_merge$" -j 8
```

Expected:
- `ws.mg4155_draft_lock_merge`: preview clean, then apply stores; the four lock kinds are named; the target lock still
  protects; studio and command doors give one score hash.
- `ws.mg4155_draft_lock_mcp`: the same merge over MCP, the same hash.
- Planted fault: today's merge (incoming lock kept) is refused after a clean preview, and the test reports it.
