# Quickstart: MG-4148

Build `mg_core_tests` and `mg_studio_tests` (see docs/README.md), then:

| Run | Expected |
|---|---|
| `ctest -R backlog.mg_4148` | all pass |
| `ctest -R backlog.r8_309` | the ten steering choices on a lead part, as before |
| `ctest -R core.r6_mgl_version_corpus` | the committed plans build to the same music |

By hand: open the studio, make a violin melody between D4 and D5, select it, Regenerate, Register "lower", offline engine. The preview
shows a change and "Create candidate" is available.
