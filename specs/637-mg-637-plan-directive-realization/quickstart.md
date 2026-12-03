# Quickstart: verify MG-637

```powershell
cmake --build --preset windows-msvc-release -j 8
ctest --preset windows-msvc-release -R "core.mgl_directives|mgl|lint|corpus|directive_no_effect" -j 8
build\windows-msvc\bin\Release\midigenesis.exe mgl validate --lint tests\fixtures\mgl\directives\no_effect.mgl
```

Expected: `mgl_directives_check: OK`; validate prints `warning mgl.compile.no_effect` lines for VOICING and CADENCE and
`lint.directive.no_effect` findings; the coverage suite passes with ENERGY TO / VARIATION / DEVELOPMENT as compiled.
Hash table: `.autonomy/evidence/MG-637/hashes-diff.txt` lists every changed score with its reason.
