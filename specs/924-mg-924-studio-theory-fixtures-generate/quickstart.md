# Quickstart: MG-924

```sh
# build (slot root, through the build token), then:
build/windows-msvc-ninja/Release/midigenesis_studio_core.exe studio theory fixtures generate --split dev --out %TEMP%/fx --json
# compare with the committed split
diff -r %TEMP%/fx/dev tests/r6/theory/fixtures/dev        # no output
ctest --preset agent-ninja-release -R "^(core\.r7_theory_fixtures_v1|cli\.r7_theory_fixtures_generate)$" --timeout 900
```

Expected: exit 0; `set_sha256` equals manifest `dev.set_sha256`; the test split's 40 groups and set hash equal the
manifest (checked by core.r7_theory_fixtures_v1).
