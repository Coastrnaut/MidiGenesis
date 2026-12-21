# Quickstart: check the feature

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.r8_366\.|cli\.mgl_effects$)"
```

Expected: seven tests pass. By hand: `midigenesis mgl effects examples/mgl/<plan>.mgl` lists every direction ([contract](contracts/effects.md)).
