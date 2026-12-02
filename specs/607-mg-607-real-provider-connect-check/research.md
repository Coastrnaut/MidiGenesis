# Research: MG-607

- **Decision**: drive the app's own paths (ClaudeConnector + HttpClaudeModelsPort + StudioConnectCommitPort;
  detectLocalModels; SongSessionPlanner; Coordinator + RoleToolPolicy with mcp::registryToolResolver), not the MG-375
  fullsong workflow. **Rationale**: the acceptance is about the studio's connect and AI song path. **Alternatives**:
  driving the GUI offscreen (MG-606 harness) - rejected: real runs need the wire guard, spend file and checkpoint of
  real_validation.
- **Decision**: test-scoped credential target `MidiGenesis/test/mg-607-connect-<pid>-<ms>` passed to
  StudioConnectCommitPort; INI settings and consent files in a temporary directory; delete plus fresh-read verification.
  **Rationale**: never touch the studio's real target or settings. **Alternatives**: memory credential store - rejected:
  the real run must exercise the Credential Manager path.
- **Decision**: mock seams are ProviderFactory::setAdapterBuilder (scripted tool-capable adapter) and the
  HttpClaudeModelsPort injected transport with transportIsMock. **Rationale**: everything above the adapter
  (validation/isolation, audit, privacy, budget, consent, wire guard, replay) runs unchanged in tests.
  **Alternatives**: a separate mock code path - rejected.
- **Decision**: in-process tests via a static library entry point. **Rationale**: the loopback MockHttpServer lives on
  the test's thread; the guarded transport's nested event loop serves it (as in test_local_detect).
- **Decision**: per-role calls from the coordinator run log "provider" events; tool calls by name from a counting
  wrapper around every tool handler inside the policy runner. **Rationale**: no core change.
- **Decision**: the final song hash is the score hash of the workspace version committed by DocumentBridge after the
  approvals.
- **Decision**: the cap constant is lowered to 71.711733 USD and the approval string extended with the owner's MG-607
  decision; every command of the tool shares it.
