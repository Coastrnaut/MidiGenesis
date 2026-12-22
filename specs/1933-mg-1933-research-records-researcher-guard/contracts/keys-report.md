# Contract: sources check keys and the technical report (MG-1933)

`mg_evidence sources check --paper-dir DIR --json`, member `result.keys.identifiers[]`:

| Field | Meaning |
|---|---|
| kind, id, status, reason | unchanged (MG-1017) |
| lines | manuscript.md line numbers, sorted; `[]` when the id is only in the technical report |
| report_lines | new, only when DIR/technical-report.md names the id: its line numbers, sorted |

No technical report: output byte-identical to MG-1017.

# Contract: evidence.r8_drift_markers

    cmake -DEVIDENCE=<mg_evidence> -DREPO=<source root> -DWORK=<scratch> -P drift_markers_test.cmake

Assertions DRF-017 (markers present and matching), DRF-018 (no file changed), DRF-030 (real manuscript as it is),
DRF-031 (changed marked number drifts), DRF-032 (changed table cell drifts). Output `r8_drift_markers: OK checks=<n>`.
