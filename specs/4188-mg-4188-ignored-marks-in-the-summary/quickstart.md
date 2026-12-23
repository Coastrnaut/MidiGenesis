# Quickstart: MG-4188 (after the build; nothing runs on paper)

1. Merge 45f754ec7a, build Release through the shared round.
2. `ctest -R "^(core\.chart_lossless$|core\.unspecified_order$|core\.factory_marks_|cli\.factory_marks)"` on the mock song folders in tests/fixtures/factory_marks/.
3. Expected: each mock song with a remark lists its code, lines and count in post.json and in `warning` lines; its
   twin without the mark gives a byte-identical post.json and events.jsonl to the base revision; the planted faults
   (entry not written, summary drops it) fail.
