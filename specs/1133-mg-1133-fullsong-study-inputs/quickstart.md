# Quickstart: MG-1133

Build (slot root, build token) then run the tests through the test pool:

```
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R fullsong.fsb_ -j 8 --timeout 900 --output-on-failure & call exit %^errorlevel%"
```

Expected: `fullsong.fsb_brief`, `fullsong.fsb_tool_turns`, `fullsong.fsb_form`, `fullsong.fsb_matched_prompts` pass;
`fullsong.fsa_resume_identity` (MG-1127 golden) still passes.

## Results
Run on 918e033e0 (branch feat/mg-1127-1133-gen after merging origin/main a35166616+), agent-ninja-release, test pool, -j 8:
- fullsong.fs (fsa_ + fsb_): 9/9 pass
- ^gen\.: 6/6 pass (gen.serialized_caps case (d) now uses --request-bytes; see MG-1133 plan divergence note)
- ^cli\.: 335/335 pass
- real_validation: 4/4 pass; authz: 1/1 pass
- ^docs\.: 49/49 pass
- ^governance\.: 412/413; the only failure is governance.r6_evidence_build_record (EBR-007), a known freeze-input check unrelated to this feature; 2 skipped (r6_corpus_census, r6_critique_stored_corpus)
