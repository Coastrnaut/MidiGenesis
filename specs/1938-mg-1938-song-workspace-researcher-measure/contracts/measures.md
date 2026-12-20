# Contract: locality and fault recovery measures (MG-1938)

## measureLocality(base, result, scopes) (mg_core, orchestration)

- Notes by stable id over base and result. Position: (track name, 1-based start bar).
- Covered when a scope is whole-song, or its bar range holds the bar and its track list is empty or names the track.
- Outside = neither position covered (a note only in one song has one position). Changed = only in one song, or any
  field or the track differs.
- Report line: `locality: <changed> of <outside> notes outside the declared scope changed (secondary by-construction
  measure, not a quality or user-outcome claim)`.

## Fault recovery tally

- Each fault fixture writes `<build>/fault-tally/<fixture>.txt` once at the end of the run.
- `fault_tally.cmake` expects the five fixtures test_crash_before_dispatch, test_crash_after_dispatch,
  test_crash_after_candidate, test_crash_during_approval, test_crash_during_manual_edit; prints each and the total
  `fault recovery: recovered R of injected I (secondary by-construction measure, not a quality or user-outcome claim)`;
  fails on a missing record, I = 0 or R < I.
