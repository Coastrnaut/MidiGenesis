# Data model: MG-428 Playhead synchronization

- **PlayheadView**: visible (bool), tick (0..kMaxTick), playing (bool), loop (TickRange; empty = none), stale (bool;
  playhead hidden, status text). Built by the bridge from the transport snapshot (song owner only).
- **FollowController**: enabled (default true), suspended (bool), lastPlaying. Transitions:
  - manual horizontal navigation while playing and enabled -> suspended;
  - pressF: suspended -> active; active -> off; off -> on;
  - seek or playback start (not playing -> playing) -> suspended = false;
  - onUpdate while enabled, not suspended, playing (or a resume jump) and no gesture -> page if needed.
- Nothing is persisted.
