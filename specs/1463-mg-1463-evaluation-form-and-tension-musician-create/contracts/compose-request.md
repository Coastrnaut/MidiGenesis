# Contract: ComposeRequest::finalChorusLift (MG-1463)

| Value | Behaviour |
|-------|-----------|
| 0 (default) | Existing route; output identical to before the feature. |
| -11..-1, 1..11 | Notes of pitched tracks starting at or after the final chorus raised by the value (octave-folded into 0..127); chords from there rebuilt in the lifted key; one key change at the final chorus; one report note. |
| other | `song.bad_lift`. |
| non-zero, form without a `chorus` section | `song.no_final_chorus`. |

Pitched track: role not Drums or Percussion and channel not 9 (0-based; MIDI channel 10). Notes that start before the
final chorus keep their pitch even when they ring into it.
