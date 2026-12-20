# Quickstart: MG-2543

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_pipeline_dropped_additions midigenesis`
2. Test: `ctest --preset agent-ninja-release -R "^(backlog\.r8_270\.ac01|test_pipeline_dropped_additions|core\.pipeline)"`
3. Manual: write a pipeline JSON with a generate stage and a transform stage `sequence{interval 2, repetitions 1}`
   over `startBar 0, bars 2`, output to `lead`; run `midigenesis pipeline p.json`. Expected: `output ... dropped=N`
   unchanged, then a `lengths` line and N `dropped-addition ... after the applied region` lines (see
   [contract](contracts/pipeline-apply-report.md)).
