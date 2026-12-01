# Research: MG-549 Render fallback

- Decision: detect a remote session with the documented combined check: `GetSystemMetrics(SM_REMOTESESSION)`, or, when
  that says local, compare the process's session id with `HKLM\System\CurrentControlSet\Control\Terminal Server\GlassSessionId`
  (S819). Rationale: SM_REMOTESESSION reports RemoteFX vGPU remote sessions as local on Windows 8 and later; MG-429 used
  SM_REMOTESESSION alone. Alternative: WTSRegisterSessionNotification (event-driven, needs a native window and message
  filter; the 2 s poll while accelerated is simpler and costs one metrics call plus at most one registry read).
- Decision: treat any accelerated -> software transition as a fallback with one polite alert. Rationale: QOpenGLWidget
  may destroy and recreate its context (reparenting, a new native window) and resources must be rebuilt (S421); the
  roll keeps all state in the widget, not in the surface, so the raster path continues with the same state.
- Decision: no automatic return to the accelerated path. Rationale: avoids flapping between paths on unstable drivers
  or session reconnects; the person can choose the preference again.
- Sources S421 (Qt QOpenGLWidget, existing), S819 (Microsoft Detecting the Remote Desktop Services environment).
