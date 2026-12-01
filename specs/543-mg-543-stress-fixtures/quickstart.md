# Quickstart: MG-543 Stress fixtures

1. `ctest --preset windows-msvc-release -R "stress_fixture"` - counts, fingerprints, bounds, SMF re-import, tool smoke.
2. `build/windows-msvc/Release/stress_fixture_tool.exe measure --reps 5` - creation time and peak memory per case.
3. `stress_fixture_tool write notes100k <new path>.mid` - open the file in any MIDI tool; an existing path is refused.
