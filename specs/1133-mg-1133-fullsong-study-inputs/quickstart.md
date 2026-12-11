# Quickstart: MG-1133

Build (slot root, build token) then run the tests through the test pool:

```
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R fullsong.fsb_ -j 8 --timeout 900 --output-on-failure & call exit %^errorlevel%"
```

Expected: `fullsong.fsb_brief`, `fullsong.fsb_tool_turns`, `fullsong.fsb_form`, `fullsong.fsb_matched_prompts` pass;
`fullsong.fsa_resume_identity` (MG-1127 golden) still passes.

## Results
(filled at implement)
