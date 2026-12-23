# Quickstart: MG-4067

Build `mg_qt_tests` and `mg_core_tests` (the fake claude), then
`ctest --preset agent-ninja-release -R "^backlog\.mg4067\."`:
- `backlog.mg4067.ac01_complete_reply_kept` - hang after success.jsonl, idle limit 1 s: ok, fixture text, reply file,
  `run_end` idle_timeout, `reply_kept` complete_after_end, 1 start.
- `backlog.mg4067.ac02_cancel_keeps_unused` - Cancel after the result: cancelled, reply file, unused_after_cancel; Cancel
  before any output stays a plain cancel.
- `backlog.mg4067.ac03_cut_off_saves_stream` - hang after truncated.jsonl: failure, stream file, no reply file.
Planted fault: restore the empty failure in the provider; ac01 fails.
