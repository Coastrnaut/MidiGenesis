# Quickstart

```text
midigenesis generate --preset house --seed 5 --out song.mid
midigenesis_studio_core studio melody expectancy --input song.mid --json      -> outcome explained, model_inputs of 3 names
midigenesis_studio_core studio melody expectancy --input song.mid --params "{\"velocity_weight\":1}" --json -> exit 2
ctest -R backlog.cap_0233.ac01_expectation_explanation_only_model_inputs
```
