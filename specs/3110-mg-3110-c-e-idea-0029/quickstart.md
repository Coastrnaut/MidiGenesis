# Quickstart

```powershell
midigenesis_ws create SONG
midigenesis_ws compose SONG --brief "a jazz song at 100 bpm with bagpipes"
ctest --preset agent-ninja-release -R "mg_3110|compose_unused_words"
```

Expected: the note names "bagpipes" ([contract](contracts/unused-words.md)).
