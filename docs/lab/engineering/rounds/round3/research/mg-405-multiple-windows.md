# Research notes: MG-405 Multiple windows/monitors

Sources: S766, S767 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S766 Microsoft, Positioning Objects on Multiple Display Monitors (monitor table; saving window placement) | A window belongs on the monitor holding its largest part; check a saved position before reuse because the monitor may be gone, then use the primary monitor; position within the work area | Keeping a saved window only while its title strip lies on a current work area guarantees it can always be grabbed and moved | Trusting saved geometry; always centring on the primary monitor | `core.shell_aux_windows` (placement table) |
| S767 Qt 6 QScreen (geometry, availableGeometry, virtual siblings) | Each screen reports its full and its available area (without the task bar); screens of a virtual desktop share coordinates | Feeding the rule with available areas keeps windows clear of the task bar on every monitor | Full screen geometry | `test_aux_windows` (placement restored) |

Design notes (project decisions):

- An auxiliary window is a view: it reads the song through the shared presentation model and edits through the one
  document with the same checks as the main roll (autocreator.md section 4: one project, transport, selection and
  history; no duplicated canonical score).
- Closing a window detaches its view at once (not when the deferred deletion runs) and calls nothing on the transport,
  the jobs or the document.
- Two windows of each kind at most; the windows close with the main window and remember their placement per slot.

## Limits

- Tests run offscreen with one virtual screen; placement across real monitors (including unplugging one) is checked
  by the rule's table only and remains owner-pending on real hardware.
