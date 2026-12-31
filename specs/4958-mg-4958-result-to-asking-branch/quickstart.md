# Quickstart: MG-4958, paid path

Every AI is a stand-in. Nothing is sent anywhere.

1. Build `mg_studio_tests`.
2. `ctest --preset agent-ninja-release -R "test_mg4958_|test_mg5284_|test_mg5231_|test_ai_verb|test_plan_editor_panel|test_candidate"`
   (offscreen). Expected: all pass.
3. On the commit with the tests and without the code, `test_mg4958_results_follow_branch` fails in the cases with "idea" in front.

By hand: open a song, make a second branch with another tempo, stay on it, open AI verbs, press Prepare. The text above Send
holds the tempo of the second branch.
