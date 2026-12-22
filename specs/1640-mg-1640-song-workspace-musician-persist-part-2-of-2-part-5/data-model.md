# Data model: MG-1640

- `struct RevertResult { CommitResult commit; int restored = 0, removed = 0, settingsRestored = 0; std::string label; }`.
- `Result<RevertResult> revertVersion(DocumentBridge& bridge, std::string_view baseToken, std::string_view version,
  const Actor& caller)`:
  - caller not a person (`ActorKind::User`) → `ws.service.not_permitted`;
  - baseToken != bridge.token() → `ws.service.stale`;
  - version unknown, first version, merge (parents != 1) or not on the bridge branch's line → `ws.revert.version`;
  - unsupported part → `ws.revert.unsupported_part` ("the version changed the <part>; only track notes and track
    settings can be reverted");
  - merge errors mapped as research R3;
  - label "Revert version <sequence>", reason text names the reverted revision id.
- No stored field; the new version is an ordinary manual edit.
