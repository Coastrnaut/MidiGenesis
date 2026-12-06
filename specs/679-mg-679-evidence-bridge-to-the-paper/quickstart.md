# Quickstart: MG-679

`python -I scripts/experiments/evidence.py test` (or `ctest --preset windows-msvc-release -R "^governance\.r6_results_registry$"`).
After a recorded run (`run_experiment.py Exx`), run `evidence.py write` and commit registry.json and registry.md.
