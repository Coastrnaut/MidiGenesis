# Data Model: MG-3462

No data structures change. Test-only entities:

- **Planted folder U**: `<build>/tests/unicode_paths/Zażółć 日本語`; holds song.mid, chart.mgchart, export/, pkg/.
- **ASCII twin A**: `<build>/tests/unicode_paths/ascii`; holds chart.mgchart, export/, pkg/ for the byte comparison.
- Rule: the driver removes `<build>/tests/unicode_paths` at the start of every run and writes nowhere else.
