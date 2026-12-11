# MG-293 amendment draft: keyboard-only workbench journey as a measured precondition

Status: draft for review (pending-a pass 001). Static reading only; nothing was built or run. No failure of the current
workbench is claimed: every row below is a proposed test, and a failure is recorded only after a run observes it
(steer.md 11.7.69).

## Sources read

- Ledger at pin f91f77541, `.autonomy/ledger.json:29926-29936`: MG-293 "Composer workbench", state pass, 1 attempt,
  scope "Add MGL plan view, agent proposals, tool browser, audition, compare, revise and approve.", acceptance
  "End-to-end native Qt journey preserves undo and locks."
- `docs/lab/engineering/research/register/feature-map/MG-293.json` at f91f77541: no sources; rationale "internal UI
  integration of existing features".
- Reader rows: `reader-receipts/claude-reconcile-001.tsv:849` (RC-0847, claude-only: keyboard-only workbench edit journey
  within a documented step count, after a source-backed layout review); `reader-receipts/claude-ledger-crosswalk-eng.tsv:101`
  (R-D-0001, b, new item); `reader-receipts/codex-ledger-crosswalk-002.tsv:2` (R-D-0001, Codex: amend MG-293 if its checks
  omit this journey; test "open a song, select track, change chord, undo, and play by keyboard; record which step fails or
  exceeds the documented journey").
- `specs/293-mg-293-composer-workbench/spec.md` (US1-US3 and their scenarios), `tests/gui/test_composer_workbench.cpp`,
  `src/gui/composer_workbench.cpp`, `src/gui/mainwindow.cpp` at this branch.

## What exists today (observed by reading, not by running)

- The journey test `fullJourneyPreservesUndoAndLocks` drives the workbench through its methods (`loadPlanText`,
  `generateProposals`, `selectProposal`, `reviseSelected`, `compareSelected`, approve), not through key events. It proves
  the acceptance (fingerprints before/after approve, undo, redo; lock digest constant), but it says nothing about
  keyboard reach.
- `dockAndAccessibility` checks that every interactive workbench control (at least 20) has a `wb*` object name and an
  accessible name. `rejectDropsTheProposal` checks one control (`wbReject`) for `Qt::TabFocus`. No test sends key events
  to the workbench.
- The menu path is View (`&View`, mainwindow.cpp:938) > "Composer &workbench" (`actionComposerWorkbench`, :974, empty
  QKeySequence). The action can redirect to the Review hub (MG-596/MG-600, :977) depending on the shell state, so the route
  depends on the start state. Undo and Redo use `QKeySequence::Undo/Redo` through the presentation dispatcher (:796-797).
- The spec has no keyboard, focus or step-count requirement. So keyboard-only use is a new measurable precondition on the
  existing journey, not a regression of the passed acceptance.

## Placement

MG-293 passed (attempts 1). Under cycle-time rule 8 a change to a passed feature becomes a new MG id (or the next round),
never a reopen; claude-reconcile-001 already keeps it as a new item for that reason. Two placements, owner or lead to
choose; no id is allocated here:
1. a new item citing MG-293 as the journey it extends; or
2. a named precondition case under R8F23-AC03 "Keyboard" (MG-1076, pending), beside AM-21 and AM-26 of
   `amendments-001.tsv`, which have the same shape.

## Fixed start state S0

- Offscreen Qt (`QT_QPA_PLATFORM=offscreen`), MainWindow built with a fresh temporary settings folder as in the existing
  test's `opts(d)`, default layout, window size 1280x800, platform default font. The presentation mode and shell state are
  the defaults of that fresh profile; the spec records them by name.
- The document holds the piece compiled from `tests/fixtures/mgl/workbench/plan.mgl` with seed 5, its plan stored, and the
  three locks of the existing journey: track PAD locked, the first BASS note locked, the plan's LOCK BAR 2 chord locked.
  This set-up is done through the test API before the keyboard phase and is not counted.
- The workbench dock is closed. Keyboard focus is on the main window's central widget
  (`QApplication::focusWidget()` recorded by object name).
- Fingerprint F0 and lock digest L0 are recorded (the existing `stateOf` and `wb::lockSnapshot`).

## Rules of the keyboard phase

- Input: only key events sent to `QApplication::focusWidget()` (or to the open menu), through QTest key functions. No
  method calls on the workbench, no `setFocus`, no mouse events.
- Step count: one key press or key chord is one step (modifiers are not counted separately); typing one field value is one
  step whatever its length; n presses of Tab are n steps.
- After every step the harness logs the focus widget's object name and accessible name. Focus loss means the focus widget
  is null or not a descendant of the main window (an open menu or popup of the main window counts as inside).

## Documented focus sequence (to be frozen in the spec before the first measured run)

The Tab counts between controls (t1..t6) are not known from static reading. They are recorded from the fixed start state
and frozen in the spec as the documented sequence before any run counts as evidence.

| Step | Keys | Focus must land on (object name) | Effect checked |
|---|---|---|---|
| 1 | Alt+V | View menu open | menu visible |
| 2 | W | the workbench (or the Review hub page that hosts it, as recorded for S0) | dock visible |
| 3 | t1 x Tab (or a documented focus key) | `wbTabs` | none |
| 4 | Right arrow | `wbTabs`, Proposals tab current | tab index 1 |
| 5 | t2 x Tab, Space | `wbGenerate` | proposals listed; fingerprint equals F0 |
| 6 | t3 x Tab, Down x r | `wbProposals`, row of `revision_specialist` | selection only; fingerprint F0 |
| 7 | t4 x Tab; set `wbReviseOp`, `wbReviseBar` = 3, `wbReviseChords` = "Dm"; Tab to `wbRevise`, Space | `wbRevise` | proposal revised; approve disabled until compare |
| 8 | t5 x Tab or Shift+Tab, Space | `wbCompare` | compare view shows the change; fingerprint F0 |
| 9 | Tab, Space | `wbAuditionCandidate` | player loaded with the candidate; fingerprint F0 |
| 10 | t6 x Tab or Shift+Tab, Space | `wbApprove` | fingerprint F1 equals the compared candidate; lock digest L0 |
| 11 | Ctrl+Z, with focus on `wbApprove` (not a text field) | unchanged | fingerprint equals F0 |
| 12 | Ctrl+Y (or the platform Redo chord) | unchanged | fingerprint equals F1 |

Step 7 is the "change chord" of the Codex test; step 9 is "play". Track selection in the main track list is row K-08
(optional, scope to be decided).

## Completion condition

All of: (a) steps 1-12 done with key events only; (b) after step 10 the fingerprint equals the compared candidate and the
lock digest equals L0; (c) after step 11 the fingerprint equals F0, after step 12 it equals F1; (d) the player loaded the
candidate at step 9 (the existing duration check); (e) no focus loss at any step; (f) total steps within the budget.

## Step budget

Proposed, to be confirmed by the owner or lead before the first measured run:
- whole journey: at most 60 steps;
- any single hop between two documented controls: at most 15 Tab or Shift+Tab presses (a longer hop needs a documented
  shortcut or mnemonic);
- once the documented sequence is frozen, a later run may not need more steps than the frozen count D for the same S0.

## Acceptance rows

Each row names its passing fixture and a failing fixture. Failing fixtures are planted by the test itself at run time
(a focus policy or action text changed on the live widget), so no second build is needed.

| Id | AC text | Input | Expected | Passing fixture | Failing fixture |
|---|---|---|---|---|---|
| K-01 | The workbench opens from S0 by keyboard | S0; Alt+V, W | Workbench (or its recorded host page) visible within 2 steps | Current menu texts `&View`, `Composer &workbench` | Test sets the action text to "Composer workbench" (no mnemonic) before step 2: not visible after 2 steps, row fails |
| K-02 | Focus enters the workbench | After K-01 | Within t1 documented presses (at most 15) the focus widget is a descendant of `composerWorkbench` | Default focus chain | Test sets `Qt::NoFocus` on every workbench child: focus never enters, row fails |
| K-03 | Every documented control is reachable | Steps 3-10 | At each step the focus widget's object name equals the table | All `wb*` controls in the chain | Test sets `wbApprove` to `Qt::NoFocus`: step 10 lands elsewhere, row fails |
| K-04 | No focus loss | Every step | Focus widget non-null and inside the main window after each step | Default build | Test connects Generate's clicked signal to disabling the focused button: focus falls to null after step 5, row fails |
| K-05 | Approval and locks by keyboard | Steps 5-10 | Fingerprint F0 until step 10; F1 equals the compared candidate; lock digest L0 | Fixture plan with three locks | Step 7 revises bar 2 (locked chord): compare refuses with `mgl.tx.locked_chord`, Approve stays disabled, completion (b) not met, row fails |
| K-06 | Undo and redo by keyboard | Steps 11-12 | F0 after Ctrl+Z, F1 after Redo | Focus on `wbApprove` | Test gives the Undo action a widget-only shortcut context on an unfocused widget: Ctrl+Z has no effect, fingerprint stays F1, row fails |
| K-07 | Step budget | The whole run | Total at most 60, every hop at most 15, and not more than the frozen D | Documented sequence | Test inserts 20 extra focusable dummy buttons before `wbApprove` in the tab chain: the hop exceeds 15, row fails |
| K-08 (optional) | Track selection by keyboard | S0 plus a documented route to the track list | The BASS track becomes the current track by key events only | Track list in the tab chain | Track list set to `Qt::NoFocus`: route fails |

## Not claimed and not covered

- No step of this journey has been run; whether the current build meets K-01..K-07 is unknown.
- Screen-reader output is not tested here (focus and accessible names are, as in R8F23-AC03); assistive technology stays
  "unverified if absent" (R8F23-AC04).
- Ctrl+Z pressed while focus is in a text field (`wbReviseChords`, `wbPlanInput`) may undo the text edit rather than the
  piece. The draft records what happens there as an observation, not a pass or fail, until the owner or lead states the
  intended behaviour.
- A source-backed layout review (RC-0847's "after a source-backed layout review") is research work and is not part of
  this draft.
