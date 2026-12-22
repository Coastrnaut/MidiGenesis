# Quickstart: MG-3950

`ctest --preset agent-ninja-release -R "core\.(prompt_directives_text|prompt_voicing_text|prompt_kit|songwriter_guide|plan_prompt_version|studio_song_plan_prompt)|song_spec|served_guide|plan_grammar|repair_counterexamples"`:
all pass.

By hand: `midigenesis mgl spec SPEC.json --prompt plan --prompt-version 2` prints a rule 6 that allows the four directions; without the
option the text is the one of before.
