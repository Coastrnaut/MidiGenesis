# Quickstart: MGL grammar export (MG-724)

Prerequisite: Release build in the slot (`cmake --preset windows-msvc`, then the release build preset).

1. Print the grammar: `build/windows-msvc/Release/midigenesis.exe mgl grammar` (EBNF), `... mgl grammar --json`.
2. Regenerate the committed files after a grammar change:
   `midigenesis mgl grammar --out docs/mgl/grammar/mgl-1.ebnf`,
   `midigenesis mgl grammar --json --out docs/mgl/grammar/mgl-1.grammar.json`,
   `midigenesis mgl grammar --schema --out docs/mgl/grammar/mgl-1.grammar.schema.json`.
3. Run the tests: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_grammar_export|core\.r6_mgl_grammar_conformance|governance\.r6_mgl_grammar_fresh)"`
   Expected: 3/3 pass; the conformance log ends with `r6_mgl_grammar_conformance: OK keywords 53/53 ...`.
