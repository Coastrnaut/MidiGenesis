# Quickstart: check MG-5256

Scripted providers only, Qt offscreen, through the wrappers for builds and tests.

`ctest -R "^(test_proof_e_gui|test_verb_reply_kept|test_mg4805_last_look|test_mg4806_ai_plan_in_history|core\.composer_history.*|core\.cost_.*|proof_e.*)$"`

- On the commit that has only the tests, the checks of the changed words fail.
- On the finished commit all pass. Then the areas composer, orchestration, budget and the AI windows.
