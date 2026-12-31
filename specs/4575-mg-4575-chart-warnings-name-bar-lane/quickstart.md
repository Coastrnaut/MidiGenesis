# Quickstart: check MG-4575

1. Write the four charts of the spec. `midigenesis chart lint FILE --dialect funk`: one warning each, with lane, section, bar and song bar.
2. The same with `midigenesis midi-export FILE --dialect funk --out X.mid`; the hash of X.mid equals that of the program before.
3. Repair each chart as its warning says (for the bend: `BEND 13 -2 > -2 3.7`) and check again: no warning. With 3.5: none either.
4. `ctest -R "mg4575|factory_judge"`.

## The files from before the feature (FR-010)

tests/fixtures/factory_places/warnings-check-before.json and warnings-post-before.json are the output of a program without this feature. They
were made again on 2026-12-30 with the program of commit fc642405e1 (gate 2; in C:/GIT/MidiGenesis-tmp/build-proto-fc642405e1, sha256 of
midigenesis.exe 15e3b093e1..., of midigenesis_ws.exe 4073eaded0...), and both came out the same. 3f9bac42b7, the first commit of the
feature, is not in it.

1. `midigenesis_ws studio chart check warnings-reply.txt --dialect funk --json` writes warnings-check-before.json.
2. `midigenesis factory record init SONG --header HEADER.json`, with the header of `header()` in tests/core_standalone/mg4575_record_unchanged_check.cpp.
3. `midigenesis factory post warnings-reply.txt --dialect funk --rules judge-400 --song SONG` writes SONG/attempt-1/post.json, which is
   warnings-post-before.json.
