# Research: MG-3533

## Row dispositions (AC-1)

| Row | Disposition | Evidence |
|-----|-------------|----------|
| E2 | Applied to privacy-security.md, "Nothing before you accept". | `tools/repo_check/checks/offline_probe.cpp`: `kSamplePeriodS = 0.005` and the limitation "a connection opened and closed between two samples outside the proxy path can be missed". |
| E3 | Applied to privacy-security.md, after "MidiGenesis cannot see what a local server forwards ...". | `src/ai/consent/privacy.cpp` redacts with `secretscan::redactPatterns`. |
| E4 | Applied to professional.md introduction. | MG-540 real validation is `pending` in `.autonomy/ledger.json` (owner Narrator walkthrough). |
| E5 | Applied to professional.md "Recover song", worded "by stopping the process abruptly (killing it)". | `tests/workspace_qt/test_workspace_crash.cpp`: "Process-kill evidence only: no power cut or drive-cache behaviour is simulated or claimed." |
| E7 | Not applied; reason: nothing left to move. | The reference pages (`docs/lab/reference/...`) were removed in the documentation cleanup before this feature; their limitations now stand in the maintained guides: REAPER as the only observed DAW import in professional.md "Observed DAW imports"; no performance figure from one host is stated in README.md or docs/guides; rows E2-E5 are applied here. |

## Test design (AC-2)

- Decision: test cipher with a known stored form, so the search looks for exact bytes; search every file of the
  temporary workspace folder (recursive), as bytes, for the stored form and the plain phrase.
- Rationale: DPAPI output differs per call and cannot be searched for; the stored-form hit before deletion proves the
  search reaches the data.
- Alternatives: searching only the database file (rejected: misses the write-ahead log and temporary files).
