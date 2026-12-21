# Quickstart: check the feature

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.r8_332\.|cli\.mgl_spec)"
```

Expected: all pass. By hand: `midigenesis mgl spec tests/fixtures/mgl/spec/good.json --plan tests/fixtures/mgl/spec/good.mgl` prints no finding
([contract](contracts/song-spec.md)).
