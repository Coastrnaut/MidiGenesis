# Contract: More space

**Core** `computeMoreSpace(score, selection, factor)` -> proposal (data-model). Pure; Qt-free; deterministic.

**UI** label from the approval record; Standard and Pro levels; selection context menu and command palette; keyboard
reachable; accessible name equal to the label; help text: changes density on the selected bars only, keeps locks and
other bars, the result may sound different than expected.

**Check** `mg_repo_check owner-sessions --dir docs/lab/engineering/owner-tools/sessions`: findings `field-missing`,
`not-person`, `simulated-text`, `readme-missing-path`; exit 0/1/2.
