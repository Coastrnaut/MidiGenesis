# Data model: MG-429 Rendering acceleration

- **RenderPreference**: Off | Auto | On (parse "off"/"auto"/"on", case-insensitive; anything else -> Off).
- **RenderProbe**: moduleAvailable, remoteSession, contextCreated, glMajor, glMinor, renderer, vendor, contextLostBefore.
- **BackendDecision**: path (Software | Accelerated), reason (one of preference_off, module_unavailable,
  remote_session, no_context, gl_too_old, software_renderer, context_lost, or "accelerated"), text
  ("Software rendering (remote session)", "Accelerated rendering (OpenGL 4.6, <renderer>)").
- **FrameStats**: n, median, p95 (nearest rank), max, mean (milliseconds).
- Roll state transitions: Software <-> Accelerated on preference change; Accelerated -> Software on context loss
  (contextLostBefore = true for the session; Auto will not retry).
