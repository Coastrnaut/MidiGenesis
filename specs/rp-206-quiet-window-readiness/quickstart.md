# Quickstart: re-check RP-206

Git Bash; no driver run, no marker created.

1. `cd C:/GIT/MidiGenesis-tmp && sha256sum <driver>` → matches the static table (a changed sha voids its row).
2. `grep -n "PAUSE\|pause_gate\|waitfor\|waitpause" <driver>` → the marker paths and position in the row.
3. `grep -L "PAUSE" offline-run.sh offline-run2.sh offline-run3.sh o-run.sh` → the "no marker check" rows.
4. Window table: every row paused/ended; start time > latest row time.
5. `grep -c "\- \[ \]" specs/rp-206-quiet-window-readiness/checklists/*.md` → 0 each.
