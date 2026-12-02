# Data model: MG-603 First-run guided tour

## TourState (per user, settings key `ui/guidedTour/state`)

| Value | Meaning | Automatic offer |
|---|---|---|
| `not_seen` (or empty / missing) | never offered or answered | yes (start screen, once) |
| `declined` | the start screen with the offer closed without taking it; also any unknown non-empty value | no |
| `skipped` | the tour was closed before finishing (Skip tour, Escape, window close) | no |
| `completed` | Finish on the last step | no |

Transitions: start screen closed without the tour: not_seen → declined (other states unchanged). Tour ended:
any → completed (finished) or skipped (not finished). Help > Guided tour... never changes the state by itself.

## TourStep (static table, 7 rows)

`id` (start, compose_ai, connect, generate, edit, panels, review), `title`, `text` (≤ 60 words), `keys` (key or
command in words), `reference` (MG-605 anchor of the place described, e.g. `ref-page-start`).

## TourSession (navigation)

`index` 0..6; `next()` (on the last step: finished), `back()` (no-op on step 0), `finished()`; position text
"Step N of 7".
