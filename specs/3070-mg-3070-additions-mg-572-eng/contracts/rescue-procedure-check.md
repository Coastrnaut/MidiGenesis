# Contract: mg3070_rescue_procedure (test program)

Invocation: `mg_qt_tests mg3070_rescue_procedure <path to docs/architecture/README.md>`. Exit 0 and one line
`mg3070_rescue_procedure: OK ...` (naming the rescue export outcome) on success; nonzero with a `CHECK failed` line on
stderr otherwise; missing argument: exit 2.

| Step | Must hold | Planted fault it must catch |
|------|-----------|-----------------------------|
| check | `health` exits 5, writes not allowed, >= 1 problem, no file changed | none needed (fixed damage) |
| keep folder | damaged folder hashes unchanged after every step | a write into the folder |
| rescue export | a copy equal to a stored version, or no file | a partial file left behind |
| restore | new workspace created; altered backup refused, no target folder | an altered backup accepted |
| validate/history | `no problems found`; every backed-up version listed; newest content equal | a missing version |
| library | resolve lists the restored copy; forget removes the entry; no folder changes | resolve without the restored root |
| guide | the restore section names every command run | a command missing from the text |

CTest: `workspace.rescue_procedure`, PASS_REGULAR_EXPRESSION `mg3070_rescue_procedure: OK`, timeout 300 s,
QT_QPA_PLATFORM=offscreen.
