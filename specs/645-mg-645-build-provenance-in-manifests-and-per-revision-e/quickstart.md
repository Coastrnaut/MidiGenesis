# Quickstart: verify MG-645

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_revision_provenance|cli\.r6_version_json)"   # Total Tests: 2
R6RX='^^(core\.r6_revision_provenance^|cli\.r6_version_json)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
build/windows-msvc/bin/Release/midigenesis --version --json    # one JSON object (contracts/version-json.md)
```

Expected: both tests pass; the three programs print the same object; the core check prints revision provenance for the
two fixture builds and `unknown` for a pre-change revision. Regression suites: `ctest -R "workspace|core\.workspace|governance|docs"`.
