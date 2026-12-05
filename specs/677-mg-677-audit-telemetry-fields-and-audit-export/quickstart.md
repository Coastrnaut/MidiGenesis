# Quickstart: MG-677 validation

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"   # Total Tests: 2
R6RX='^^(core\.r6_audit_fields^|cli\.r6_audit_export)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Manual run (offline): `build/windows-msvc/Release/midigenesis_studio_core studio audit export audit.json --out out/a.jsonl --json`
prints the envelope (contract: contracts/studio-audit-export.md); running it again to another file gives identical bytes.
