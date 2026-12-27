# Research: MG-3309

## R1 Focus change
- Decision: send QFocusEvent(FocusOut) then FocusIn to the keyboard, as MG-416's pointer check does. Rationale: offscreen
  focus changes between widgets are not reliable without an active window. Alternative: setFocus on another widget
  (rejected: depends on window activation offscreen).

## R2 Destroy
- Decision: a second keyboard on the same roll with its own RecordingAudition, Space pressed, then deleted.

## R3 Strip
- Decision: the studio's pianoKeyboard() strip and keyAuditioner() (as in test_key_audition), offscreen without an audio
  device; active()/lastStopReason() observe the audition.

## R4 Planted
- Decision: a test-only subclass of PianoKeyboardWidget whose focusOutEvent calls only QWidget::focusOutEvent (MG-416's
  stop reverted); the FR-001 oracle must report the sounding note.
