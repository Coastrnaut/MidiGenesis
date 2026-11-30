# Quickstart: validate MG-148

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_mgl_lexer|core.mgl_standalone" --output-on-failure
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 24
ctest --preset windows-msvc-core-debug -R core.mgl_standalone
```

Expected: every `tests/fixtures/mgl/lex/*.mgl` dump equals its `.tokens` file; every case in
`lex/errors.json` yields the listed `code@line:col`; caps (size, tokens, word, string, number,
diagnostics) produce their codes; 5000 random/mutated inputs terminate with an end-of-input token;
1 MiB valid input lexes in under 1 s. See [contracts/lexical-grammar.md](contracts/lexical-grammar.md).
