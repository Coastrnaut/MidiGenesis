# MG-459 Session controls: research notes

Round 3 research note. New source S821 and reused sources S310, S398 and S622 are registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md. S821 was read on 2026-12-01 as a read-only page
fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S821 | Rosala (NN/g), User Control and Freedom | Clear exits; cancellation; undo and redo; do not trap users | Provide clearly marked exits and an easy, clearly labeled Cancel. Let people abandon tasks. Never trap them. | Pause, Resume and Cancel are always shown. A disabled control states its reason in text. Cancel is confirmed with "No" as the default and keeps finished work. After reopening, nothing continues by itself, so the person is not trapped in a run they did not resume. | Hide controls that cannot be used (rejected: the reason is invisible). Cancel without a confirmation (rejected: unfinished tasks cannot be restored). | `test_session_controls_bar` lifecycleCloseReopen. |
| S310 | Amershi et al. 2019 | G9 (support efficient correction), G17 (provide global controls) | People need global controls over AI behaviour and ways to correct it. | The session controls sit outside any single task and govern the whole run. | Per-task controls only (rejected: no global stop). | `core.session_controls` guided lifecycle. |
| S398 / S622 | NN/g, Visibility of system status; Progress indicators | Status guidance | Show the actual state. | Actual counts per task state and pending decisions as text. No percentage and no time estimate. | A progress bar from task counts (rejected: tasks differ in size, so the bar would invent progress). | `test_session_controls_bar` checks that no percentage is shown. |

Limitations: automated checks only, not user research. No provider exists in the tests. "Nothing sent" is shown by the
unchanged request-journal and ledger census, not by observing a network. The bar is not yet placed in the Studio 2.0
shell (MG-466). It also does not run tasks: a dispatcher must ask `admitTask`.
