# Data model: MG-987

No new data. Outputs that must not change: mg_ledger stdout/stderr bytes and exit codes, the files it writes
(ledger.json, feature-evidence.md, owner-review.md, baseline files), all pinned by the ledger_cpp expected files.
mg_job_run: exit codes (command's code; 2 usage; 125 Windows API failure; 130 stopped by a console control event;
POSIX 127 when exec fails) and its stderr messages, pinned by governance.job_run (12 cases) and governance.build_token.
The r7_portable scan list: tools/ledger and tools/job_run (*.cpp, *.h); patterns `_WIN32`, the Windows SDK header,
`popen(`, `_popen(`, `_wpopen(`.
