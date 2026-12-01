# Research: MG-527 Keyboard action map

Inputs: MG-308 checklist A11Y-06, A11Y-08 (docs/round3/research/accessibility.md, S335, S336, S338); MG-302 inventory gaps G1-G3; MG-305 finding F05. New sources in the S490-S499 range are recorded in docs/research/sources.json and the source register.

- Decision: Tools keeps Alt+T, Transport becomes Alt+N. Rationale: Windows applications conventionally use Alt+T for Tools; N is unused in the menu bar and in panel shortcuts. Alternatives: "T&ransport" (Alt+R, collides with the Generators reset shortcut), "Trans&port" (Alt+P, collides with Generators preview).
- Decision: Generators export moves to Alt+X. Rationale: X is free in the menu bar and inside the panel. Alternative: remove panel Alt shortcuts entirely (rejected: they are an existing feature, MG-256).
- Decision: conflict model with scopes "window" and "panel:<dock>"; window overlaps everything, a panel overlaps only itself. Rationale: Qt resolves WidgetWithChildrenShortcut only while focus is inside the panel; a panel shortcut equal to a window shortcut silently wins there (ambiguity), so it is reported.
- Decision: reserved keys Tab, Backtab, Esc, F6, Shift+F6, F10, Alt+F4 and any Alt+<menu-bar access key>. Rationale: focus movement (WCAG 2.1.2), menu activation and window close are platform conventions; F6 pane cycling is assigned to MG-528.
- Decision: one key per command, overrides only, stored as QKeySequence PortableText in QSettings. Rationale: minimal stored data, readable, forward compatible. Alternative: JSON blob (rejected: harder to repair by hand).
- Decision: refuse, do not steal, on conflict. Rationale: no silent changes (H3 user control).
- Decision: View > Panels uses show + raise + focus, not QDockWidget::toggleViewAction. Rationale: a toggle on a tabbed, already-open but hidden-behind panel would close it instead of bringing it forward.
