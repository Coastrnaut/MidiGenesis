# MG-537 Accessible alerts: research note

Round 3 research note. Access date for the new source: 2026-12-01. Related: [keyboard.md](../ux/keyboard.md),
[accessibility.md](accessibility.md) (MG-308 checklist A11Y-15, A11Y-17), [specs/537](../../../../../../specs/537-mg-537-accessible-alerts/spec.md).

## Scope and non-goals

Scope: save failures and recovery, provider and network problems of the composer session, and the number of changes
awaiting approval are announced without moving focus and are shown as status text. Non-goals: a visible alert log,
alerts for every status message, and screen-reader speech checks (MG-540).

## Sources

| ID | Source | Used for |
|---|---|---|
| S714 | Qt, QAccessibleAnnouncementEvent | announcement with Polite or Assertive politeness (Qt 6.8+) |
| S608, S609 | WCAG 4.1.3 understanding; Qt QAccessible (MG-525) | status messages without focus; update events only while a client is active |

## Decisions

- One alert centre per window sends each alert two ways. The status bar shows the text, and its tooltip and accessible
  description carry it in full (MG-535). While a client is active, the alert is also announced on the status bar. Focus
  never moves and no window opens.
- Save failures and provider, network and run errors are assertive. Recovery ("Saved again (version N).") and approval
  counts are polite.
- The composer session now keeps the reason a requested provider is not used (`providerNotice()`). Before, that reason
  was overwritten by "Running (offline)..." before any update signal, so nothing outside the panel could see it.
- An alert equal to the previous alert of its kind is dropped. A new save failure is always announced, even with the
  same wording as an earlier one. The last 20 alerts stay in memory only.

## Deviations from the plan

- The plan said the composer session would be used through its public API only. The fallback reason was not visible
  there, so `ComposerSessionService` gained `providerNotice()`. That is a single field, set where the four "Offline: ..."
  reasons are written and cleared when a provider is chosen.
- "Offline: no provider is configured" is assertive like the other provider problems. The person asked for provider
  use and did not get it.

## Limitations

- Events are checked through Qt's update handler on the offscreen platform. How Narrator voices them is not verified.
- Alerts come from the save badge and the composer session only. The provider studio's connection checks keep their
  own status labels.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Results come from automated tests only.
