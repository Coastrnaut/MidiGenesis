# Data Model: Every question of the merge window has a command option

## Request (shared merge action)

| Field | Meaning | Rules |
|---|---|---|
| track | a track number (the window's active track) | optional; not with bars |
| bars | first and last bar, from 1, both included | optional; whole numbers >= 1; swapped when reversed |
| answers | list of (conflict key, choice) | keys unique; choice in keep_current, take incoming, take base |
| answerRest | the choice for every conflict not named (`*`) | optional |

## Answer text

`KEY=CHOICE[,KEY=CHOICE...]`; KEY is `<kind>:<identity>` as in the report (`note:42`, `track:3`, `chord:1920`, `section:4`, `constraint:c1`, `plan:plan`) or `*`; CHOICE is `keep_current`, `take_incoming` or `take_base`. Spaces around items are ignored. Empty text, an item without `=`, an unknown choice or `*` twice are usage errors.

## Report

`answered`: the applied answers as `KEY=CHOICE`, in the conflicts' order (present only when answers were given).
