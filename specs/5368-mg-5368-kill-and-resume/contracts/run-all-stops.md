# Contract: the three tests

`mg_core_tests run_all_stops <between|record|file> --mg-evidence EXE --midigenesis EXE --source DIR --stand-in EXE`

| CTest name | Mode | Stops |
|---|---|---|
| `evidence.run_all_stopped_between_records` | `between` | at every point before a record; one case with a changed file |
| `evidence.run_all_stopped_in_record` | `record` | the same points, half of the next record added |
| `evidence.run_all_stopped_in_file` | `file` | at every other point; while E82 works; in a resume that repairs the journal |

Each prints `run_all_stops_<mode>: OK` when all checks hold.

| Check | Holds when |
|---|---|
| RSP-000 | the made-up root and the uninterrupted run are there |
| RSP-001 | the list has the start and end of each stage and at least one file point; as many records as points before a record |
| RSP-002 | the run was stopped at the wanted point |
| RSP-003 | the resume ends complete, exit 0 (plan not written: exit 7, `evidence.refused.plan_unreadable`, folder unchanged, no start) |
| RSP-004 | the content root is that of the uninterrupted run |
| RSP-005 | the starts of each entry are as in the data model |
| RSP-006 | each file of a finished entry is unchanged, none added or removed |
| RSP-007 | the resume's record lists exactly the finished stages as taken over |
| RSP-008 | no temporary file is left |
| RSP-009 | a changed file of a finished entry: that entry starts again, the reason names the file, the content is right |
| RSP-010 | half a record is named, with its line, in the resume's record and in run.log |
| RSP-011 | after a stop inside a file the target is absent or complete, and the temporary file is there |
| RSP-012 | the resume's record lists that temporary file as removed |
| RSP-013 | an entry stopped while it worked: its folder is listed as removed |
