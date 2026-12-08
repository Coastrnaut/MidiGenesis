# MG-969 T004: edits of tests/r6/end_user_paths/honesty-reasons.json (research R6)

governance.r6_test_honesty keys a pass-pattern test by name `match` (tried first) or by program key (the script after
-P for cmake, the first non-option argument for python, otherwise the executable). After conversion every converted
check runs as `mg_core_tests <program> ...`, so its key is `mg_core_tests.exe`, already covered by the `test-runners`
entry, whose reason ("the runner returns the test program's own exit code; the pattern is the program's closing summary
line, printed only after every check passed") holds for the seven closing-OK checks. Each edit lands in the commit of
its conversion (serialized with MG-967 and MG-968 on the branch); an entry key left behind after its last test is gone
is a stale-entry defect, so the key leaves in the same commit as the registration change.

| Conversion commit | Entry | Edit |
|---|---|---|
| midi_info (T008) | `midi-info` | replace the whole entry (below): `programs` becomes `match` |
| analyze_all (T010) | `python-checks` | remove `"analyze_all_check.py"` |
| r6_export_report (T011) | `python-checks` | remove `"r6_export_report_check.py"` |
| adherence (T012) | `python-checks` | remove `"adherence_cli_check.py"` |
| cli_option (T013) | `python-checks` | remove `"cli_option_check.py"` (all four names move in that one commit) |
| r6_version_json (T014) | `python-checks` | remove `"r6_version_json_check.py"` |
| compose (T015) | `python-checks` | remove `"compose_cli_check.py"` |
| album (T016) | `python-checks` | remove `"album_cli_check.py"` |
| mg_unittest_parallel removal (T009) | none | it was never a test program (no entry) |

New `midi-info` entry (replaces the current one, same id and position):

```json
    {
      "id": "midi-info",
      "match": "cli\\.generate_profile_metre_.*_check",
      "reason": "tests/scripts/midi_info.cpp (program midi_info on mg_core_tests) is a read-only information printer used as a second look at a generated file: its test-only SMF reader parses every track before printing, so a malformed file prints an `error:` line and exits 1 before the `timesig=` line that the pattern reads."
    },
```

Why a `match` and not the runner key: the metre checks print `timesig=<metre>` first and the information line after it,
not a closing `<name>: OK` line, so the `test-runners` reason does not describe them. The match covers exactly the three
names cli.generate_profile_metre_{jazz_waltz,celtic_jig,synthwave}_check (the generate tests are named without
`_check` and are plain exit-code tests of midigenesis, not pass-pattern tests of this entry). A `match` and a program key
covering the same test is not a defect (match is tried first); the three tests do not also count against
`test-runners`, whose other tests keep it non-stale.

After the eight commits the `python-checks` entry keeps its remaining keys (evidence.py, test_*.py and the other
retained Python checks); MG-968 removes its own six keys separately (its registration plan section 5).

Check after each commit: `ctest --preset agent-ninja-release -R "^governance\.r6_test_honesty$"` (through the build
token) passes; a stale or missing reason is reported as `DEFECT <file>:<line> <text>`.
