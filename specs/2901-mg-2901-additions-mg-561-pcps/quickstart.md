# Quickstart: MG-2901

- Core: `ctest -R "^core\.decided_drafts$"`: taken drafts, promotions whole and limited, an undo, a later edit, another branch, an approval without a draft.
- Window and command line: `ctest -R "^test_mg2901_approval_known_after_stop$"`: an approval stopped after each write, for the three kinds of rows; a stopped acceptance on the command line and in the window.
- Neighbours: guided mode, approval inbox, composer session, candidate decisions, MG-4147, MG-4112, MG-561's crash test, MG-2900.
