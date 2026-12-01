# Quickstart: MG-431 Piano roll integration gate

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "layered_roll|pianoroll|document_workspace" -j 16
# Native capture (real platform plugin), evidence only:
$env:MIDIGENESIS_GATE_CAPTURE = "<repo>/.autonomy/evidence/MG-431/native-roll.png"
build\windows-msvc\Release\test_layered_roll_gate.exe nativeCapture
```

Owner-pending: interactive native visual and interaction smoke by a person.
