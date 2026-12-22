# Contract: edit impact (library)

`Result<EditImpact> editImpact(const Composition& before, const Composition& after, const ImpactTarget& target)`
- Errors: `region.malformed` (unreadable region locks on the before side).
- Counts per FR-001/FR-002; lists per FR-003..FR-005, in track order then tick then id.
- `summary()`: "<n> notes changed (<fields>), <a> added, <r> removed, <c> controller changes; <k> outside the target;
  <l> lock changes; <d> new doublings", or "no change outside the target" when that list is empty.

`std::string checkEditImpact(const Composition& before, const Composition& after, const ImpactTarget& t,
const EditImpact& r)`: "" when `r` is right; else the first wrong rule: `counts`, `outside_target`, `locks`, `doublings`.

Read-only and deterministic; no file, network or provider.

Change labels: "added", "removed", "changed: <fields>" with fields from onset, length, pitch, velocity, articulation,
lock; "changed: other" when a note differs only outside those six (motif id, release velocity). Such a note counts as
changed and in no field.

Reject keeps the selection (FR-007, `test_composer_workbench` slot `rejectKeepsTheSharedSelection`): the tracks, active
track, notes and range held when Reject is pressed are identical afterwards. The focus is checked only when the window
is active; an offscreen test window may have no focus widget.
