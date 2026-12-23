# Quickstart: MG-4188 (after the build; nothing runs on paper)

1. On this branch (base: see plan.md), build Release through the shared round.
2. `ctest -R "^(core\.chart_lossless$|core\.unspecified_order$|core\.factory_marks_|cli\.factory_marks)"` on the mock song folders in tests/fixtures/factory_marks/.
3. Expected: each mock song with a remark lists its code, lines and count in post.json and in `note` lines; its
   twin without the mark has no `remarks` field in post.json or its events and no new event; the planted faults
   (entry not written, summary drops it) fail.
