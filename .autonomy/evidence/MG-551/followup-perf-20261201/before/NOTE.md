# Baseline ("before") gate runs

The executables of these runs were built from revision fba6c869 (main before this follow-up, including the 1M .mgproj
import fix) and copied aside; the gate script records the checkout's revision at run time (for example `30af386f+working-tree`) in
`revision.txt` and `commands.txt` because it reads `git rev-parse` of the checkout, not of the executables. The `-Build`
folder named in `commands.txt` holds those baseline executables.

The local folder of the baseline executables is written as `<scratch>\aebc-before` in `commands.txt` (a user-profile path redacted after the run).
