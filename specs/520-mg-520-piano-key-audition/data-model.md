# Data model: MG-520 Piano key audition

All state is session-only.

| Entity | Fields | Rules |
|---|---|---|
| Key audition | active, pitch (0..127), lastStopReason, status text | at most one at a time; owned through the shared transport (owner instrument_preview, label "key audition") |
| Audition note | program, channel from the active track; velocity 96; 3840 ticks at 120 BPM | finite: at most 4 s plus the release |
| Keyboard mapping | legacy (topPitch, rowHeight) or MG-407 viewport | a pitch outside 0..127 is ignored |

Stop reasons: release, retrigger, focus_lost, hidden, escape, app_inactive, preempted, destroyed.

State flow:
- Idle goes to Playing on press.
- Playing goes back to Idle on any stop reason.
- A press on another key while Playing is handled as retrigger, then Playing again with the new pitch.
