# Contract: what is shown before a send (MG-4558)

- Status bar full text, tooltip, accessible description: `connectionStatusText(status, n)`; n = 0 gives today's text.
- Composer session Start (no workbench case: it never sends to a provider): one line per changed role from `announceRoleModelChanges`, in role order, before the first send; recorded in
  the session record; the start goes on.
