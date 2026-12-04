# Research: MG-828 (R6-252)

## R1 Where the policy state is recorded
- Decision: explicit `OfferSnapshot` taken by the flow at start, restored by `OnlineOfferPolicy::withdraw(snapshot)`.
- Rationale: "Cancel leaves the session exactly as it was" also when the journey starts in Accepted (an earlier route
  acceptance) or Connected (File > Connect AI while connected); an implicit record inside accept() would lose that.
- Alternatives: implicit record on the first accept from a non-Accepted mode (rejected: wrong for journeys started in
  Accepted); a restore without core support by calling accept/chooseOffline (rejected: chooseOffline announces).

## R2 Which sentence to show
- Decision: `qt::detectStateText(state)` (fixed text per state, local_detect.cpp).
- Rationale: fixed, redacted, testable; `LocalDetectResult::detail` may carry server origin/status text.
- Alternatives: `r.detail` (rejected: variable text, may hold an origin).

## R3 How "Compose offline" reaches the offline path
- Decision: `ConnectionOutcome::offlineChosen` on a Cancelled outcome; the start screen calls its own composeOffline(),
  the shell calls chooseOffline() and posts the announcement.
- Rationale: one offline path with its announcement (never silent); no new outcome kind for existing switch statements.
- Alternatives: a new Kind::Offline (rejected: wider change to every consumer); Failed(Declined) (rejected: gives Fallback mode, not Offline).

## R4 Test registration
- Decision: `tests/gui/r6_connect_flow.cpp` registered by hand in `tests/qt/CMakeLists.txt` under the two gui.r6_* names.
- Rationale: the `tests/gui/test_*.cpp` glob would add a third unnamed registration of the same studio windows.
