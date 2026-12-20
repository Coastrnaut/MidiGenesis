# Contract: plan.lessons v1 (MG-1975)

Block (appended to the plan system text after a blank line when `PlanPromptOptions.lessons` is true and the prompt
version is 2 or 3):

```
Advisory lessons (optional advice from offline notes on symbolic songs; nobody listened, and they are not shown to
improve songs; the plan rules above always win, and the song stays original):
- register_floor_width: <text> (source: 4dfaf356b:docs/lab/songs2/NOTES.md)
- ... one line per lesson, in the data-model order
```

Pinned by SHA-256 in tests/core_standalone/prompt_kit_check.cpp. No check, finding or score reads the lessons.
