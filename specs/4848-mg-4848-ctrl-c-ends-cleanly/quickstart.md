# Quickstart: check the stop key

```text
ctest --preset agent-ninja-release -R "^(cli\.factory_stop_key|core\.factory_ended_now)$"
```

Expected: both pass; no real model, no network. By hand, with the fake program only: `midigenesis_ws factory run ... --fake-claude PATH`, one
Ctrl+C during a song, then the same command again. The texts are in [contracts/stop-key.md](contracts/stop-key.md). Closing the console window
is checked by hand: the test uses Ctrl+Break, which takes the same way in the program.
