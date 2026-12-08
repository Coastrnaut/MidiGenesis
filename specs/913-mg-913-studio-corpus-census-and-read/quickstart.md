# Quickstart: MG-913

Build and test (slot root, through the build token):

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R \"^(core\.r7_corpus|cli\.r7_corpus|governance\.r7_corpus_single_reader|core\.r7_corpus_taxonomy|cli\.r7_corpus_holdout_verify)$\" --timeout 900 & call exit %^errorlevel%"
```

Scenarios (expected results in contracts/corpus-cli.md):
1. `midigenesis_studio_core corpus census --root tests/fixtures/r7/corpus/planted --json` equals
   tests/fixtures/r7/corpus/expected/census.json.
2. The conflict root refuses with exit 5 `studio.validation.corpus.conflict`.
3. `corpus taxonomy --root tests/fixtures/r7/corpus/taxonomy --p1 none` equals expected/taxonomy.json; the canary root
   exits 5 `studio.validation.corpus.unredacted`.
4. holdout-verify on a planted git root built by the CLI test gives each of the seven verdicts.
5. `corpus attributes --root .` on the repository gives outcome `equal`.
6. On a full checkout with .autonomy/evidence, `corpus census --root . --check docs/lab/engineering/rounds/round6/results/corpus-census.json` gives `equal`.
