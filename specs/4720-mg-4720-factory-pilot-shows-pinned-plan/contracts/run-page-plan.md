# Contract: Song factory Run page, plan and start (MG-4720)

## Plan

- New folder: plan made with the boxes; pilot, jobs and cell cap pinned in `run.json` (`run_options`); shown as pinned.
- Existing plan, Pilot box = pinned pilot: table pilot rows = first `pinned pilot` rows; caps line:
  **owner wording** "caps: %1 at a time, cell cap %2, pilot %3, purpose %4, USD-eq cap %5, pause at %6% of the five-hour
  window" with %1 and %2 the pinned jobs and cell cap ("none" when the plan pins no cell cap) and %5 = the pinned `usd_eq`
  or "none". For an older plan without `run_options`, %1 and %2 come from the boxes and the line ends with **owner
  wording** "; jobs and cell cap are not pinned in this older plan and are bound to this shown plan".
- Existing plan, Pilot box != pinned pilot: code `factory.pilot_pinned`, **owner wording** "this run folder's plan pins a
  pilot of %1 songs, but the Pilot box says %2; set the box to %1 to read and approve this plan, or choose a new folder for
  another pilot. Nothing was approved or sent". No plan sha shown; Approve refused (`consent.required`).

- Existing plan with `run_options`, Jobs or Cell cap box != pinned value: code `factory.run_options_changed` (from the
  runner), **owner wording** "this run folder's plan pins %1 at a time and cell cap %2, but %3 was given; plan a new folder
  to use other values; nothing was written or sent". No plan sha shown; Approve refused (`consent.required`).

## Command line (same runner rule)

- `factory plan ... [--jobs 1..16] [--cap-cells N]`: pins them in a new plan (usage text **owner wording** "(pinned in the
  plan; run and rerun keep them)").
- `factory run` / `factory rerun` on a folder whose plan pins them: without `--jobs` / `--cap-cells` the pinned values are
  used; another value refuses `factory.run_options_changed` with the text above, nothing written or sent.
- An older plan without `run_options`: unchanged behaviour (per-start options), never extended.

## Box change after a plan

- Pilot, Jobs or Cell cap changed: plan cleared; state line **owner wording** "The plan was withdrawn because a run option
  changed; make the plan again and read it before approving."

## Start and rerun

- No shown plan, or the boxes differ from the shown plan: code `consent.required`, **owner wording** "make the plan and read
  it first; nothing was sent". Checked before any route is resolved.
- Otherwise unchanged: the runner checks consent, request bytes, usage guard; no fallback, switch or resend.
- Every refusal above happens before any route is resolved, tries no other route, resends nothing and leaves
  `consent.json` unchanged (FR-008).
