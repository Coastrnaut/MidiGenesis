# Quickstart: MG-169 validation

Windows only; writes and deletes uniquely named entries `MidiGenesis/test/<uuid>` in the current
user's Credential Manager; uses generated fake keys; no network.

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_credentials|test_claude_messages|governance.threat_model"
cmdkey /list | findstr MidiGenesis/test   # expected: no output after the run
```

Expected: round trip, overwrite, delete (twice), invalid-key table, no connection after delete, env
override opt-in, redaction, echo redaction, plaintext scan with 0 hits; threat model clean with T10
mitigation implemented.
