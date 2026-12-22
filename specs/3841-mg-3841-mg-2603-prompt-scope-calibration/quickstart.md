# Quickstart: MG-3841

Build `midigenesis` and `mg_core_tests` (agent-ninja-release), then:

```text
midigenesis aliases --scope
midigenesis aliases --profiles            # last line: 59 profiles
midigenesis aliases --check-page docs/guides/engines.md   # alias page current
ctest --preset agent-ninja-release -R "^(cli\.aliases|core\.profile_calibration_examples)"
```

To regenerate the page after a preset or synonym change: run `midigenesis aliases --page` and paste its output over
the block between the markers in docs/guides/engines.md.
