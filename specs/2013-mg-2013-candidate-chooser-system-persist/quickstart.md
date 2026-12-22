# Quickstart: MG-2013
```
ctest --preset agent-ninja-release -R "^orchestration\.candidate_rebase_unrelated$|^candidate\.cli_gui_parity$|^core\.approval_inbox$" -j 8 --timeout 900
```
Expected: unrelated edit -> one Offered rebase, approvable, notes identical; related edits -> reasons, stale; CLI and panel-equivalent selection acceptance give identical content hashes and decision rationales for whole, one-track and tracks+bars selections. Qt tests run with QT_QPA_PLATFORM=offscreen.
