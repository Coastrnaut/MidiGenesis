# Contract: preset family in the gate manifest

- `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -DGATE_PRESET_FAMILY=windows-msvc-ninja ... -P cmake/gate.cmake`
  writes `"preset_family": "windows-msvc-ninja"` after `"kind"` in every manifest write of that run.
- Without `GATE_PRESET_FAMILY`, or with the host default family, the manifest has no `preset_family` key.
- `-DGATE_RESUME=<run>` with a family other than the recorded one (absent key = host default) exits non-zero before any
  step with `recorded with preset family '<a>', resumed with '<b>'`.
- Workflow driver: `MG_GATE_PRESET_FAMILY=windows-msvc-ninja cmake --workflow --preset gate` behaves the same.
- Install, stage, cpack and zip-check commands keep `windows-msvc` (C38).
- `mg_repo_check gate-evidence` accepts a Ninja manifest only if its required steps ran `--preset windows-msvc-ninja*`
  presets; a manifest naming another family is a finding.
