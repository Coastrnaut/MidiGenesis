# MG-3820 planted faults (T011)

Run 2026-12-21, 05:57 to 06:38 EST, on 0576986260, Release, through the test token. All faults were in one temporary build, never
committed, and an environment variable switched on one at a time (the method of the MG-1200 census faults). Each run was all
11 `fullsong.fsd_*` and `fullsong.issue_text_*` tests. The faults were then removed.

| criterion | fault | tests that failed | signal |
|---|---|---|---|
| | none (same build) | none, 11 of 11 passed | |
| AC-1 | suffix missing | issue_text_positions, issue_text_positions_limits, issue_text_hash, fsd_strict_options | the expected line is not in the text sent |
| AC-1 | note number one too high | the same four | "added note 1" for note 0 |
| AC-1 | section one too high | the same four | "section 1" for section 0 |
| AC-1 | bar one too high | the same four | "bar 2" for bar 1 |
| AC-1 | beat one too high | the same four | "beat 3" for beat 2 |
| AC-2 | a position guessed for an issue without one | issue_text_positions_limits | "added note 0" where nothing is expected |
| AC-3 | the old hash written for the new text | issue_text_hash, fsd_strict_options | the record holds f3e8ba12 instead of b0053d7e |
