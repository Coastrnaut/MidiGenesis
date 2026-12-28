# Quickstart: check the words of a pause

All checks use the stand-in for Claude Code; nothing is sent. After a Release build:

```text
ctest --preset agent-ninja-release -R "mg_4810|cli\.factory_|core\.factory_" -j 8
```

Expected: all pass. The new test covers the limit before the first song and after it, no room for one more song, a wait that ran out, a second start, and two batches in turn. The texts are in [contracts/texts.md](contracts/texts.md).

Planted faults: `C:/GIT/MidiGenesis-tmp/w-4802/plants/*-4810-*.patch`; each turns the test red and is taken back afterwards.
