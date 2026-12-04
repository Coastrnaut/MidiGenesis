# Quickstart: validating MG-837

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(governance\.r6_ledger_cpp_roundtrip|governance\.r6_ledger_cpp_validate_diff|governance\.r6_ledger_cpp_negative)"   # Total Tests: 3
ctest --preset windows-msvc-release -R "^governance\.r6_ledger_cpp_" -j 8 --output-on-failure
```

By hand (build tree `out/build/windows-msvc`, Release):

```bash
out/build/windows-msvc/tools/ledger/Release/mg_ledger.exe validate        # same output as python -I scripts/ledger.py validate
out/build/windows-msvc/tools/ledger/Release/mg_ledger.exe roundtrip .autonomy/ledger.json /tmp/x.json && cmp .autonomy/ledger.json /tmp/x.json
```

Expected: the three tests pass; the diff report lists every case as SAME. See contracts/mg_ledger-cli.md for the
harness variables and data-model.md for the planted cases.
