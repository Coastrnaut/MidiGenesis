# Research: MG-314 Usability baseline

Sources S430..S434 are recorded in docs/research/sources.json and the source register; the feature note is
docs/round3/research/mg-314-usability-baseline.md.

## R1 What to count, and how it relates to human performance

- **Decision**: count keystroke-level operators (pointing, button presses, keystrokes including modifiers) per
  step and derive a keystroke-level-model prediction; report measured software time separately.
- **Rationale**: S430 (Card, Moran and Newell 1980) predicts expert error-free execution time from operator
  counts plus mental preparation and system response; it reports about 21% prediction error for single tasks.
  S431 (Kieras 1993) gives practical operator values (K 0.28 s, P 1.1 s, B 0.1 s, H 0.4 s, M 1.2 s) and says
  the placement of M is the hardest part, so the rule used here (one M before each primary step) is stated.
- **Alternatives**: report only raw counts (rejected: no time estimate at all); full GOMS/CogTool models
  (rejected: heavier, still a model).

## R2 How to drive the real UI

- **Decision**: QTest synthetic input (mouseClick, mouseDClick, keyClick, keyClicks) on live widgets on the
  `offscreen` platform (S432).
- **Rationale**: exercises the same menus, shortcuts and dialogs as a user; no OS input injection or visible
  window. Limitation: synthetic events skip pointer travel and OS-level input, so time is software response,
  not motor time.
- **Alternatives**: calling `QAction::trigger()` / panel methods (rejected: bypasses menus, shortcuts and
  dialogs, so clicks and discoverability would be invented); Windows UI Automation (rejected: needs a visible
  desktop session, not CI-safe).

## R3 Timing method

- **Decision**: `QElapsedTimer` per plan run, N=10 for the report and 3 in the test; min/median/max/stdev.
- **Rationale**: S433 documents a monotonic clock unaffected by wall-clock changes. Variance must be shown
  (AutoCreator section 7).
- **Alternatives**: `std::chrono::steady_clock` directly (equivalent); single run (rejected: no variance).

## R4 Automation versus user research

- **Decision**: label every output "automated measurement - not user research" and list what it cannot show.
- **Rationale**: S434 (Budiu, NN/g 2017) distinguishes quantitative studies with participants (task time,
  success, errors, satisfaction, typically larger samples) from qualitative ones; a scripted replay has no
  participants, so it provides neither, only a reproducible benchmark of the software and a model estimate.
- **Alternatives**: none; a participant study is out of scope by owner decision.

## R5 Primary count consistency

- **Decision**: the check compares executed primary steps with the MG-303 summary table and the step ids and
  inventory refs with the MG-303 plan tables.
- **Rationale**: keeps analysis (MG-303) and measurement (MG-314) from drifting apart silently.
