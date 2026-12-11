# RP-217 deviation 003 (2026-12-10, before any case ran)

Source: the non-writer check check-deviations-002.md, items R-1 and M-2. Written by the research lead.

- **R-1 (E3, M11 coverage): fixed.**
  - Whether a re-import difference counts as "reported" is decided from the `diffs` rows of `smf diff`, not from its own reported/unreported split. That split (`covered()`, src/midi/smf_doc.cpp:185) accepts items from any `.mid` target and works per track.
  - A difference is covered only by a `same_pitch_overlap` item on `full_composition.mid` with the same track name. Each such item covers at most 2 differences.
  - Every difference left over counts as `m11`. Items from `variations/` never cover anything.
- **M-2 (T9): noted in the report.** At the current source no export path emits an item that T9 counts. T9 is kept as a guard, and the report states "T9 cannot fire at source <sha>" next to its count.

| Item | Severity | Disposition |
|---|---|---|
| R-1 | changes the primary | fixed |
| M-2 | minor | fixed (report note) |
