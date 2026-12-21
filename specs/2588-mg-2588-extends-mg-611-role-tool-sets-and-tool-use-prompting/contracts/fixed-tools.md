# Contract: fixed tools and propose commands (MG-2588)

- `RoleToolSession::clientTools(...)`: the first call fixes the list. A later call may return new handlers; its definitions must equal the fixed ones or the next request is refused.
- `RoleToolSession::offersFixedTools(request)`: true when the request carries no tools or exactly the fixed list.
- Refusal: failure kind Unsupported, code `orch.role.tools_changed`, before sending; 0 provider calls are counted for it.
- `propose_only_check catalogue <dir>`: runs every command with side effect "propose"; a command without an exercise fails by name.
- `propose_only_check fixed`: the 20 roles with planted text, and a runner that changes the list.
