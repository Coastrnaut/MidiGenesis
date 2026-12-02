# Research: MG-594 Contextual AI actions

Sources: S1060-S1062 (see docs/round4/research/contextual-ai-actions.md and the source register).

## R1 - Where actions live

- Decision: in the editors' context menus plus a toolbar, the same three verbs everywhere, disabled entries explain why.
- Rationale: commands placed at the object they act on reduce the distance to the action (S1060 context menu guidance);
  disabled-with-reason keeps the menu stable and discoverable.
- Alternatives: a separate AI panel only (today's Regions/Variants tabs) - kept, but it is far from the selection.

## R2 - Preview before apply, candidates not edits

- Decision: a read-only preview with exact counts, then candidates held for approval.
- Rationale: human-AI interaction guidance favours making clear what the system will do and supporting efficient
  correction/dismissal (S1061); the Round 3 approval model already requires the person's decision.
- Alternatives: apply and undo - rejected, it writes main.

## R3 - Which task owns the results

- Decision: one guided session with one task per action.
- Rationale: reuses MG-359/MG-454/MG-457 without new tables; the inbox, task cards and activity view see it.
- Alternatives: candidates without a task row (not visible in the inbox); a shared long-lived session (sessions cannot
  gain tasks after creation).
- Limitation: every action leaves one guided session open until the person completes or cancels it; composer panels that
  follow "the latest open session" may pick it. Recorded for MG-596.

## R4 - Provider route

- Decision: a host-supplied seam; record intent before send; no silent fallback (S1062 timeouts/errors guidance on
  explicit failure handling, and the Round 3 rules).
- Alternatives: call the provider factory from core - forbidden (core is network-free).

## R5 - Context menu hook without editing editors

- Decision: an event filter for QEvent::ContextMenu installed from outside; keyboard (Menu key, Shift+F10) produces
  the same event.
- Alternatives: `customContextMenuRequested` (changes widget policy), editing each widget (conflicts with the parallel
  roll performance work).
