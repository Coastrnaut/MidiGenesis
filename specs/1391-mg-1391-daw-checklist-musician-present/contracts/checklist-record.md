# Contract: record paragraph of `daw_import_checklist.md`

The paragraph stands between the procedure text and the heading `## Song`:

```text
Recorded import of other MidiGenesis files (not of this export):

- DAW: REAPER 7.86
- Date: 2026-12-01
- How: automated script import, no person
- Files: 41, SMF export version 2 (this export has version 3)
- Checks that agreed: track names; notes; programs; controller lanes; tempo and time signatures; markers

Nothing is recorded for any other DAW. Every box below is still pending for this export.
```

Every box is `- [ ]`. The status line and the result line keep their text (`pending`).

Test `governance.daw_checklist_record`: exit 0 with `daw_checklist_record_check: OK` only when the real checklist agrees with the
summary, no box is ticked, no other DAW has a result, and each planted change is found in the named field.
