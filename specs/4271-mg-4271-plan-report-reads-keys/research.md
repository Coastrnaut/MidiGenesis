# Research: MG-4271

## R1 Where the rule lives
Decision: test the product function `planTranslation` (the report the plan check stores) with an inline synthetic plan
whose KEY line is replaced per pair, as plan_edit_check does. Rationale: it is the function the product caller uses
(llm_song_plan.cpp:816); the report's key row is its first row. Alternative: drive `studio song create` (ai.brief_key_text
does this for the kept cases); rejected for the new pairs because the plan there follows the brief, so a plan in another
key (AC-2) cannot be made through it.

## R2 What a key without a mode is
Decision: "E" is E major (`planKeyFromText`), "A#" is A# major; A# and Bb have pitch class 10, so A# against Bb major
is kept. "D minor" against F major: pitch classes 2 and 5 differ, so changed (relative keys are different keys).

## R3 Stored reports
Decision: AC-3 is proven at the stored-report reader the history uses: `planTranslationFromJson` on a stored list whose
key row says "changed" for "E" and E major returns "changed" (nothing computed), and `planTranslationJson` of the read
rows dumps byte for byte the stored text. For "texts equal before keep their bytes", the report made today for "E major"
against E major dumps the same bytes as a list written by hand in the pre-MG-3986 form (the words comparison also gave
kept). Alternative: a full attempt through SongSessionPlanner history with an edited stored event; rejected as heavier
and not more telling, since history reads the field only through `readPlanReports` -> `planTranslationFromJson`.

## R4 Plant
Decision: plant-4271-words-compare.diff removes the line that sets the key result from the key rule in `comparedKey`,
so the words comparison decides again; ac01 must go red ("E" against E major becomes changed). ac02 and ac03 stay green
with it (the plant only shows that ac01 catches the old comparison).
