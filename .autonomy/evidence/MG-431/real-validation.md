# MG-431 real validation: native visual and interaction smoke

## Agent-recorded (actual, this host, 2026-12-01)

- `test_layered_roll_gate` run on the native Windows platform plugin (not offscreen): 7/7 slots passed
  (native-run.txt). The `nativeCapture` slot saved native-roll.png, a real grab (1320x600) of the drum-lane strip and
  the layered roll on the 7-track, 160-bar gate fixture around bar 80, with loop band, playhead and a proposal
  overlay. Software (raster) rendering; the session is a remote desktop session (see MG-429 real-validation.md).
- These are automated interactions (synthetic key and mouse events), not a person's use of the roll.

## Owner-pending

- Interactive smoke by the owner on a local console: open the roll on a long multi-track song, edit with mouse and
  keyboard, preview and approve a proposal, audition keys and drum lanes on a real audio device, close and reopen,
  and judge legibility of colours, patterns and labels. Not performed and not claimed.
