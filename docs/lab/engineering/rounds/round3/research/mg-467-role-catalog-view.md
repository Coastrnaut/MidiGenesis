# Research notes: MG-467 Role catalog view

Sources: S840 (new); S720, S427 (reused) (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S840 Microsoft HAX Guideline 1 (description; patterns 1A, 1C, 1E) | Help people understand what an AI system can and cannot do, including task and domain gaps | Show all 20 contracts with the capabilities the code really dispatches; label roles no workflow runs as "contract only" | Only runnable roles; every role "available" | `core.agentviz_role_catalog` (capability oracle) |
| S720 NN/g Visibility of system status (Knowledge is power; Appropriate feedback) | People need to know the current state to decide what to do next; keep trouble visible instead of hiding it | Statuses come from stored task states; failed, interrupted and uncertain tasks keep the role "assigned" so they are not read as done | A separate failed status per role | `core.agentviz_role_catalog` (attention states) |
| S427 WCAG 2.2 SC 1.4.1 Use of Color | Colour must not be the only visual means of conveying information | Every status has a word and a unique symbol beside its theme token colour | Colour chips only | `core.agentviz_role_catalog` (unique cues), `test_role_catalog_panel` |

Design notes (project decisions):

- Runnable = durable-plan task kind (MG-358) or staged coordinator stage (MG-212): 16 of 20 roles today; percussion,
  counterpoint and genre specialists and the coordinator profile are contract only.
- Status precedence: open work > completed > skipped; a cancelled sibling never hides a success.
- Sources: durable sessions (newest first), the composer-session record of the latest checkpoint, or none; a source
  that cannot be read gives "unknown" for every role, never a guess.

## Limits

- The panel is not docked into the Studio 2.0 shell yet (seam for the shell integration owner, as for MG-444).
- Screen-reader output is not automated beyond accessible names and the text listing; no manual Narrator claim.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The tests show the behaviour exists, not that it is
usable or musically good.
