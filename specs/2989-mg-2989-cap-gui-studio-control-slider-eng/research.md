# Research: MG-2989

## R1 Where the rule lives
Decision: `ai::wizardDialSteps(const gen::ComposeRequest& beforeDials)` in ai.h/ai.cpp, next to applyWizardDials. The wizard needs the request before the dials; split `request()` into `requestBeforeDials()` (lines 189-200) and the dial step, so the range uses the same sections the dials will move.
Alternatives: computing the range in the GUI (rejected: FR-007 wants one shared rule).

## R2 Snapping
Decision: connect each slider's valueChanged to a snap step that sets the snapped value with signals blocked, then refreshes its label. setSingleStep/setPageStep: Creativity 20 (50->70, 50->30 with the snap), Complexity 5. setTickInterval/TickPosition for visible ticks. Creativity mapping: 0..30 -> 30, 31..69 -> 50, 70..100 -> 70 (matches ai.cpp:904 and 908).

## R3 Range refresh
Decision: recompute when genre, duration, tempo, seed or the instrument checks change (the inputs of planFromConstraints), and after applyPrompt. Rounding: low down and high up to the step of 5, at most 100 (the last stop is the one where every section reaches its limit). 50 is always inside: at 50 the shift is 0, and low <= 50 <= high holds for any energies in 0..1 by FR-004 (low is at most 50 and high at least 50).

## R4 Empty plan
Decision: when the request has no sections (planFromConstraints failed), Complexity is disabled and reads "No sections to change"; request() still applies 50.
