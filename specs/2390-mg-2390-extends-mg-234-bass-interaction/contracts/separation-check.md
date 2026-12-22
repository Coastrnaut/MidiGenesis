# Contract: cross-family separation check (MG-2390)

- `backlog.r8_117.ac01` = `mg_qt_tests test_bass_interaction crossFamilyIndependence`: passes when 6 x 28 pairs are
  separated and 28 of 28 strategies produced notes; prints
  `cross-family: 6 properties x 28 strategies (accompaniment 11, pads 3, arpeggio 14) x 25 runs separated; refused R, empty E`.
- `backlog.r8_117.ac01_planted` = `... crossFamilyPlanted`: passes when the vacuous property is reported as holding
  for every strategy by the same routine.
Both: TIMEOUT 300, QT_QPA_PLATFORM=offscreen, exit code of QtTest (no pass pattern).
