# Quickstart: MG-589 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6 --target test_local_detect
ctest --preset windows-msvc-release -R "^test_local_detect$" -j 6
```

Expected: all slots pass. The suite uses scripted loopback servers on random ports (labelled mock); it never
contacts port 1234. Owner fixture: `qwen/qwen3.8-27b` loaded with 66048 tokens yields "Use local model
qwen/qwen3.8-27b", context 66048, output 16384.

Optional real validation (owner, not automated): with LM Studio running and a model loaded, open AI settings and
press "Detect"; the offer should name the loaded model and its loaded context length.
