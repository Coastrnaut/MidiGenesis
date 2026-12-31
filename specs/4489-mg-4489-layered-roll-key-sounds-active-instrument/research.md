# Research: In the layered roll a key sounds with the active track's instrument

## R1. Where the track comes from
- Decision: the single shared KeyAuditioner is built with `[this] { return roll_->track(); }` (mainwindow.cpp:752-754 at 4fd72c77b9) and the shell wraps that same object for its keyboard, roll and velocity lane (studio_shell.cpp:562-573).
- Rationale: research JPEND RRR.md MG-4489 read it the same way (its lines 758-759 at its revision).

## R2. One key sound or two
- Decision: one key sound, the track given per press.
- Rationale: two KeyAuditioners would claim the same transport owner and label ("key audition"); each would stop the other's sound by its own rules, and `owns()` could not tell them apart.
- Alternatives considered: swapping the shared question to the layered roll (breaks the single-track strip, research's naive build); a second auditioner (rejected above).

## R3. The retrigger rule
- Decision: compare the track as well as pitch and velocity (key_audition.cpp:59 returns at once today).
- Rationale: otherwise a key held for track 1 stays track 1's when the same key is pressed for track 2 (US3 AS2).

## R4. How the test sees the sound
- Decision: the transport's loaded key (`key:program:%1/channel:%2/pitch:%3/...`, key_audition.cpp) after the press.
- Rationale: it names the program and channel used, with no audio device (`audioDevice = false`, as in test_layered_roll_audition_bridge.cpp).

## R5. Making track 2 active in the test
- Decision: Alt+Down sent to the shell's layered roll view, which ends in `activeTrackChanged` (MG-530).
- Rationale: the spec forbids setting the single-track roll's track (FR-007); the existing bridge test sets it by hand and has one track, so it cannot see the fault.
