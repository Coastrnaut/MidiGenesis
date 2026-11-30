# Tasks: MG-062 Local LLM connection

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-062/`.

- [x] T001 Write tests in tests/qt/test_llm_client.cpp (red recorded in .autonomy/evidence/MG-062/red-phase-build.log)
- [x] T002 Implement OpenAiCompatibleProvider and planWithFallback
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
