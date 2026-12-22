# Quickstart: usage-reader-shared

Build mg_core_tests and mg_qt_tests, then
`ctest --preset agent-ninja-release -R "usage_reader|auto_usage|cli_usage" --timeout 900`.
Expect: slow answer under the limit read, over it stopped; four routes at once make one read; stale, damaged, future
and other-login files force a read; the headings-only report is retried; an unknown reading sends nothing.
