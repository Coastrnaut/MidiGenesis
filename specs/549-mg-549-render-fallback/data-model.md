# Data model: MG-549 Render fallback

- **BackendDecision** (MG-429): path (software|accelerated), reason, text.
- **Fallback transition**: before decision, after decision; a sentence when before.path = accelerated and after.path =
  software; reasons: context_lost, remote_session, no_context, module_unavailable, gl_too_old, software_renderer.
- **Remote-session reader**: function returning bool (system by default; injectable in tests); polled every 2000 ms while
  the decision path is accelerated.
Nothing is persisted; the preference (MG-429) is unchanged.
