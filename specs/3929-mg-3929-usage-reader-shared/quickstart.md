# Quickstart: MG-3929

Build mg_core_tests, mg_qt_tests, midigenesis_ws and midigenesis, then
`ctest --preset agent-ninja-release -R "cli_usage_reader|claude_cli_usage_reader|factory_auto_usage|claude_cli" --timeout 900`.
Expect: slow answer under the limit read, over it stopped; four routes at once make one read; stale, damaged, future
and other-login files force a read; the headings-only report is retried and holds the login 60 s; a reply event settles
the receipt and three sends make one usage read; a status other than allowed stops before the next send; an unknown
reading carries no figure; 60 lanes with one hang then an answer all get the reading with two reads; 60 lanes with
every read failing all pause after four tries with four reads; the real program refuses the test folders.
