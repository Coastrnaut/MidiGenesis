# Contract: render fallback (MG-549)

| Item | Behaviour |
|---|---|
| `describeFallback(before, after)` | "Piano roll drawing switched to software rendering: <reason text>. Editing is unchanged." when before.path = Accelerated and after.path = Software; "" otherwise |
| `fallbackReasonText(reason)` | context_lost: "the graphics context was lost"; remote_session: "a remote desktop session is active"; no_context: "no OpenGL context could be created"; module_unavailable: "OpenGL support is not built in"; gl_too_old: "the OpenGL version is too old"; software_renderer: "only a software OpenGL renderer is available"; other: the reason code |
| `LayeredRollWidget::recheckRenderEnvironment()` | when the decision is accelerated and the remote reader says remote: probe refreshed with remoteSession = true, decision recomputed (software, remote_session) |
| timer | every `kRemoteRecheckMs` (2000 ms) while the decision is accelerated; stopped otherwise |
| `renderFallback(QString)` signal | emitted once per accelerated -> software transition, with the describeFallback sentence |
| studio | posts the sentence as a polite alert (AlertKind::Rendering) through the alert centre |
| `isRemoteSessionNow()` | SM_REMOTESESSION, else process session id != GlassSessionId (when the key exists) |
