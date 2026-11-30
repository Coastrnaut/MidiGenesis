# Quickstart: MG-276

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_evaluation|test_studio|studio.startup" --output-on-failure
```

Expected: heatmap model 8 x 8 for the AABA-like fixture with similarity 1 for repeated and transposed bars;
rendered heatmap pixels equal the value colours; tension and energy curves drawn; per-track breakdown 2 rows x 8
metrics; candidate differences sorted by |delta|; JSON parses, CSV has 64 similarity, 8 tension, 8 energy and
16 track rows plus difference rows; export to an unwritable path fails with a message; `dockEvaluation` present,
buttons named. Interactive: open MidiGenesis Studio, compose, raise the Evaluation dock. See
[contracts/evaluation-api.md](contracts/evaluation-api.md).
