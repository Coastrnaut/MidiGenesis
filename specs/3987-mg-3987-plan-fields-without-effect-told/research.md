# Research: MG-3987

## Which fields act

- **Decision**: Name, key, tempo, metre, and names, bars and order of sections act. Prompt, genre, mood, target duration, instruments, constraints, song kinds and section kinds don't.
- **Rationale**: Read in `src/composer/ai_song_flow.cpp`, `generationPlanText` with `applySections`; approval hands that text to the roles (`src/gui/ai_song_flow.cpp`, `approvePlan`). The kinds change the tasks of the approved session (`src/orchestration/plan_editing.cpp`). The rest goes into the session's stored brief, and no role request that reads it was found.
- **Alternatives considered**: Making the fields act: another feature, because the AI's tracks would have to be asked for again.

## What a change is measured against

- **Decision**: What the editor returns right after it was filled from this AI plan's stored draft.
- **Rationale**: The editor has no field for layers and tuning, cuts "bass, fretless" into two instruments and trims text. Against the stored draft an untouched editor would count as changed.
- **Alternatives considered**: Storing the measure with the saved plan: a second copy that can go stale, while the stored proposal is always there. A copy of the editor's trimming and cutting rules: two rules for one thing.

## When the measure is made

- **Decision**: Each time an AI plan comes into the editor whose id differs from the one that the measure belongs to: fill the form with the AI's draft, read it, put the former content back.
- **Rationale**: The editor may already hold a saved plan of the AI plan (opened from the list, or after a restart). The form does not signal typed values while it is filled (MG-3988).
- **Alternatives considered**: A second, hidden editor: a whole panel for one comparison.

## Where the sentence stands

- **Decision**: Own label under the review line.
- **Rationale**: The review line already carries the plan and up to three values; a screen reader reads this one alone.
- **Alternatives considered**: At the end of the review line: too long to be read. A question box: the ruling excludes it.
