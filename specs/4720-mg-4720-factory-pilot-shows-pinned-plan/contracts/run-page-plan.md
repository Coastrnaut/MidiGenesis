# Contract: Song factory Run page, plan and start (MG-4720)

## Plan

- New folder: plan made with the boxes; shown as pinned.
- Existing plan, Pilot box = pinned pilot: table pilot rows = first `pinned pilot` rows; caps line:
  **owner wording** "caps: %1 at a time, cell cap %2, pilot %3, purpose %4, USD-eq cap %5, pause at %6% of the five-hour
  window" with %5 = the pinned `usd_eq` or "none".
- Existing plan, Pilot box != pinned pilot: code `factory.pilot_pinned`, **owner wording** "this run folder's plan pins a
  pilot of %1 songs, but the Pilot box says %2; set the box to %1 to read and approve this plan, or choose a new folder for
  another pilot. Nothing was approved or sent". No plan sha shown; Approve refused (`consent.required`).

## Box change after a plan

- Pilot, Jobs or Cell cap changed: plan cleared; state line **owner wording** "The plan was withdrawn because a run option
  changed; make the plan again and read it before approving."

## Start and rerun

- No shown plan, or the boxes differ from the shown plan: code `consent.required`, **owner wording** "make the plan and read
  it first; nothing was sent". Checked before any route is resolved.
- Otherwise unchanged: the runner checks consent, request bytes, usage guard; no fallback, switch or resend.
