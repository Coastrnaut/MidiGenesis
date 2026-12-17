# Quickstart: MG-3644 validation

Prerequisites: a Release build (`build/windows-msvc-ninja/Release`) and the experiment Python.

1. `ctest --test-dir build/windows-msvc-ninja -C Release -R "^cli\.(chart_replace|experiment_atomic_bundles)$"`:
   both pass.
2. By hand: extract BASS notes of `tests/fixtures/chart/funk-002.mgchart` (`midigenesis chart-extract … --section N`),
   write a `mg.chart.replace/1` request adding one note, removing one and repitching one, run
   `midigenesis chart-replace REQ.json --base funk-002.mgchart --out new.mgchart`: exit 0, the answer lists the
   section with one added and one removed row per change. Add a same-pitch overlap: exit 5,
   `chart.replace.overlap` naming lane, pitch and ticks, and `new.mgchart` absent.
3. Existing suites: `ctest -R "^(cli\.chart_write|core\.experiment_|cli\.lifecycle)"` still pass.
