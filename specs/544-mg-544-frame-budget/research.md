# Research: MG-544 Frame budget

Sources S754 (web.dev RAIL model), S755 (Microsoft Learn, high-resolution time stamps).

- Decision: 16.7 ms = one 60 Hz frame (AutoCreator target); report work-only frame time, excluding presentation.
  Rationale: S754 states a 16 ms per-frame maximum at 60 fps and advises keeping app work near 10 ms because the
  rest of the frame is rendering/presentation; so a work-only time at 16.7 ms already leaves no presentation margin -
  the report says so instead of claiming smoothness. Alternatives: measure display presentation (needs a display
  pipeline probe; not available in a remote session).
- Decision: `std::chrono::steady_clock` (QPC on MSVC) per frame. Rationale: S755: QPC is the recommended source for
  interval measurement with sub-microsecond resolution on TSC systems; frame times are milliseconds, so resolution is
  not limiting. Alternatives: GetTickCount64 (10-16 ms resolution, unusable).
- Decision: median of three runs' p95 for target labels; spread reported. Rationale: a shared host's load varies
  (MG-542 showed up to 9x p95 spread under load).
- Decision: software OpenGL is labelled as such (`isSoftwareRenderer`), never as acceleration.
