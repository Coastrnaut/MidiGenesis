# Research notes: MG-393 Workspace switcher

Sources: S672, S673 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S672 NN/g, Tabs Used Right | Tabs suit a few clearly grouped views not compared side by side; mark the selected tab with more than one cue; one- or two-word labels; one row directly above the panel | Five one-word workspace tabs in one row under the header make switching a single interaction | Drop-down selector; one window per workspace | `test_workspace_switcher` (tab click, Ctrl+digit, menu) |
| S673 Qt QTabBar | currentChanged on every change, per-tab data, accessible tab names, mnemonic navigation | A bare tab bar bound to the shared model keeps one owner of the selection; pages stay with the shell | QTabWidget owning pages | Tab data = workspace id; spoken tab names |

Design notes (project decisions):

- Behind the migration flag `--shell=studio2`; the classic studio is the default and unchanged (AutoCreator section 7).
- Every switch path dispatches `actionWorkspace<Name>` (MG-392); only view state changes; the per-user setting
  `shell/workspace` is restored before any switch is saved; damaged values fall back to Compose with a message.
- Edit hosts the layered roll (default) and keeps the classic timeline + single-track roll; Arrange hosts the
  arrangement timeline view; one shared track selection and active track.

## Limits

- Automated input on the offscreen platform only; no user study (owner decision). Audio device output not checked.
