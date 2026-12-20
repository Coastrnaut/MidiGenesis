# Research: MG-1565

- Decision: resolve findings against the live song on each Enter. Rationale: findings carry ticks and track indexes, not
  note ids; a stale finding must refuse rather than select other notes. Alternative: cache note ids at check time
  (rejected: silently wrong after edits).
- Decision: Shift+F10 and Key_Menu handled in the roll's key handler, not only through QEvent::ContextMenu. Rationale:
  the offscreen platform and some keyboards do not synthesise a context-menu event for Shift+F10; handling the key
  makes the behaviour the same everywhere. A keyboard QContextMenuEvent is routed to the same function.
- Decision: QMenu::popup (non-blocking) plus aboutToHide to restore focus. Rationale: testable without a nested event
  loop; focus restored on every close path. Alternative: exec() (blocks tests).
- Decision: menu anchor = top-left of the cursor note's rectangle, clamped into the roll. Rationale: "at the note".
