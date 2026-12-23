# Quickstart: MG-1634

`ctest --preset agent-ninja-release -R "^backlog\.cap_0254\.ac01_promote_refuses_stale_revision$"` passes, and
`-R "^(mcp\.r6_promote_merge|cli\.r6_ws_promote_merge)$"` still passes. Area: `^(backlog\.cap_0254|mcp\.|cli\.r6_ws_promote_merge)`.
