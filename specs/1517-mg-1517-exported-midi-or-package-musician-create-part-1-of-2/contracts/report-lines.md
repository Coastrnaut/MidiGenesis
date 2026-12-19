# Contract: export report lines of a production export

Both surfaces show the same lines for the same song and name:

- `midigenesis midi-export SONG --dir P --name N`: stderr, one line each.
- Studio, File > Guided export: the dialog's status text, after the "Exported ..." sentence, one line each.

Lines (empty report: no line at all):

```text
export_report: N.mid items=<count>
midi_rewritten: <describe() line>          (per rewrite)
midi_key_approximated: <detail>            (per key approximation)
export_drop: <kind>=<n>                    (key_change, same_pitch_overlap when n > 0)
```

Files: the production items of the dialog write the same relative names and bytes as `midi-export` (`N.mid`, `stems/NN-<track>.mid`,
`stems.json`, `daw_import_checklist.md`); no plain-bundle file.
