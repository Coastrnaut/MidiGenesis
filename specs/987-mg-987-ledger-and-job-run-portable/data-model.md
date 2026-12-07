# Data model: MG-987

No new data. Outputs that must not change: mg_ledger stdout/stderr bytes and exit codes, the files it writes
(ledger.json, feature-evidence.md, owner-review.md, baseline files), all pinned by the ledger_cpp expected files.
The r7_portable scan list: tools/ledger/*.cpp, tools/ledger/*.h (+ tools/job_run/*.cpp after C23); patterns `_WIN32`,
`windows.h`, `popen(`, `_popen(`, `_wpopen(`.
