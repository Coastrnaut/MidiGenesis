# Quickstart: ABC text after the end of a tune

Build (through the build token): mg_core_tests and midigenesis (Release, windows-msvc-ninja).

Run (through the test token):

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0220\.ac01_abc_json_import_via_mgl|cli\.mgl_import|cli\.mgl_import_abc_text_after_tune)$" -j 8 --timeout 900
```

Expected:

- note_import_check prints "note_import_check: OK"; its new case reports the tune with the text line has the tune's notes
  only and one "line(s) of text after the tune" note.
- cli.mgl_import_abc_text_after_tune prints "mgl_import_abc_end: OK": the import ends 0, `mgl compile` of the written plan
  counts the tune's notes only, the output names the text line; two-tune files end with the second-tune refusal and write
  nothing; the planted fault `text-as-notes` (an expectation with ten extra notes) is refused.
- cli.mgl_import still passes (FR-005).

Manual check: write `X:1\nT:T\nM:4/4\nL:1/4\nK:C\nC D E F | G4 |]\n\nLearned at the old band\n` to t.abc and run
`midigenesis mgl import t.abc --out t.mgl`; the output names "1 line(s) of text after the tune left out, first in line 8".
