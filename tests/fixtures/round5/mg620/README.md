# MG-620 fixtures

What this is: two plan variants that differ only in how the hook line follows the harmony.
How to run it: nothing to run here; the test `core.mgl_theme_follow` uses the same variants (run with `ctest --preset
windows-msvc-release`).

Copies of `tests/fixtures/round5/pre-repair/pop_bright_window.mgl` (MG-616 pin, text sha256 31a074ea...) that differ
only in the HOOK_LINE track: `FOLLOW HARMONY chorus` (snap, the default) and `FOLLOW HARMONY chorus TRANSPOSE`.
Used by the quickstart and the evidence measurement with `docs/lab/songs/fit.py`; the core check
`core.mgl_theme_follow` derives the same variants from the pinned file in memory.
