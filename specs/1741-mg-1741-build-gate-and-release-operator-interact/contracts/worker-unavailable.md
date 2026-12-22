# Contract: extension command while the worker is unavailable (MG-1741)

- Tools > "Generate into selected track (extension)" (`actionGenerateExtension`, route Alt+T then G):
  - all enabled workers running: text unchanged, no remark.
  - at least one enabled extension stopped and none running: text gets " - unavailable"; status tip and tool tip:
    "Unavailable: the worker process of extension <id> stopped. Enable it again in Tools > Extensions."
  - used in that state: status bar shows that sentence; refusal code `extension.worker_unavailable`; no proposal; score unchanged.
- `MainWindow::generateFromExtension(id)` for a stopped extension returns `extension.worker_unavailable` with the message
  "extension '<id>' is unavailable: its worker process stopped; enable it again in Tools > Extensions".
- `ExtensionHost::generate` for a stopped extension returns `extension.worker_unavailable`; no request is sent.
- Extensions window status column: see data-model.md.
- Score edits: unaffected in every state.
