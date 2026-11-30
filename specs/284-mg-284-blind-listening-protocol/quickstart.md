# Quickstart: MG-284

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "blind_listening|audio_listening|protocol"
python scripts/protocol_check.py check
```

Expected: `test_blind_listening` passes; `protocol_check` still reports the frozen version unchanged and human evidence pending. To prepare a real study, follow `docs/protocol/blind-listening.md` (owner-run; prompts supplied by the owner).
